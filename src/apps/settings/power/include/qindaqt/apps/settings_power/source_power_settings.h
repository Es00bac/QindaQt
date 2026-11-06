// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <qindaqt/services/power_client/power_client.h>
#include <qindaqt/services/settings_client/confirmed_value_writer.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <QObject>
#include <QVariantList>
namespace QindaQt::Apps::SettingsPower {
// GUI-thread editor of confirmed native source rules. Borrows both clients;
// its dedicated SettingsClient outlives it and has this sole mutation owner.
// A save is a newer exact-owner readback, never a claim of hardware execution.
class SourcePowerSettings final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QVariantList sourceRows READ sourceRows NOTIFY changed)
  Q_PROPERTY(bool available READ available NOTIFY changed)
  Q_PROPERTY(bool busy READ busy NOTIFY changed)
  Q_PROPERTY(bool profilesEnabled READ profilesEnabled NOTIFY changed)
  Q_PROPERTY(QVariantMap criticalRules READ criticalRules NOTIFY changed)
  Q_PROPERTY(bool nativeIdleReady READ nativeIdleReady NOTIFY changed)
  Q_PROPERTY(QString statusText READ statusText NOTIFY changed)
  Q_PROPERTY(QString errorText READ errorText NOTIFY changed)
public:
  SourcePowerSettings(Power::PowerClient &, Services::SettingsClient::SettingsClient &,
                      QObject *parent = nullptr);
  static QStringList scopedKeys();
  QVariantList sourceRows() const;
  bool available() const;
  bool busy() const { return m_writer.busy(); }
  bool profilesEnabled() const;
  QVariantMap criticalRules() const;
  bool nativeIdleReady() const;
  QString statusText() const;
  QString errorText() const { return m_writer.error(); }
  Q_INVOKABLE bool setPreference(const QString &source, const QString &field, const QVariant &value);
  Q_INVOKABLE bool setProfilesEnabled(bool enabled);
  Q_INVOKABLE bool setCriticalAction(const QString &action);
  Q_INVOKABLE bool setCriticalSeconds(int seconds);
  Q_INVOKABLE bool setSeconds(const QString &source, const QString &field, int seconds);
Q_SIGNALS:
  void changed();
private:
  QVariantMap displayValues() const;
  QVariantMap m_lastConfirmed;
  Power::PowerClient &m_power;
  Services::SettingsClient::SettingsClient &m_settings;
  Services::SettingsClient::ConfirmedValueWriter m_writer;
};
}
