// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "shell_liveness_monitor.h"

#include <qindaqt/platform/recovery_backoff/recovery_backoff.h>
#include <qindaqt/session_supervisor/shell_liveness_policy.h>

#include <QList>
#include <QObject>
#include <QStringList>
#include <QtTypes>

#include <functional>
#include <memory>

namespace QindaQt::SessionSupervisor {

// AGENT-CONTRACT (ADR-0445): the supervisor's reaction to a shell whose event
// loop stopped. It owns the liveness channel for each launch (through
// ShellLivenessMonitor), picks the signal, and escalates; it never restarts the
// shell. A signalled shell ends like a crashed one and the supervisor's normal
// paced restart, with the same token, takes over.
//
//  - The first `maximumCoreDumps` hangs in a row get SIGABRT, so a core records
//    where the GUI thread was stuck; later ones get SIGKILL, so a persistent
//    hang cannot fill the disk. shellStable() restarts the count.
//  - A shell still alive `abortGrace` after SIGABRT (it ignored it, or its core
//    is stuck) is killed.
//
// AGENT-GUARD: signals go through the injected Signaller, never straight to a
// process id. The supervisor's implementation refuses any process that is not
// the shell it is supervising right now, which keeps a late verdict (or the
// escalation timer) from signalling a recycled pid.
//
// Threading: same-thread QObject. Ownership: this object holds the child's end
// of the channel only between prepareLaunch() and launchFinished().
class ShellLiveness final : public QObject {
    Q_OBJECT

public:
    // Sends `signalNumber` to `processId`; false when that process is not the
    // supervised shell any more (nothing was sent).
    using Signaller = std::function<bool(qint64 processId, int signalNumber)>;

    struct Launch {
        QStringList arguments;  // appended to the shell's command line
        QList<int> inherited;   // descriptors the child must inherit
    };

    ShellLiveness(ShellLivenessPolicy policy, Signaller signaller,
                  const Platform::Recovery::RecoveryTimerFactory &timers = {},
                  QObject *parent = nullptr);
    ~ShellLiveness() override;

    // Opens a fresh channel for the next shell process. Empty when the check is
    // off or the channel could not be opened (the shell then runs unwatched).
    [[nodiscard]] Launch prepareLaunch();
    // The launch attempt is over: closes the child's end and, on success, starts
    // the countdown for `processId`.
    void launchFinished(bool started, qint64 processId);
    // The shell ended (or its start failed): cancel the countdown and escalation.
    void shellExited();
    // The shell ran long enough to be called healthy: restart the abort count.
    void shellStable();
    // The session is stopping or starting over.
    void stop();

Q_SIGNALS:
    // A signal was sent to the shell because it stopped pinging.
    void signalled(qint64 processId, int signalNumber);

private:
    void unresponsive(qint64 processId);
    void escalate();
    void closeChildEnd();

    const ShellLivenessPolicy m_policy;
    const Signaller m_signaller;
    ShellLivenessMonitor m_monitor;
    std::unique_ptr<Platform::Recovery::RecoveryTimer> m_escalation;
    int m_childEnd = -1;
    int m_hangCount = 0;
    qint64 m_abortedProcessId = 0;
};

} // namespace QindaQt::SessionSupervisor
