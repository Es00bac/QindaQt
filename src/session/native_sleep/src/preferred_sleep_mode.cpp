// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/session/native_sleep/preferred_sleep_mode.h>
#include <qindaqt/services/settings_client/settings_client.h>
namespace QindaQt::Session::NativeSleep {
using namespace Services::SettingsClient;
QStringList PreferredSleepMode::scopedKeys() {
  return {QStringLiteral("power.sleep.ac.mode"), QStringLiteral("power.sleep.battery.mode"),
          QStringLiteral("power.sleep.lowBattery.mode")};
}
PreferredSleepMode::PreferredSleepMode(SettingsClient &settings, Source source, QObject *parent)
    : QObject(parent), m_settings(settings), m_source(std::move(source)) {
  connect(&settings, &SettingsClient::snapshotChanged, this, &PreferredSleepMode::refreshSource);
  connect(&settings, &SettingsClient::stateChanged, this, &PreferredSleepMode::refreshSource);
  connect(&settings, &SettingsClient::ownerChanged, this, &PreferredSleepMode::refreshSource);
  refreshSource();
}
void PreferredSleepMode::refreshSource() {
  std::optional<SleepMode> mode;
  QString stamp;
  const auto source = m_source ? m_source() : std::nullopt;
  const auto &snapshot = m_settings.snapshot();
  if (source && !source->owner.isEmpty() && source->epoch != 0 &&
      QStringList{QStringLiteral("ac"), QStringLiteral("battery"), QStringLiteral("lowBattery")}.contains(source->name) &&
      m_settings.state() == ClientState::Ready && snapshot && snapshot->owner == m_settings.currentOwner() &&
      !snapshot->epoch.isEmpty()) {
    const auto value = snapshot->values.value(QStringLiteral("power.sleep.%1.mode").arg(source->name));
    if (value.metaType().id() == QMetaType::QString) {
      const auto token = value.toString();
      mode = tokenMode(token);
      if (mode) stamp = source->owner + QLatin1Char('|') + QString::number(source->epoch) + QLatin1Char('|') +
          source->name + QLatin1Char('|') + snapshot->owner + QLatin1Char('|') + snapshot->epoch + QLatin1Char('|') + token;
    }
  }
  if (mode == m_mode && stamp == m_stamp) return;
  m_mode = mode; m_stamp = stamp; Q_EMIT changed();
}
}
