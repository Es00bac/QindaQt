// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/services/notification_presentation/presentation_access_token.h"
#include "qindaqt/session_supervisor/direct_parent_process.h"
#include "qindaqt/session_supervisor/session_process_supervisor.h"
#include "qindaqt/session_supervisor/session_service.h"
#include "qindaqt/session_supervisor/tokenized_process_launcher.h"

#include <QFile>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QProcess>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <cerrno>
#include <limits>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/wait.h>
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

class ChildSubreaperScope final {
public:
    ChildSubreaperScope()
    {
        m_active = ::prctl(PR_GET_CHILD_SUBREAPER, &m_previous) == 0
                   && ::prctl(PR_SET_CHILD_SUBREAPER, 1) == 0;
    }

    ~ChildSubreaperScope()
    {
        if (m_active) {
            ::prctl(PR_SET_CHILD_SUBREAPER, m_previous);
        }
    }

    [[nodiscard]] bool active() const noexcept { return m_active; }

private:
    int m_previous = 0;
    bool m_active = false;
};

std::optional<pid_t> startLifetimeParent(QProcess &parent, const QStringList &arguments,
                                         QString *error)
{
    parent.start(QStringLiteral(QINDAQT_SESSION_PARENT_DEATH_HELPER), arguments);
    if (!parent.waitForStarted(5'000) || !parent.waitForReadyRead(5'000)) {
        *error = parent.errorString();
        return std::nullopt;
    }
    const QString line = QString::fromUtf8(parent.readLine()).trimmed();
    const QStringList fields = line.split(QLatin1Char(' '));
    bool valid = false;
    const qint64 processId = fields.size() == 2 ? fields.at(1).toLongLong(&valid) : 0;
    if (!valid || fields.constFirst() != QLatin1String("ready")
        || !SessionSupervisor::isUsableCompositorProcessId(processId)) {
        *error = QStringLiteral("invalid lifetime-helper report: %1").arg(line);
        return std::nullopt;
    }
    return static_cast<pid_t>(processId);
}

std::optional<int> reapAfterParentDeath(pid_t childProcessId)
{
    constexpr int Attempts = 500;
    for (int attempt = 0; attempt < Attempts; ++attempt) {
        int status = 0;
        const pid_t result = ::waitpid(childProcessId, &status, WNOHANG);
        if (result == childProcessId) {
            return status;
        }
        if (result < 0 && errno != EINTR && errno != ECHILD) {
            return std::nullopt;
        }
        QThread::msleep(10);
    }
    return std::nullopt;
}

} // namespace

class SessionProcessSupervisorTests final : public QObject {
    Q_OBJECT

private slots:
    void launcherPassesASecretOnlyThroughTheDescriptor();
    void validatesCompositorProcessIdentifiers();
    void parentDeathTerminatesTheWitnessedSessionChild();
    void supervisorDeathTerminatesATokenizedChild();
    void buildsTheExactNonSecretShellArguments();
    void supervisorKeepsResidentHostAcrossRepeatedShellCrashes();
    void supervisorRestartsShellOnceWithoutRestartingHost();
    void supervisorResetsBackoffAfterStableShellRun();
    void supervisorStopsDuringShellRestartDelayWithoutRespawn();
    void supervisorKeepsSessionAliveWhenReplacementLaunchFails();
    void supervisorRollsBackWhenTheSecondChildCannotStart();
    void session1AuthenticatesShellAndStopsChildrenInOrder();
    void optionalSecretAgentKeepsRestartingWithoutBlockingSession();
    void optionalWelcomeStartsAfterShellAndDoesNotRestart();
    void optionalDesktopControlsAndPolkitAgentKeepRestartingWithoutBlockingSession();
    void missingOptionalHelpersAreSkippedWithoutFailingTheSession();
    void emptyHelperOptionsStartNothingAndRetryNothing();
    void optionalChildRestartPacingResetsForANewSession();
    void session1DescriptorMatchesTheFixedSurface();
};

void SessionProcessSupervisorTests::launcherPassesASecretOnlyThroughTheDescriptor()
{
    const auto token = Services::NotificationPresentation::PresentationAccessToken::generate();
    const QString secret = token.toHex();
    QProcess child;
    QString error;
    QVERIFY2(SessionSupervisor::TokenizedProcessLauncher::start(
                 child, QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER),
                 {QStringLiteral("--quick-exit")}, token, &error),
             qPrintable(error));
    QVERIFY(child.waitForFinished(5'000));
    QCOMPARE(child.exitStatus(), QProcess::NormalExit);
    QCOMPARE(child.exitCode(), 0);
    QVERIFY(child.readAllStandardOutput().contains("token-channel-ok host"));
    QVERIFY(!child.arguments().join(QLatin1Char(' ')).contains(secret));
    const QString descriptor = child.arguments().constLast();
    bool valid = false;
    QVERIFY(descriptor.toInt(&valid) >= 3);
    QVERIFY(valid);
    QCOMPARE(child.arguments(),
             QStringList({QStringLiteral("--quick-exit"), QStringLiteral("--presentation-token-fd"),
                          descriptor}));
}

void SessionProcessSupervisorTests::validatesCompositorProcessIdentifiers()
{
    QVERIFY(!SessionSupervisor::isUsableCompositorProcessId(-1));
    QVERIFY(!SessionSupervisor::isUsableCompositorProcessId(0));
    QVERIFY(!SessionSupervisor::isUsableCompositorProcessId(1));
    QVERIFY(SessionSupervisor::isUsableCompositorProcessId(2));
    constexpr qint64 MaximumProcessId = static_cast<qint64>(std::numeric_limits<pid_t>::max());
    QVERIFY(SessionSupervisor::isUsableCompositorProcessId(MaximumProcessId));
    if constexpr (MaximumProcessId < std::numeric_limits<qint64>::max()) {
        QVERIFY(!SessionSupervisor::isUsableCompositorProcessId(MaximumProcessId + 1));
    }
}

void SessionProcessSupervisorTests::parentDeathTerminatesTheWitnessedSessionChild()
{
    ChildSubreaperScope subreaper;
    QVERIFY(subreaper.active());
    QProcess parent;
    QString error;
    const auto childProcessId =
        startLifetimeParent(parent, {QStringLiteral("--spawn-witness")}, &error);
    QVERIFY2(childProcessId.has_value(), qPrintable(error));
    parent.kill();
    QVERIFY(parent.waitForFinished(5'000));

    const auto status = reapAfterParentDeath(*childProcessId);
    QVERIFY(status.has_value());
    QVERIFY(WIFSIGNALED(*status));
    QCOMPARE(WTERMSIG(*status), SIGKILL);
}

void SessionProcessSupervisorTests::supervisorDeathTerminatesATokenizedChild()
{
    ChildSubreaperScope subreaper;
    QVERIFY(subreaper.active());
    QProcess parent;
    QString error;
    const auto childProcessId = startLifetimeParent(
        parent,
        {QStringLiteral("--spawn-token-child"), QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER)},
        &error);
    QVERIFY2(childProcessId.has_value(), qPrintable(error));
    parent.kill();
    QVERIFY(parent.waitForFinished(5'000));

    const auto status = reapAfterParentDeath(*childProcessId);
    QVERIFY(status.has_value());
    QVERIFY(WIFSIGNALED(*status));
    QCOMPARE(WTERMSIG(*status), SIGKILL);
}

void SessionProcessSupervisorTests::buildsTheExactNonSecretShellArguments()
{
    auto options = privateSessionOptions();
    options.profileId = QStringLiteral("test-shell-role");
    options.themeId = QStringLiteral("test-theme");
    options.compositorProcessId = 42'424;
    QString error;
    const auto arguments = SessionSupervisor::shellProcessArguments(options, &error);
    QVERIFY2(arguments.has_value(), qPrintable(error));
    QCOMPARE(*arguments,
             QStringList({QStringLiteral("--profile"), QStringLiteral("test-shell-role"),
                          QStringLiteral("--theme"), QStringLiteral("test-theme"),
                          QStringLiteral("--compositor-pid"), QStringLiteral("42424")}));

    options.compositorProcessId = 0;
    QVERIFY(!SessionSupervisor::shellProcessArguments(options, &error).has_value());
    QVERIFY(!error.isEmpty());
}

void SessionProcessSupervisorTests::supervisorKeepsResidentHostAcrossRepeatedShellCrashes()
{
    auto options = privateSessionOptions();
    options.notificationHostExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy restarted(&supervisor, &SessionSupervisor::SessionProcessSupervisor::shellRestarted);
    QSignalSpy finished(&supervisor, &SessionSupervisor::SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QVERIFY(supervisor.isRunning());
    const qint64 hostProcessId = supervisor.notificationHostProcessId();
    for (int crash = 0; crash < 3; ++crash) {
        const qint64 shellProcessId = supervisor.shellProcessId();
        QVERIFY(shellProcessId > 1);
        QCOMPARE(::kill(static_cast<pid_t>(shellProcessId), SIGTERM), 0);
        QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), crash + 1, 5'000);
        QCOMPARE(supervisor.notificationHostProcessId(), hostProcessId);
        QVERIFY(supervisor.isRunning());
        QCOMPARE(supervisor.shellRestartCount(), crash + 1);
    }
    QCOMPARE(finished.size(), 0);
    supervisor.stop();
}

void SessionProcessSupervisorTests::supervisorRestartsShellOnceWithoutRestartingHost()
{
    auto options = privateSessionOptions();
    options.notificationHostExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy restarted(&supervisor, &SessionSupervisor::SessionProcessSupervisor::shellRestarted);
    QSignalSpy finished(&supervisor, &SessionSupervisor::SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 hostProcessId = supervisor.notificationHostProcessId();
    const qint64 shellProcessId = supervisor.shellProcessId();
    QVERIFY(hostProcessId > 1);
    QVERIFY(shellProcessId > 1);

    QCOMPARE(::kill(static_cast<pid_t>(shellProcessId), SIGTERM), 0);
    QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), 1, 5'000);
    QCOMPARE(restarted.constFirst().at(0).toLongLong(), shellProcessId);
    const qint64 replacementProcessId = restarted.constFirst().at(1).toLongLong();
    QVERIFY(replacementProcessId > 1);
    QVERIFY(replacementProcessId != shellProcessId);
    QCOMPARE(supervisor.notificationHostProcessId(), hostProcessId);
    QCOMPARE(supervisor.shellProcessId(), replacementProcessId);
    QCOMPARE(supervisor.shellRestartCount(), 1);
    QVERIFY(supervisor.isRunning());
    QCOMPARE(finished.size(), 0);

    supervisor.stop();
    QVERIFY(!supervisor.isRunning());
    QCOMPARE(supervisor.notificationHostProcessId(), 0);
    QCOMPARE(supervisor.shellProcessId(), 0);
    QCOMPARE(supervisor.shellRestartCount(), 0);
    QCOMPARE(finished.size(), 0);
}

void SessionProcessSupervisorTests::supervisorResetsBackoffAfterStableShellRun()
{
    auto options = privateSessionOptions();
    options.notificationHostExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy restarted(&supervisor, &SessionSupervisor::SessionProcessSupervisor::shellRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));

    const qint64 initialShellProcessId = supervisor.shellProcessId();
    QCOMPARE(::kill(static_cast<pid_t>(initialShellProcessId), SIGTERM), 0);
    QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), 1, 5'000);
    QCOMPARE(supervisor.shellRestartCount(), 1);
    QTRY_COMPARE_WITH_TIMEOUT(supervisor.shellRestartCount(), 0, 35'000);
    QVERIFY(supervisor.shellProcessId() > 1);
    QVERIFY(supervisor.isRunning());
    supervisor.stop();
}

void SessionProcessSupervisorTests::supervisorStopsDuringShellRestartDelayWithoutRespawn()
{
    auto options = privateSessionOptions();
    options.notificationHostExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy restarted(&supervisor, &SessionSupervisor::SessionProcessSupervisor::shellRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 shellProcessId = supervisor.shellProcessId();
    QVERIFY(shellProcessId > 1);
    QCOMPARE(::kill(static_cast<pid_t>(shellProcessId), SIGTERM), 0);
    QTRY_COMPARE_WITH_TIMEOUT(supervisor.shellRestartCount(), 1, 2'000);
    supervisor.stop();
    QTest::qWait(1'500);
    QCOMPARE(restarted.size(), 0);
    QVERIFY(!supervisor.isRunning());
}

void SessionProcessSupervisorTests::supervisorKeepsSessionAliveWhenReplacementLaunchFails()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());
    const QString source = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    const QString disposableShell =
        temporaryDirectory.filePath(QStringLiteral("disposable-shell-helper"));
    QVERIFY(QFile::copy(source, disposableShell));
    QVERIFY(QFile::setPermissions(disposableShell, QFile::permissions(source)));

    auto options = privateSessionOptions();
    options.notificationHostExecutable = source;
    options.shellExecutable = disposableShell;
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy restarted(&supervisor, &SessionSupervisor::SessionProcessSupervisor::shellRestarted);
    QSignalSpy finished(&supervisor, &SessionSupervisor::SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 hostProcessId = supervisor.notificationHostProcessId();
    const qint64 initialShellProcessId = supervisor.shellProcessId();
    QVERIFY(hostProcessId > 1);
    QVERIFY(initialShellProcessId > 1);
    QVERIFY(QFile::remove(disposableShell));

    QCOMPARE(::kill(static_cast<pid_t>(initialShellProcessId), SIGTERM), 0);
    QTRY_COMPARE_WITH_TIMEOUT(supervisor.shellRestartCount(), 2, 4'000);
    QCOMPARE(restarted.size(), 0);
    QCOMPARE(finished.size(), 0);
    QCOMPARE(supervisor.notificationHostProcessId(), hostProcessId);
    QVERIFY(supervisor.isRunning());
    QVERIFY(!supervisor.canLogout());

    QVERIFY(QFile::copy(source, disposableShell));
    QVERIFY(QFile::setPermissions(disposableShell, QFile::permissions(source)));
    QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), 1, 5'000);
    QVERIFY(supervisor.isRunning());
    QCOMPARE(supervisor.notificationHostProcessId(), hostProcessId);
    supervisor.stop();
}

void SessionProcessSupervisorTests::supervisorRollsBackWhenTheSecondChildCannotStart()
{
    auto options = privateSessionOptions();
    options.notificationHostExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral("/definitely/missing/qindaqt-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QString error;
    QVERIFY(!supervisor.start(&error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!supervisor.isRunning());
}

void SessionProcessSupervisorTests::session1AuthenticatesShellAndStopsChildrenInOrder()
{
    qputenv("QINDAQT_TEST_SESSION1_LOGOUT", QByteArrayLiteral("1"));
    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", QByteArrayLiteral("30000"));
    const auto environmentGuard = qScopeGuard([] {
        qunsetenv("QINDAQT_TEST_SESSION1_LOGOUT");
        qunsetenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS");
    });
    auto options = privateSessionOptions();
    options.notificationHostExecutable =
        QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable =
        QStringLiteral(QINDAQT_SESSION_PLAIN_CHILD_HELPER);
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    SessionSupervisor::SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy finished(&supervisor,
                        &SessionSupervisor::SessionProcessSupervisor::finished);
    QSignalSpy stopping(
        &supervisor,
        &SessionSupervisor::SessionProcessSupervisor::childStopRequested);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    SessionSupervisor::SessionService service(
        supervisor, QDBusConnection::sessionBus());
    QVERIFY2(service.start(&error), qPrintable(error));

    QDBusInterface unauthorized(
        QStringLiteral("org.qindaqt.Session1"),
        QStringLiteral("/org/qindaqt/Session1"),
        QStringLiteral("org.qindaqt.Session1"),
        QDBusConnection::sessionBus());
    QDBusPendingCallWatcher deniedWatcher(
        unauthorized.asyncCall(QStringLiteral("CanLogout")));
    QSignalSpy deniedFinished(&deniedWatcher, &QDBusPendingCallWatcher::finished);
    QTRY_COMPARE_WITH_TIMEOUT(deniedFinished.size(), 1, 2'000);
    const QDBusPendingReply<bool> denied = deniedWatcher;
    QVERIFY(!denied.isValid());
    QCOMPARE(denied.error().name(),
             QStringLiteral("org.qindaqt.Session1.Error.Unauthorized"));

    QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 5'000);
    QCOMPARE(finished.first().at(0).toInt(), 0);
    QCOMPARE(finished.first().at(1).toString(), QStringLiteral("logout requested"));
    QCOMPARE(stopping.size(), 3);
    QCOMPARE(stopping.at(0).at(0).toString(), QStringLiteral("shell"));
    QCOMPARE(stopping.at(1).at(0).toString(), QStringLiteral("notification-host"));
    QCOMPARE(stopping.at(2).at(0).toString(), QStringLiteral("network-secret-agent"));
    QVERIFY(!supervisor.isRunning());
    QVERIFY(!supervisor.canLogout());
}

void SessionProcessSupervisorTests::optionalSecretAgentKeepsRestartingWithoutBlockingSession()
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

void SessionProcessSupervisorTests::optionalWelcomeStartsAfterShellAndDoesNotRestart()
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

void SessionProcessSupervisorTests::optionalDesktopControlsAndPolkitAgentKeepRestartingWithoutBlockingSession()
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

void SessionProcessSupervisorTests::missingOptionalHelpersAreSkippedWithoutFailingTheSession()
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

void SessionProcessSupervisorTests::emptyHelperOptionsStartNothingAndRetryNothing()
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

void SessionProcessSupervisorTests::session1DescriptorMatchesTheFixedSurface()
{
    QFile descriptor(QStringLiteral(QINDAQT_SESSION1_XML));
    QVERIFY(descriptor.open(QIODevice::ReadOnly));
    const QByteArray xml = descriptor.readAll();
    QVERIFY(xml.contains("interface name=\"org.qindaqt.Session1\""));
    QCOMPARE(xml.count("method name=\"CanLogout\""), 1);
    QCOMPARE(xml.count("method name=\"Logout\""), 1);
    QCOMPARE(xml.count("direction=\"out\""), 1);
}

void SessionProcessSupervisorTests::optionalChildRestartPacingResetsForANewSession()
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

QTEST_GUILESS_MAIN(SessionProcessSupervisorTests)

#include "tst_session_process_supervisor.moc"
