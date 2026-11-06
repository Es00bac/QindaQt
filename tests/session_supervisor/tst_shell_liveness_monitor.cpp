// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0445: the supervisor's evidence that the shell is not hung. The channel
// is real (a datagram socketpair the test writes to like the shell would); the
// countdown is driven by manual timers, so every delay is checked exactly.

#include "src/session_supervisor/src/shell_liveness_monitor.h"

#include <QSignalSpy>
#include <QtTest>

#include <cstring>
#include <sys/socket.h>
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
    [[nodiscard]] ManualRecoveryTimer &timer() { return *created.at(0); }
};

void sendLine(int descriptor, const char *line)
{
    QVERIFY2(::send(descriptor, line, std::strlen(line), MSG_DONTWAIT) >= 0,
             "could not write to the liveness channel");
}

} // namespace

class ShellLivenessMonitorTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void aShellSilentFromTheStartIsUnresponsiveAfterTheStartupGrace();
    void theFirstHeartbeatSwitchesToTheDeadlineAndEachOneRenewsIt();
    void anythingButTheKeepAliveLineIsIgnored();
    void aPingWaitingUnreadWhenTheDeadlineFiresSavesTheShell();
    void disarmingCancelsTheCountdownAndClosesTheChannel();
    void eachProcessGetsAFreshChannel();
};

void ShellLivenessMonitorTests::aShellSilentFromTheStartIsUnresponsiveAfterTheStartupGrace()
{
    ManualTimers timers;
    ShellLivenessMonitor monitor(milliseconds{45'000}, milliseconds{180'000}, timers.factory());
    QSignalSpy unresponsive(&monitor, &ShellLivenessMonitor::unresponsive);
    const int child = monitor.openChannel();
    QVERIFY(child >= 0);
    monitor.arm(4321);
    QVERIFY(monitor.armed());
    // A loading shell gets the long wait, not the deadline.
    QCOMPARE(qint64(timers.timer().requested().last().count()), qint64(180'000));
    QVERIFY(timers.timer().fire());
    QCOMPARE(unresponsive.size(), 1);
    QCOMPARE(unresponsive.constFirst().at(0).toLongLong(), qint64(4321));
    // One verdict per process.
    QVERIFY(!timers.timer().fire());
    QCOMPARE(unresponsive.size(), 1);
    ::close(child);
}

void ShellLivenessMonitorTests::theFirstHeartbeatSwitchesToTheDeadlineAndEachOneRenewsIt()
{
    ManualTimers timers;
    ShellLivenessMonitor monitor(milliseconds{45'000}, milliseconds{180'000}, timers.factory());
    QSignalSpy unresponsive(&monitor, &ShellLivenessMonitor::unresponsive);
    const int child = monitor.openChannel();
    QVERIFY(child >= 0);
    monitor.arm(4321);

    sendLine(child, "WATCHDOG=1");
    QTRY_COMPARE_WITH_TIMEOUT(monitor.heartbeats(), 1, 5'000);
    QCOMPARE(qint64(timers.timer().requested().last().count()), qint64(45'000));
    sendLine(child, "WATCHDOG=1");
    sendLine(child, "WATCHDOG=1");
    QTRY_COMPARE_WITH_TIMEOUT(monitor.heartbeats(), 3, 5'000);
    // Every ping restarted the same countdown.
    QCOMPARE(timers.timer().requested().size(), 4);
    QVERIFY(timers.timer().isActive());
    QCOMPARE(unresponsive.size(), 0);

    // Then the shell goes quiet: the deadline, not the grace, elapses.
    QVERIFY(timers.timer().fire());
    QCOMPARE(unresponsive.size(), 1);
    ::close(child);
}

void ShellLivenessMonitorTests::anythingButTheKeepAliveLineIsIgnored()
{
    ManualTimers timers;
    ShellLivenessMonitor monitor(milliseconds{45'000}, milliseconds{180'000}, timers.factory());
    const int child = monitor.openChannel();
    QVERIFY(child >= 0);
    monitor.arm(4321);
    const qsizetype before = timers.timer().requested().size();

    sendLine(child, "READY=1");
    sendLine(child, "WATCHDOG=1 ");
    sendLine(child, "WATCHDOG=1\nSTATUS=fine");
    sendLine(child, "");
    QTest::qWait(200);
    // None of them is a ping: no heartbeat, no renewed countdown.
    QCOMPARE(monitor.heartbeats(), 0);
    QCOMPARE(timers.timer().requested().size(), before);
    ::close(child);
}

void ShellLivenessMonitorTests::aPingWaitingUnreadWhenTheDeadlineFiresSavesTheShell()
{
    // The supervisor's own loop was stalled, so the timer is dispatched before
    // the socket: the ping that arrived in time is still unread when the
    // deadline elapses. The shell must not be blamed for the supervisor's delay.
    ManualTimers timers;
    ShellLivenessMonitor monitor(milliseconds{45'000}, milliseconds{180'000}, timers.factory());
    QSignalSpy unresponsive(&monitor, &ShellLivenessMonitor::unresponsive);
    const int child = monitor.openChannel();
    QVERIFY(child >= 0);
    monitor.arm(4321);
    sendLine(child, "WATCHDOG=1"); // not processed: no event loop turn yet
    QCOMPARE(monitor.heartbeats(), 0);

    QVERIFY(timers.timer().fire());
    QCOMPARE(unresponsive.size(), 0);
    QCOMPARE(monitor.heartbeats(), 1);
    // The countdown restarted from the ping, on the steady-state deadline.
    QVERIFY(timers.timer().isActive());
    QCOMPARE(qint64(timers.timer().requested().last().count()), qint64(45'000));

    // And with nothing waiting the same expiry is a genuine verdict.
    QVERIFY(timers.timer().fire());
    QCOMPARE(unresponsive.size(), 1);
    ::close(child);
}

void ShellLivenessMonitorTests::disarmingCancelsTheCountdownAndClosesTheChannel()
{
    ManualTimers timers;
    ShellLivenessMonitor monitor(milliseconds{45'000}, milliseconds{180'000}, timers.factory());
    QSignalSpy unresponsive(&monitor, &ShellLivenessMonitor::unresponsive);
    const int child = monitor.openChannel();
    QVERIFY(child >= 0);
    monitor.arm(4321);
    sendLine(child, "WATCHDOG=1");
    QTRY_COMPARE_WITH_TIMEOUT(monitor.heartbeats(), 1, 5'000);

    monitor.disarm();
    QVERIFY(!monitor.armed());
    QVERIFY(!timers.timer().isActive());
    QVERIFY(!timers.timer().fire());
    QCOMPARE(unresponsive.size(), 0);
    QCOMPARE(monitor.heartbeats(), 0);
    // The parent end is gone: a stale writer gets an error, not a hearing.
    QCOMPARE(::send(child, "WATCHDOG=1", 10, MSG_DONTWAIT | MSG_NOSIGNAL), ssize_t(-1));
    ::close(child);
}

void ShellLivenessMonitorTests::eachProcessGetsAFreshChannel()
{
    ManualTimers timers;
    ShellLivenessMonitor monitor(milliseconds{45'000}, milliseconds{180'000}, timers.factory());
    const int first = monitor.openChannel();
    QVERIFY(first >= 0);
    monitor.arm(1111);
    sendLine(first, "WATCHDOG=1");
    QTRY_COMPARE_WITH_TIMEOUT(monitor.heartbeats(), 1, 5'000);

    // The replacement shell: a new channel, a clean slate, the long grace again.
    const int second = monitor.openChannel();
    QVERIFY(second >= 0);
    QCOMPARE(monitor.heartbeats(), 0);
    monitor.arm(2222);
    QCOMPARE(qint64(timers.timer().requested().last().count()), qint64(180'000));
    // The predecessor's end cannot speak for the new process.
    ::send(first, "WATCHDOG=1", 10, MSG_DONTWAIT | MSG_NOSIGNAL);
    QTest::qWait(150);
    QCOMPARE(monitor.heartbeats(), 0);
    ::close(first);
    ::close(second);
}

QTEST_GUILESS_MAIN(ShellLivenessMonitorTests)

#include "tst_shell_liveness_monitor.moc"
