// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/apps/settings_power/source_power_settings.h>
#include "power_settings_test_support.h"
#include "../../../support/settings_client_fixture.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
using namespace QindaQt;
using namespace Apps::SettingsPower;
using namespace Services::SettingsClient;
using namespace Apps::SettingsPower::TestSupport;
namespace {
struct Fixture {
  Tests::FakeSettingsTransport transport;
  SettingsClient settings{transport, SourcePowerSettings::scopedKeys(), {200, 0, {10}}};
  FakePowerTransport powerTransport;
  Power::PowerClient power{&powerTransport};
  SourcePowerSettings model{power, settings};
  QVariantMap values;
  Fixture() {
    QFile schema(QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings/schema-v2.json"));
    QVERIFY(schema.open(QIODevice::ReadOnly));
    for (const auto &item : QJsonDocument::fromJson(schema.readAll()).object().value("settings").toArray()) {
      const auto row = item.toObject(); const auto key = row.value("key").toString();
      if (SourcePowerSettings::scopedKeys().contains(key)) {
        auto value = row.value("default").toVariant();
        if (row.value("type").toString() == QStringLiteral("integer")) value = QVariant::fromValue<qint64>(value.toLongLong());
        values.insert(key, value);
      }
    }
    QVERIFY(settings.start()); Q_EMIT transport.ownerChanged(":1.20");
    QTRY_COMPARE(transport.snapshots.size(), 1);
    const auto request = transport.snapshots.takeFirst();
    Q_EMIT transport.snapshotReceived(request.token, request.owner, Tests::fakeSnapshotWire(0, values));
    QVERIFY(model.available());
    publish(power, powerTransport, readySnapshot());
  }
};
}
class SourcePowerSettingsTests final : public QObject {
  Q_OBJECT
private Q_SLOTS:
  void sourceRulesAreExplicitAndNeverInventExecution() {
    Fixture f;
    QCOMPARE(f.model.sourceRows().size(), 3);
    QVERIFY(!f.model.profilesEnabled()); QVERIFY(!f.model.nativeIdleReady());
    for (const auto &row : f.model.sourceRows()) {
      QVERIFY(row.toMap().value("confirmed").toBool());
      QVERIFY(!row.toMap().value("lidEnabled").toBool());
    }
    Q_EMIT f.powerTransport.idleInhibitorsChanged(":1.80", 7, 0);
    QVERIFY(f.model.nativeIdleReady());
    Q_EMIT f.powerTransport.idleInhibitorsChanged(":1.99", 0, 0);
    QVERIFY(f.model.nativeIdleReady()); // foreign owner cannot revoke current truth
    Q_EMIT f.powerTransport.idleInhibitorsChanged(":1.80", 0, 0);
    QVERIFY(!f.model.nativeIdleReady());
  }
  void boundsAndUnknownFieldsNeverReachSettings() {
    Fixture f;
    QVERIFY(!f.model.setPreference("other", "lidEnabled", true));
    QVERIFY(!f.model.setPreference("ac", "command", "bad"));
    QVERIFY(!f.model.setPreference("ac", "lidEnabled", "true"));
    QVERIFY(!f.model.setPreference("ac", "sleepMode", "shell"));
    QVERIFY(!f.model.setPreference("ac", "idleSeconds", 3.5));
    QVERIFY(!f.model.setSeconds("ac", "idleSeconds", 14401));
    QVERIFY(!f.model.setSeconds("ac", "lidEnabled", 1));
    QVERIFY(!f.model.setCriticalAction("reboot"));
    QVERIFY(!f.model.setCriticalSeconds(4)); QVERIFY(!f.model.setCriticalSeconds(301));
    QVERIFY(f.transport.commits.isEmpty());
  }
  void eachSaveRequiresFreshExactReadbackAndOwnerLossDoesNotReplay() {
    Fixture f;
    QVERIFY(f.model.setPreference("battery", "sleepMode", "suspend-then-hibernate"));
    QTRY_COMPARE(f.transport.commits.size(), 1);
    const auto write = f.transport.commits.takeFirst();
    const QString key = QStringLiteral("power.sleep.battery.mode");
    f.values[key] = QStringLiteral("suspend-then-hibernate");
    Q_EMIT f.transport.commitReceived(write.token, write.owner, Tests::fakeCommitWire(
        Services::SettingsProtocol::SettingsWireStatus::Applied, 0, 1, {{key, f.values[key]}}));
    QVERIFY(f.model.busy()); QTRY_COMPARE(f.transport.snapshots.size(), 1);
    const auto readback = f.transport.snapshots.takeFirst();
    Q_EMIT f.transport.snapshotReceived(readback.token, readback.owner, Tests::fakeSnapshotWire(1, f.values));
    QTRY_VERIFY(!f.model.busy());
    QCOMPARE(f.model.sourceRows().at(1).toMap().value("sleepMode").toString(), QStringLiteral("suspend-then-hibernate"));
    QVERIFY(f.model.setPreference("battery", "lidEnabled", true)); QTRY_COMPARE(f.transport.commits.size(), 1);
    Q_EMIT f.transport.ownerChanged(QString{});
    QTRY_VERIFY(!f.model.available()); QVERIFY(!f.model.busy()); QVERIFY(!f.model.errorText().isEmpty());
    QTest::qWait(80); QCOMPARE(f.transport.commits.size(), 1);
  }
};
QTEST_GUILESS_MAIN(SourcePowerSettingsTests)
#include "tst_source_power_settings.moc"
