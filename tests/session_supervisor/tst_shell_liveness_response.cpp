// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0445: what the supervisor does about a shell that stopped pinging: which
// signal, how often a core is left, when SIGABRT escalates to SIGKILL, and that
// a stale verdict signals nothing. Manual timers and a recording signaller, so no
// process is started and every delay is checked exactly; the sibling
// qindaqt.session-shell-liveness test proves the same behavior with a real child.

#include "src/session_supervisor/src/shell_liveness.h"

#include <QSignalSpy>
#include <QtTest>

#include <csignal>
#include <fcntl.h>
#include <unistd.h>

using namespace QindaQt::SessionSupervisor;
using namespace QindaQt::Platform::Recovery;
using std::chrono::milliseconds;

namespace {

struct ManualTimers {
    QList<ManualRecoveryTimer *> created;
    [[nodiscard]] RecoveryTimerFactory factory()
    {
        return [this] {
            auto timer = std::make_unique<ManualRecoveryTimer>();
            created.append(timer.get());
            return timer;
        };
    }
    // Construction order inside ShellLiveness: the monitor's countdown first,
    // then the abort escalation.
    [[nodiscard]] ManualRecoveryTimer &countdown() { return *created.at(0); }
    [[nodiscard]] ManualRecoveryTimer &escalation() { return *created.at(1); }
};

struct Sent {
    qint64 processId;
    int signalNumber;
};

[[nodiscard]] ShellLivenessPolicy enabledPolicy()
{
    ShellLivenessPolicy policy;
    policy.enabled = true;
    policy.heartbeatInterval = milliseconds{10'000};
    policy.deadline = milliseconds{45'000};
    policy.startupGrace = milliseconds{180'000};
    policy.abortGrace = milliseconds{15'000};
    policy.maximumCoreDumps = 2;
    return policy;
}

} // namespace

class ShellLivenessResponseTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void aDisabledCheckAddsNoArgumentsAndNoDescriptor();
    void anEnabledCheckHandsTheChildOneDescriptorAndWatchesTheLaunchedProcess();
    void aFailedLaunchClosesTheChannelAndWatchesNothing();
    void aHangGetsSigabrtThenSigkillIfTheShellIsStillThere();
    void aShellThatExitsAfterSigabrtIsNotKilled();
    void aPersistentHangStopsLeavingCoresUntilAStableRun();
    void aVerdictForAShellThatIsGoneSignalsNothingAndIsNotCounted();
};

void ShellLivenessResponseTests::aDisabledCheckAddsNoArgumentsAndNoDescriptor()
{
    ManualTimers timers;
    ShellLiveness liveness(ShellLivenessPolicy{}, [](qint64, int) { return true; },
                           timers.factory());
    const auto launch = liveness.prepareLaunch();
    QVERIFY(launch.arguments.isEmpty());
    QVERIFY(launch.inherited.isEmpty());
    liveness.launchFinished(true, 4321);
    QVERIFY(!timers.countdown().isActive());
}

void ShellLivenessResponseTests::anEnabledCheckHandsTheChildOneDescriptorAndWatchesTheLaunchedProcess()
{
    ManualTimers timers;
    ShellLiveness liveness(enabledPolicy(), [](qint64, int) { return true; }, timers.factory());
    const auto launch = liveness.prepareLaunch();
    QCOMPARE(launch.inherited.size(), 1);
    const int descriptor = launch.inherited.constFirst();
    QVERIFY(descriptor >= 3);
    QCOMPARE(launch.arguments,
             (QStringList{QStringLiteral("--liveness-fd"), QString::number(descriptor),
                          QStringLiteral("--liveness-interval-ms"), QStringLiteral("10000")}));
    // Still open until the launch is over: the child inherits it.
    QVERIFY(::fcntl(descriptor, F_GETFD) >= 0);
    QVERIFY(!timers.countdown().isActive());

    liveness.launchFinished(true, 4321);
    // The supervisor's copy is closed; the child keeps its own.
    QCOMPARE(::fcntl(descriptor, F_GETFD), -1);
    QVERIFY(timers.countdown().isActive());
    QCOMPARE(qint64(timers.countdown().requested().last().count()), qint64(180'000));
}

void ShellLivenessResponseTests::aFailedLaunchClosesTheChannelAndWatchesNothing()
{
    ManualTimers timers;
    ShellLiveness liveness(enabledPolicy(), [](qint64, int) { return true; }, timers.factory());
    const int descriptor = liveness.prepareLaunch().inherited.constFirst();
    liveness.launchFinished(false, 0);
    QCOMPARE(::fcntl(descriptor, F_GETFD), -1);
    QVERIFY(!timers.countdown().isActive());
}

void ShellLivenessResponseTests::aHangGetsSigabrtThenSigkillIfTheShellIsStillThere()
{
    ManualTimers timers;
    QList<Sent> sent;
    ShellLiveness liveness(enabledPolicy(), [&sent](qint64 pid, int number) {
        sent.append({pid, number});
        return true;
    }, timers.factory());
    QSignalSpy signalled(&liveness, &ShellLiveness::signalled);
    (void)liveness.prepareLaunch();
    liveness.launchFinished(true, 4321);

    QVERIFY(timers.countdown().fire()); // the startup grace elapses: silent shell
    QCOMPARE(sent.size(), 1);
    QCOMPARE(sent.constFirst().processId, qint64(4321));
    QCOMPARE(sent.constFirst().signalNumber, int(SIGABRT));
    QCOMPARE(signalled.size(), 1);
    QVERIFY(timers.escalation().isActive());
    QCOMPARE(qint64(timers.escalation().requested().last().count()), qint64(15'000));

    // 15 s later it is still running: killed, once.
    QVERIFY(timers.escalation().fire());
    QCOMPARE(sent.size(), 2);
    QCOMPARE(sent.at(1).processId, qint64(4321));
    QCOMPARE(sent.at(1).signalNumber, int(SIGKILL));
    QCOMPARE(signalled.size(), 2);
    QVERIFY(!timers.escalation().fire());
}

void ShellLivenessResponseTests::aShellThatExitsAfterSigabrtIsNotKilled()
{
    ManualTimers timers;
    QList<Sent> sent;
    ShellLiveness liveness(enabledPolicy(), [&sent](qint64 pid, int number) {
        sent.append({pid, number});
        return true;
    }, timers.factory());
    (void)liveness.prepareLaunch();
    liveness.launchFinished(true, 4321);
    QVERIFY(timers.countdown().fire());
    QCOMPARE(sent.size(), 1);

    liveness.shellExited(); // the core was written and the shell is gone
    QVERIFY(!timers.escalation().isActive());
    QVERIFY(!timers.escalation().fire());
    QCOMPARE(sent.size(), 1);
}

void ShellLivenessResponseTests::aPersistentHangStopsLeavingCoresUntilAStableRun()
{
    ManualTimers timers;
    QList<Sent> sent;
    ShellLiveness liveness(enabledPolicy(), [&sent](qint64 pid, int number) {
        sent.append({pid, number});
        return true;
    }, timers.factory());
    const auto hangOnce = [&](qint64 pid) {
        (void)liveness.prepareLaunch();
        liveness.launchFinished(true, pid);
        QVERIFY(timers.countdown().fire());
        liveness.shellExited();
    };
    // maximumCoreDumps is 2: two cores, then SIGKILL.
    hangOnce(101);
    hangOnce(102);
    hangOnce(103);
    hangOnce(104);
    QCOMPARE(sent.size(), 4);
    QCOMPARE(sent.at(0).signalNumber, int(SIGABRT));
    QCOMPARE(sent.at(1).signalNumber, int(SIGABRT));
    QCOMPARE(sent.at(2).signalNumber, int(SIGKILL));
    QCOMPARE(sent.at(3).signalNumber, int(SIGKILL));
    // SIGKILL needs no escalation.
    QVERIFY(!timers.escalation().isActive());

    // A shell that then runs long enough to be called stable earns cores again.
    liveness.shellStable();
    hangOnce(105);
    QCOMPARE(sent.size(), 5);
    QCOMPARE(sent.at(4).signalNumber, int(SIGABRT));

    // A new session starts the count over as well.
    liveness.stop();
    hangOnce(106);
    hangOnce(107);
    hangOnce(108);
    QCOMPARE(sent.at(5).signalNumber, int(SIGABRT));
    QCOMPARE(sent.at(6).signalNumber, int(SIGABRT));
    QCOMPARE(sent.at(7).signalNumber, int(SIGKILL));
}

void ShellLivenessResponseTests::aVerdictForAShellThatIsGoneSignalsNothingAndIsNotCounted()
{
    ManualTimers timers;
    bool shellStillSupervised = false;
    QList<Sent> sent;
    ShellLiveness liveness(enabledPolicy(), [&](qint64 pid, int number) {
        if (!shellStillSupervised) {
            return false; // the supervisor refuses a process it no longer runs
        }
        sent.append({pid, number});
        return true;
    }, timers.factory());
    QSignalSpy signalled(&liveness, &ShellLiveness::signalled);
    (void)liveness.prepareLaunch();
    liveness.launchFinished(true, 4321);
    QVERIFY(timers.countdown().fire());
    QCOMPARE(signalled.size(), 0);
    QVERIFY(!timers.escalation().isActive());

    // The stale verdict did not use up one of the core dumps.
    shellStillSupervised = true;
    (void)liveness.prepareLaunch();
    liveness.launchFinished(true, 4322);
    QVERIFY(timers.countdown().fire());
    QCOMPARE(sent.size(), 1);
    QCOMPARE(sent.constFirst().signalNumber, int(SIGABRT));
}

QTEST_GUILESS_MAIN(ShellLivenessResponseTests)

#include "tst_shell_liveness_response.moc"
