// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/app_appearance/application_token_session.h>

#include <qindaqt/app_appearance/application_appearance_controller.h>
#include <qindaqt/design_tokens/token_facade.h>
#include <qindaqt/services/settings_client/qt_settings_transport.h>
#include <qindaqt/services/settings_client/settings_client.h>

#include <QDBusConnection>
#include <QQmlEngine>

namespace QindaQt::AppAppearance {

QStringList ApplicationTokenSession::scopedKeys() {
  return {QStringLiteral("appearance.theme"),
          QStringLiteral("appearance.colorScheme"),
          QStringLiteral("appearance.iconTheme"),
          QStringLiteral("fonts.family"),
          QStringLiteral("fonts.monospaceFamily"),
          QStringLiteral("fonts.pointSize"),
          QStringLiteral("accessibility.textScale"),
          QStringLiteral("accessibility.highContrast"),
          QStringLiteral("accessibility.reducedMotion"),
          QStringLiteral("accessibility.reducedTransparency")};
}

ApplicationTokenSession::ApplicationTokenSession(QQmlEngine &engine,
                                                 QString fallbackThemeId,
                                                 QStringList themeDirectories,
                                                 QObject *parent)
    : QObject(parent), m_engine(engine) {
  m_ownedTransport =
      std::make_unique<Services::SettingsClient::QtSettingsTransport>(
          QDBusConnection::sessionBus());
  initialize(*m_ownedTransport, std::move(fallbackThemeId),
             std::move(themeDirectories));
  // ADR-0456: interface density travels on the controller's own
  // purpose-scoped client, never on the scope above (an older Settings1
  // without `appearance.density` must cost only density). The injected test
  // form leaves it at standard.
  m_controller->followDensity(QDBusConnection::sessionBus());
}

ApplicationTokenSession::ApplicationTokenSession(
    QQmlEngine &engine, Services::SettingsClient::SettingsTransport &transport,
    QString fallbackThemeId, QStringList themeDirectories, QObject *parent)
    : QObject(parent), m_engine(engine) {
  initialize(transport, std::move(fallbackThemeId), std::move(themeDirectories));
}

ApplicationTokenSession::~ApplicationTokenSession() = default;

void ApplicationTokenSession::initialize(
    Services::SettingsClient::SettingsTransport &transport,
    QString fallbackThemeId, QStringList themeDirectories) {
  m_client = std::make_unique<Services::SettingsClient::SettingsClient>(
      transport, scopedKeys());
  QString error;
  if (!m_client->start(&error)) {
    m_lastError = error;
    // AGENT-GUARD: qInfo, not qWarning. A missing Settings1 or Tokens module is an
    // expected state (probes, private buses) and harnesses run with
    // QT_FATAL_WARNINGS=1; a warning here would abort every app self-check.
    qInfo("application tokens: appearance preferences are unavailable");
  }
  if (fallbackThemeId.isEmpty()) {
    fallbackThemeId = QStringLiteral("qinda-dark");
  }
  m_controller = std::make_unique<ApplicationAppearanceController>(
      *m_client,
      themeDirectories.isEmpty() ? standardThemeDirectories() : themeDirectories,
      fallbackThemeId);
  connect(m_controller.get(), &ApplicationAppearanceController::appearanceChanged,
          this, &ApplicationTokenSession::republish);
  registerTokens();
}

// AGENT-GUARD: resolve the singleton synchronously, here, and never through a
// QQmlComponent. A component that imports QindaQt.Tokens from its dynamic
// plugin can be left Loading by setData(); when the application then loads a
// root QML importing the same module, Qt 6.11 never completes it and never
// emits statusChanged. Every installed r56 app published nothing that way and
// kept the toolkit preset. The uri overload of singletonInstance loads the
// module itself; it needs no prior import. The engine owns the facade.
void ApplicationTokenSession::registerTokens() {
  m_facade = m_engine.singletonInstance<DesignTokens::TokenFacade *>(
      "QindaQt.Tokens", "Tokens");
  if (m_facade == nullptr) {
    m_lastError = QStringLiteral("QindaQt.Tokens is unavailable");
    qInfo("application tokens: QindaQt.Tokens is unavailable; keeping the toolkit preset");
    return;
  }
  republish();
}

void ApplicationTokenSession::republish() {
  if (m_facade == nullptr || !m_controller) {
    return;
  }
  QString error;
  const bool ok = m_controller->publishTokens(*m_facade, &error);
  if (!ok) {
    // The facade keeps its previous tokens when a publication is rejected.
    m_lastError = error;
    qInfo("application tokens: publication rejected");
    return;
  }
  if (!m_published) {
    m_published = true;
    m_lastError.clear();
    Q_EMIT publishedChanged();
  }
}

} // namespace QindaQt::AppAppearance
