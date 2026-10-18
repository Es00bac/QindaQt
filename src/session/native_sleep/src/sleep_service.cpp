// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/session/native_sleep/sleep_service.h>
#include <qindaqt/session/native_sleep/preferred_sleep_mode.h>
#include <QDBusConnectionInterface>
#include <QDBusError>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QPointer>
namespace QindaQt::Session::NativeSleep {
namespace {
const QString Service = QStringLiteral("org.qindaqt.Sleep1");
const QString Path = QStringLiteral("/org/qindaqt/Sleep1");
const QString Session = QStringLiteral("org.qindaqt.Session1");
}
SleepService::SleepService(QDBusConnection bus, SleepCoordinator &coordinator,
    quint32 uid, QObject *parent)
    : QDBusVirtualObject(parent), m_bus(std::move(bus)), m_coordinator(coordinator), m_uid(uid) {
  connect(&m_coordinator, &SleepCoordinator::suspendFinished, this, &SleepService::finish);
  connect(&m_coordinator, &SleepCoordinator::availabilityChanged, this, &SleepService::publishAvailability);
}
SleepService::SleepService(QDBusConnection bus, SleepCoordinator &coordinator,
    PreferredSleepMode &preferred, quint32 uid, QObject *parent)
    : SleepService(std::move(bus), coordinator, uid, parent) {
  m_preferred = &preferred;
  connect(&preferred, &PreferredSleepMode::changed, this, [this] {
    if (m_pendingPreferred && m_pending) {
      const auto token = m_ownedSleepToken;
      if (token) static_cast<void>(m_coordinator.cancelRequest(token));
      finish(SleepResult::Refused);
    }
    for (const auto id : m_queries.keys())
      if (m_queries.value(id).member() == QStringLiteral("CanSleep")) finishQuery(id, false);
    publishAvailability();
  });
}
SleepService::~SleepService() { stop(); }
bool SleepService::start() {
  if (m_started) return true;
  if (!m_bus.isConnected()) return false;
  // AGENT-NOTE: one explicitly bounded query; the supervisor watcher below
  // keeps ownership current afterwards. Never change the connection's shared
  // interface timeout (ADR-0379).
  auto query = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
      QStringLiteral("/org/freedesktop/DBus"), QStringLiteral("org.freedesktop.DBus"),
      QStringLiteral("GetNameOwner"));
  query << Session;
  const QDBusReply<QString> owner = m_bus.call(query, QDBus::Block, 1000);
  if (!owner.isValid() || owner.value() != m_bus.baseService() ||
      !m_bus.registerVirtualObject(Path, this)) return false;
  if (!m_bus.registerService(Service)) { m_bus.unregisterObject(Path); return false; }
  m_started = true;
  publishAvailability();
  m_supervisorWatcher = new QDBusServiceWatcher(Session, m_bus,
      QDBusServiceWatcher::WatchForOwnerChange, this);
  connect(m_supervisorWatcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
      [this](const QString &, const QString &, const QString &replacementOwner) {
    if (replacementOwner != m_bus.baseService()) { m_coordinator.stop(); stop(); }
  });
  return true;
}
void SleepService::stop() {
  ++m_generation;
  // A retired public handoff cannot leave its accepted mutation alive. Stop
  // emits Refused before dispatch or Uncertain after dispatch, then fences it.
  if (m_pending) m_coordinator.stop();
  finish(SleepResult::Refused);
  for (const auto id : m_queries.keys()) finishQuery(id, false);
  if (m_started) { m_bus.unregisterService(Service); m_bus.unregisterObject(Path); }
  m_started = false;
  if (m_supervisorWatcher) {
    // AGENT-GUARD: Qt emits more than one watcher signal for owner loss. Retire
    // callbacks now, but do not destroy the sender within its metacall.
    m_supervisorWatcher->disconnect(this);
    m_supervisorWatcher->setWatchedServices({});
    m_supervisorWatcher->deleteLater();
    m_supervisorWatcher = nullptr;
  }
}
QString SleepService::introspect(const QString &) const {
  QString xml = QStringLiteral("<interface name=\"org.qindaqt.Sleep1\">");
  for (const auto mode : {SleepMode::Suspend, SleepMode::Hibernate,
                         SleepMode::HybridSleep, SleepMode::SuspendThenHibernate}) {
    for (const auto &method : {capabilityMethod(mode), actionMethod(mode)})
      xml += QStringLiteral("<method name=\"%1\"><arg type=\"b\" direction=\"out\"/></method>").arg(method);
  }
  xml += QStringLiteral("<method name=\"CanSleep\"><arg type=\"b\" direction=\"out\"/></method>"
      "<method name=\"Sleep\"><arg type=\"b\" direction=\"out\"/></method>"
      "<method name=\"GetCapabilities\"><arg type=\"a{sv}\" direction=\"out\"/></method>");
  return xml + QStringLiteral("<signal name=\"Changed\"/></interface>");
}
bool SleepService::handleMessage(const QDBusMessage &message, const QDBusConnection &) {
  if (message.path() != Path || message.interface() != Service) return false;
  const bool all = message.member() == QStringLiteral("GetCapabilities");
  const bool preferred = message.member() == QStringLiteral("Sleep") || message.member() == QStringLiteral("CanSleep");
  const bool query = all || message.member().startsWith(QStringLiteral("Can"));
  const auto mode = preferred ? (m_preferred ? m_preferred->mode() : std::nullopt) : methodMode(message.member(), query);
  if (!all && !preferred && !mode) return false;
  if (preferred && !mode) { m_bus.send(message.createReply(QVariant(false))); return true; }
  if (!message.signature().isEmpty()) {
    m_bus.send(message.createErrorReply(QDBusError::InvalidArgs,
        QStringLiteral("Sleep1 methods require no arguments"))); return true;
  }
  // Bound readonly in-flight work independently of the sole mutation slot.
  if (!m_started || m_pending || (query && m_queries.size() >= 16)) {
    if (all) m_bus.send(message.createErrorReply(QDBusError::LimitsExceeded, QStringLiteral("Sleep queries are temporarily unavailable")));
    else m_bus.send(message.createReply(QVariant(false)));
    return true;
  }
  const auto id = ++m_querySerial;
  if (query) m_queries.insert(id, message);
  else { m_pending = message; m_pendingId = id; m_pendingPreferred = preferred; publishAvailability(); }
  const auto preferredStamp = preferred && m_preferred ? m_preferred->stamp() : QString{};
  const auto generation = m_generation;
  auto call = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
      QStringLiteral("/org/freedesktop/DBus"), QStringLiteral("org.freedesktop.DBus"),
      QStringLiteral("GetConnectionUnixUser"));
  call.setArguments({message.service()});
  auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call, 1000), this);
  connect(watcher, &QDBusPendingCallWatcher::finished, this,
      [this, watcher, generation, id, query, all, preferred, preferredStamp, mode] {
    const QDBusPendingReply<quint32> reply = *watcher;
    watcher->deleteLater();
    if (!m_started || generation != m_generation ||
        (query ? !m_queries.contains(id) : (!m_pending.has_value() || m_pendingId != id))) return;
    const auto denied = [this, query, id] {
      if (query) finishQuery(id, false); else finish(SleepResult::Refused);
    };
    // Supervisor ownership is watched: losing Session1 stops this service, so
    // m_started already proves it without another daemon round trip.
    if (!m_bus.isConnected() || reply.isError() || reply.value() != m_uid) {
      denied(); return;
    }
    if (preferred && (!m_preferred || preferredStamp != m_preferred->stamp())) { denied(); return; }
    if (all) { queryCapabilities(id); return; }
    if (query) {
      m_coordinator.queryCapability(*mode, [self = QPointer<SleepService>(this), generation, id, preferred, preferredStamp](bool capable) {
        if (self && self->m_started && generation == self->m_generation) self->finishQuery(id, capable && (!preferred || (self->m_preferred && self->m_preferred->stamp() == preferredStamp)));
      });
    } else if (!m_coordinator.requestSleep(*mode)) denied();
    else m_ownedSleepToken = m_coordinator.requestToken();
  });
  return true;
}
void SleepService::finishQuery(quint64 id, bool capable) {
  const auto query = m_queries.find(id);
  if (query == m_queries.end()) return;
  const auto message = query.value(); m_queries.erase(query);
  if (message.member() == QStringLiteral("GetCapabilities")) {
    m_bus.send(message.createErrorReply(QDBusError::Failed, QStringLiteral("Sleep query retired")));
  } else m_bus.send(message.createReply(QVariant(capable)));
}
void SleepService::finish(SleepResult result) {
  if (!m_pending) return;
  const auto reply = result == SleepResult::Uncertain
      ? m_pending->createErrorReply(QStringLiteral("org.qindaqt.Sleep1.Uncertain"),
          QStringLiteral("Sleep dispatch could not be confirmed; it was not replayed"))
      : m_pending->createReply(QVariant(result == SleepResult::Confirmed));
  m_pending.reset(); m_pendingId = m_ownedSleepToken = 0; m_pendingPreferred = false; m_bus.send(reply);
  publishAvailability();
}
void SleepService::publishAvailability() {
  const auto current = QString::number(m_started && !m_pending && m_coordinator.canSuspend()) +
      QLatin1Char('|') + (m_preferred ? m_preferred->stamp() : QString{});
  if (m_publishedAvailability == current) return;
  m_publishedAvailability = current;
  if (m_started) m_bus.send(QDBusMessage::createSignal(Path, Service, QStringLiteral("Changed")));
}
}
