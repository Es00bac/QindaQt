// SPDX-License-Identifier: LGPL-3.0-or-later
// AGENT-GUARD: kept apart from application_appearance_tokens.cpp on purpose.
// That file needs the TokenFacade symbols (shared QindaQt.Tokens library);
// consumers that never publish tokens, such as the Qt platform theme plugin,
// link this static library without it, and pulling TokenFacade in through
// this file would leave them with unresolved references.
#include <qindaqt/app_appearance/application_appearance_controller.h>
#include <qindaqt/app_appearance/density_preference.h>

#include <QDBusConnection>

namespace QindaQt::AppAppearance {

void ApplicationAppearanceController::followDensity(
    const QDBusConnection &connection) {
  m_density = std::make_unique<DensityPreference>(connection);
  connect(m_density.get(), &DensityPreference::densityChanged, this,
          &ApplicationAppearanceController::appearanceChanged);
}

void ApplicationAppearanceController::followDensity(
    Services::SettingsClient::SettingsClient &densityClient) {
  m_density = std::make_unique<DensityPreference>(densityClient);
  connect(m_density.get(), &DensityPreference::densityChanged, this,
          &ApplicationAppearanceController::appearanceChanged);
}

QString ApplicationAppearanceController::densityId() const {
  return m_density ? m_density->densityId() : QStringLiteral("standard");
}

} // namespace QindaQt::AppAppearance
