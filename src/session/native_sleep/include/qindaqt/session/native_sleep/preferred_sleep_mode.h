// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/session/native_sleep/sleep_mode.h>
#include <QObject>
#include <QStringList>
#include <functional>
namespace QindaQt::Services::SettingsClient { class SettingsClient; }
namespace QindaQt::Session::NativeSleep {
struct SleepSource final {
  QString name; // ac, battery, lowBattery
  QString owner;
  quint64 epoch = 0;
};
// Read-only, same-thread policy over a borrowed dedicated SettingsClient and
// a constructor-visible source identity provider. Both outlive this object.
// The source owner calls refreshSource on its current-owner/state/source
// transitions. Unknown authority produces no mode, never a guessed action.
class PreferredSleepMode final : public QObject {
  Q_OBJECT
public:
  using Source = std::function<std::optional<SleepSource>()>;
  PreferredSleepMode(Services::SettingsClient::SettingsClient &settings, Source source,
                     QObject *parent = nullptr);
  static QStringList scopedKeys();
  std::optional<SleepMode> mode() const { return m_mode; }
  QString stamp() const { return m_stamp; }
  void refreshSource();
Q_SIGNALS:
  void changed();
private:
  Services::SettingsClient::SettingsClient &m_settings;
  Source m_source;
  std::optional<SleepMode> m_mode;
  QString m_stamp;
};
}
