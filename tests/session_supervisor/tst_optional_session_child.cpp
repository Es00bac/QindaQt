// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0445: an optional session child comes back after every unexpected exit
// for as long as the session lives. The pacing is observed through injected
// manual timers, so the schedule is checked exactly and without sleeping; the
// processes are real (the plain helper exits on its own), so what is restarted
// is a genuine child.

#include "qindaqt/session_supervisor/session_optional_child.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <csignal>

using namespace QindaQt::SessionSupervisor;
using namespace QindaQt::Platform::Recovery;
using std::chrono::milliseconds;

namespace {

// The child creates its restart timer first and its stable-run timer second.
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
    [[nodiscard]] ManualRecoveryTimer &restart() { return *created.at(0); }
    [[nodiscard]] ManualRecoveryTimer &stable() { return *created.at(1); }
};

[[nodiscard]] QString helper() { return QStringLiteral(QINDAQT_SESSION_PLAIN_CHILD_HELPER); }

} // namespace

class OptionalSessionChildTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    // The helper models a failing child by default: it exits with status 1.
    void init()
    {
        qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", "20");
        qputenv("QINDAQT_TEST_PLAIN_CHILD_EXIT_CODE", "1");
    }
    void cleanup()
    {
        qunsetenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS");
        qunsetenv("QINDAQT_TEST_PLAIN_CHILD_EXIT_CODE");
    }

    void everyExitIsRestartedWithGrowingDelaysAndItNeverGivesUp();
    void aStableRunStartsThePacingOverAndResetsTheCount();
    void stopCancelsARestartThatIsOnlyWaitingForItsDelay();
    void aVanishedProgramIsRetriedUntilItReturns();
    void aChildThatKeepsDecliningIsLeftAloneAfterThreeQuickCleanExits();
    void aCleanExitAfterAStableRunIsStillRestarted();
    void anExplicitBudgetStillEndsTheChild();
    void aMissingProgramIsDeclinedWithoutRetrying();
    void aDirectoryIsNotAProgram();
    void realTimersRestartTheChildRepeatedly();
};

void OptionalSessionChildTests::everyExitIsRestartedWithGrowingDelaysAndItNeverGivesUp()
{
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("polkit-agent"), {}, ChildRestartPolicy{},
                               timers.factory());
    QSignalSpy restarted(&child, &OptionalSessionChild::restarted);

    // The first generation stays up long enough to learn its pid; it is then
    // killed, and every later generation exits by itself after 20 ms.
    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", "80000");
    child.start(helper());
    QVERIFY(child.isRunning());
    QTRY_VERIFY_WITH_TIMEOUT(child.processId() > 1, 5'000);
    qint64 previous = child.processId();
    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", "20");
    QCOMPARE(::kill(static_cast<pid_t>(previous), SIGKILL), 0);

    // Nine consecutive exits. The old one-restart budget gave up after the
    // second; the pacing doubles from 1 s and holds at 30 s.
    const QList<int> expectedDelays{1'000, 2'000, 4'000, 8'000, 16'000,
                                    30'000, 30'000, 30'000, 30'000};
    for (int attempt = 0; attempt < expectedDelays.size(); ++attempt) {
        QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
        QVERIFY(!child.isRunning());
        QCOMPARE(child.processId(), qint64(0));
        QCOMPARE(timers.restart().requested().size(), attempt + 1);
        QCOMPARE(qint64(timers.restart().requested().last().count()),
                 qint64(expectedDelays.at(attempt)));
        QCOMPARE(child.restartCount(), attempt + 1);

        QVERIFY(timers.restart().fire());
        QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), attempt + 1, 5'000);
        QCOMPARE(restarted.last().at(0).toString(), QStringLiteral("polkit-agent"));
        QCOMPARE(restarted.last().at(1).toLongLong(), previous);
        const qint64 current = restarted.last().at(2).toLongLong();
        QVERIFY(current > 1);
        QVERIFY(current != previous);
        previous = current;
    }
    child.stop();
    QVERIFY(!child.isRunning());
    QVERIFY(!child.isRecovering());
}

void OptionalSessionChildTests::aStableRunStartsThePacingOverAndResetsTheCount()
{
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("desktop-controls"), {}, ChildRestartPolicy{},
                               timers.factory());
    child.start(helper());

    // Three quick failures climb the schedule.
    for (int attempt = 0; attempt < 3; ++attempt) {
        QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
        QVERIFY(timers.restart().fire());
    }
    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
    QCOMPARE(qint64(timers.restart().requested().last().count()), qint64(8'000));
    QCOMPARE(child.restartCount(), 4);

    // The next generation stays up; the stable-run timer arms with the
    // configured run and, when it elapses, forgives the earlier failures.
    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", "80000");
    QVERIFY(timers.restart().fire());
    QTRY_VERIFY_WITH_TIMEOUT(child.isRunning() && child.processId() > 1, 5'000);
    QTRY_VERIFY_WITH_TIMEOUT(timers.stable().isActive(), 5'000);
    QCOMPARE(qint64(timers.stable().requested().last().count()), qint64(30'000));
    QVERIFY(timers.stable().fire());
    QCOMPARE(child.restartCount(), 0);

    // A crash after a stable run waits the first delay again, not the sixteenth.
    const qint64 stableProcess = child.processId();
    QCOMPARE(::kill(static_cast<pid_t>(stableProcess), SIGKILL), 0);
    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
    QCOMPARE(qint64(timers.restart().requested().last().count()), qint64(1'000));
    QCOMPARE(child.restartCount(), 1);
    child.stop();
}

void OptionalSessionChildTests::stopCancelsARestartThatIsOnlyWaitingForItsDelay()
{
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("night-light"), {}, ChildRestartPolicy{},
                               timers.factory());
    QSignalSpy stopRequested(&child, &OptionalSessionChild::stopRequested);
    child.start(helper());
    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);

    child.stop();
    // Nothing was running, so there is nothing to announce or terminate...
    QCOMPARE(stopRequested.size(), 0);
    // ...but the armed restart is gone: a logout must not resurrect the child.
    QVERIFY(!child.isRecovering());
    QVERIFY(!timers.restart().isActive());
    QVERIFY(!timers.restart().fire());
    QTest::qWait(150);
    QVERIFY(!child.isRunning());

    // A running child is announced exactly once and is really gone afterwards.
    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", "80000");
    child.resetRestartCount();
    child.start(helper());
    QVERIFY(child.isRunning());
    QTRY_VERIFY_WITH_TIMEOUT(child.processId() > 1, 5'000);
    const qint64 running = child.processId();
    child.stop();
    QCOMPARE(stopRequested.size(), 1);
    QCOMPARE(::kill(static_cast<pid_t>(running), 0), -1);
    QVERIFY(!child.isRecovering());
}

void OptionalSessionChildTests::aVanishedProgramIsRetriedUntilItReturns()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString source = helper();
    const QString disposable = directory.filePath(QStringLiteral("disposable-child"));
    QVERIFY(QFile::copy(source, disposable));
    QVERIFY(QFile::setPermissions(disposable, QFile::permissions(source)));

    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", "250");
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("polkit-agent"), {}, ChildRestartPolicy{},
                               timers.factory());
    QSignalSpy restarted(&child, &OptionalSessionChild::restarted);
    child.start(disposable);
    QVERIFY(child.isRunning());
    // Wait until it has really been exec'd: removing the file earlier races the
    // child's execve and would test a failed first start instead.
    QTRY_VERIFY_WITH_TIMEOUT(child.processId() > 1, 5'000);
    // A package update replaces the file while the child is still running.
    QVERIFY(QFile::remove(disposable));

    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
    QVERIFY(timers.restart().fire());
    // The attempt finds no program: one more failed attempt, not the end.
    QVERIFY(child.isRecovering());
    QVERIFY(!child.isRunning());
    QCOMPARE(timers.restart().requested().size(), 2);
    QCOMPARE(qint64(timers.restart().requested().last().count()), qint64(2'000));
    QCOMPARE(restarted.size(), 0);

    QVERIFY(QFile::copy(source, disposable));
    QVERIFY(QFile::setPermissions(disposable, QFile::permissions(source)));
    QVERIFY(timers.restart().fire());
    QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), 1, 5'000);
    child.stop();
}

void OptionalSessionChildTests::aChildThatKeepsDecliningIsLeftAloneAfterThreeQuickCleanExits()
{
    // NightLight yields to the instance that already owns its bus name and
    // exits 0 at once. That is not a failure to recover from: it is retried
    // twice in case it only raced a sibling that was shutting down, then left
    // alone, instead of being respawned every 30 seconds for the whole login.
    qputenv("QINDAQT_TEST_PLAIN_CHILD_EXIT_CODE", "0");
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("night-light"), {}, ChildRestartPolicy{},
                               timers.factory());
    QSignalSpy restarted(&child, &OptionalSessionChild::restarted);
    child.start(helper());

    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
    QCOMPARE(qint64(timers.restart().requested().last().count()), qint64(1'000));
    QVERIFY(timers.restart().fire());
    QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), 1, 5'000);
    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
    QCOMPARE(qint64(timers.restart().requested().last().count()), qint64(2'000));
    QVERIFY(timers.restart().fire());
    QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), 2, 5'000);

    // The third quick clean exit ends it for this session.
    QTRY_VERIFY_WITH_TIMEOUT(!child.isRunning(), 5'000);
    QVERIFY(!child.isRecovering());
    QCOMPARE(timers.restart().requested().size(), 2);
    QCOMPARE(child.restartCount(), 2);

    // A new session supervises it again from the start.
    child.resetRestartCount();
    child.start(helper());
    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
    child.stop();
}

void OptionalSessionChildTests::aCleanExitAfterAStableRunIsStillRestarted()
{
    // The XEmbed tray proxy exits 0 when its X display goes away after hours
    // of use, and the secret agent exits 0 when a bus connection is lost. A
    // clean exit after a stable run is a loss to recover from, however often
    // it happens.
    qputenv("QINDAQT_TEST_PLAIN_CHILD_EXIT_CODE", "0");
    qputenv("QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", "300");
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("xembed-tray-proxy"), {}, ChildRestartPolicy{},
                               timers.factory());
    QSignalSpy restarted(&child, &OptionalSessionChild::restarted);
    child.start(helper());
    for (int generation = 0; generation < 5; ++generation) {
        // Each generation is declared stable while it runs, then exits cleanly.
        QTRY_VERIFY_WITH_TIMEOUT(timers.stable().isActive(), 5'000);
        QVERIFY(timers.stable().fire());
        QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
        QCOMPARE(qint64(timers.restart().requested().last().count()), qint64(1'000));
        QVERIFY(timers.restart().fire());
        QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), generation + 1, 5'000);
    }
    child.stop();
}

void OptionalSessionChildTests::anExplicitBudgetStillEndsTheChild()
{
    ManualTimers timers;
    ChildRestartPolicy policy;
    policy.maximumRestarts = 1;
    OptionalSessionChild child(QStringLiteral("keyring"), {}, policy, timers.factory());
    QSignalSpy restarted(&child, &OptionalSessionChild::restarted);
    child.start(helper());
    QTRY_VERIFY_WITH_TIMEOUT(child.isRecovering(), 5'000);
    QVERIFY(timers.restart().fire());
    QTRY_COMPARE_WITH_TIMEOUT(restarted.size(), 1, 5'000);
    // The second exit finds the budget spent and leaves the child stopped.
    QTRY_VERIFY_WITH_TIMEOUT(!child.isRunning(), 5'000);
    QVERIFY(!child.isRecovering());
    QCOMPARE(child.restartCount(), 1);
    QCOMPARE(timers.restart().requested().size(), 1);
}

void OptionalSessionChildTests::aMissingProgramIsDeclinedWithoutRetrying()
{
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("removable-media"), {}, ChildRestartPolicy{},
                               timers.factory());
    child.start(QStringLiteral("/nonexistent/qindaqt-removable-media"));
    child.start({});
    QVERIFY(!child.isRunning());
    QVERIFY(!child.isRecovering());
    QCOMPARE(timers.restart().requested().size(), 0);
    QCOMPARE(child.restartCount(), 0);
}

void OptionalSessionChildTests::aDirectoryIsNotAProgram()
{
    // A directory has the execute bit. An empty helper option resolved against
    // the application directory used to reach the child as that directory, and
    // with unlimited restarts it would have been exec'd and retried all login.
    ManualTimers timers;
    OptionalSessionChild child(QStringLiteral("removable-media"), {}, ChildRestartPolicy{},
                               timers.factory());
    child.start(QDir::tempPath());
    child.start(QDir::tempPath() + QLatin1Char('/'));
    QVERIFY(!child.isRunning());
    QVERIFY(!child.isRecovering());
    QCOMPARE(timers.restart().requested().size(), 0);
    QCOMPARE(child.restartCount(), 0);
}

void OptionalSessionChildTests::realTimersRestartTheChildRepeatedly()
{
    ChildRestartPolicy policy;
    policy.initialDelay = milliseconds{20};
    policy.maximumDelay = milliseconds{80};
    policy.stableRun = milliseconds{5'000};
    OptionalSessionChild child(QStringLiteral("xembed-tray-proxy"), {}, policy, {});
    QSignalSpy restarted(&child, &OptionalSessionChild::restarted);
    child.start(helper());
    QTRY_VERIFY_WITH_TIMEOUT(restarted.size() >= 6, 10'000);
    child.stop();
    QVERIFY(!child.isRunning());
    QVERIFY(!child.isRecovering());
}

QTEST_GUILESS_MAIN(OptionalSessionChildTests)

#include "tst_optional_session_child.moc"
