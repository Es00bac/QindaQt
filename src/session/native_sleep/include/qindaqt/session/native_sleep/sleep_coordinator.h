// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QTimer>
#include <qindaqt/session/native_sleep/logind_sleep_transport.h>
#include <qindaqt/session/native_lock_runtime/native_lock_runtime.h>
namespace QindaQt::Session::NativeSleep {
// Same-thread borrowed collaborators must outlive this coordinator. No unlock
// authority: logind Unlock is observed but cannot authenticate the native lock.
// A delay inhibitor is finite logind courtesy, never a veto of external sleep.
// AGENT-CONTRACT (ADR-0379): availabilityChanged() fires exactly when
// canSuspend() changes value; Sleep1.Changed forwards it one-to-one, so
// clients re-query only on a real change and an idle session emits nothing.
class SleepCoordinator final : public QObject {
  Q_OBJECT
public:
  SleepCoordinator(LogindSleepTransport &transport,
      NativeLockRuntime::Runtime &runtime,
      Services::SessionLockState::NativeLockStateMonitor &state,
      QObject *parent = nullptr);
  ~SleepCoordinator() override;
  void start();
  void stop();
  bool canSuspend() const;
  // Consumer assembly remains present while an external or own sleep is in
  // progress. Temporary dispatch unavailability must not destroy idle leases.
  bool authorityReady() const;
  void queryCapability(SleepMode mode, std::function<void(bool)> completion);
  bool requestSleep(SleepMode mode);
  // A caller may retire only the exact outstanding request it submitted.
  // Tokens are same-thread sequence receipts, not transferable sleep authority.
  quint64 requestToken() const { return m_manual ? m_serial : 0; }
  bool cancelRequest(quint64 token);
  bool requestSuspend() { return requestSleep(SleepMode::Suspend); }
Q_SIGNALS:
  void availabilityChanged();
  void authorityReadinessChanged();
  void suspendFinished(QindaQt::Session::NativeSleep::SleepResult result);
private:
  void preparing(bool preparing);
  void authorityChanged();
  void syncLockedHint();
  void finishManual(SleepResult result);
  void refuseManual();
  void notifyAvailability();
  LogindSleepTransport &m_transport;
  NativeLockRuntime::Runtime &m_runtime;
  Services::SessionLockState::NativeLockStateMonitor &m_state;
  QTimer m_deadline;
  quint64 m_serial = 0;
  bool m_started = false, m_manual = false, m_sleepGate = false;
  bool m_published = false;
  bool m_authorityPublished = false;
};
}
