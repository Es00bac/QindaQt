// SPDX-License-Identifier: LGPL-3.0-or-later
#include "shell_liveness_monitor.h"

#include <QByteArray>

#include <sys/socket.h>
#include <unistd.h>

#include <utility>

namespace QindaQt::SessionSupervisor {
namespace {

constexpr QByteArrayView KeepAlive{"WATCHDOG=1"};

} // namespace

using Platform::Recovery::QtRecoveryTimer;
using Platform::Recovery::RecoveryTimer;

ShellLivenessMonitor::ShellLivenessMonitor(std::chrono::milliseconds deadline,
                                           std::chrono::milliseconds startupGrace,
                                           const Platform::Recovery::RecoveryTimerFactory &timers,
                                           QObject *parent)
    : QObject(parent)
    , m_deadline(deadline)
    , m_startupGrace(startupGrace)
    , m_timer(timers ? timers() : nullptr)
{
    if (!m_timer) {
        m_timer = std::make_unique<QtRecoveryTimer>();
    }
    connect(m_timer.get(), &RecoveryTimer::timeout, this, &ShellLivenessMonitor::elapsed);
}

ShellLivenessMonitor::~ShellLivenessMonitor() { closeChannel(); }

int ShellLivenessMonitor::openChannel()
{
    disarm();
    int ends[2] = {-1, -1};
    if (::socketpair(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0, ends) != 0) {
        return -1;
    }
    m_parentEnd = ends[0];
    m_notifier = std::make_unique<QSocketNotifier>(m_parentEnd, QSocketNotifier::Read);
    connect(m_notifier.get(), &QSocketNotifier::activated, this, [this] { drain(); });
    return ends[1];
}

void ShellLivenessMonitor::arm(qint64 processId)
{
    if (m_parentEnd < 0 || processId <= 1) {
        return;
    }
    m_processId = processId;
    // A heartbeat that raced ahead of this call has already been counted; the
    // process is then past its startup, so only the deadline applies.
    m_timer->start(m_sawHeartbeat ? m_deadline : m_startupGrace);
}

void ShellLivenessMonitor::disarm()
{
    m_timer->stop();
    m_processId = 0;
    m_heartbeats = 0;
    m_sawHeartbeat = false;
    closeChannel();
}

void ShellLivenessMonitor::closeChannel()
{
    m_notifier.reset();
    if (m_parentEnd >= 0) {
        ::close(m_parentEnd);
        m_parentEnd = -1;
    }
}

void ShellLivenessMonitor::drain()
{
    char buffer[64];
    for (;;) {
        const ssize_t size = ::recv(m_parentEnd, buffer, sizeof(buffer), MSG_DONTWAIT);
        if (size < 0) {
            return;
        }
        if (QByteArrayView(buffer, static_cast<qsizetype>(size)) != KeepAlive) {
            continue;
        }
        ++m_heartbeats;
        m_sawHeartbeat = true;
        if (armed()) {
            m_timer->start(m_deadline);
        }
    }
}

void ShellLivenessMonitor::elapsed()
{
    const qint64 processId = m_processId;
    if (processId <= 1) {
        return;
    }
    // AGENT-GUARD: this loop may itself have been stalled (a long blocking call
    // in qindaqt-session, a resume from suspend), in which case pings that
    // arrived before the deadline are still unread and the timer can be
    // dispatched before the socket. Read them before blaming the shell; a ping
    // renews the countdown inside drain(). Without this a healthy shell would be
    // aborted whenever the supervisor was the slow one.
    if (m_parentEnd >= 0) {
        const int before = m_heartbeats;
        drain();
        if (m_heartbeats != before) {
            return;
        }
    }
    // One report per process; the supervisor disarms when the process ends.
    m_processId = 0;
    Q_EMIT unresponsive(processId);
}

} // namespace QindaQt::SessionSupervisor
