// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QByteArrayView>
#include <QObject>
#include <QProcessEnvironment>
#include <QString>
#include <QTimer>
#include <QtTypes>

#include <chrono>
#include <optional>

namespace QindaQt::Platform::ServiceWatchdog {

// AGENT-NOTE (ADR-0445): a resident session service that systemd supervises
// proves it is alive by pinging from its own main event loop. systemd's
// WatchdogSec= then turns a hung service (blocked main thread, deadlock, a
// D-Bus dispatch that never returns) into a failure it restarts, where a bare
// Restart=on-failure only ever reacts to a process that already died. See
// architecture/session-resilience.md.

// What systemd tells a service started with WatchdogSec= (sd_watchdog_enabled(3)).
struct WatchdogContract final {
    // NOTIFY_SOCKET: a filesystem path, or "@name" for the abstract namespace.
    QByteArray notifySocket;
    // WATCHDOG_USEC: the deadline between two keep-alive pings.
    std::chrono::microseconds timeout{0};
    // When >= 0, pings go to this connected datagram socket instead of
    // `notifySocket`. qindaqt-session uses it as the "service manager" of the
    // shell, with the same one-line protocol (ADR-0445).
    int descriptor = -1;
};

// Reads the sd_watchdog_enabled(3) contract. nullopt means systemd is not
// watching this process: no socket, no or invalid WATCHDOG_USEC, or a
// WATCHDOG_PID that names another process (the variables were inherited from
// a parent that is the watched one).
[[nodiscard]] std::optional<WatchdogContract>
contractFromEnvironment(const QProcessEnvironment &environment, qint64 processId);

// Sends one datagram to the notify socket. Never blocks: a full socket buffer
// fails instead of waiting, so a stalled service manager cannot stall the
// service. `error` receives a short reason on failure.
[[nodiscard]] bool sendNotification(const QByteArray &notifySocket,
                                    QByteArrayView message, QString *error = nullptr);

// Sends one datagram on a connected datagram socket (a socketpair end). Never
// blocks and never raises SIGPIPE.
[[nodiscard]] bool sendNotificationOnDescriptor(int descriptor, QByteArrayView message,
                                                QString *error = nullptr);

// Same-thread QObject. The ping is driven by a QTimer on the thread that owns
// this object, so it stops exactly when that thread's event loop stops. Own it
// on the thread that serves the service's D-Bus requests.
//
// AGENT-GUARD: never ping from a helper thread or a signal handler. A ping
// that survives a hung main loop makes WatchdogSec= decorative and silently
// restores the "hung forever" failure this class exists to end.
class SystemdWatchdog final : public QObject {
    Q_OBJECT

public:
    explicit SystemdWatchdog(WatchdogContract contract, QObject *parent = nullptr);
    ~SystemdWatchdog() override;

    // Starts the heartbeat for the current process when systemd is watching it
    // and returns it (owned by `parent`); nullptr when it is not, which is the
    // normal case for a service started by D-Bus activation without systemd or
    // inside a test. Call it after QCoreApplication exists and before exec().
    static SystemdWatchdog *engage(QObject *parent);

    // The same heartbeat to a socketpair end the supervisor passed down (the
    // shell's liveness channel). The descriptor is marked close-on-exec so
    // applications started by this process never inherit it. Returns nullptr
    // when `descriptor` is not an open descriptor.
    static SystemdWatchdog *engageOnDescriptor(QObject *parent, int descriptor,
                                               std::chrono::milliseconds interval);

    // One third of the deadline, so a single lost or late ping never trips it.
    [[nodiscard]] std::chrono::milliseconds interval() const noexcept { return m_interval; }
    [[nodiscard]] int pingsSent() const noexcept { return m_sent; }
    [[nodiscard]] int pingsFailed() const noexcept { return m_failed; }

    void pingNow();

private:
    WatchdogContract m_contract;
    std::chrono::milliseconds m_interval{0};
    QTimer m_timer;
    int m_sent = 0;
    int m_failed = 0;
    bool m_reportedFailure = false;
};

} // namespace QindaQt::Platform::ServiceWatchdog
