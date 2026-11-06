// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <qindaqt/platform/recovery_backoff/recovery_backoff.h>

#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QtTypes>

#include <chrono>
#include <memory>

namespace QindaQt::SessionSupervisor {

// How a supervised child comes back after it ends. The defaults are the
// shell's (ADR-0103): 1, 2, 4, 8, 16, then 30 seconds between attempts, and a
// run of 30 seconds starts the schedule over.
struct ChildRestartPolicy final {
    std::chrono::milliseconds initialDelay{1'000};
    std::chrono::milliseconds maximumDelay{30'000};
    // A child that stays up this long is healthy again: the next failure waits
    // initialDelay and restartCount() returns to zero.
    std::chrono::milliseconds stableRun{30'000};
    // Restarts allowed before the child is left stopped for the rest of the
    // session, counted from the last stable run. Negative means no limit.
    int maximumRestarts = -1;
    // A child that exits with status 0 before it has been stable is declining
    // to run (NightLight yields to the instance that already owns its bus
    // name), not failing. It is retried, in case it only raced a sibling that
    // was shutting down, but after this many in a row it is left alone for the
    // rest of the session instead of being respawned every 30 seconds. A crash,
    // a signal or a non-zero status always restarts. Negative means no limit.
    int maximumQuickCleanExits = 3;
};

// One optional supervised session child. `start` is given the already-resolved
// program and silently declines an empty or non-executable one: an absent
// optional helper must never make the session unusable. The child never
// participates in readiness and cannot end the session; `stopRequested(role)`
// fires only when a live child is about to be terminated.
//
// AGENT-CONTRACT (ADR-0445): after an unexpected exit the child is restarted
// for as long as the session lives, paced by ChildRestartPolicy. The earlier
// one-restart budget left polkit prompts, media keys, tray icons and the
// network secret agent permanently dead after a second crash. Only two things
// may stop the restarts: a policy with an explicit maximumRestarts (the
// keyring, which D-Bus activation also restarts), and a run of quick clean
// exits (a child that keeps politely declining to run). A child that must be
// restarted after it chose to exit has to exit with a non-zero status.
//
// Threading: same-thread QObject; every signal is emitted from the owning
// thread's event loop. Ownership: the child process is killed with this object.
class OptionalSessionChild final : public QObject {
    Q_OBJECT

public:
    OptionalSessionChild(QString role, QStringList arguments, QObject *parent = nullptr);
    // `timers` seeds the restart and stable-run timers; tests inject
    // Platform::Recovery::ManualRecoveryTimer through it.
    OptionalSessionChild(QString role, QStringList arguments, ChildRestartPolicy policy,
                         Platform::Recovery::RecoveryTimerFactory timers,
                         QObject *parent = nullptr);
    ~OptionalSessionChild() override;

    OptionalSessionChild(const OptionalSessionChild &) = delete;
    OptionalSessionChild &operator=(const OptionalSessionChild &) = delete;

    // Replaces the pacing. Call before start(); a pending restart is cancelled.
    void setRestartPolicy(const ChildRestartPolicy &policy);

    void start(const QString &resolvedProgram);
    void stop() noexcept;

    // AGENT-CONTRACT: the restart count belongs to one supervised session. The
    // supervisor resets it only after this child has been stopped for a
    // session transition, mirroring the shell counter.
    void resetRestartCount() noexcept;

    [[nodiscard]] bool isRunning() const noexcept;
    // True while a restart is armed and the process is not yet running.
    [[nodiscard]] bool isRecovering() const noexcept;
    [[nodiscard]] qint64 processId() const noexcept;
    // Restarts scheduled since the last stable run or reset.
    [[nodiscard]] int restartCount() const noexcept;
    [[nodiscard]] const QString &role() const noexcept { return m_role; }

Q_SIGNALS:
    void restarted(const QString &role, qint64 previousProcessId,
                   qint64 processId);
    void stopRequested(const QString &role);

private:
    void ended(const QString &how, bool cleanExit);
    bool launch();
    void scheduleRestart(const QString &reason);
    void attemptRestart();
    void markStable();

    const QString m_role;
    const QStringList m_arguments;
    ChildRestartPolicy m_policy;
    Platform::Recovery::RecoveryTimerFactory m_timers;
    std::unique_ptr<Platform::Recovery::RecoveryBackoff> m_backoff;
    std::unique_ptr<Platform::Recovery::RecoveryTimer> m_stable;
    QProcess m_process;
    QString m_program;
    qint64 m_processId = 0;
    qint64 m_previousProcessId = 0;
    int m_restartCount = 0;
    int m_quickCleanExits = 0;
    bool m_runWasStable = false;
    bool m_wanted = false;
    bool m_stopping = false;
};

} // namespace QindaQt::SessionSupervisor
