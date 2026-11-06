// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_sleep_composition.h"
#include <qindaqt/session/native_sleep/logind_sleep_transport.h>
#include <qindaqt/session/native_sleep/sleep_coordinator.h>
#include <qindaqt/session/native_sleep/sleep_service.h>
#include <qindaqt/session/native_sleep/preferred_sleep_mode.h>
#include <qindaqt/session/idle_policy/source_preferences.h>
#include <qindaqt/services/power_client/power_client.h>
#include <qindaqt/services/settings_client/qt_settings_transport.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <QProcessEnvironment>
#include <unistd.h>
namespace QindaQt::SessionSupervisor {
class NativeSleepComposition::Private final {
public:
  Private(QDBusConnection sessionBus, Power::PowerClient &power, Session::NativeLockRuntime::Runtime &runtime,
      Services::SessionLockState::NativeLockStateMonitor &monitor,
      std::function<bool()> admission)
      : transport(QDBusConnection::systemBus(),
            QProcessEnvironment::systemEnvironment().value(QStringLiteral("XDG_SESSION_ID")),
            static_cast<quint32>(getuid()), static_cast<quint32>(getpid()), std::move(admission)),
        coordinator(transport, runtime, monitor), modeTransport(sessionBus),
        modeSettings(modeTransport, Session::NativeSleep::PreferredSleepMode::scopedKeys()),
        mode(modeSettings, [client = &power]() -> std::optional<Session::NativeSleep::SleepSource> {
          if (!client->hasSnapshot() || client->owner().isEmpty() ||
              (client->state() != Power::PowerClientState::Ready && client->state() != Power::PowerClientState::Degraded)) return {};
          const auto snapshot = client->snapshot();
          if (!snapshot.capabilities.testFlag(Power::Capability::Supplies) ||
              (!snapshot.source.onBattery && !snapshot.source.acPresent)) return {};
          const auto source = Session::IdlePolicy::selectPowerSourceProfile(snapshot);
          if (!source) return {};
          return Session::NativeSleep::SleepSource{Session::IdlePolicy::powerSourceProfileKey(*source), client->owner(), snapshot.epoch};
        }), service(std::move(sessionBus), coordinator, mode, static_cast<quint32>(getuid())) {
    QObject::connect(&power, &Power::PowerClient::snapshotChanged, &mode, &Session::NativeSleep::PreferredSleepMode::refreshSource);
    QObject::connect(&power, &Power::PowerClient::stateChanged, &mode, &Session::NativeSleep::PreferredSleepMode::refreshSource);
  }
  Session::NativeSleep::LogindSleepTransport transport;
  Session::NativeSleep::SleepCoordinator coordinator;
  Services::SettingsClient::QtSettingsTransport modeTransport;
  Services::SettingsClient::SettingsClient modeSettings;
  Session::NativeSleep::PreferredSleepMode mode;
  Session::NativeSleep::SleepService service;
};
NativeSleepComposition::NativeSleepComposition(QDBusConnection sessionBus,
    Power::PowerClient &power,
    Session::NativeLockRuntime::Runtime &runtime,
    Services::SessionLockState::NativeLockStateMonitor &monitor,
    std::function<bool()> admission)
    : d(std::make_unique<Private>(std::move(sessionBus), power, runtime, monitor, std::move(admission))) {}
NativeSleepComposition::~NativeSleepComposition() { stop(); }
bool NativeSleepComposition::start() {
  if (!d->service.start()) return false;
  d->coordinator.start();
  static_cast<void>(d->modeSettings.start());
  return true;
}
Session::NativeSleep::SleepCoordinator &NativeSleepComposition::coordinator() { return d->coordinator; }
Session::NativeSleep::PreferredSleepMode &NativeSleepComposition::preferredMode() { return d->mode; }
void NativeSleepComposition::admissionChanged() { d->transport.reevaluateAdmission(); }
void NativeSleepComposition::stop() {
  d->coordinator.stop();
  d->service.stop();
  d->modeSettings.stop();
}
}
