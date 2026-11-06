// SPDX-License-Identifier: GPL-3.0-or-later
#include "lock_objects_p.h"
#include <qindaqt/services/power_client/idle_inhibitor_client.h>
#include <QDBusServiceWatcher>
#include <QDBusMessage>
#include <limits>
#include <utility>
namespace QindaQt::Services::NativeLock {
void ScreenSaverObject::setIdleInhibitors(Power::IdleInhibitorClient *client) {
  clearIdleInhibitors();
  if (m_idle) disconnect(m_idle, nullptr, this, nullptr);
  m_idle = client;
  if (!m_idle) return;
  if (!m_inhibitorOwners) {
    m_inhibitorOwners = new QDBusServiceWatcher({}, m_bus,
        QDBusServiceWatcher::WatchForUnregistration, this);
    connect(m_inhibitorOwners, &QDBusServiceWatcher::serviceUnregistered,
            this, [this](const QString &owner) {
      const auto cookies = m_inhibitors.keys();
      for (const auto cookie : cookies)
        if (m_inhibitors.value(cookie).owner == owner) retireInhibitor(cookie, false);
    });
  }
  connect(m_idle, &Power::IdleInhibitorClient::acquired, this,
          [this](quint64 token, bool success) {
    if (token > std::numeric_limits<uint>::max()) return;
    const uint cookie = static_cast<uint>(token);
    auto it = m_inhibitors.find(cookie);
    if (it == m_inhibitors.end()) return;
    if (!success) { retireInhibitor(cookie, true); return; }
    it->pending = false;
    m_bus.send(it->call.createReply(QVariant::fromValue(cookie)));
  });
  connect(m_idle, &Power::IdleInhibitorClient::revoked, this,
          &ScreenSaverObject::clearIdleInhibitors);
}
uint ScreenSaverObject::Inhibit(const QString &application, const QString &reason) {
  if (!authorized()) return 0;
  if (!m_idle) { unsupported(); return 0; }
  if (m_inhibitors.size() >= 32 || m_nextCookie == std::numeric_limits<uint>::max()) {
    sendErrorReply(QStringLiteral("org.freedesktop.ScreenSaver.Error.LimitsExceeded"),
                   QStringLiteral("Idle inhibitor capacity is exhausted"));
    return 0;
  }
  const auto cookie = ++m_nextCookie;
  const auto call = message();
  const auto owner = call.service();
  setDelayedReply(true);
  // AGENT-GUARD: facade cookies are tied to the actual unique caller. They
  // never expose the Power1 handle or allow one peer to release another's
  // lease. A pending caller exit also cancels its late successful acquisition.
  m_inhibitors.insert(cookie, {owner, call, true});
  m_inhibitorOwners->addWatchedService(owner);
  m_idle->acquire(cookie, application, reason);
  return 0;
}
void ScreenSaverObject::UnInhibit(uint cookie) {
  if (!authorized()) return;
  if (!m_idle) { unsupported(); return; }
  const auto it = m_inhibitors.constFind(cookie);
  if (it == m_inhibitors.cend() || it->owner != message().service()) {
    sendErrorReply(QStringLiteral("org.freedesktop.ScreenSaver.Error.InvalidCookie"),
                   QStringLiteral("No idle inhibitor belongs to this caller and cookie"));
    return;
  }
  retireInhibitor(cookie, false);
}
void ScreenSaverObject::retireInhibitor(uint cookie, bool reply) {
  const auto it = m_inhibitors.find(cookie);
  if (it == m_inhibitors.end()) return;
  const auto entry = it.value();
  m_inhibitors.erase(it);
  if (m_idle) m_idle->cancel(cookie);
  bool ownerRetained = false;
  for (const auto &remaining : std::as_const(m_inhibitors))
    ownerRetained = ownerRetained || remaining.owner == entry.owner;
  if (!ownerRetained && m_inhibitorOwners) m_inhibitorOwners->removeWatchedService(entry.owner);
  if (entry.pending && reply)
    m_bus.send(entry.call.createErrorReply(QStringLiteral("org.qindaqt.Lock1.Error.Unsupported"),
        QStringLiteral("Automatic idle policy cannot confirm complete inhibition")));
}
void ScreenSaverObject::clearIdleInhibitors() {
  const auto cookies = m_inhibitors.keys();
  for (const auto cookie : cookies) retireInhibitor(cookie, true);
}
} // namespace QindaQt::Services::NativeLock
