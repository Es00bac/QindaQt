// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QDBusVirtualObject>
#include <QDBusConnection>
#include <qindaqt/session/native_sleep/sleep_coordinator.h>
#include <optional>
#include <QHash>
class QDBusServiceWatcher;
namespace QindaQt::Session::NativeSleep {
class PreferredSleepMode;
// Supervisor-owned public manual handoff. Claims only Sleep1, requires the
// connection's own Session1 owner, and admits actual daemon-resolved caller UID.
// Same-thread borrowed coordinator outlives the facade. Stopping a pending
// handoff also revokes the coordinator to cancel its accepted work and FD.
// The composition owner restarts it explicitly. No queue or replay.
class SleepService final : public QDBusVirtualObject {
  Q_OBJECT
public:
  SleepService(QDBusConnection bus, SleepCoordinator &coordinator,
               quint32 sessionUid, QObject *parent = nullptr);
  // Preferred mode is a same-thread borrowed policy and must outlive this
  // facade. Its owner/source changes retire preferred requests, not explicit
  // requests for one of the four named modes.
  SleepService(QDBusConnection bus, SleepCoordinator &coordinator,
               PreferredSleepMode &preferred, quint32 sessionUid, QObject *parent = nullptr);
  ~SleepService() override;
  bool start();
  void stop();
  QString introspect(const QString &path) const override;
  bool handleMessage(const QDBusMessage &message, const QDBusConnection &connection) override;
private:
  void finish(SleepResult result);
  void finishQuery(quint64 id, bool capable);
  void queryCapabilities(quint64 id);
  void finishCapabilities(quint64 id, const QVariantMap &capabilities);
  void publishAvailability();
  QDBusConnection m_bus;
  SleepCoordinator &m_coordinator;
  PreferredSleepMode *m_preferred = nullptr;
  const quint32 m_uid;
  QDBusServiceWatcher *m_supervisorWatcher = nullptr;
  std::optional<QDBusMessage> m_pending;
  QHash<quint64, QDBusMessage> m_queries;
  quint64 m_generation = 0, m_querySerial = 0;
  quint64 m_pendingId = 0;
  quint64 m_ownedSleepToken = 0;
  bool m_started = false;
  bool m_pendingPreferred = false;
  QString m_publishedAvailability;
};
}
