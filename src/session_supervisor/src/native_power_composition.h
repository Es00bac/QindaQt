// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusConnection>
#include <memory>
#include <functional>
namespace QindaQt::Platform::Compositor { class CompositorAttachment; }
namespace QindaQt::Power { class PowerClient; }
namespace QindaQt::Session::NativeLockRuntime { class Runtime; }
namespace QindaQt::Session::NativeSleep { class SleepCoordinator; class PreferredSleepMode; }
namespace QindaQt::SessionSupervisor {
// Assembly only: collaborators remain borrowed on the supervisor Qt thread.
// This lifetime withdraws consumer declarations before releasing own causes.
class NativePowerComposition final {
public:
    NativePowerComposition(QDBusConnection bus, Platform::Compositor::CompositorAttachment &attachment,
        Power::PowerClient &power, Session::NativeLockRuntime::Runtime &lock,
        Session::NativeSleep::SleepCoordinator &sleep, Session::NativeSleep::PreferredSleepMode &mode,
        std::function<bool()> lockReady);
    ~NativePowerComposition();
    // Constructs observers and starts asynchronous acquisition. True means
    // assembly started, not effective policy; Power1's full-scope receipt is
    // the public readiness boundary. No nested event loop or readiness poll.
    bool start();
    void stop();
private:
    class Private;
    std::unique_ptr<Private> d;
};
}
