// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusConnection>
#include <functional>
#include <memory>
namespace QindaQt::Services::SessionLockState { class NativeLockStateMonitor; }
namespace QindaQt::Session::NativeLockRuntime { class Runtime; }
namespace QindaQt::Session::NativeSleep { class SleepCoordinator; class PreferredSleepMode; }
namespace QindaQt::Power { class PowerClient; }
namespace QindaQt::SessionSupervisor {
// Composition only. Borrowed same-thread runtime, monitor and readonly
// supervisor/ordinary-attachment admission must outlive this owner.
class NativeSleepComposition final {
public:
  NativeSleepComposition(QDBusConnection sessionBus,
      Power::PowerClient &power,
      Session::NativeLockRuntime::Runtime &runtime,
      Services::SessionLockState::NativeLockStateMonitor &monitor,
      std::function<bool()> admission);
  ~NativeSleepComposition();
  bool start();
  void stop();
  // The admission owner calls this when supervisor/attachment liveness
  // changes; admission is never polled (ADR-0379).
  void admissionChanged();
  // Borrowed same-thread coordinator remains owned by this composition.
  Session::NativeSleep::SleepCoordinator &coordinator();
  Session::NativeSleep::PreferredSleepMode &preferredMode();
private:
  class Private;
  std::unique_ptr<Private> d;
};
}
