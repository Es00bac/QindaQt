// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0445: the packaged Settings1 process, started directly against a private
// bus daemon that is then killed, ends with a FAILURE status. It used to exit 0
// (`Disconnected -> quit()`), which systemd's Restart=on-failure treats as a
// clean finish: the unit stayed stopped after the bus came back. The sibling
// process-lifecycle test only proves the process disappears; it cannot see the
// status because the daemon, not the test, spawns that process. A duplicate
// beside a live owner, by contrast, must exit 0 so systemd lets it settle.

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QtTest>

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

namespace {
QProcessEnvironment serviceEnvironment(const QString &busAddress, const QTemporaryDir &directory)
{
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("DBUS_SESSION_BUS_ADDRESS"), busAddress);
    environment.insert(QStringLiteral("XDG_CONFIG_HOME"),
                       QDir(directory.path()).filePath(QStringLiteral("config")));
    environment.insert(QStringLiteral("QINDAQT_SETTINGS_SCHEMA_DIR"),
                       QStringLiteral(QINDAQT_SOURCE_DIR "/data/settings"));
    environment.remove(QStringLiteral("DBUS_STARTER_ADDRESS"));
    environment.remove(QStringLiteral("DBUS_STARTER_BUS_TYPE"));
    environment.remove(QStringLiteral("NOTIFY_SOCKET"));
    environment.remove(QStringLiteral("WATCHDOG_USEC"));
    return environment;
}
} // namespace

class SettingsServiceBusLossStatusTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void exitsWithAFailureStatusWhenTheBusIsLost();
    void exitsCleanlyWhenASiblingAlreadyServesTheName();
};


// A duplicate Settings1 beside a live owner used to exit 3, which the unit's
// Restart=on-failure with StartLimitIntervalSec=0 retries without end.
void SettingsServiceBusLossStatusTests::exitsCleanlyWhenASiblingAlreadyServesTheName()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    PrivateBusDaemon daemon;
    QVERIFY2(daemon.start(), "could not start a private dbus-daemon");
    const QString siblingName = QStringLiteral("settings-name-sibling");
    QDBusConnection sibling = QDBusConnection::connectToBus(daemon.address(), siblingName);
    QVERIFY(sibling.isConnected());
    QVERIFY(sibling.registerService(QStringLiteral("org.qindaqt.Settings1")));

    QProcess service;
    service.setProcessEnvironment(serviceEnvironment(daemon.address(), directory));
    service.start(QStringLiteral(QINDAQT_SETTINGS_SERVICE_EXECUTABLE), {});
    QVERIFY2(service.waitForStarted(5'000), qPrintable(service.errorString()));
    QVERIFY2(service.waitForFinished(10'000), "the duplicate did not stop beside the live owner");
    QCOMPARE(service.exitStatus(), QProcess::NormalExit);
    QVERIFY2(service.exitCode() == 0, service.readAllStandardError().constData());
    QCOMPARE(sibling.interface()->serviceOwner(QStringLiteral("org.qindaqt.Settings1")).value(),
             sibling.baseService());
    QDBusConnection::disconnectFromBus(siblingName);
}

void SettingsServiceBusLossStatusTests::exitsWithAFailureStatusWhenTheBusIsLost()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    PrivateBusDaemon daemon;
    QVERIFY2(daemon.start(), "could not start a private dbus-daemon");

    QProcess service;
    service.setProcessEnvironment(serviceEnvironment(daemon.address(), directory));
    service.start(QStringLiteral(QINDAQT_SETTINGS_SERVICE_EXECUTABLE), {});
    QVERIFY2(service.waitForStarted(5'000), qPrintable(service.errorString()));

    const QString observer = QStringLiteral("settings-bus-loss-observer");
    QDBusConnection bus = QDBusConnection::connectToBus(daemon.address(), observer);
    QVERIFY(bus.isConnected());
    QTRY_VERIFY_WITH_TIMEOUT(
        bus.interface()->isServiceRegistered(QStringLiteral("org.qindaqt.Settings1")), 10'000);

    // The bus daemon dies under the running service.
    daemon.stop();
    QVERIFY2(service.waitForFinished(10'000), "the service did not exit when its bus was lost");
    QCOMPARE(service.exitStatus(), QProcess::NormalExit);
    QVERIFY2(service.exitCode() != 0,
             "exit status 0 is 'finished' to systemd: the unit would not be restarted");
    QCOMPARE(service.exitCode(), 75);
    QDBusConnection::disconnectFromBus(observer);
}

QTEST_GUILESS_MAIN(SettingsServiceBusLossStatusTests)

#include "tst_settings_service_bus_loss_status.moc"
