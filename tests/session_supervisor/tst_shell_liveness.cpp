// SPDX-License-Identifier: GPL-3.0-or-later

// ADR-0445: a shell that is alive but no longer running its event loop is
// aborted (SIGABRT leaves a core that records the hang) and replaced through
// the normal shell restart, with the same token. The fake shell is the token
// helper: it pings the supervisor's liveness channel like the real shell and
// can be told to go silent or to block its main thread.

#include "qindaqt/session_supervisor/session_process_supervisor.h"

#include <QFile>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <csignal>

using namespace QindaQt::SessionSupervisor;
using std::chrono::milliseconds;

namespace {

// AGENT-GUARD: generous on purpose. These run in parallel with other suites on a
// heavily loaded host, and a healthy fake shell that is descheduled for longer
// than the deadline would be a false verdict. Every wait below is a multiple of
// the deadline; do not tighten them to make the test faster.
[[nodiscard]] SessionProcessOptions watchedOptions(milliseconds deadline = milliseconds{1'000},
                                                   milliseconds startupGrace = milliseconds{6'000})
{
    SessionProcessOptions options;
    options.notificationHostExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.shellExecutable = QStringLiteral(QINDAQT_SESSION_TOKEN_CHILD_HELPER);
    options.networkSecretAgentExecutable.clear();
    options.desktopControlsExecutable.clear();
    options.polkitAgentExecutable.clear();
    options.powerDevilExecutable.clear();
    options.globalShortcutDaemonExecutable.clear();
    options.inputMethodDaemonExecutable.clear();
    options.xembedTrayProxyExecutable.clear();
    options.nightLightExecutable.clear();
    options.welcomeExecutable.clear();
    options.keyringExecutable.clear();
    options.profileId = QStringLiteral("test-hold-shell");
    options.compositorProcessId = 42'424;
    options.shellLiveness.enabled = true;
    options.shellLiveness.heartbeatInterval = milliseconds{50};
    options.shellLiveness.deadline = deadline;
    options.shellLiveness.startupGrace = startupGrace;
    options.shellLiveness.abortGrace = milliseconds{1'500};
    options.shellLiveness.maximumCoreDumps = 3;
    return options;
}

[[nodiscard]] int lineCount(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return 0;
    }
    return int(QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts).size());
}

} // namespace

class ShellLivenessTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        QVERIFY(m_directory.isValid());
        m_log = m_directory.filePath(QStringLiteral("tokens"));
        m_marker = m_directory.filePath(QStringLiteral("aborts"));
        QFile::remove(m_log);
        QFile::remove(m_marker);
        qputenv("QINDAQT_TEST_TOKEN_LOG", m_log.toLocal8Bit());
        qputenv("QINDAQT_TEST_SHELL_ABRT_MARKER", m_marker.toLocal8Bit());
    }
    void cleanup()
    {
        for (const char *name : {"QINDAQT_TEST_TOKEN_LOG", "QINDAQT_TEST_SHELL_ABRT_MARKER",
                                 "QINDAQT_TEST_SHELL_FAULT", "QINDAQT_TEST_SHELL_FAULT_AFTER_MS",
                                 "QINDAQT_TEST_SHELL_FAULT_GENERATIONS",
                                 "QINDAQT_TEST_SHELL_IGNORE_ABRT"}) {
            qunsetenv(name);
        }
    }

    void aShellThatStopsAnsweringIsAbortedAndReplaced();
    void aHealthyShellIsNeverTouched();
    void aShellThatNeverPingsIsAbortedAfterTheStartupGrace();
    void aShellThatIgnoresAbortIsKilledAfterTheGrace();
    void repeatedHangsStopProducingCores();
    void stoppingTheSessionCancelsTheVerdict();

private:
    QTemporaryDir m_directory;
    QString m_log;
    QString m_marker;
};

void ShellLivenessTests::aShellThatStopsAnsweringIsAbortedAndReplaced()
{
    qputenv("QINDAQT_TEST_SHELL_FAULT", "hang");
    qputenv("QINDAQT_TEST_SHELL_FAULT_AFTER_MS", "300");
    SessionProcessSupervisor supervisor(watchedOptions());
    QSignalSpy signalled(&supervisor, &SessionProcessSupervisor::shellLivenessSignalled);
    QSignalSpy shellRestarted(&supervisor, &SessionProcessSupervisor::shellRestarted);
    QSignalSpy finished(&supervisor, &SessionProcessSupervisor::finished);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 host = supervisor.notificationHostProcessId();
    const qint64 hungShell = supervisor.shellProcessId();
    QVERIFY(hungShell > 1);

    // It pinged, then its GUI thread blocked; silence for the one-second deadline.
    QTRY_COMPARE_WITH_TIMEOUT(signalled.size(), 1, 10'000);
    QCOMPARE(signalled.constFirst().at(0).toLongLong(), hungShell);
    QCOMPARE(signalled.constFirst().at(1).toInt(), int(SIGABRT));
    // It really died of SIGABRT (the helper records the signal, then re-raises).
    QTRY_COMPARE_WITH_TIMEOUT(lineCount(m_marker), 1, 5'000);

    // The ordinary shell restart follows, host untouched, session alive.
    QTRY_COMPARE_WITH_TIMEOUT(shellRestarted.size(), 1, 10'000);
    QCOMPARE(shellRestarted.constFirst().at(0).toLongLong(), hungShell);
    const qint64 replacement = shellRestarted.constFirst().at(1).toLongLong();
    QVERIFY(replacement > 1 && replacement != hungShell);
    QCOMPARE(supervisor.notificationHostProcessId(), host);
    QVERIFY(supervisor.isRunning());
    QCOMPARE(finished.size(), 0);

    // The replacement is healthy and is left alone.
    QTest::qWait(2'500);
    QCOMPARE(signalled.size(), 1);
    QCOMPARE(supervisor.shellProcessId(), replacement);

    // Same token handling: host, hung shell and replacement shell all got it.
    QCOMPARE(lineCount(m_log), 3);
    QFile log(m_log);
    QVERIFY(log.open(QIODevice::ReadOnly | QIODevice::Text));
    QSet<QString> digests;
    for (const QString &line : QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        digests.insert(line.split(QLatin1Char(' ')).at(2));
    }
    QCOMPARE(digests.size(), 1);
    supervisor.stop();
}

void ShellLivenessTests::aHealthyShellIsNeverTouched()
{
    SessionProcessSupervisor supervisor(watchedOptions());
    QSignalSpy signalled(&supervisor, &SessionProcessSupervisor::shellLivenessSignalled);
    QSignalSpy shellRestarted(&supervisor, &SessionProcessSupervisor::shellRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 shell = supervisor.shellProcessId();
    // Three deadlines of steady pings: never a verdict, never a restart.
    QTest::qWait(3'200);
    QCOMPARE(signalled.size(), 0);
    QCOMPARE(shellRestarted.size(), 0);
    QCOMPARE(supervisor.shellProcessId(), shell);
    QCOMPARE(lineCount(m_marker), 0);
    supervisor.stop();
}

void ShellLivenessTests::aShellThatNeverPingsIsAbortedAfterTheStartupGrace()
{
    // A shell that never reaches its event loop: the long startup grace, then
    // the same verdict as a hang.
    qputenv("QINDAQT_TEST_SHELL_FAULT", "silent");
    SessionProcessSupervisor supervisor(watchedOptions(milliseconds{1'000}, milliseconds{2'500}));
    QSignalSpy signalled(&supervisor, &SessionProcessSupervisor::shellLivenessSignalled);
    QSignalSpy shellRestarted(&supervisor, &SessionProcessSupervisor::shellRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QElapsedTimer elapsed;
    elapsed.start();
    QTest::qWait(1'000);
    QCOMPARE(signalled.size(), 0); // still inside the grace
    QTRY_COMPARE_WITH_TIMEOUT(signalled.size(), 1, 10'000);
    QVERIFY2(elapsed.elapsed() >= 2'400, "the startup grace was not honored");
    QCOMPARE(signalled.constFirst().at(1).toInt(), int(SIGABRT));
    QTRY_COMPARE_WITH_TIMEOUT(shellRestarted.size(), 1, 10'000);
    supervisor.stop();
}

void ShellLivenessTests::aShellThatIgnoresAbortIsKilledAfterTheGrace()
{
    qputenv("QINDAQT_TEST_SHELL_FAULT", "hang");
    qputenv("QINDAQT_TEST_SHELL_FAULT_AFTER_MS", "200");
    qputenv("QINDAQT_TEST_SHELL_IGNORE_ABRT", "1");
    SessionProcessSupervisor supervisor(watchedOptions());
    QSignalSpy signalled(&supervisor, &SessionProcessSupervisor::shellLivenessSignalled);
    QSignalSpy shellRestarted(&supervisor, &SessionProcessSupervisor::shellRestarted);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    const qint64 hungShell = supervisor.shellProcessId();

    QTRY_COMPARE_WITH_TIMEOUT(signalled.size(), 2, 10'000);
    QCOMPARE(signalled.at(0).at(1).toInt(), int(SIGABRT));
    QCOMPARE(signalled.at(1).at(0).toLongLong(), hungShell);
    QCOMPARE(signalled.at(1).at(1).toInt(), int(SIGKILL));
    QTRY_COMPARE_WITH_TIMEOUT(shellRestarted.size(), 1, 10'000);
    QCOMPARE(::kill(static_cast<pid_t>(hungShell), 0), -1);
    supervisor.stop();
}

void ShellLivenessTests::repeatedHangsStopProducingCores()
{
    // A persistent hang (a compositor that never answers) must not fill the
    // disk with 60 MB cores: the first abort leaves one, the next is SIGKILL.
    qputenv("QINDAQT_TEST_SHELL_FAULT", "hang");
    qputenv("QINDAQT_TEST_SHELL_FAULT_AFTER_MS", "100");
    qputenv("QINDAQT_TEST_SHELL_FAULT_GENERATIONS", "3");
    auto options = watchedOptions();
    options.shellLiveness.maximumCoreDumps = 1;
    SessionProcessSupervisor supervisor(std::move(options));
    QSignalSpy signalled(&supervisor, &SessionProcessSupervisor::shellLivenessSignalled);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));

    QTRY_VERIFY_WITH_TIMEOUT(signalled.size() >= 2, 20'000);
    QCOMPARE(signalled.at(0).at(1).toInt(), int(SIGABRT));
    QCOMPARE(signalled.at(1).at(1).toInt(), int(SIGKILL));
    QCOMPARE(lineCount(m_marker), 1);
    supervisor.stop();
}

void ShellLivenessTests::stoppingTheSessionCancelsTheVerdict()
{
    qputenv("QINDAQT_TEST_SHELL_FAULT", "hang");
    qputenv("QINDAQT_TEST_SHELL_FAULT_AFTER_MS", "100");
    SessionProcessSupervisor supervisor(watchedOptions(milliseconds{2'000}));
    QSignalSpy signalled(&supervisor, &SessionProcessSupervisor::shellLivenessSignalled);
    QString error;
    QVERIFY2(supervisor.start(&error), qPrintable(error));
    QTest::qWait(300); // hung, but the deadline has not elapsed
    supervisor.stop();
    QTest::qWait(2'500);
    QCOMPARE(signalled.size(), 0);
    QCOMPARE(lineCount(m_marker), 0);
}

QTEST_GUILESS_MAIN(ShellLivenessTests)

#include "tst_shell_liveness.moc"
