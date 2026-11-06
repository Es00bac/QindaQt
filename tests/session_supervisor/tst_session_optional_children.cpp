// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0445: optional session children (secret agent, desktop controls, polkit
// agent, Welcome) as supervised by the real SessionProcessSupervisor. Split from
// tst_session_process_supervisor.cpp, which keeps the essential host/shell,
// Session1 and lifetime-witness behavior, so neither file outgrows the shape
// limit and a failure here names the optional-child contract.

#include "qindaqt/session_supervisor/session_process_supervisor.h"

#include <QSignalSpy>
#include <QtTest>

#include <chrono>
#include <signal.h>
#include <sys/types.h>
#include <utility>

using namespace QindaQt;

namespace {

SessionSupervisor::SessionProcessOptions privateSessionOptions()
{
    SessionSupervisor::SessionProcessOptions options;
    // AGENT-GUARD: general process fixtures must never resolve an installed
    // resident by default. Night Light has its own explicit lifetime fixture.
    options.nightLightExecutable.clear();
    return options;
}

// Short pacing so a child that exits every 20 ms is seen restarting several
// times inside a unit test; production keeps the 1 s .. 30 s defaults.
SessionSupervisor::ChildRestartPolicy fastRestarts()
{
    SessionSupervisor::ChildRestartPolicy policy;
    policy.initialDelay = std::chrono::milliseconds{10};
    policy.maximumDelay = std::chrono::milliseconds{40};
    policy.stableRun = std::chrono::milliseconds{5'000};
    return policy;
}

// The plain helper exits with status 1 after 20 ms: a child that keeps failing.
// (Status 0 would be a child declining to run, which the supervisor retries
// only a few times.)
class FailingHelperScope final {
public:
    FailingHelperScope()
    {
        qunsetenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS");
        qputenv("QINDAQT_TEST_PLAIN_CHILD_EXIT_CODE", "1");
    }
    ~FailingHelperScope() { qunsetenv("QINDAQT_TEST_PLAIN_CHILD_EXIT_CODE"); }
};

} // namespace

class SessionOptionalChildrenTests final : public QObject {
    Q_OBJECT

private slots:
    void optionalSecretAgentKeepsRestartingWithoutBlockingSession();
    void optionalWelcomeStartsAfterShellAndDoesNotRestart();
    void optionalDesktopControlsAndPolkitAgentKeepRestartingWithoutBlockingSession();
    void missingOptionalHelpersAreSkippedWithoutFailingTheSession();
    void emptyHelperOptionsStartNothingAndRetryNothing();
    void optionalChildRestartPacingResetsForANewSession();
};

void SessionOptionalChildrenTests::optionalSecretAgentKeepsRestartingWithoutBlockingSession()
{
    const FailingHelperScope failingHelper;
    auto options = privateSessionOptions();
    options.notificationHostExecutable =
        QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable =
        QStringLiteral(QINDAQT_SESSION_PLAIN_CHILD_HELPER);
    options.childRestart = fastRestarts();
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy restarted(
        &supervisor,
        &SessionSupervisor::SessionProcessSupervisor::networkSecretAgentRestarted);
    QSignalSpy finished(&supervisor,
                        &SessionSupervisor::SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QVERIFY(supervisor.isRunning());
    // The helper exits every 20 ms. The earlier budget stopped after one
    // restart and left NetworkManager without a password agent for the login.
    QTRY_VERIFY_WITH_TIMEOUT(restarted.size() >= 5, 10'000);
    QVERIFY(supervisor.networkSecretAgentRestartCount() >= 5);
    QCOMPARE(finished.size(), 0);
    QVERIFY(supervisor.isRunning());
    supervisor.stop();
    QCOMPARE(supervisor.networkSecretAgentProcessId(), qint64(0));
}

void SessionOptionalChildrenTests::optionalWelcomeStartsAfterShellAndDoesNotRestart()
{
    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", QByteArrayLiteral("30000"));
    const auto environmentGuard = qScopeGuard([] {
        qunsetenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS");
    });
    auto options = privateSessionOptions();
    options.notificationHostExecutable =
        QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable.clear();
    options.welcomeExecutable = QStringLiteral(QINDAQT_SESSION_PLAIN_CHILD_HELPER);
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy finished(&supervisor,
                        &SessionSupervisor::SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QVERIFY(supervisor.shellProcessId() > 1);
    QTRY_VERIFY_WITH_TIMEOUT(supervisor.welcomeProcessId() > 1, 5'000);

    const qint64 welcomeProcessId = supervisor.welcomeProcessId();
    QFile argumentsFile(QStringLiteral("/proc/%1/cmdline").arg(welcomeProcessId));
    QVERIFY(argumentsFile.open(QIODevice::ReadOnly));
    const QByteArray arguments = argumentsFile.readAll();
    QVERIFY(arguments.contains("--first-launch"));

    QCOMPARE(::kill(static_cast<pid_t>(welcomeProcessId), SIGTERM), 0);
    QTRY_COMPARE_WITH_TIMEOUT(supervisor.welcomeProcessId(), qint64(0), 5'000);
    QTest::qWait(100);
    QCOMPARE(supervisor.welcomeProcessId(), qint64(0));
    QVERIFY(supervisor.isRunning());
    QCOMPARE(finished.size(), 0);
    supervisor.stop();
}

void SessionOptionalChildrenTests::optionalDesktopControlsAndPolkitAgentKeepRestartingWithoutBlockingSession()
{
    const FailingHelperScope failingHelper;
    auto options = privateSessionOptions();
    options.notificationHostExecutable =
        QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable.clear();
    options.desktopControlsExecutable =
        QStringLiteral(QINDAQT_SESSION_PLAIN_CHILD_HELPER);
    options.polkitAgentExecutable =
        QStringLiteral(QINDAQT_SESSION_PLAIN_CHILD_HELPER);
    options.childRestart = fastRestarts();
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy desktopControlsRestarted(
        &supervisor,
        &SessionSupervisor::SessionProcessSupervisor::desktopControlsRestarted);
    QSignalSpy polkitAgentRestarted(
        &supervisor,
        &SessionSupervisor::SessionProcessSupervisor::polkitAgentRestarted);
    QSignalSpy finished(&supervisor,
                        &SessionSupervisor::SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QVERIFY(supervisor.isRunning());
    // The polkit agent crashed twice on 2026-10-31 and the one-restart budget
    // left the session without privilege prompts; five restarts each prove
    // there is no longer a budget to spend.
    QTRY_VERIFY_WITH_TIMEOUT(desktopControlsRestarted.size() >= 5, 10'000);
    QTRY_VERIFY_WITH_TIMEOUT(polkitAgentRestarted.size() >= 5, 10'000);
    QVERIFY(supervisor.desktopControlsRestartCount() >= 5);
    QVERIFY(supervisor.polkitAgentRestartCount() >= 5);
    QCOMPARE(finished.size(), 0);
    QVERIFY(supervisor.isRunning());
    supervisor.stop();
    QCOMPARE(supervisor.desktopControlsProcessId(), qint64(0));
    QCOMPARE(supervisor.polkitAgentProcessId(), qint64(0));
}

void SessionOptionalChildrenTests::missingOptionalHelpersAreSkippedWithoutFailingTheSession()
{
    auto options = privateSessionOptions();
    options.notificationHostExecutable =
        QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable.clear();
    options.desktopControlsExecutable =
        QStringLiteral("/nonexistent/qindaqt-desktop-controls");
    options.polkitAgentExecutable.clear();
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy finished(&supervisor,
                        &SessionSupervisor::SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QVERIFY(supervisor.isRunning());
    QCOMPARE(supervisor.desktopControlsProcessId(), qint64(0));
    QCOMPARE(supervisor.polkitAgentProcessId(), qint64(0));
    QCOMPARE(supervisor.desktopControlsRestartCount(), 0);
    QCOMPARE(supervisor.polkitAgentRestartCount(), 0);
    QCOMPARE(finished.size(), 0);
    supervisor.stop();
}

void SessionOptionalChildrenTests::emptyHelperOptionsStartNothingAndRetryNothing()
{
    // An empty option means "no such helper". Resolved against the application
    // directory it used to become that directory (which is "executable"), and
    // every restartable child then exec'd it and failed in a loop all login.
    auto options = privateSessionOptions();
    options.notificationHostExecutable =
        QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable.clear();
    options.desktopControlsExecutable.clear();
    options.polkitAgentExecutable.clear();
    options.removableMediaExecutable.clear();
    options.xembedTrayProxyExecutable.clear();
    options.welcomeExecutable.clear();
    options.childRestart = fastRestarts();
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QTest::qWait(400);
    QCOMPARE(supervisor.networkSecretAgentRestartCount(), 0);
    QCOMPARE(supervisor.desktopControlsRestartCount(), 0);
    QCOMPARE(supervisor.polkitAgentRestartCount(), 0);
    QCOMPARE(supervisor.nightLightRestartCount(), 0);
    QCOMPARE(supervisor.networkSecretAgentProcessId(), qint64(0));
    QCOMPARE(supervisor.desktopControlsProcessId(), qint64(0));
    QCOMPARE(supervisor.removableMediaProcessId(), qint64(0));
    QCOMPARE(supervisor.xembedTrayProxyProcessId(), qint64(0));
    QVERIFY(supervisor.isRunning());
    supervisor.stop();
}

void SessionOptionalChildrenTests::optionalChildRestartPacingResetsForANewSession()
{
    const FailingHelperScope failingHelper;
    auto options = privateSessionOptions();
    options.notificationHostExecutable =
        QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable.clear();
    options.desktopControlsExecutable =
        QStringLiteral(QINDAQT_SESSION_PLAIN_CHILD_HELPER);
    options.polkitAgentExecutable.clear();
    options.childRestart = fastRestarts();
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy restarted(
        &supervisor,
        &SessionSupervisor::SessionProcessSupervisor::desktopControlsRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    // Session one: the short-lived helper keeps being restarted, so the count
    // climbs well past the old budget of one.
    QTRY_VERIFY_WITH_TIMEOUT(restarted.size() >= 4, 10'000);
    QVERIFY(supervisor.desktopControlsRestartCount() >= 4);
    QVERIFY(supervisor.isRunning());
    supervisor.stop();
    QCOMPARE(supervisor.desktopControlsRestartCount(), 0);

    // Session two: the same supervisor object starts the pacing over and the
    // child is supervised again from the beginning.
    const qsizetype before = restarted.size();
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QVERIFY(supervisor.isRunning());
    QVERIFY(supervisor.desktopControlsRestartCount() <= 1);
    QTRY_VERIFY_WITH_TIMEOUT(restarted.size() >= before + 4, 10'000);
    QVERIFY(supervisor.isRunning());
    supervisor.stop();
}

QTEST_GUILESS_MAIN(SessionOptionalChildrenTests)

#include "tst_session_optional_children.moc"
