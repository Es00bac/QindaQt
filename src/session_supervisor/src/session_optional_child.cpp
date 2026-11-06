// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/session_supervisor/session_optional_child.h"

#include "qindaqt/session_supervisor/supervised_process_launcher.h"

#include <QFileInfo>
#include <QLoggingCategory>

#include <limits>
#include <utility>

namespace QindaQt::SessionSupervisor {
namespace {

constexpr int StopTimeoutMilliseconds = 2'000;

Q_LOGGING_CATEGORY(OPTIONAL_CHILD, "qindaqt.session-supervisor")

// AGENT-GUARD: a directory carries the execute bit too. Accepting one would
// make a restartable child exec it, fail, and be retried for the whole session.
bool isLaunchable(const QString &program)
{
    const QFileInfo info(program);
    return !program.isEmpty() && info.isFile() && info.isExecutable();
}

} // namespace

using Platform::Recovery::BackoffPolicy;
using Platform::Recovery::QtRecoveryTimer;
using Platform::Recovery::RecoveryBackoff;
using Platform::Recovery::RecoveryTimer;

OptionalSessionChild::OptionalSessionChild(QString role, QStringList arguments,
                                           QObject *parent)
    : OptionalSessionChild(std::move(role), std::move(arguments), ChildRestartPolicy{}, {},
                           parent)
{
}

OptionalSessionChild::OptionalSessionChild(QString role, QStringList arguments,
                                           ChildRestartPolicy policy,
                                           Platform::Recovery::RecoveryTimerFactory timers,
                                           QObject *parent)
    : QObject(parent)
    , m_role(std::move(role))
    , m_arguments(std::move(arguments))
    , m_policy(policy)
    , m_timers(std::move(timers))
{
    // The backoff timer is created first and the stable-run timer second; the
    // deterministic tests rely on that order.
    setRestartPolicy(m_policy);
    m_stable = m_timers ? m_timers() : nullptr;
    if (!m_stable) {
        m_stable = std::make_unique<QtRecoveryTimer>();
    }
    connect(m_stable.get(), &RecoveryTimer::timeout, this, &OptionalSessionChild::markStable);

    m_process.setProcessChannelMode(QProcess::ForwardedChannels);
    connect(&m_process, &QProcess::finished, this,
            [this](int code, QProcess::ExitStatus status) {
                const bool normal = status == QProcess::NormalExit;
                ended(normal ? QStringLiteral("exited %1").arg(code)
                             : QStringLiteral("crashed"),
                      normal && code == 0);
            });
    connect(&m_process, &QProcess::started, this, [this] {
        m_processId = m_process.processId();
        m_runWasStable = false;
        m_stable->start(m_policy.stableRun);
        if (m_restartCount > 0 && m_previousProcessId > 1) {
            Q_EMIT restarted(m_role, m_previousProcessId, m_processId);
            m_previousProcessId = 0;
        }
    });
    connect(&m_process, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
                if (error == QProcess::FailedToStart) {
                    ended(QStringLiteral("failed to start: %1").arg(m_process.errorString()),
                          false);
                }
            });
}

OptionalSessionChild::~OptionalSessionChild() { stop(); }

void OptionalSessionChild::setRestartPolicy(const ChildRestartPolicy &policy)
{
    m_policy = policy;
    m_backoff = std::make_unique<RecoveryBackoff>(
        BackoffPolicy{policy.initialDelay, policy.maximumDelay}, m_timers);
    connect(m_backoff.get(), &RecoveryBackoff::retry, this, &OptionalSessionChild::attemptRestart);
}

bool OptionalSessionChild::launch()
{
    QString ignored;
    return SupervisedProcessLauncher::start(m_process, m_program, m_arguments, &ignored);
}

void OptionalSessionChild::start(const QString &resolvedProgram)
{
    // A restart that is merely waiting for its delay is the same child; a
    // second start() must not race it with a second process.
    if (isRunning() || isRecovering() || !isLaunchable(resolvedProgram)) {
        return;
    }
    m_program = resolvedProgram;
    m_wanted = true;
    if (!launch()) {
        m_wanted = false;
        m_processId = 0;
    }
}

void OptionalSessionChild::stop() noexcept
{
    // AGENT-GUARD: a stopped session must also cancel a restart that is only
    // waiting for its delay, or the child reappears after logout.
    m_wanted = false;
    m_backoff->cancel();
    m_stable->stop();
    if (m_process.state() == QProcess::NotRunning) {
        m_processId = 0;
        return;
    }
    m_stopping = true;
    Q_EMIT stopRequested(m_role);
    m_process.terminate();
    if (!m_process.waitForFinished(StopTimeoutMilliseconds)) {
        m_process.kill();
        m_process.waitForFinished(StopTimeoutMilliseconds);
    }
    m_stopping = false;
    m_processId = 0;
}

bool OptionalSessionChild::isRunning() const noexcept
{
    return m_process.state() != QProcess::NotRunning;
}

bool OptionalSessionChild::isRecovering() const noexcept
{
    return m_wanted && !isRunning() && m_backoff->pending();
}

void OptionalSessionChild::resetRestartCount() noexcept
{
    // AGENT-GUARD: callers reset only after stop(); resetting a live child
    // would hide a crash loop that is still in progress.
    m_restartCount = 0;
    m_quickCleanExits = 0;
    m_previousProcessId = 0;
    m_backoff->reset();
}

qint64 OptionalSessionChild::processId() const noexcept
{
    return isRunning() ? m_processId : 0;
}

int OptionalSessionChild::restartCount() const noexcept
{
    return m_restartCount;
}

void OptionalSessionChild::ended(const QString &how, bool cleanExit)
{
    m_stable->stop();
    const qint64 endedProcessId = m_processId;
    m_processId = 0;
    if (m_stopping || !m_wanted) {
        return;
    }
    if (endedProcessId > 1) {
        m_previousProcessId = endedProcessId;
    }
    // A clean exit before the run was stable is the child declining to run.
    // Anything else (a crash, a signal, a failure status, a long run that then
    // ended) is a failure to recover from and clears the streak.
    if (cleanExit && !m_runWasStable) {
        ++m_quickCleanExits;
        if (m_policy.maximumQuickCleanExits >= 0
            && m_quickCleanExits >= m_policy.maximumQuickCleanExits) {
            qCInfo(OPTIONAL_CHILD) << m_role << "declined to run" << m_quickCleanExits
                                   << "times in a row (" << how
                                   << "); leaving it stopped for this session";
            m_wanted = false;
            return;
        }
    } else {
        m_quickCleanExits = 0;
    }
    scheduleRestart(how);
}

void OptionalSessionChild::scheduleRestart(const QString &reason)
{
    if (!m_wanted || m_stopping) {
        return;
    }
    if (m_policy.maximumRestarts >= 0 && m_restartCount >= m_policy.maximumRestarts) {
        qCInfo(OPTIONAL_CHILD) << m_role << "ended (" << reason
                               << ") and its restart budget is spent; leaving it stopped";
        m_wanted = false;
        return;
    }
    if (m_restartCount < std::numeric_limits<int>::max()) {
        ++m_restartCount;
    }
    const auto delay = m_backoff->schedule();
    qCInfo(OPTIONAL_CHILD) << m_role << "ended (" << reason << "); restart" << m_restartCount
                           << "in" << delay.count() << "ms";
}

void OptionalSessionChild::attemptRestart()
{
    if (!m_wanted || m_stopping || isRunning()) {
        return;
    }
    // AGENT-NOTE: an installed update can replace the program while it is
    // down. A missing or unlaunchable program is one more failed attempt, not
    // the end of the child: the next attempt finds the new file.
    if (!isLaunchable(m_program)) {
        scheduleRestart(QStringLiteral("program is not executable"));
        return;
    }
    if (!launch()) {
        scheduleRestart(QStringLiteral("could not launch"));
    }
}

void OptionalSessionChild::markStable()
{
    if (m_restartCount != 0) {
        qCInfo(OPTIONAL_CHILD) << m_role << "stable; resetting restart pacing";
    }
    m_runWasStable = true;
    m_restartCount = 0;
    m_quickCleanExits = 0;
    m_backoff->reset();
}

} // namespace QindaQt::SessionSupervisor
