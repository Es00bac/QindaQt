// SPDX-License-Identifier: LGPL-3.0-or-later
#include "saver_activity_gate.h"
#include <QDBusPendingCallWatcher>
#include <QDBusServiceWatcher>
#include <memory>
namespace QindaQt::Session::DesktopControls {
namespace {
const QString Saver = QStringLiteral("org.freedesktop.ScreenSaver");
const QString Session = QStringLiteral("org.qindaqt.Session1");
const QString Path = QStringLiteral("/ScreenSaver");
const QString Daemon = QStringLiteral("org.freedesktop.DBus");
bool valid(const QDBusMessage &reply, const QString &signature) {
  return reply.type() == QDBusMessage::ReplyMessage && reply.signature() == signature;
}
}
SaverActivityGate::SaverActivityGate(QDBusConnection bus, Power::PowerClient &power, QObject *parent)
    : QObject(parent), m_bus(std::move(bus)), m_power(power) {
  m_resolve.setSingleShot(true); m_resolve.setInterval(0);
  connect(&m_resolve, &QTimer::timeout, this, &SaverActivityGate::resolve);
  connect(&m_recovery, &Platform::Recovery::RecoveryBackoff::retry, this, &SaverActivityGate::resolve);
  connect(&power, &Power::PowerClient::stateChanged, this, &SaverActivityGate::publish);
  connect(&power, &Power::PowerClient::snapshotChanged, this, &SaverActivityGate::publish);
  connect(&power, &Power::PowerClient::idleInhibitorStateChanged, this, &SaverActivityGate::publish);
}
SaverActivityGate::~SaverActivityGate() { stop(); }
void SaverActivityGate::start() {
  if (m_started) return;
  m_started = true;
  m_bus.connect({}, QStringLiteral("/org/freedesktop/DBus/Local"), QStringLiteral("org.freedesktop.DBus.Local"),
      QStringLiteral("Disconnected"), this, SLOT(disconnected()));
  m_watcher = new QDBusServiceWatcher(Saver, m_bus,
      QDBusServiceWatcher::WatchForOwnerChange, this);
  m_watcher->addWatchedService(Session);
  connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] {
    invalidate(); m_recovery.reset(); m_resolve.start();
  });
  m_resolve.start();
}
void SaverActivityGate::stop() {
  m_started = false; m_resolve.stop(); m_recovery.reset(); invalidate();
  m_bus.disconnect({}, QStringLiteral("/org/freedesktop/DBus/Local"), QStringLiteral("org.freedesktop.DBus.Local"),
      QStringLiteral("Disconnected"), this, SLOT(disconnected()));
  if (m_watcher) { m_watcher->disconnect(this); m_watcher->deleteLater(); m_watcher = nullptr; }
}
void SaverActivityGate::invalidate() {
  ++m_generation; ++m_query; m_knownUnlocked = false;
  if (!m_owner.isEmpty()) m_bus.disconnect(m_owner, Path, Saver, QStringLiteral("ActiveChanged"),
      this, SLOT(activeChanged(bool,QDBusMessage)));
  m_owner.clear(); publish();
}
bool SaverActivityGate::allowsPlayback() const {
  if (!m_started || !m_knownUnlocked || m_owner.isEmpty() || !m_bus.isConnected() ||
      !m_power.hasSnapshot() ||
      (m_power.state() != Power::PowerClientState::Ready && m_power.state() != Power::PowerClientState::Degraded) ||
      !m_power.hasIdleInhibitorState()) return false;
  const auto p = m_power.snapshot();
  if (!p.wireValid || p.availability == Power::Availability::Starting ||
      p.availability == Power::Availability::Unavailable ||
      !p.capabilities.testFlag(Power::Capability::Supplies) || p.source.preparingForSleep) return false;
  // Scope zero is valid legacy runtime truth, not permission to ignore a
  // lease. Native/portal/ScreenSaver leases share this atomic owner-bound pair.
  return !(m_power.activeIdleInhibitorScopes().testFlag(Power::IdleInhibitorScope::AutomaticLock) ||
      m_power.activeIdleInhibitorScopes().testFlag(Power::IdleInhibitorScope::DisplayOff));
}
void SaverActivityGate::publish() {
  const bool value = allowsPlayback();
  if (value == m_published) return;
  m_published = value; Q_EMIT changed();
}
void SaverActivityGate::disconnected() { stop(); }
void SaverActivityGate::resolve() {
  if (!m_started || !m_bus.isConnected()) return;
  invalidate(); const auto generation = m_generation;
  struct Owners { int remaining = 2; QString session, saver; };
  auto owners = std::make_shared<Owners>();
  for (const auto &service : {Saver, Session}) {
    auto message = QDBusMessage::createMethodCall(Daemon, QStringLiteral("/org/freedesktop/DBus"),
        Daemon, QStringLiteral("GetNameOwner"));
    message.setArguments({service});
    auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 750), this);
    connect(pending, &QDBusPendingCallWatcher::finished, this, [this, pending, owners, generation, service] {
      const auto reply = pending->reply(); pending->deleteLater();
      if (!m_started || generation != m_generation) return;
      const auto owner = valid(reply, QStringLiteral("s")) ? reply.arguments().first().toString() : QString{};
      if (owner.startsWith(u':')) {
        if (service == Saver) owners->saver = owner; else owners->session = owner;
      }
      if (--owners->remaining != 0) return;
      if (owners->saver.isEmpty() || owners->saver != owners->session) { m_recovery.schedule(); return; }
      m_owner = owners->saver;
      if (!m_bus.connect(m_owner, Path, Saver, QStringLiteral("ActiveChanged"),
          this, SLOT(activeChanged(bool,QDBusMessage)))) { invalidate(); m_recovery.schedule(); return; }
      queryActive();
    });
  }
}
void SaverActivityGate::queryActive() {
  if (!m_started || m_owner.isEmpty()) return;
  const auto generation = m_generation; const auto query = ++m_query;
  auto message = QDBusMessage::createMethodCall(m_owner, Path, Saver, QStringLiteral("GetActive"));
  auto *pending = new QDBusPendingCallWatcher(m_bus.asyncCall(message, 750), this);
  connect(pending, &QDBusPendingCallWatcher::finished, this, [this, pending, generation, query] {
    const auto reply = pending->reply(); pending->deleteLater();
    if (!m_started || generation != m_generation || query != m_query) return;
    m_knownUnlocked = valid(reply, QStringLiteral("b")) && !reply.arguments().first().toBool();
    if (valid(reply, QStringLiteral("b"))) m_recovery.reset(); else m_recovery.schedule();
    publish();
  });
}
void SaverActivityGate::activeChanged(bool active, const QDBusMessage &message) {
  if (!m_started || message.service() != m_owner || message.path() != Path) return;
  // AGENT-GUARD: an active edge retires a pending old GetActive(false). An
  // inactive edge is advisory and needs fresh same-owner readback to resume.
  ++m_query; m_knownUnlocked = false; publish();
  if (!active) queryActive();
}
}
