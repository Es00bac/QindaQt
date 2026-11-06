// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/services/notification_presentation/presentation_access_token.h"
#include "qindaqt/session_autostart/autostart_catalog.h"
#include "qindaqt/session_supervisor/session_optional_child.h"
#include <qindaqt/platform/recovery_backoff/recovery_backoff.h>
#include <qindaqt/session_supervisor/shell_liveness_policy.h>

#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QtTypes>

#include <chrono>
#include <optional>
#include <memory>

namespace QindaQt::SessionSupervisor {

class FirstLaunchWelcome;
class KeyringSessionLifetime;
class ShellLiveness;
class PortalSessionLifetime;
class SessionAutostartRunner;

struct SessionProcessOptions final {
    QString notificationHostExecutable = QStringLiteral("qindaqt-notification-host");
    QString shellExecutable = QStringLiteral("qindaqt-shell");
    QString networkSecretAgentExecutable =
        QStringLiteral("qindaqt-network-secret-agent");
    QString welcomeExecutable = QStringLiteral("qindaqt-welcome");
    // Production main resolves this; empty isolates private supervisor tests
    // from the host's physical storage and remembered insertion choices.
    QString removableMediaExecutable;
    // Media keys, screenshot launch, and idle display-off. Started after the
    // shell so the compositor's global-shortcut service already exists.
    QString desktopControlsExecutable = QStringLiteral("qindaqt-desktop-controls");
    // Authentication-agent helper for polkit privilege prompts. An empty value
    // means the session has no agent to offer; the caller resolves known
    // distribution paths before constructing the options.
    QString polkitAgentExecutable;
    // Empty disables keyring ownership in private sessions. Production uses
    // the installed native executable; no distribution fallback (ADR-0296).
    QString keyringExecutable;
    // Empty isolates private sessions; production supplies the sibling native
    // portal. Its dedicated session connection binds ordinary display lifetime.
    QString portalExecutable;
    // Night Light schedule authority; D-Bus activation also starts it when
    // Settings is closed, while this session-owned child keeps it resident.
    QString nightLightExecutable = QStringLiteral("/usr/bin/qindaqt-night-light-service");
    // Empty disables the daemon in private sessions; production resolves the
    // distribution PowerDevil executable before constructing this supervisor.
    QString powerDevilExecutable;
    // KGlobalAccel is a separate daemon on Plasma 6. A private QindaQt bus
    // cannot use the distribution's systemd user unit, so production owns the
    // daemon as an optional session child.
    QString globalShortcutDaemonExecutable;
    // The input method daemon behind QT_IM_MODULE/GTK_IM_MODULE/XMODIFIERS,
    // which sessionenvironment.cpp sets when it is installed. Those variables
    // are a promise that something is listening: a toolkit builds its input
    // context once, at startup, and an application that starts while the
    // daemon is absent has no input method for its whole life and never
    // retries. It belongs in this process tree for the same reason as the
    // XEmbed tray proxy -- QindaQt does not activate graphical-session.target,
    // so a systemd user unit hung off it is never started at all. Empty
    // disables it; production resolves the executable.
    QString inputMethodDaemonExecutable;
    // The XEmbed-to-StatusNotifier tray proxy (ADR-0229), which is what gives
    // Wine, Proton and Steam tray icons somewhere to dock. It ships a systemd
    // user unit, but that unit is `WantedBy=graphical-session.target` and
    // QindaQt never activates that target, so systemd would never start it -
    // the same reason PowerDevil and KGlobalAccel live here. Empty disables
    // it; the proxy itself waits for XWayland and exits cleanly when there is
    // no X display at all.
    QString xembedTrayProxyExecutable =
        QStringLiteral("qindaqt-xembed-tray-proxy");
    // Empty roots disable general autostart in a private session. Production
    // qindaqt-session fills this from XDG and starts one batch per login.
    SessionAutostart::ScanOptions autostart;
    // Pacing for the notification host and every optional child (ADR-0445).
    // The shell keeps ADR-0103's constants. Tests shorten it; production keeps
    // the defaults.
    ChildRestartPolicy childRestart;
    ShellLivenessPolicy shellLiveness;
    QString profileId;
    QString themeId;
    qint64 compositorProcessId = 0;
};

// Builds the non-secret portion of the shell process contract. The tokenized
// launcher appends its inherited descriptor after this exact argument list.
[[nodiscard]] std::optional<QStringList> shellProcessArguments(
    const SessionProcessOptions &options, QString *error = nullptr);

// Owns the essential notification host and shell plus optional installed
// network-secret-agent, desktop-controls, polkit-agent, PowerDevil and first-launch
// Welcome children. The host and the shell are session-resident and recover
// independently (ADR-0103, ADR-0445): an unexpected exit of either schedules a
// paced replacement with a fresh token descriptor while the other keeps
// running, so applications and the other process survive. The token never
// leaves supervisor memory; a replacement host presents the same token, and
// the shell re-registers when it sees the new owner. Retry delay is bounded
// and resets after a stable run. Each optional child restarts without limit,
// paced the same way, and never participates in readiness. Welcome starts once
// after the shell, never restarts, and cannot end the session. Only an
// explicit stop or logout and supervisor/compositor death end the session.
class SessionProcessSupervisor final : public QObject {
    Q_OBJECT

public:
    explicit SessionProcessSupervisor(SessionProcessOptions options,
                                      QObject *parent = nullptr);
    ~SessionProcessSupervisor() override;

    [[nodiscard]] bool start(QString *error = nullptr);
    void stop() noexcept;
    void requestLogout();
    [[nodiscard]] bool isRunning() const noexcept;
    [[nodiscard]] bool canLogout() const noexcept;

    // Read-only process diagnostics never transfer ownership. A returned PID
    // is valid only while the corresponding child remains supervised.
    [[nodiscard]] qint64 notificationHostProcessId() const noexcept;
    [[nodiscard]] int notificationHostRestartCount() const noexcept;
    [[nodiscard]] qint64 shellProcessId() const noexcept;
    [[nodiscard]] int shellRestartCount() const noexcept;
    [[nodiscard]] qint64 networkSecretAgentProcessId() const noexcept;
    [[nodiscard]] int networkSecretAgentRestartCount() const noexcept;
    [[nodiscard]] qint64 desktopControlsProcessId() const noexcept;
    [[nodiscard]] int desktopControlsRestartCount() const noexcept;
    [[nodiscard]] qint64 powerDevilProcessId() const noexcept;
    [[nodiscard]] qint64 globalShortcutDaemonProcessId() const noexcept;
    [[nodiscard]] qint64 inputMethodDaemonProcessId() const noexcept;
    [[nodiscard]] qint64 xembedTrayProxyProcessId() const noexcept;
    [[nodiscard]] qint64 polkitAgentProcessId() const noexcept;
    [[nodiscard]] int polkitAgentRestartCount() const noexcept;
    [[nodiscard]] qint64 nightLightProcessId() const noexcept;
    [[nodiscard]] int nightLightRestartCount() const noexcept;
    [[nodiscard]] qint64 welcomeProcessId() const noexcept;
    [[nodiscard]] qint64 removableMediaProcessId() const noexcept;

Q_SIGNALS:
    // The shell stopped pinging and was sent `signalNumber` (SIGABRT, then
    // SIGKILL if it ignored it). The normal shell restart follows.
    void shellLivenessSignalled(qint64 processId, int signalNumber);
    void notificationHostRestarted(qint64 previousProcessId, qint64 processId);
    void shellRestarted(qint64 previousProcessId, qint64 processId);
    void networkSecretAgentRestarted(qint64 previousProcessId,
                                     qint64 processId);
    void desktopControlsRestarted(qint64 previousProcessId, qint64 processId);
    void polkitAgentRestarted(qint64 previousProcessId, qint64 processId);
    void childStopRequested(const QString &role);
    void finished(int exitCode, const QString &message);

private:
    enum class ChildRole {
        NotificationHost,
        Shell,
    };

    [[nodiscard]] QString resolveExecutable(const QString &configured) const;
    [[nodiscard]] bool startShell(QString *error,
                                  qint64 predecessorProcessId = 0);
    void scheduleShellRestart(qint64 predecessorProcessId,
                               const QString &reason);
    void attemptShellRestart();
    void resetShellRestartBackoff();
    [[nodiscard]] bool signalShell(qint64 processId, int signalNumber);
    void scheduleHostRestart(qint64 predecessorProcessId, const QString &reason);
    void attemptHostRestart();
    void resetHostRestartBackoff();
    void startNetworkSecretAgent();
    void startOptionalChildren();
    void startWelcome();
    void childFinished(ChildRole role, int exitCode,
                       QProcess::ExitStatus exitStatus);
    void shellProcessError(QProcess::ProcessError error);
    static void stopChild(QProcess &process) noexcept;

    SessionProcessOptions m_options;
    QProcess m_host;
    QProcess m_shell;
    std::unique_ptr<OptionalSessionChild> m_networkSecretAgent;
    std::unique_ptr<FirstLaunchWelcome> m_welcome;
    std::unique_ptr<SessionAutostartRunner> m_autostart;
    std::unique_ptr<OptionalSessionChild> m_desktopControls;
    std::unique_ptr<OptionalSessionChild> m_removableMedia;
    std::unique_ptr<KeyringSessionLifetime> m_keyring;
    std::unique_ptr<PortalSessionLifetime> m_portal;
    std::unique_ptr<PortalSessionLifetime> m_capturePortal;
    std::unique_ptr<OptionalSessionChild> m_nightLight;
    std::unique_ptr<OptionalSessionChild> m_polkitAgent;
    std::unique_ptr<OptionalSessionChild> m_powerDevil;
    std::unique_ptr<OptionalSessionChild> m_globalShortcutDaemon;
    std::unique_ptr<OptionalSessionChild> m_inputMethodDaemon;
    std::unique_ptr<OptionalSessionChild> m_xembedTrayProxy;
    std::optional<Services::NotificationPresentation::PresentationAccessToken>
        m_token;
    qint64 m_hostProcessId = 0;
    qint64 m_shellProcessId = 0;
    // Host recovery: one armed retry on the shared bounded schedule, and a
    // stable-run timer that returns the schedule to its first delay.
    Platform::Recovery::RecoveryBackoff m_hostRestartBackoff;
    QTimer m_hostStableTimer;
    qint64 m_hostPredecessorProcessId = 0;
    int m_hostRestartCount = 0;
    int m_shellRestartCount = 0;
    int m_shellRestartDelayMilliseconds = 0;
    qint64 m_shellPredecessorProcessId = 0;
    bool m_shellRestartAttemptInProgress = false;
    QTimer m_shellRestartTimer;
    QTimer m_shellStableTimer;
    std::unique_ptr<ShellLiveness> m_shellLiveness;
    bool m_running = false;
    bool m_stopping = false;
};

} // namespace QindaQt::SessionSupervisor
