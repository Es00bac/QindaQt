// SPDX-License-Identifier: LGPL-3.0-or-later

// ADR-0445: a resident service whose session bus disappears exits with a
// failure status, so `Restart=on-failure` brings a fresh process back when the
// bus does. The earlier `Disconnected -> quit()` exited 0, which systemd treats
// as "finished": the unit stayed stopped until a client happened to activate it.

#include "qindaqt/platform/service_watchdog/bus_loss_exit.h"

#include <QDBusConnection>
#include <QProcess>
#include <QSignalSpy>
#include <QtTest>

#include <vector>

using namespace QindaQt::Platform::ServiceWatchdog;

namespace {

class PrivateBusDaemon final {
public:
    ~PrivateBusDaemon() { stop(); }

    bool start()
    {
        m_process.start(QStringLiteral(QINDAQT_DBUS_DAEMON_EXECUTABLE),
                        {QStringLiteral("--session"), QStringLiteral("--nofork"),
                         QStringLiteral("--print-address=1")});
        if (!m_process.waitForStarted(5'000) || !m_process.waitForReadyRead(5'000)) {
            return false;
        }
        m_address = QString::fromUtf8(m_process.readLine()).trimmed();
        return !m_address.isEmpty();
    }

    void stop() noexcept
    {
        if (m_process.state() == QProcess::NotRunning) {
            return;
        }
        m_process.terminate();
        if (!m_process.waitForFinished(5'000)) {
            m_process.kill();
            m_process.waitForFinished(5'000);
        }
    }

    [[nodiscard]] const QString &address() const noexcept { return m_address; }

private:
    QProcess m_process;
    QString m_address;
};

} // namespace

class BusLossExitTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void theStatusIsAFailureThatSystemdRestarts();
    void aLostBusExitsOnceWithTheFailureStatus();
    void aLiveBusNeverExits();
    void anInvalidConnectionIsReportedNotArmed();
};

void BusLossExitTests::theStatusIsAFailureThatSystemdRestarts()
{
    // 0 would be "finished": Restart=on-failure leaves the unit stopped.
    QVERIFY(BusLostExitStatus != 0);
    // The status Network1 already uses to ask for a fresh owner (EX_TEMPFAIL).
    QCOMPARE(BusLostExitStatus, 75);
}

void BusLossExitTests::aLostBusExitsOnceWithTheFailureStatus()
{
    PrivateBusDaemon daemon;
    QVERIFY2(daemon.start(), "could not start a private dbus-daemon");
    const QString name = QStringLiteral("bus-loss-exit-lost");
    QDBusConnection bus = QDBusConnection::connectToBus(daemon.address(), name);
    QVERIFY(bus.isConnected());

    QObject context;
    std::vector<int> statuses;
    QVERIFY(exitOnBusLoss(&context, bus, [&statuses](int status) { statuses.push_back(status); }));
    QTest::qWait(150);
    QVERIFY(statuses.empty());

    // The daemon dies: a genuine bus loss, observed by the connection.
    daemon.stop();
    QTRY_VERIFY_WITH_TIMEOUT(!statuses.empty(), 5'000);
    QTest::qWait(200);
    QCOMPARE(statuses.size(), std::size_t{1});
    QCOMPARE(statuses.front(), BusLostExitStatus);
    QVERIFY(statuses.front() != 0);
    QDBusConnection::disconnectFromBus(name);
}

void BusLossExitTests::aLiveBusNeverExits()
{
    PrivateBusDaemon daemon;
    QVERIFY2(daemon.start(), "could not start a private dbus-daemon");
    const QString name = QStringLiteral("bus-loss-exit-live");
    QDBusConnection bus = QDBusConnection::connectToBus(daemon.address(), name);
    QVERIFY(bus.isConnected());

    std::vector<int> statuses;
    {
        QObject context;
        QVERIFY(exitOnBusLoss(&context, bus, [&statuses](int status) { statuses.push_back(status); }));
        QTest::qWait(400);
        QVERIFY(statuses.empty());
    }
    // The guard dies with its context; a later loss calls nothing.
    daemon.stop();
    QTest::qWait(300);
    QVERIFY(statuses.empty());
    QDBusConnection::disconnectFromBus(name);
}

void BusLossExitTests::anInvalidConnectionIsReportedNotArmed()
{
    QObject context;
    QVERIFY(!exitOnBusLoss(&context, QDBusConnection(QStringLiteral("bus-loss-exit-absent"))));
    // No guard is left behind to fire on nothing.
    QVERIFY(context.children().isEmpty());
}

QTEST_GUILESS_MAIN(BusLossExitTests)

#include "tst_bus_loss_exit.moc"
