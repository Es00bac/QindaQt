// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/platform/service_watchdog/systemd_watchdog.h"

#include <QElapsedTimer>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <mutex>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace QindaQt::Platform::ServiceWatchdog;
using std::chrono::microseconds;
using std::chrono::milliseconds;

namespace {

// Stands in for systemd's notify socket. A thread of its own receives, so the
// test can block the main event loop and still observe what the service sent
// (or failed to send) while it was blocked.
class FakeNotifySocket final {
public:
    explicit FakeNotifySocket(const QString &path)
        : m_address(path.toLocal8Bit())
    {
        m_descriptor = ::socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
        sockaddr_un address{};
        address.sun_family = AF_UNIX;
        std::strncpy(address.sun_path, m_address.constData(), sizeof(address.sun_path) - 1);
        m_ready = m_descriptor >= 0
                  && ::bind(m_descriptor, reinterpret_cast<sockaddr *>(&address),
                            sizeof(address)) == 0;
        if (m_ready) {
            m_thread = std::thread([this] { receive(); });
        }
    }

    ~FakeNotifySocket()
    {
        m_stop = true;
        if (m_thread.joinable()) {
            m_thread.join();
        }
        if (m_descriptor >= 0) {
            ::close(m_descriptor);
        }
    }

    [[nodiscard]] bool ready() const noexcept { return m_ready; }
    [[nodiscard]] const QByteArray &address() const noexcept { return m_address; }

    [[nodiscard]] std::vector<QByteArray> received() const
    {
        std::lock_guard lock(m_mutex);
        return m_received;
    }

    [[nodiscard]] int count() const
    {
        std::lock_guard lock(m_mutex);
        return static_cast<int>(m_received.size());
    }

private:
    void receive()
    {
        while (!m_stop) {
            pollfd wait{m_descriptor, POLLIN, 0};
            if (::poll(&wait, 1, 20) <= 0) {
                continue;
            }
            char buffer[256];
            const ssize_t size = ::recv(m_descriptor, buffer, sizeof(buffer), MSG_DONTWAIT);
            if (size <= 0) {
                continue;
            }
            std::lock_guard lock(m_mutex);
            m_received.emplace_back(buffer, static_cast<qsizetype>(size));
        }
    }

    QByteArray m_address;
    int m_descriptor = -1;
    bool m_ready = false;
    std::atomic<bool> m_stop{false};
    std::thread m_thread;
    mutable std::mutex m_mutex;
    std::vector<QByteArray> m_received;
};

QProcessEnvironment environmentFor(const QByteArray &socket, const QByteArray &microseconds,
                                   const QByteArray &watchedProcess = {})
{
    QProcessEnvironment environment;
    if (!socket.isEmpty()) {
        environment.insert(QStringLiteral("NOTIFY_SOCKET"), QString::fromLocal8Bit(socket));
    }
    if (!microseconds.isEmpty()) {
        environment.insert(QStringLiteral("WATCHDOG_USEC"), QString::fromLatin1(microseconds));
    }
    if (!watchedProcess.isEmpty()) {
        environment.insert(QStringLiteral("WATCHDOG_PID"), QString::fromLatin1(watchedProcess));
    }
    return environment;
}

} // namespace

class SystemdWatchdogTests final : public QObject {
    Q_OBJECT

private Q_SLOTS:
    void contractRequiresSocketAndPositiveDeadline();
    void contractIgnoresVariablesInheritedFromAnotherProcess();
    void contractAcceptsAbstractSocketAndMatchingProcess();
    void sendNotificationDeliversTheExactKeepAliveDatagram();
    void sendNotificationFailsWithoutBlockingWhenNobodyListens();
    void heartbeatPingsFromTheEventLoopAtOneThirdOfTheDeadline();
    void aBlockedEventLoopStopsTheHeartbeat();
    void anUnreachableManagerCountsFailuresAndKeepsTrying();
    void engageIsInertWithoutAWatchdogContract();
};

void SystemdWatchdogTests::contractRequiresSocketAndPositiveDeadline()
{
    QVERIFY(!contractFromEnvironment(QProcessEnvironment(), 100));
    // WatchdogSec= unset: systemd exports NOTIFY_SOCKET for other reasons but no deadline.
    QVERIFY(!contractFromEnvironment(environmentFor("/run/user/1/systemd/notify", {}), 100));
    QVERIFY(!contractFromEnvironment(environmentFor("/run/user/1/systemd/notify", "0"), 100));
    QVERIFY(!contractFromEnvironment(environmentFor("/run/user/1/systemd/notify", "-5"), 100));
    QVERIFY(!contractFromEnvironment(environmentFor("/run/user/1/systemd/notify", "soon"), 100));
    // A deadline without a socket has nowhere to ping.
    QVERIFY(!contractFromEnvironment(environmentFor({}, "60000000"), 100));

    const auto contract =
        contractFromEnvironment(environmentFor("/run/user/1/systemd/notify", "60000000"), 100);
    QVERIFY(contract.has_value());
    QCOMPARE(contract->notifySocket, QByteArray("/run/user/1/systemd/notify"));
    QCOMPARE(contract->timeout, microseconds{60'000'000});
}

void SystemdWatchdogTests::contractIgnoresVariablesInheritedFromAnotherProcess()
{
    // A helper this service spawned inherits the variables but is not the
    // process systemd watches; pinging for it would mask the real service.
    QVERIFY(!contractFromEnvironment(
        environmentFor("/run/user/1/systemd/notify", "60000000", "4242"), 100));
    QVERIFY(!contractFromEnvironment(
        environmentFor("/run/user/1/systemd/notify", "60000000", "not-a-pid"), 100));
}

void SystemdWatchdogTests::contractAcceptsAbstractSocketAndMatchingProcess()
{
    const auto contract =
        contractFromEnvironment(environmentFor("@abstract/notify", "30000000", "100"), 100);
    QVERIFY(contract.has_value());
    QCOMPARE(contract->notifySocket, QByteArray("@abstract/notify"));
}

void SystemdWatchdogTests::sendNotificationDeliversTheExactKeepAliveDatagram()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    FakeNotifySocket socket(directory.filePath(QStringLiteral("notify")));
    QVERIFY(socket.ready());

    QString error;
    QVERIFY2(sendNotification(socket.address(), "WATCHDOG=1", &error), qPrintable(error));
    QTRY_COMPARE_WITH_TIMEOUT(socket.count(), 1, 2'000);
    // sd_notify(3) protocol: exactly the assignment, no terminator, no framing.
    QCOMPARE(socket.received().front(), QByteArray("WATCHDOG=1"));
}

void SystemdWatchdogTests::sendNotificationFailsWithoutBlockingWhenNobodyListens()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QString error;
    QElapsedTimer elapsed;
    elapsed.start();
    QVERIFY(!sendNotification(directory.filePath(QStringLiteral("absent")).toLocal8Bit(),
                              "WATCHDOG=1", &error));
    QVERIFY(!error.isEmpty());
    QVERIFY2(elapsed.elapsed() < 1'000, "a missing manager must not stall the service");

    QVERIFY(!sendNotification({}, "WATCHDOG=1", &error));
    QVERIFY(!sendNotification("relative/path", "WATCHDOG=1", &error));
    QVERIFY(!sendNotification(QByteArray(200, '/'), "WATCHDOG=1", &error));
}

void SystemdWatchdogTests::heartbeatPingsFromTheEventLoopAtOneThirdOfTheDeadline()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    FakeNotifySocket socket(directory.filePath(QStringLiteral("notify")));
    QVERIFY(socket.ready());

    // 300 ms deadline -> 100 ms heartbeat.
    SystemdWatchdog watchdog({socket.address(), microseconds{300'000}});
    QCOMPARE(watchdog.interval(), milliseconds{100});
    QTRY_VERIFY_WITH_TIMEOUT(socket.count() >= 3, 3'000);
    QCOMPARE(socket.received().front(), QByteArray("WATCHDOG=1"));
    QVERIFY(watchdog.pingsSent() >= 3);
    QCOMPARE(watchdog.pingsFailed(), 0);
}

void SystemdWatchdogTests::aBlockedEventLoopStopsTheHeartbeat()
{
    // The property that makes the watchdog worth having: pings are driven by
    // the main loop, so a hung loop stops them and systemd restarts the service.
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    FakeNotifySocket socket(directory.filePath(QStringLiteral("notify")));
    QVERIFY(socket.ready());

    SystemdWatchdog watchdog({socket.address(), microseconds{150'000}});
    QCOMPARE(watchdog.interval(), milliseconds{50});
    QTRY_VERIFY_WITH_TIMEOUT(socket.count() >= 2, 3'000);

    // Block this thread (the one owning the watchdog) for several intervals.
    const int before = socket.count();
    QThread::msleep(400);
    const int during = socket.count();
    // At most the one ping that was already queued in the kernel may land.
    QVERIFY2(during - before <= 1,
             qPrintable(QStringLiteral("%1 pings arrived while the loop was blocked")
                            .arg(during - before)));

    // And it resumes by itself once the loop runs again.
    QTRY_VERIFY_WITH_TIMEOUT(socket.count() >= during + 2, 3'000);
}

void SystemdWatchdogTests::anUnreachableManagerCountsFailuresAndKeepsTrying()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QByteArray path = directory.filePath(QStringLiteral("notify")).toLocal8Bit();
    SystemdWatchdog watchdog({path, microseconds{150'000}});
    QTRY_VERIFY_WITH_TIMEOUT(watchdog.pingsFailed() >= 3, 3'000);
    QCOMPARE(watchdog.pingsSent(), 0);

    // The manager comes back (a restarted user manager rebinds the socket):
    // pings resume without recreating the watchdog.
    FakeNotifySocket socket(QString::fromLocal8Bit(path));
    QVERIFY(socket.ready());
    QTRY_VERIFY_WITH_TIMEOUT(socket.count() >= 2, 3'000);
    QVERIFY(watchdog.pingsSent() >= 2);
}

void SystemdWatchdogTests::engageIsInertWithoutAWatchdogContract()
{
    qunsetenv("NOTIFY_SOCKET");
    qunsetenv("WATCHDOG_USEC");
    qunsetenv("WATCHDOG_PID");
    QObject parent;
    QVERIFY(SystemdWatchdog::engage(&parent) == nullptr);
    QVERIFY(parent.children().isEmpty());

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    FakeNotifySocket socket(directory.filePath(QStringLiteral("notify")));
    QVERIFY(socket.ready());
    qputenv("NOTIFY_SOCKET", socket.address());
    qputenv("WATCHDOG_USEC", "300000");
    qputenv("WATCHDOG_PID", QByteArray::number(QCoreApplication::applicationPid()));
    auto *watchdog = SystemdWatchdog::engage(&parent);
    QVERIFY(watchdog != nullptr);
    QCOMPARE(watchdog->parent(), &parent);
    QTRY_VERIFY_WITH_TIMEOUT(socket.count() >= 1, 3'000);
    qunsetenv("NOTIFY_SOCKET");
    qunsetenv("WATCHDOG_USEC");
    qunsetenv("WATCHDOG_PID");
}

QTEST_GUILESS_MAIN(SystemdWatchdogTests)

#include "tst_systemd_watchdog.moc"
