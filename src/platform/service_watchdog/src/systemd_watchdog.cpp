// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/platform/service_watchdog/systemd_watchdog.h"

#include <QCoreApplication>
#include <QLoggingCategory>

#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstring>
#include <utility>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace QindaQt::Platform::ServiceWatchdog {
namespace {

Q_LOGGING_CATEGORY(SERVICE_WATCHDOG, "qindaqt.service-watchdog")

constexpr auto NotifySocketVariable = "NOTIFY_SOCKET";
constexpr auto WatchdogMicrosecondsVariable = "WATCHDOG_USEC";
constexpr auto WatchdogProcessVariable = "WATCHDOG_PID";
constexpr QByteArrayView KeepAlive{"WATCHDOG=1"};
// A pathological WATCHDOG_USEC must not become a busy loop.
constexpr std::chrono::milliseconds MinimumInterval{10};

void setError(QString *error, QString message)
{
    if (error != nullptr) {
        *error = std::move(message);
    }
}

} // namespace

std::optional<WatchdogContract>
contractFromEnvironment(const QProcessEnvironment &environment, qint64 processId)
{
    const QByteArray socket = environment.value(QString::fromLatin1(NotifySocketVariable))
                                  .toLocal8Bit();
    if (socket.isEmpty()) {
        return std::nullopt;
    }
    bool valid = false;
    const qint64 microseconds =
        environment.value(QString::fromLatin1(WatchdogMicrosecondsVariable))
            .toLongLong(&valid);
    if (!valid || microseconds <= 0) {
        return std::nullopt;
    }
    const QString owner = environment.value(QString::fromLatin1(WatchdogProcessVariable));
    if (!owner.isEmpty()) {
        bool ownerValid = false;
        const qint64 watched = owner.toLongLong(&ownerValid);
        if (!ownerValid || watched != processId) {
            return std::nullopt;
        }
    }
    return WatchdogContract{socket, std::chrono::microseconds{microseconds}};
}

bool sendNotification(const QByteArray &notifySocket, QByteArrayView message,
                      QString *error)
{
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    // The terminating NUL is only required for filesystem paths.
    if (notifySocket.isEmpty() || notifySocket.size() >= static_cast<qsizetype>(sizeof(address.sun_path))
        || (notifySocket.front() != '/' && notifySocket.front() != '@')) {
        setError(error, QStringLiteral("notify socket address is not usable"));
        return false;
    }
    std::memcpy(address.sun_path, notifySocket.constData(),
                static_cast<size_t>(notifySocket.size()));
    if (address.sun_path[0] == '@') {
        address.sun_path[0] = '\0';
    }
    const socklen_t length = static_cast<socklen_t>(
        offsetof(sockaddr_un, sun_path) + static_cast<size_t>(notifySocket.size()));

    const int descriptor = ::socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (descriptor < 0) {
        setError(error, QStringLiteral("socket: %1").arg(QString::fromLocal8Bit(std::strerror(errno))));
        return false;
    }
    ssize_t sent;
    do {
        sent = ::sendto(descriptor, message.constData(), static_cast<size_t>(message.size()),
                        MSG_NOSIGNAL | MSG_DONTWAIT,
                        reinterpret_cast<const sockaddr *>(&address), length);
    } while (sent < 0 && errno == EINTR);
    const int sendError = errno;
    ::close(descriptor);
    if (sent != static_cast<ssize_t>(message.size())) {
        setError(error, QStringLiteral("sendto: %1")
                            .arg(QString::fromLocal8Bit(std::strerror(sendError))));
        return false;
    }
    setError(error, {});
    return true;
}

SystemdWatchdog::SystemdWatchdog(WatchdogContract contract, QObject *parent)
    : QObject(parent)
    , m_contract(std::move(contract))
    , m_interval(std::max(
          MinimumInterval,
          std::chrono::duration_cast<std::chrono::milliseconds>(m_contract.timeout) / 3))
{
    m_timer.setInterval(m_interval);
    // AGENT-NOTE: coarse is enough (deadline / 3 leaves a wide margin) and lets
    // the kernel batch an otherwise idle service's wakeups.
    m_timer.setTimerType(Qt::CoarseTimer);
    connect(&m_timer, &QTimer::timeout, this, &SystemdWatchdog::pingNow);
    m_timer.start();
}

SystemdWatchdog::~SystemdWatchdog() = default;

SystemdWatchdog *SystemdWatchdog::engage(QObject *parent)
{
    const auto contract = contractFromEnvironment(QProcessEnvironment::systemEnvironment(),
                                                  QCoreApplication::applicationPid());
    if (!contract.has_value()) {
        return nullptr;
    }
    auto *watchdog = new SystemdWatchdog(*contract, parent);
    qCInfo(SERVICE_WATCHDOG) << "systemd watchdog engaged; pinging every"
                             << watchdog->interval().count() << "ms";
    return watchdog;
}

void SystemdWatchdog::pingNow()
{
    QString error;
    if (sendNotification(m_contract.notifySocket, KeepAlive, &error)) {
        ++m_sent;
        m_reportedFailure = false;
        return;
    }
    ++m_failed;
    // One line per outage, not per tick: the journal must stay readable while
    // the service manager is unreachable.
    if (!m_reportedFailure) {
        m_reportedFailure = true;
        qCWarning(SERVICE_WATCHDOG) << "watchdog ping failed:" << error;
    }
}

} // namespace QindaQt::Platform::ServiceWatchdog
