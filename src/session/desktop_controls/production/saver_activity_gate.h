// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/platform/recovery_backoff/recovery_backoff.h>
#include <qindaqt/services/power_client/power_client.h>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QObject>
#include <QTimer>
class QDBusServiceWatcher;
namespace QindaQt::Session::DesktopControls {
// Passive visual admission, never lock/protection authority. Borrows a public
// PowerClient on this thread. Owns asynchronous ScreenSaver observation on the
// supplied bus; only the current Session1/ScreenSaver owner quorum can answer.
// Owner loss, unknown state, sleep preparation or an idle lease withdraws it.
class SaverActivityGate final : public QObject {
  Q_OBJECT
public:
  SaverActivityGate(QDBusConnection, Power::PowerClient &, QObject *parent = nullptr);
  ~SaverActivityGate() override;
  void start();
  void stop();
  bool allowsPlayback() const;
Q_SIGNALS:
  void changed();
private Q_SLOTS:
  void activeChanged(bool active, const QDBusMessage &message);
  void disconnected();
private:
  void resolve();
  void queryActive();
  void invalidate();
  void publish();
  QDBusConnection m_bus;
  Power::PowerClient &m_power;
  Platform::Recovery::RecoveryBackoff m_recovery;
  QDBusServiceWatcher *m_watcher = nullptr;
  QTimer m_resolve;
  QString m_owner;
  quint64 m_generation = 0, m_query = 0;
  bool m_started = false, m_knownUnlocked = false, m_published = false;
};
}
