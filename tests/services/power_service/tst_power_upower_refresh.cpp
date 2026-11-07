// SPDX-License-Identifier: GPL-3.0-or-later
//
// Refresh coalescing and change suppression for the UPower adapter. Counting
// EnumerateDevices calls on the fake service counts refresh cycles.

#include "support/fake_power_collaborators.h"
#include "support/fake_upower_service.h"
#include "support/private_bus.h"

#include <qindaqt/services/power_service/adapters/upower_battery_collaborator.h>
#include <qindaqt/services/power_service/power_service_coordinator.h>

#include <QtDBus/QDBusConnection>
#include <QtTest>

#include <memory>

using namespace QindaQt::Power;
using namespace QindaQt::Tests;

namespace {

const QString kBatteryPath =
    QStringLiteral("/org/freedesktop/UPower/devices/battery_BAT0");
const QString kLinePath =
    QStringLiteral("/org/freedesktop/UPower/devices/line_power_AC");

QVariantMap batteryProperties(const double percentage = 55.5)
{
    QVariantMap properties;
    properties.insert(QStringLiteral("Type"), QVariant(uint(2)));
    properties.insert(QStringLiteral("PowerSupply"), QVariant(true));
    properties.insert(QStringLiteral("IsPresent"), QVariant(true));
    properties.insert(QStringLiteral("State"), QVariant(uint(2)));
    properties.insert(QStringLiteral("Percentage"), QVariant(percentage));
    properties.insert(QStringLiteral("BatteryLevel"), QVariant(uint(1)));
    properties.insert(QStringLiteral("Energy"), QVariant(27.5));
    properties.insert(QStringLiteral("EnergyFull"), QVariant(50.0));
    properties.insert(QStringLiteral("EnergyRate"), QVariant(9.5));
    properties.insert(QStringLiteral("TimeToEmpty"), QVariant(qint64(10'432)));
    properties.insert(QStringLiteral("WarningLevel"), QVariant(uint(2)));
    return properties;
}

struct Row
{
    std::unique_ptr<PrivateBus> bus;
    std::unique_ptr<FakeUpowerService> fake;
    QDBusConnection fakeConnection{QStringLiteral("invalid-fake")};
    std::unique_ptr<Upstream::UpowerBatteryCollaborator> adapter;
    FakeProfileCollaborator profiles;
    FakeSessionCollaborator session;
    std::unique_ptr<PowerServiceCoordinator> coordinator;
    std::unique_ptr<QSignalSpy> snapshotSpy;
    std::unique_ptr<QSignalSpy> invalidatedSpy;

    bool start()
    {
        bus = std::make_unique<PrivateBus>();
        if (!bus->start()) {
            return false;
        }
        fakeConnection = bus->openConnection(QStringLiteral("fake"));
        fake = std::make_unique<FakeUpowerService>(fakeConnection);
        if (!fake->registerService()) {
            return false;
        }
        fake->setDevices({{kBatteryPath, batteryProperties()}});
        fake->setOnBattery(true);
        adapter = std::make_unique<Upstream::UpowerBatteryCollaborator>(
            bus->connection);
        coordinator = std::make_unique<PowerServiceCoordinator>(adapter.get(), &profiles,
                                                               &session);
        snapshotSpy = std::make_unique<QSignalSpy>(
            coordinator.get(), &PowerServiceCoordinator::snapshotChanged);
        invalidatedSpy = std::make_unique<QSignalSpy>(
            coordinator.get(), &PowerServiceCoordinator::invalidated);
        coordinator->start();
        profiles.publish(fixtureProfileFacts());
        session.publish(fixtureSessionFacts());
        return true;
    }

    // Lets the leading refresh finish and the throttle window expire.
    bool settle()
    {
        if (!QTest::qWaitFor([&] { return coordinator->snapshot().supplies.size() == 1; })) {
            return false;
        }
        QTest::qWait(700);
        return true;
    }
};

} // namespace

class PowerUpowerRefreshTests final : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void rapidPropertiesChangedCoalesceIntoFewRefreshCycles();
    void identicalFactsPublishNothing();
    void realPercentageChangePublishesExactlyOnce();
    void acUnplugStillPublishesPromptly();
};

void PowerUpowerRefreshTests::rapidPropertiesChangedCoalesceIntoFewRefreshCycles()
{
    Row row;
    QVERIFY(row.start());
    QVERIFY(row.settle());
    const int before = row.fake->enumerateCount();
    // Spaced wider than one fake round trip, so without coalescing each event
    // completes its own refresh cycle (10 cycles); with the leading-edge
    // throttle there is the leading refresh plus at most one trailing refresh.
    for (int i = 0; i < 10; ++i) {
        row.fake->emitDevicePropertiesChanged(kBatteryPath);
        QTest::qWait(20);
    }
    QTest::qWait(900);
    const int cycles = row.fake->enumerateCount() - before;
    QVERIFY2(cycles >= 1 && cycles <= 2, qPrintable(QString::number(cycles)));
}

void PowerUpowerRefreshTests::identicalFactsPublishNothing()
{
    Row row;
    QVERIFY(row.start());
    QVERIFY(row.settle());
    const qsizetype snapshots = row.snapshotSpy->size();
    const qsizetype invalidations = row.invalidatedSpy->size();
    const quint64 revision = row.coordinator->snapshot().revision;
    for (int i = 0; i < 10; ++i) {
        row.fake->emitDevicePropertiesChanged(kBatteryPath);
        QTest::qWait(30);
    }
    QTest::qWait(900);
    QCOMPARE(row.snapshotSpy->size(), snapshots);
    QCOMPARE(row.invalidatedSpy->size(), invalidations);
    QCOMPARE(row.coordinator->snapshot().revision, revision);
}

void PowerUpowerRefreshTests::realPercentageChangePublishesExactlyOnce()
{
    Row row;
    QVERIFY(row.start());
    QVERIFY(row.settle());
    const qsizetype invalidations = row.invalidatedSpy->size();
    const quint64 revision = row.coordinator->snapshot().revision;
    row.fake->setDevices({{kBatteryPath, batteryProperties(80.0)}});
    for (int i = 0; i < 10; ++i) {
        row.fake->emitDevicePropertiesChanged(kBatteryPath);
        QTest::qWait(20);
    }
    QTRY_COMPARE(row.coordinator->snapshot().supplies.constFirst().percentage, 80.0);
    QTest::qWait(900);
    QCOMPARE(row.invalidatedSpy->size(), invalidations + 1);
    QCOMPARE(row.coordinator->snapshot().revision, revision + 1);
}

void PowerUpowerRefreshTests::acUnplugStillPublishesPromptly()
{
    Row row;
    QVERIFY(row.start());
    QVERIFY(row.settle());
    QVERIFY(row.coordinator->snapshot().source.onBattery);
    row.fake->setOnBattery(false);
    QElapsedTimer timer;
    timer.start();
    row.fake->emitServicePropertiesChanged();
    QTRY_VERIFY_WITH_TIMEOUT(!row.coordinator->snapshot().source.onBattery, 1000);
    QVERIFY2(timer.elapsed() < 400, qPrintable(QString::number(timer.elapsed())));
}

QTEST_GUILESS_MAIN(PowerUpowerRefreshTests)
#include "tst_power_upower_refresh.moc"
