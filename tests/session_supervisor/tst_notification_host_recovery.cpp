// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0445: a crash of the notification host no longer ends the compositor
// session (ADR-0019 and ADR-0103 made it fatal, which turned a small daemon's
// crash into the loss of every open application). The host is replaced on the
// shell's paced schedule, with the same in-memory session token, while the
// shell and the session keep running.

#include "qindaqt/session_supervisor/session_process_supervisor.h"

#include <QFile>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <csignal>

using namespace QindaQt::SessionSupervisor;
using std::chrono::milliseconds;

namespace {

[[nodiscard]] SessionProcessOptions holdingOptions(ChildRestartPolicy restart)
{
    SessionProcessOptions options;
    options.notificationHostExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable.clear();
    options.desktopControlsExecutable.clear();
    options.polkitAgentExecutable.clear();
    options.powerDevilExecutable.clear();
    options.globalShortcutDaemonExecutable.clear();
    options.inputMethodDaemonExecutable.clear();
    options.xembedTrayProxyExecutable.clear();
    options.nightLightExecutable.clear();
    options.welcomeExecutable.clear();
    options.keyringExecutable.clear();
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    options.childRestart = restart;
    return options;
}

[[nodiscard]] ChildRestartPolicy pacing(milliseconds initial, milliseconds maximum,
                                        milliseconds stable)
{
    ChildRestartPolicy policy;
    policy.initialDelay = initial;
    policy.maximumDelay = maximum;
    policy.stableRun = stable;
    return policy;
}

// Short enough to run inside a unit test, long enough to observe the order.
[[nodiscard]] ChildRestartPolicy fast()
{
    return pacing(milliseconds{10}, milliseconds{40}, milliseconds{400});
}

[[nodiscard]] QStringList tokenLog(const QString &path)
{
    QFile log(path);
    if (!log.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
}

} // namespace

class NotificationHostRecoveryTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void cleanup() { qunsetenv("QINDAQT_TEST_TOKEN_LOG"); }

    void anExitedHostIsReplacedWhileTheShellAndSessionKeepRunning();
    void theReplacementHostReceivesTheSameSessionToken();
    void aCrashLoopingHostIsPacedAndNeverEndsTheSession();
    void thePacingStartsOverAfterAStableHostRun();
    void stopDuringTheHostDelayDoesNotRespawnTheHost();
    void aHostThatCannotBeLaunchedIsRetriedUntilItCan();
    void theShellIsReplacedWhileTheHostIsStillDown();
};

void NotificationHostRecoveryTests::anExitedHostIsReplacedWhileTheShellAndSessionKeepRunning()
{
    SessionProcessSupervisor supervisor(holdingOptions(fast()));
    QSignalSpy hostRestarted(&supervisor, &SessionProcessSupervisor::notificationHostRestarted);
    QSignalSpy shellRestarted(&supervisor, &SessionProcessSupervisor::shellRestarted);
    QSignalSpy finished(&supervisor, &SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 host = supervisor.notificationHostProcessId();
    const qint64 shell = supervisor.shellProcessId();
    QVERIFY(host > 1);
    QVERIFY(shell > 1);

    // A crash, not a polite exit.
    QCOMPARE(::kill(static_cast<pid_t>(host), SIGKILL), 0);
    QTRY_COMPARE_WITH_TIMEOUT(hostRestarted.size(), 1, 5'000);
    QCOMPARE(hostRestarted.constFirst().at(0).toLongLong(), host);
    const qint64 replacement = hostRestarted.constFirst().at(1).toLongLong();
    QVERIFY(replacement > 1);
    QVERIFY(replacement != host);

    QVERIFY(supervisor.isRunning());
    QCOMPARE(finished.size(), 0);
    QCOMPARE(supervisor.notificationHostProcessId(), replacement);
    QCOMPARE(supervisor.notificationHostRestartCount(), 1);
    // The shell was not touched: its panel, windows and state survive.
    QCOMPARE(supervisor.shellProcessId(), shell);
    QCOMPARE(shellRestarted.size(), 0);
    QVERIFY(supervisor.canLogout());

    supervisor.stop();
    QCOMPARE(supervisor.notificationHostProcessId(), qint64(0));
    QCOMPARE(supervisor.notificationHostRestartCount(), 0);
}

void NotificationHostRecoveryTests::theReplacementHostReceivesTheSameSessionToken()
{
    // The shell authenticates to the host with the token it was started with.
    // A replacement host with another token would leave the surviving shell
    // unable to register, so the token must be the same one.
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString log = directory.filePath(QStringLiteral("tokens"));
    qputenv("QINDAQT_TEST_TOKEN_LOG", log.toLocal8Bit());

    SessionProcessSupervisor supervisor(holdingOptions(fast()));
    QSignalSpy hostRestarted(&supervisor, &SessionProcessSupervisor::notificationHostRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    // Let the first host and the shell record their token before the crash: a
    // helper killed before it has started up records nothing, and on a busy
    // machine that is the usual outcome of killing it at once.
    QTRY_COMPARE_WITH_TIMEOUT(int(tokenLog(log).size()), 2, 10'000);
    QCOMPARE(::kill(static_cast<pid_t>(supervisor.notificationHostProcessId()), SIGKILL), 0);
    QTRY_COMPARE_WITH_TIMEOUT(hostRestarted.size(), 1, 5'000);
    QTRY_COMPARE_WITH_TIMEOUT(int(tokenLog(log).size()), 3, 10'000);
    supervisor.stop();

    QSet<QString> digests;
    QStringList roles;
    for (const QString &line : tokenLog(log)) {
        const QStringList fields = line.split(QLatin1Char(' '));
        QCOMPARE(fields.size(), 3);
        roles.append(fields.at(0));
        digests.insert(fields.at(2));
    }
    roles.sort();
    QCOMPARE(roles, (QStringList{QStringLiteral("host"), QStringLiteral("host"),
                                 QStringLiteral("shell")}));
    QCOMPARE(digests.size(), 1);
}

void NotificationHostRecoveryTests::aCrashLoopingHostIsPacedAndNeverEndsTheSession()
{
    SessionProcessSupervisor supervisor(holdingOptions(fast()));
    QSignalSpy hostRestarted(&supervisor, &SessionProcessSupervisor::notificationHostRestarted);
    QSignalSpy finished(&supervisor, &SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 shell = supervisor.shellProcessId();

    // Six crashes in a row. The old behavior ended the session at the first.
    for (int crash = 0; crash < 6; ++crash) {
        const qint64 host = supervisor.notificationHostProcessId();
        QVERIFY(host > 1);
        QCOMPARE(::kill(static_cast<pid_t>(host), SIGKILL), 0);
        QTRY_COMPARE_WITH_TIMEOUT(hostRestarted.size(), crash + 1, 5'000);
        QCOMPARE(supervisor.notificationHostRestartCount(), crash + 1);
        QVERIFY(supervisor.isRunning());
    }
    QCOMPARE(finished.size(), 0);
    QCOMPARE(supervisor.shellProcessId(), shell);
    supervisor.stop();
}

void NotificationHostRecoveryTests::thePacingStartsOverAfterAStableHostRun()
{
    SessionProcessSupervisor supervisor(holdingOptions(fast()));
    QSignalSpy hostRestarted(&supervisor, &SessionProcessSupervisor::notificationHostRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QCOMPARE(::kill(static_cast<pid_t>(supervisor.notificationHostProcessId()), SIGKILL), 0);
    QTRY_COMPARE_WITH_TIMEOUT(hostRestarted.size(), 1, 5'000);
    QCOMPARE(supervisor.notificationHostRestartCount(), 1);
    // The replacement stays up for the stable run (400 ms): the count resets.
    QTRY_COMPARE_WITH_TIMEOUT(supervisor.notificationHostRestartCount(), 0, 5'000);
    QVERIFY(supervisor.isRunning());
    supervisor.stop();
}

void NotificationHostRecoveryTests::stopDuringTheHostDelayDoesNotRespawnTheHost()
{
    // A delay long enough to stop inside it.
    SessionProcessSupervisor supervisor(holdingOptions(
        pacing(milliseconds{600}, milliseconds{600}, milliseconds{5'000})));
    QSignalSpy hostRestarted(&supervisor, &SessionProcessSupervisor::notificationHostRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QCOMPARE(::kill(static_cast<pid_t>(supervisor.notificationHostProcessId()), SIGKILL), 0);
    QTRY_COMPARE_WITH_TIMEOUT(supervisor.notificationHostRestartCount(), 1, 5'000);
    QCOMPARE(supervisor.notificationHostProcessId(), qint64(0));

    supervisor.stop();
    QTest::qWait(1'000);
    // A logout during the delay must not bring the host back.
    QCOMPARE(hostRestarted.size(), 0);
    QCOMPARE(supervisor.notificationHostProcessId(), qint64(0));
    QVERIFY(!supervisor.isRunning());
}

void NotificationHostRecoveryTests::aHostThatCannotBeLaunchedIsRetriedUntilItCan()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString source = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    const QString disposableHost = directory.filePath(QStringLiteral("disposable-host"));
    QVERIFY(QFile::copy(source, disposableHost));
    QVERIFY(QFile::setPermissions(disposableHost, QFile::permissions(source)));

    SessionProcessOptions options = holdingOptions(fast());
    options.notificationHostExecutable = disposableHost;
    SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy hostRestarted(&supervisor, &SessionProcessSupervisor::notificationHostRestarted);
    QSignalSpy finished(&supervisor, &SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 host = supervisor.notificationHostProcessId();
    // An installed update replaces the host binary while it is running.
    QVERIFY(QFile::remove(disposableHost));
    QCOMPARE(::kill(static_cast<pid_t>(host), SIGKILL), 0);

    QTRY_VERIFY_WITH_TIMEOUT(supervisor.notificationHostRestartCount() >= 3, 5'000);
    QCOMPARE(hostRestarted.size(), 0);
    QCOMPARE(finished.size(), 0);
    QVERIFY(supervisor.isRunning());

    QVERIFY(QFile::copy(source, disposableHost));
    QVERIFY(QFile::setPermissions(disposableHost, QFile::permissions(source)));
    QTRY_COMPARE_WITH_TIMEOUT(hostRestarted.size(), 1, 5'000);
    QCOMPARE(hostRestarted.constFirst().at(0).toLongLong(), host);
    QVERIFY(supervisor.notificationHostProcessId() > 1);
    supervisor.stop();
}

void NotificationHostRecoveryTests::theShellIsReplacedWhileTheHostIsStillDown()
{
    // Host delay 2.5 s, shell delay 1 s (its fixed first retry): the shell
    // must not wait for a healthy host, as ADR-0103 used to require.
    SessionProcessSupervisor supervisor(holdingOptions(
        pacing(milliseconds{2'500}, milliseconds{2'500}, milliseconds{5'000})));
    QSignalSpy hostRestarted(&supervisor, &SessionProcessSupervisor::notificationHostRestarted);
    QSignalSpy shellRestarted(&supervisor, &SessionProcessSupervisor::shellRestarted);
    QSignalSpy finished(&supervisor, &SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 host = supervisor.notificationHostProcessId();
    const qint64 shell = supervisor.shellProcessId();
    QCOMPARE(::kill(static_cast<pid_t>(host), SIGKILL), 0);
    QTRY_COMPARE_WITH_TIMEOUT(supervisor.notificationHostRestartCount(), 1, 5'000);
    QCOMPARE(::kill(static_cast<pid_t>(shell), SIGKILL), 0);

    QTRY_COMPARE_WITH_TIMEOUT(shellRestarted.size(), 1, 5'000);
    QCOMPARE(hostRestarted.size(), 0);
    QCOMPARE(supervisor.notificationHostProcessId(), qint64(0));
    QVERIFY(supervisor.isRunning());

    QTRY_COMPARE_WITH_TIMEOUT(hostRestarted.size(), 1, 8'000);
    QCOMPARE(finished.size(), 0);
    supervisor.stop();
}

QTEST_GUILESS_MAIN(NotificationHostRecoveryTests)

#include "tst_notification_host_recovery.moc"
