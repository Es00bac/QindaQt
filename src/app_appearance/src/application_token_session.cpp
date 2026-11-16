// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/app_appearance/application_token_session.h>

#include <qindaqt/app_appearance/application_appearance_controller.h>
#include <qindaqt/design_tokens/token_facade.h>
#include <qindaqt/services/settings_client/qt_settings_transport.h>
#include <qindaqt/services/settings_client/settings_client.h>

#include <QDBusConnection>
#include <QQmlComponent>
#include <QQmlEngine>

namespace QindaQt::AppAppearance {

namespace {
// AGENT-CONTRACT: importing the module and reading one property is what makes
// the engine construct the singleton; engine.singletonInstance() alone returns
// null before any QML has imported QindaQt.Tokens.
constexpr auto RegistrationSource = R"qml(
    import QtQuick
    import QindaQt.Tokens 1.0
    QtObject { property int revision: Tokens.qstRevision }
)qml";
} // namespace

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

ApplicationTokenSession::~ApplicationTokenSession() {
  // Drop QML objects before the controller so no binding sees a dead facade.
  m_registration.reset();
  m_component.reset();
}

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

void ApplicationTokenSession::registerTokens() {
  m_component = std::make_unique<QQmlComponent>(&m_engine);
  m_component->setData(QByteArray(RegistrationSource),
                       QUrl(QStringLiteral("inline:qindaqt-application-token-session.qml")));
  if (m_component->status() == QQmlComponent::Loading) {
    // Never spin a nested event loop: startup must not block on QML loading.
    connect(m_component.get(), &QQmlComponent::statusChanged, this,
            [this] { onComponentStatus(); });
    return;
  }
  onComponentStatus();
}

void ApplicationTokenSession::onComponentStatus() {
  if (m_component->status() == QQmlComponent::Loading) {
    return;
  }
  if (!m_component->isReady()) {
    m_lastError = m_component->errorString().trimmed();
    qInfo("application tokens: QindaQt.Tokens is unavailable; keeping the toolkit preset");
    return;
  }
  m_registration.reset(m_component->create());
  if (!m_registration) {
    m_lastError = m_component->errorString().trimmed();
    return;
  }
  m_facade = m_engine.singletonInstance<DesignTokens::TokenFacade *>(
      "QindaQt.Tokens", "Tokens");
  if (m_facade == nullptr) {
    m_lastError = QStringLiteral("QindaQt.Tokens singleton was not registered");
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
