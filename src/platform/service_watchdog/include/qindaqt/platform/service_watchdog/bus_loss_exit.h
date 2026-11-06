// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QDBusConnection>
#include <QObject>

#include <functional>

namespace QindaQt::Platform::ServiceWatchdog {

// AGENT-CONTRACT (ADR-0445): a resident service that was constructed on one
// session bus must not outlive it (reconnecting would resume with stale epoch
// and owner state), and the way it ends decides whether it comes back. Exit
// status 0 is "finished" to systemd, so `Restart=on-failure` leaves the unit
// stopped until some client happens to activate it; at 02:09:46 on 2026-10-22
// the clipboard, network and Bluetooth services stayed stopped after the bus
// daemon was OOM-killed, until an external script started them about twenty
// seconds later. A non-zero status is a
// failure, and the unit's paced restart brings a fresh process back as soon as
// the bus (socket-activated) returns. 75 is EX_TEMPFAIL, the status Network1
// already uses to ask for a fresh owner.
inline constexpr int BusLostExitStatus = 75;

// Arms the exit: when `bus` reports the local Disconnected signal, `exitAction`
// is called once with BusLostExitStatus. The default action is
// QCoreApplication::exit, so exec() returns that status from main. Returns
// false when the Disconnected signal cannot be observed (an invalid
// connection); the caller reports that and exits, as it did before.
//
// Threading: `context` owns the guard and must live on the thread that runs
// the event loop; `exitAction` runs on that thread.
[[nodiscard]] bool exitOnBusLoss(QObject *context, const QDBusConnection &bus,
                                 std::function<void(int)> exitAction = {});

} // namespace QindaQt::Platform::ServiceWatchdog
