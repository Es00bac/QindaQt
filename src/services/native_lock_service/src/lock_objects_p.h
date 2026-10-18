// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "manual_lock_gateway_p.h"
#include "qindaqt/services/session_lock_state/native_lock_state_monitor.h"
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QHash>
#include <QVariantMap>
class QDBusServiceWatcher;
namespace QindaQt::Power { class IdleInhibitorClient; }
namespace QindaQt::Services::NativeLock {
class LockSnapshot final : public QObject {
  Q_OBJECT
public:
  explicit LockSnapshot(SessionLockState::NativeLockStateMonitor &monitor,
                        QObject *parent = nullptr);
  QVariantMap get();
  void restart();
  SessionLockState::LockState state();
  QString epoch;
  quint64 revision = 1;
Q_SIGNALS:
  void changed(const QString &epoch, quint64 revision);
  void activeChanged(bool active);

private:
  void update();
  SessionLockState::NativeLockStateMonitor &m_monitor;
  SessionLockState::LockState m_state = SessionLockState::LockState::Unknown;
  bool m_protected = false;
};
class LockObjectBase : public QObject, protected QDBusContext {
  Q_OBJECT
public:
  LockObjectBase(QDBusConnection bus, ManualLockGateway &gateway,
                 QObject *parent = nullptr);

protected:
  bool authorized();
  void unsupported();
  void request(bool nativeReply);
  QDBusConnection m_bus;
  ManualLockGateway &m_gateway;

private:
  // AGENT-NOTE: a bus daemon never reuses a unique name, so a same-user
  // answer for one stays true for that name's lifetime. Caching it keeps
  // frequent GetActive callers off the daemon (ADR-0379). Bounded; cleared
  // wholesale when full.
  QHash<QString, bool> m_sameUser;
};
class NativeLockObject final : public LockObjectBase {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.qindaqt.Lock1")
  Q_CLASSINFO(
      "D-Bus Introspection",
      "<interface name=\"org.qindaqt.Lock1\"><method name=\"GetState\"><arg "
      "direction=\"out\" type=\"a{sv}\" name=\"state\"/></method><method "
      "name=\"RequestLock\"><arg direction=\"out\" type=\"b\" "
      "name=\"admitted\"/></method><signal name=\"Changed\"><arg type=\"s\" "
      "name=\"epoch\"/><arg type=\"t\" "
      "name=\"revision\"/></signal></interface>")
public:
  NativeLockObject(QDBusConnection bus, ManualLockGateway &gateway,
                   LockSnapshot &snapshot, QObject *parent = nullptr);
public Q_SLOTS:
  QVariantMap GetState();
  void RequestLock();
Q_SIGNALS:
  void Changed(const QString &epoch, quint64 revision);

private:
  LockSnapshot &m_snapshot;
};
class ScreenSaverObject final : public LockObjectBase {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ScreenSaver")
public:
  ScreenSaverObject(QDBusConnection bus, ManualLockGateway &gateway,
                    LockSnapshot &snapshot, QObject *parent = nullptr);
  void setIdleInhibitors(Power::IdleInhibitorClient *client);
  void clearIdleInhibitors();
public Q_SLOTS:
  void Lock();
  bool GetActive();
  bool SetActive(bool active);
  uint GetActiveTime();
  uint GetSessionIdleTime();
  uint Throttle(const QString &application, const QString &reason);
  void UnThrottle(uint cookie);
  void SimulateUserActivity();
  uint Inhibit(const QString &application, const QString &reason);
  void UnInhibit(uint cookie);
Q_SIGNALS:
  void ActiveChanged(bool active);

private:
  struct Inhibition {
    QString owner;
    QDBusMessage call;
    bool pending = true;
  };
  void retireInhibitor(uint cookie, bool reply);
  LockSnapshot &m_snapshot;
  Power::IdleInhibitorClient *m_idle = nullptr;
  QDBusServiceWatcher *m_inhibitorOwners = nullptr;
  QHash<uint, Inhibition> m_inhibitors;
  uint m_nextCookie = 0;
};
} // namespace QindaQt::Services::NativeLock
