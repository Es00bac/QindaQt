// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/session_supervisor/session_process_supervisor.h"

#include "qindaqt/session_supervisor/direct_parent_process.h"
#include "qindaqt/session_supervisor/session_optional_child.h"
#include "qindaqt/session_supervisor/supervised_process_launcher.h"
#include "qindaqt/session_supervisor/tokenized_process_launcher.h"
#include "first_launch_welcome.h"
#include "keyring_session_lifetime.h"
#include "portal_session_lifetime.h"
#include "session_autostart_runner.h"
#include "shell_liveness.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QLoggingCategory>

#include <algorithm>
#include <csignal>
#include <limits>
#include <sys/types.h>
#include <unistd.h>
#include <utility>

namespace QindaQt::SessionSupervisor {
namespace {

constexpr int StopTimeoutMilliseconds = 2'000;
constexpr int ShellRestartInitialDelayMilliseconds = 1'000;
constexpr int ShellRestartMaximumDelayMilliseconds = 30'000;
// A shell must remain healthy for a meaningful interval before a crash loop
// may return to the first retry delay. This keeps repeated short-lived shells
// paced instead of allowing each replacement to reset the backoff.
constexpr int ShellStableRunMilliseconds = 30'000;

Q_LOGGING_CATEGORY(SESSION_SUPERVISOR, "qindaqt.session-supervisor")

void setError(QString *error, QString message)
{
    if (error != nullptr) {
        *error = std::move(message);
    }
}

} // namespace

std::optional<QStringList> shellProcessArguments(const SessionProcessOptions &options,
                                                 QString *error)
{
    if (!isUsableCompositorProcessId(options.compositorProcessId)) {
        setError(error, QStringLiteral("expected compositor process id is invalid"));
        return std::nullopt;
    }
    QStringList arguments;
    if (!options.profileId.isEmpty()) {
        arguments.append({QStringLiteral("--profile"), options.profileId});
    }
    if (!options.themeId.isEmpty()) {
        arguments.append({QStringLiteral("--theme"), options.themeId});
    }
    arguments.append(
        {QStringLiteral("--compositor-pid"), QString::number(options.compositorProcessId)});
    setError(error, {});
    return arguments;
}

SessionProcessSupervisor::SessionProcessSupervisor(SessionProcessOptions options, QObject *parent)
    : QObject(parent), m_options(std::move(options))
      , m_networkSecretAgent(std::make_unique<OptionalSessionChild>(
            QStringLiteral("network-secret-agent"), QStringList{}))
      , m_welcome(std::make_unique<FirstLaunchWelcome>())
      , m_autostart(std::make_unique<SessionAutostartRunner>(m_options.autostart))
      , m_desktopControls(std::make_unique<OptionalSessionChild>(
            QStringLiteral("desktop-controls"), QStringList{}))
      , m_removableMedia(std::make_unique<OptionalSessionChild>(
            QStringLiteral("removable-media"), QStringList{QStringLiteral("--watch")}))
      , m_keyring(std::make_unique<KeyringSessionLifetime>(this))
      , m_portal(std::make_unique<PortalSessionLifetime>(this))
      , m_capturePortal(std::make_unique<PortalSessionLifetime>(true, this))
      , m_nightLight(std::make_unique<OptionalSessionChild>(
            QStringLiteral("night-light"), QStringList{}))
      , m_polkitAgent(std::make_unique<OptionalSessionChild>(
            QStringLiteral("polkit-agent"), QStringList{}))
      , m_powerDevil(std::make_unique<OptionalSessionChild>(
            QStringLiteral("powerdevil"), QStringList{}))
      , m_globalShortcutDaemon(std::make_unique<OptionalSessionChild>(
            QStringLiteral("global-shortcuts"), QStringList{}))
      , m_inputMethodDaemon(std::make_unique<OptionalSessionChild>(
            QStringLiteral("input-method"),
            QStringList{QStringLiteral("--replace"), QStringLiteral("--xim"),
                        QStringLiteral("--panel"), QStringLiteral("disable"),
                        // AGENT-NOTE: On qinda, IBus 1.5.33 exits 255 with
                        // "Can not execute default config program" when it
                        // resolves this helper implicitly. The installed
                        // Gentoo helper runs when named explicitly; without
                        // it no input context survives session startup.
                        QStringLiteral("--config"),
                        QStringLiteral("/usr/libexec/ibus-dconf")}))
      , m_xembedTrayProxy(std::make_unique<OptionalSessionChild>(
            QStringLiteral("xembed-tray-proxy"), QStringList{}))
      , m_hostRestartBackoff(Platform::Recovery::BackoffPolicy{
            m_options.childRestart.initialDelay, m_options.childRestart.maximumDelay})
{
    // AGENT-CONTRACT (ADR-0445): every optional child restarts for as long as
    // the session lives, with the options' pacing. The keyring child keeps its
    // own bounded policy inside KeyringSessionLifetime.
    for (OptionalSessionChild *child :
         {m_networkSecretAgent.get(), m_desktopControls.get(), m_removableMedia.get(),
          m_nightLight.get(), m_polkitAgent.get(), m_powerDevil.get(),
          m_globalShortcutDaemon.get(), m_inputMethodDaemon.get(),
          m_xembedTrayProxy.get()}) {
        child->setRestartPolicy(m_options.childRestart);
    }
    m_shellRestartTimer.setSingleShot(true);
    m_shellStableTimer.setSingleShot(true);
    m_hostStableTimer.setSingleShot(true);
    m_shellLiveness = std::make_unique<ShellLiveness>(
        m_options.shellLiveness,
        [this](qint64 processId, int signalNumber) { return signalShell(processId, signalNumber); },
        Platform::Recovery::RecoveryTimerFactory{}, this);
    connect(m_shellLiveness.get(), &ShellLiveness::signalled, this,
            &SessionProcessSupervisor::shellLivenessSignalled);
    connect(&m_hostRestartBackoff, &Platform::Recovery::RecoveryBackoff::retry, this,
            &SessionProcessSupervisor::attemptHostRestart);
    connect(&m_hostStableTimer, &QTimer::timeout, this,
            &SessionProcessSupervisor::resetHostRestartBackoff);
    connect(m_networkSecretAgent.get(), &OptionalSessionChild::restarted, this,
            [this](const QString &, qint64 previousProcessId, qint64 processId) {
                Q_EMIT networkSecretAgentRestarted(previousProcessId, processId);
            });
    connect(m_networkSecretAgent.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(&m_shellRestartTimer, &QTimer::timeout, this,
            &SessionProcessSupervisor::attemptShellRestart);
    connect(&m_shellStableTimer, &QTimer::timeout, this,
            &SessionProcessSupervisor::resetShellRestartBackoff);
    connect(m_desktopControls.get(), &OptionalSessionChild::restarted, this,
            [this](const QString &, qint64 previousProcessId, qint64 processId) {
                Q_EMIT desktopControlsRestarted(previousProcessId, processId);
            });
    connect(m_polkitAgent.get(), &OptionalSessionChild::restarted, this,
            [this](const QString &, qint64 previousProcessId, qint64 processId) {
                Q_EMIT polkitAgentRestarted(previousProcessId, processId);
            });
    connect(m_desktopControls.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(m_polkitAgent.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(m_removableMedia.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(m_powerDevil.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(m_globalShortcutDaemon.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(m_inputMethodDaemon.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(m_nightLight.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    connect(m_xembedTrayProxy.get(), &OptionalSessionChild::stopRequested, this,
            [this](const QString &role) { Q_EMIT childStopRequested(role); });
    m_host.setProcessChannelMode(QProcess::ForwardedChannels);
    m_shell.setProcessChannelMode(QProcess::ForwardedChannels);
    connect(&m_host, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        childFinished(ChildRole::NotificationHost, code, status);
    });
    connect(&m_shell, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        childFinished(ChildRole::Shell, code, status);
    });
    connect(&m_shell, &QProcess::errorOccurred, this,
            &SessionProcessSupervisor::shellProcessError);
}

SessionProcessSupervisor::~SessionProcessSupervisor() { stop(); }

bool SessionProcessSupervisor::start(QString *error)
{
    if (m_running || m_stopping) {
        setError(error, QStringLiteral("QindaQt session supervisor is already active"));
        return false;
    }
    if (!shellProcessArguments(m_options, error).has_value()) {
        return false;
    }
    m_shellRestartCount = 0;
    m_shellRestartDelayMilliseconds = 0;
    m_shellPredecessorProcessId = 0;
    m_shellRestartTimer.stop();
    m_shellStableTimer.stop();
    m_shellLiveness->stop();
    m_hostRestartBackoff.reset();
    m_hostStableTimer.stop();
    m_hostRestartCount = 0;
    m_hostPredecessorProcessId = 0;
    // AGENT-GUARD: restart pacing is per session; reset only now that any
    // previous session's children were stopped by stop().
    m_networkSecretAgent->resetRestartCount();
    m_desktopControls->resetRestartCount();
    m_removableMedia->resetRestartCount();
    m_keyring->resetRestartCount();
    m_nightLight->resetRestartCount();
    m_polkitAgent->resetRestartCount();
    m_powerDevil->resetRestartCount();
    m_globalShortcutDaemon->resetRestartCount();
    m_inputMethodDaemon->resetRestartCount();
    m_xembedTrayProxy->resetRestartCount();
    m_hostProcessId = 0;
    m_shellProcessId = 0;
    m_token = Services::NotificationPresentation::PresentationAccessToken::generate();
    const QString hostProgram = resolveExecutable(m_options.notificationHostExecutable);
    if (!TokenizedProcessLauncher::start(m_host, hostProgram, {}, *m_token, error)) {
        m_token.reset();
        return false;
    }
    m_hostProcessId = m_host.processId();

    if (!startShell(error)) {
        m_stopping = true;
        stopChild(m_host);
        m_hostProcessId = 0;
        m_token.reset();
        m_stopping = false;
        return false;
    }
    m_running = true;
    startNetworkSecretAgent();
    startOptionalChildren();
    startWelcome();
    // AGENT-CONTRACT: defer the batch to the first event-loop turn. main
    // registers Session1 and other session bridges after start() returns,
    // before user applications can consume them. A stop before that turn
    // cancels launch; shell replacement never schedules this callback.
    QTimer::singleShot(0, this, [this] {
        if (m_running && !m_stopping)
            m_autostart->startOnce();
    });
    setError(error, {});
    return true;
}

void SessionProcessSupervisor::stop() noexcept
{
    if (m_stopping) {
        return;
    }
    m_stopping = true;
    m_running = false;
    // AGENT-GUARD: Clear running state and hold m_stopping across both waits so
    // reentrant finished signals cannot launch a replacement. The restart
    // count is reset only after both children are stopped for the next session.
    m_token.reset();
    if (m_welcome->isRunning()) {
        Q_EMIT childStopRequested(QStringLiteral("welcome"));
    }
    m_welcome->stop();
    m_autostart->stop();
    m_removableMedia->stop();
    // AGENT-GUARD: a logout must not race a liveness verdict into SIGABRT.
    m_shellLiveness->stop();
    if (m_shell.state() != QProcess::NotRunning) {
        Q_EMIT childStopRequested(QStringLiteral("shell"));
    }
    stopChild(m_shell);
    // AGENT-GUARD: cancel a pending host replacement before stopping the host,
    // or the host reappears after logout.
    m_hostRestartBackoff.cancel();
    m_hostStableTimer.stop();
    if (m_host.state() != QProcess::NotRunning) {
        Q_EMIT childStopRequested(QStringLiteral("notification-host"));
    }
    stopChild(m_host);
    m_networkSecretAgent->stop();
    m_desktopControls->stop();
    m_capturePortal->stop();
    m_portal->stop();
    m_keyring->stop();
    m_nightLight->stop();
    m_polkitAgent->stop();
    m_powerDevil->stop();
    m_globalShortcutDaemon->stop();
    m_inputMethodDaemon->stop();
    // AGENT-GUARD: the tray proxy MUST be stopped here. A survivor keeps
    // owning `_NET_SYSTEM_TRAY_S0`, and the next session's proxy would find
    // the selection taken and go inert by design (ADR-0229) - so logging out
    // and back in would silently lose every Wine/Proton tray icon until the
    // stale process died. Pinned by qindaqt.session-xembed-tray-proxy-lifetime,
    // which caught exactly this omission.
    m_xembedTrayProxy->stop();
    m_shellProcessId = 0;
    m_hostProcessId = 0;
    m_hostRestartBackoff.reset();
    m_hostRestartCount = 0;
    m_hostPredecessorProcessId = 0;
    m_shellRestartCount = 0;
    m_shellRestartDelayMilliseconds = 0;
    m_shellPredecessorProcessId = 0;
    m_shellRestartTimer.stop();
    m_shellStableTimer.stop();
    m_shellLiveness->stop();
    // All optional children are stopped above; their pacing belongs to the
    // next session.
    m_networkSecretAgent->resetRestartCount();
    m_desktopControls->resetRestartCount();
    m_removableMedia->resetRestartCount();
    m_keyring->resetRestartCount();
    m_nightLight->resetRestartCount();
    m_polkitAgent->resetRestartCount();
    m_powerDevil->resetRestartCount();
    m_globalShortcutDaemon->resetRestartCount();
    m_inputMethodDaemon->resetRestartCount();
    m_xembedTrayProxy->resetRestartCount();
    m_stopping = false;
}

void SessionProcessSupervisor::requestLogout()
{
    if (!canLogout()) {
        return;
    }
    stop();
    Q_EMIT finished(0, QStringLiteral("logout requested"));
}

QString SessionProcessSupervisor::resolveExecutable(const QString &configured) const
{
    // AGENT-GUARD: an empty option means "no such helper". Joined onto the
    // application directory it becomes the directory itself, which reports
    // itself executable, and a restartable child would then try to exec it
    // forever. (ADR-0445 made the restarts unlimited and exposed this.)
    if (configured.isEmpty()) {
        return {};
    }
    const QFileInfo requested(configured);
    if (requested.isAbsolute() || configured.contains(QLatin1Char('/'))) {
        return configured;
    }
    const QString sibling = QCoreApplication::applicationDirPath() + QLatin1Char('/') + configured;
    return QFileInfo(sibling).isExecutable() ? sibling : configured;
}

bool SessionProcessSupervisor::startShell(QString *error, qint64 predecessorProcessId)
{
    if (!m_token.has_value()) {
        setError(error, QStringLiteral("presentation token is unavailable"));
        return false;
    }
    auto arguments = shellProcessArguments(m_options, error);
    if (!arguments.has_value()) {
        return false;
    }
    if (predecessorProcessId > 1
        && qEnvironmentVariable("QINDAQT_DEVELOPMENT_CONTROL") == QLatin1String("1")) {
        // This non-secret lineage hint exists only for the private live-test
        // shell. Ordinary production replacements retain their exact argv.
        arguments->append({QStringLiteral("--development-evidence-predecessor-pid"),
                           QString::number(predecessorProcessId)});
    }
    const QString program = resolveExecutable(m_options.shellExecutable);
    // AGENT-CONTRACT (ADR-0445): the shell's liveness channel is one more
    // inherited descriptor beside the one-shot token pipe. It is opened per
    // launch, so a replacement never shares a channel with its predecessor.
    const ShellLiveness::Launch liveness = m_shellLiveness->prepareLaunch();
    arguments->append(liveness.arguments);
    const bool started = TokenizedProcessLauncher::start(m_shell, program, *arguments, *m_token,
                                                         error, liveness.inherited);
    m_shellLiveness->launchFinished(started, started ? m_shell.processId() : 0);
    if (!started) {
        m_shellProcessId = 0;
        return false;
    }
    m_shellProcessId = m_shell.processId();
    m_shellStableTimer.start(ShellStableRunMilliseconds);
    return true;
}

bool SessionProcessSupervisor::signalShell(qint64 processId, int signalNumber)
{
    // AGENT-GUARD: only the shell this supervisor is running right now may be
    // signalled; a verdict that outlived its process must not reach a recycled pid.
    if (!m_running || m_stopping || processId != m_shellProcessId
        || m_shell.state() == QProcess::NotRunning) {
        return false;
    }
    return ::kill(static_cast<pid_t>(processId), signalNumber) == 0;
}

void SessionProcessSupervisor::scheduleShellRestart(qint64 predecessorProcessId,
                                                    const QString &reason)
{
    if (!m_running || m_stopping || m_shellRestartTimer.isActive()) {
        return;
    }
    m_shellStableTimer.stop();
    m_shellPredecessorProcessId = predecessorProcessId;
    if (m_shellRestartCount == 0) {
        m_shellRestartDelayMilliseconds = ShellRestartInitialDelayMilliseconds;
    } else {
        m_shellRestartDelayMilliseconds = std::min(
            ShellRestartMaximumDelayMilliseconds,
            std::max(ShellRestartInitialDelayMilliseconds,
                     m_shellRestartDelayMilliseconds * 2));
    }
    if (m_shellRestartCount < std::numeric_limits<int>::max()) {
        ++m_shellRestartCount;
    }
    qCInfo(SESSION_SUPERVISOR)
        << "shell restart scheduled" << m_shellRestartCount << "in"
        << m_shellRestartDelayMilliseconds << "ms:" << reason;
    m_shellRestartTimer.start(m_shellRestartDelayMilliseconds);
}

void SessionProcessSupervisor::attemptShellRestart()
{
    if (!m_running || m_stopping) {
        return;
    }
    const qint64 predecessorProcessId = m_shellPredecessorProcessId;
    m_shellPredecessorProcessId = 0;
    m_shellRestartAttemptInProgress = true;
    QString error;
    // AGENT-CONTRACT: A replacement reuses only the in-memory session token.
    // TokenizedProcessLauncher creates a new one-shot descriptor, and
    // shellProcessArguments repeats the same authenticated compositor PID.
    const bool started = startShell(&error, predecessorProcessId);
    m_shellRestartAttemptInProgress = false;
    if (started) {
        qCInfo(SESSION_SUPERVISOR) << "shell replacement started"
                                   << m_shellProcessId;
        Q_EMIT shellRestarted(predecessorProcessId, m_shellProcessId);
        return;
    }
    scheduleShellRestart(predecessorProcessId,
                         QStringLiteral("could not start replacement: %1")
                             .arg(error));
}

void SessionProcessSupervisor::resetShellRestartBackoff()
{
    if (!m_running || m_stopping || m_shell.state() == QProcess::NotRunning) {
        return;
    }
    if (m_shellRestartCount != 0) {
        qCInfo(SESSION_SUPERVISOR) << "shell stable; resetting restart backoff";
    }
    m_shellRestartCount = 0;
    m_shellRestartDelayMilliseconds = 0;
    m_shellLiveness->shellStable();
}

void SessionProcessSupervisor::startNetworkSecretAgent()
{
    // Optional autostart is intentionally sibling-only for a bare production
    // name. Searching ambient PATH could launch a foreign development build.
    // OptionalSessionChild declines a missing or non-executable program.
    m_networkSecretAgent->start(resolveExecutable(m_options.networkSecretAgentExecutable));
}

void SessionProcessSupervisor::startOptionalChildren()
{
    // AGENT-CONTRACT: these children start after the shell establishes the
    // compositor session. KGlobalAccel is a separate desktop daemon; keeping
    // it in this tree makes shortcuts available on QindaQt's private bus where
    // the distribution's systemd user activation cannot run. PowerDevil remains
    // an optional transitional child for desktop integrations; native display
    // off runs in NativeLockComposition. Polkit registers prompts for this
    // session. Missing optional executables never prevent login. The
    // XEmbed tray proxy is here for exactly that reason too: its own systemd
    // unit was `WantedBy=graphical-session.target`, so nothing ever started
    // it and Wine/Proton/Steam tray icons had no selection owner to dock
    // with.
    // AGENT-CONTRACT: the input method daemon starts before the user can open
    // anything. A toolkit reads QT_IM_MODULE once and builds its input context
    // at startup; an application launched while the daemon is down has no
    // input method for its whole life, so dictation, the on-screen keyboard
    // and complex-script input all fail in that window with nothing to
    // report. sessionenvironment.cpp sets those variables only when this
    // executable exists, and this is what makes them true.
    m_inputMethodDaemon->start(m_options.inputMethodDaemonExecutable);
    m_globalShortcutDaemon->start(m_options.globalShortcutDaemonExecutable);
    m_powerDevil->start(m_options.powerDevilExecutable);
    // The tray proxy needs the session's XWayland display, which exists once
    // the shell has established the compositor session. It waits for the
    // display itself, so starting it here rather than later is safe.
    m_xembedTrayProxy->start(resolveExecutable(m_options.xembedTrayProxyExecutable));
    m_desktopControls->start(resolveExecutable(m_options.desktopControlsExecutable));
    // AGENT-NOTE (ADR-0290, ADR-0445): a registration conflict exits the agent
    // with status 2; OptionalSessionChild does not inspect the exit code, and
    // its paced schedule (1 s doubling to 30 s) bounds the retries. A crashed
    // agent is therefore replaced without limit, so a second crash no longer
    // leaves the session without privilege prompts.
    m_polkitAgent->start(m_options.polkitAgentExecutable);
    m_keyring->start(m_options.keyringExecutable);
    m_portal->start(resolveExecutable(m_options.portalExecutable), qEnvironmentVariable("WAYLAND_DISPLAY"));
    m_capturePortal->attachCapture(qEnvironmentVariable("WAYLAND_DISPLAY"));
    m_nightLight->start(resolveExecutable(m_options.nightLightExecutable));

    m_removableMedia->start(resolveExecutable(m_options.removableMediaExecutable));
}

void SessionProcessSupervisor::startWelcome()
{
    // AGENT-CONTRACT: Launch only after the essential shell successfully
    // starts. The executable owns its show-next-launch decision; the session
    // supervisor owns only this optional child's lifetime.
    m_welcome->start(resolveExecutable(m_options.welcomeExecutable));
}

void SessionProcessSupervisor::childFinished(ChildRole role, int exitCode,
                                             QProcess::ExitStatus exitStatus)
{
    if (!m_running || m_stopping) {
        return;
    }
    const QString how = exitStatus == QProcess::NormalExit ? QString::number(exitCode)
                                                           : QStringLiteral("abnormally");
    // AGENT-CONTRACT (ADR-0445, superseding ADR-0019/ADR-0103 on host exit):
    // neither essential child ends the session. The host and the shell are
    // replaced independently, on the same paced schedule, so a crash of one
    // costs that process's state and nothing else. Only requestLogout() and
    // supervisor/compositor death end a session.
    if (role == ChildRole::NotificationHost) {
        const qint64 previousProcessId = m_hostProcessId;
        m_hostProcessId = 0;
        m_hostStableTimer.stop();
        scheduleHostRestart(previousProcessId,
                            QStringLiteral("notification host exited %1").arg(how));
        return;
    }
    const qint64 previousProcessId = m_shellProcessId;
    m_shellProcessId = 0;
    m_shellLiveness->shellExited();
    scheduleShellRestart(previousProcessId, QStringLiteral("shell exited %1").arg(how));
}

void SessionProcessSupervisor::scheduleHostRestart(qint64 predecessorProcessId,
                                                   const QString &reason)
{
    if (!m_running || m_stopping) {
        return;
    }
    if (predecessorProcessId > 1) {
        m_hostPredecessorProcessId = predecessorProcessId;
    }
    if (m_hostRestartCount < std::numeric_limits<int>::max()) {
        ++m_hostRestartCount;
    }
    const auto delay = m_hostRestartBackoff.schedule();
    qCInfo(SESSION_SUPERVISOR) << "notification host restart scheduled" << m_hostRestartCount
                               << "in" << delay.count() << "ms:" << reason;
}

void SessionProcessSupervisor::attemptHostRestart()
{
    if (!m_running || m_stopping || !m_token.has_value()
        || m_host.state() != QProcess::NotRunning) {
        return;
    }
    const qint64 predecessorProcessId = m_hostPredecessorProcessId;
    QString error;
    // AGENT-CONTRACT: the replacement host gets a new one-shot descriptor that
    // carries the same in-memory session token. The shell keeps running and
    // re-registers with the new owner (NotificationPresentationClient handles
    // an owner change), so its token never has to leave the supervisor.
    if (!TokenizedProcessLauncher::start(
            m_host, resolveExecutable(m_options.notificationHostExecutable), {}, *m_token,
            &error)) {
        scheduleHostRestart(predecessorProcessId,
                            QStringLiteral("could not start replacement: %1").arg(error));
        return;
    }
    m_hostProcessId = m_host.processId();
    m_hostPredecessorProcessId = 0;
    m_hostStableTimer.start(m_options.childRestart.stableRun);
    qCInfo(SESSION_SUPERVISOR) << "notification host replacement started" << m_hostProcessId;
    Q_EMIT notificationHostRestarted(predecessorProcessId, m_hostProcessId);
}

void SessionProcessSupervisor::resetHostRestartBackoff()
{
    if (!m_running || m_stopping || m_host.state() == QProcess::NotRunning) {
        return;
    }
    if (m_hostRestartCount != 0) {
        qCInfo(SESSION_SUPERVISOR) << "notification host stable; resetting restart backoff";
    }
    m_hostRestartCount = 0;
    m_hostRestartBackoff.reset();
}

void SessionProcessSupervisor::shellProcessError(QProcess::ProcessError error)
{
    if (error != QProcess::FailedToStart || !m_running || m_stopping
        || m_shellRestartAttemptInProgress) {
        return;
    }
    m_shellLiveness->shellExited();
    const qint64 predecessorProcessId = m_shellProcessId;
    m_shellProcessId = 0;
    scheduleShellRestart(predecessorProcessId,
                         QStringLiteral("shell failed to start: %1")
                             .arg(m_shell.errorString()));
}

void SessionProcessSupervisor::stopChild(QProcess &process) noexcept
{
    if (process.state() == QProcess::NotRunning) {
        return;
    }
    process.terminate();
    if (!process.waitForFinished(StopTimeoutMilliseconds)) {
        process.kill();
        process.waitForFinished(StopTimeoutMilliseconds);
    }
}

} // namespace QindaQt::SessionSupervisor
