// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <qindaqt/platform/recovery_backoff/recovery_backoff.h>

#include <QObject>
#include <QSocketNotifier>
#include <QtTypes>

#include <chrono>
#include <memory>

namespace QindaQt::SessionSupervisor {

// AGENT-CONTRACT (ADR-0445): the supervisor's only evidence that qindaqt-shell
// is not hung. The shell pings "WATCHDOG=1" (systemd's sd_notify keep-alive
// line, QindaQt::ServiceWatchdog) on a private datagram socketpair from the
// timer of its GUI thread, so the pings stop exactly when that thread stops
// processing events. Nothing else is trusted: the channel is inherited by the
// shell only (the shell marks it close-on-exec, so applications it starts never
// hold it), the line is matched exactly, and this class decides nothing about
// what to do with a silent shell: it emits unresponsive() once and the
// supervisor owns the signal and the restart.
//
// The first wait is the startup grace (a shell loading QML at login, or under
// heavy load, is slow but alive); the first heartbeat switches to the deadline
// and every later one renews it.
//
// Threading: same-thread QObject. Ownership: the monitor owns the parent end of
// the channel; the caller closes the child end after the child has started.
class ShellLivenessMonitor final : public QObject {
    Q_OBJECT

public:
    ShellLivenessMonitor(std::chrono::milliseconds deadline,
                         std::chrono::milliseconds startupGrace,
                         const Platform::Recovery::RecoveryTimerFactory &timers = {},
                         QObject *parent = nullptr);
    ~ShellLivenessMonitor() override;

    // Opens a fresh channel for the next shell process, closing any previous
    // one, and returns the child's end (to inherit and then close), or -1.
    [[nodiscard]] int openChannel();
    // The process holding the child's end has started: begin the countdown.
    void arm(qint64 processId);
    // The process ended or the session is stopping: cancel and close.
    void disarm();

    [[nodiscard]] bool armed() const noexcept { return m_processId > 0; }
    [[nodiscard]] int heartbeats() const noexcept { return m_heartbeats; }

Q_SIGNALS:
    // Emitted once per armed process whose countdown elapsed without a heartbeat.
    void unresponsive(qint64 processId);

private:
    void drain();
    void closeChannel();
    void elapsed();

    const std::chrono::milliseconds m_deadline;
    const std::chrono::milliseconds m_startupGrace;
    std::unique_ptr<Platform::Recovery::RecoveryTimer> m_timer;
    std::unique_ptr<QSocketNotifier> m_notifier;
    int m_parentEnd = -1;
    qint64 m_processId = 0;
    int m_heartbeats = 0;
    bool m_sawHeartbeat = false;
};

} // namespace QindaQt::SessionSupervisor
