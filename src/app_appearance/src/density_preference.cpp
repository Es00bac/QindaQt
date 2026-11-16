// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/app_appearance/density_preference.h>

#include <qindaqt/design_tokens/density.h>
#include <qindaqt/services/settings_client/qt_settings_transport.h>
#include <qindaqt/services/settings_client/settings_client.h>

#include <QDBusConnection>

namespace QindaQt::AppAppearance {

using Services::SettingsClient::QtSettingsTransport;
using Services::SettingsClient::SettingsClient;

DensityPreference::DensityPreference(SettingsClient &client, QObject *parent)
    : QObject(parent), m_client(&client),
      m_density(QString::fromLatin1(DesignTokens::Density::defaultId)) {
  connect(m_client, &SettingsClient::snapshotChanged, this,
          &DensityPreference::applySnapshot);
  applySnapshot();
}

DensityPreference::DensityPreference(const QDBusConnection &connection,
                                     QObject *parent)
    : QObject(parent),
      m_transport(std::make_unique<QtSettingsTransport>(connection)),
      m_density(QString::fromLatin1(DesignTokens::Density::defaultId)) {
  m_ownedClient = std::make_unique<SettingsClient>(*m_transport, scopedKeys());
  m_client = m_ownedClient.get();
  connect(m_client, &SettingsClient::snapshotChanged, this,
          &DensityPreference::applySnapshot);
  QString error;
  if (!m_client->start(&error)) {
    qWarning("QindaQt interface density preference is unavailable");
  }
}

DensityPreference::~DensityPreference() {
  if (m_ownedClient) m_ownedClient->stop();
}

QStringList DensityPreference::scopedKeys() {
  return {QString::fromLatin1(Key)};
}

void DensityPreference::applySnapshot() {
  if (!m_client->snapshot()) return;
  const QVariant value = m_client->snapshot()->values.value(QString::fromLatin1(Key));
  if (value.typeId() != QMetaType::QString) return;
  const QString id = value.toString();
  // Unknown ids retain the last confirmed density rather than guessing.
  if (!DesignTokens::Density::isKnown(id) || id == m_density) return;
  m_density = id;
  emit densityChanged(m_density);
}

} // namespace QindaQt::AppAppearance
