// SPDX-License-Identifier: LGPL-3.0-or-later
#include "shell_liveness.h"

#include <QLoggingCategory>

#include <csignal>
#include <unistd.h>
#include <utility>

namespace QindaQt::SessionSupervisor {
namespace {

Q_LOGGING_CATEGORY(SHELL_LIVENESS, "qindaqt.session-supervisor")

} // namespace

using Platform::Recovery::QtRecoveryTimer;
using Platform::Recovery::RecoveryTimer;

ShellLiveness::ShellLiveness(ShellLivenessPolicy policy, Signaller signaller,
                             const Platform::Recovery::RecoveryTimerFactory &timers, QObject *parent)
    : QObject(parent)
    , m_policy(policy)
    , m_signaller(std::move(signaller))
    , m_monitor(policy.deadline, policy.startupGrace, timers, this)
    , m_escalation(timers ? timers() : nullptr)
{
    if (!m_escalation) {
        m_escalation = std::make_unique<QtRecoveryTimer>();
    }
    connect(&m_monitor, &ShellLivenessMonitor::unresponsive, this, &ShellLiveness::unresponsive);
    connect(m_escalation.get(), &RecoveryTimer::timeout, this, &ShellLiveness::escalate);
}

ShellLiveness::~ShellLiveness() { closeChildEnd(); }

ShellLiveness::Launch ShellLiveness::prepareLaunch()
{
    closeChildEnd(); // an attempt that never reported
    if (!m_policy.enabled) {
        return {};
    }
    m_childEnd = m_monitor.openChannel();
    if (m_childEnd < 0) {
        qCWarning(SHELL_LIVENESS) << "shell liveness channel unavailable; the shell starts without"
                                     " hang detection";
        return {};
    }
    return {{QStringLiteral("--liveness-fd"), QString::number(m_childEnd),
             QStringLiteral("--liveness-interval-ms"),
             QString::number(m_policy.heartbeatInterval.count())},
            {m_childEnd}};
}

void ShellLiveness::launchFinished(bool started, qint64 processId)
{
    const bool watched = m_childEnd >= 0;
    closeChildEnd(); // the child holds its own copy now
    if (!watched) {
        return;
    }
    if (started) {
        m_monitor.arm(processId);
    } else {
        m_monitor.disarm();
    }
}

void ShellLiveness::shellExited()
{
    m_monitor.disarm();
    m_escalation->stop();
    m_abortedProcessId = 0;
}

void ShellLiveness::shellStable() { m_hangCount = 0; }

void ShellLiveness::stop()
{
    closeChildEnd();
    shellExited();
    m_hangCount = 0;
}

void ShellLiveness::closeChildEnd()
{
    if (m_childEnd >= 0) {
        ::close(m_childEnd);
        m_childEnd = -1;
    }
}

void ShellLiveness::unresponsive(qint64 processId)
{
    const int hangs = m_hangCount + 1;
    const int signalNumber = hangs <= m_policy.maximumCoreDumps ? SIGABRT : SIGKILL;
    if (!m_signaller(processId, signalNumber)) {
        return; // the shell ended or was replaced while the verdict was reached
    }
    m_hangCount = hangs;
    qCWarning(SHELL_LIVENESS) << "shell" << processId << "stopped answering; hang" << hangs
                              << "-> signal" << signalNumber;
    Q_EMIT signalled(processId, signalNumber);
    if (signalNumber == SIGABRT) {
        m_abortedProcessId = processId;
        m_escalation->start(m_policy.abortGrace);
    }
}

void ShellLiveness::escalate()
{
    const qint64 processId = std::exchange(m_abortedProcessId, 0);
    // Still there after the grace: it ignored SIGABRT or its core dump is stuck.
    if (processId <= 1 || !m_signaller(processId, SIGKILL)) {
        return;
    }
    qCWarning(SHELL_LIVENESS) << "shell" << processId << "did not exit after SIGABRT; killed it";
    Q_EMIT signalled(processId, SIGKILL);
}

} // namespace QindaQt::SessionSupervisor
