// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

#include <memory>

class QQmlEngine;

namespace QindaQt::DesignTokens {
class TokenFacade;
}
namespace QindaQt::Services::SettingsClient {
class SettingsClient;
class SettingsTransport;
} // namespace QindaQt::Services::SettingsClient

namespace QindaQt::AppAppearance {

class ApplicationAppearanceController;

// One composition per QindaTK-based first-party application (ADR-0460).
// It reads the desktop appearance, font and accessibility preferences from
// Settings1 on its OWN scoped client and publishes them into the
// QindaQt.Tokens singleton of the given engine, so the QindaTK bridge
// (`QindaQtTheme {}`) turns them into Tk.Theme colours and text sizes.
//
// Ownership: the session owns its transport (session-bus form), client and
// controller; it BORROWS the engine and, in the injected-transport form, the
// transport. Both borrowed objects must outlive the session; create the session
// after the engine and destroy it before the engine.
// Threading: GUI thread only.
// Errors: construction never fails and never waits on the bus or an event
// loop. A missing Settings1, a missing QindaQt.Tokens module, or a rejected
// theme only record lastError() and leave the last good tokens (or QindaTK's
// own preset) in place. The session never writes a setting.
// Timing: the constructor loads the QindaQt.Tokens module and publishes the
// fallback theme before it returns, so the application's root QML sees ready
// tokens on its first binding pass; Settings1 values follow asynchronously.
// AGENT-GUARD: the scoped keys are all in schema-v2 today. Do not add a key
// that is new to the schema to this client: Settings1 rejects a whole snapshot
// containing an unknown key and every text size would silently stop following.
class ApplicationTokenSession final : public QObject {
  Q_OBJECT
public:
  // Session-bus form used by main(). An empty themeDirectories means
  // standardThemeDirectories(); an empty fallback means qinda-dark.
  explicit ApplicationTokenSession(QQmlEngine &engine,
                                   QString fallbackThemeId = {},
                                   QStringList themeDirectories = {},
                                   QObject *parent = nullptr);
  // Injected form for tests and probes. The transport is borrowed and is not
  // started by the session beyond SettingsClient::start().
  ApplicationTokenSession(QQmlEngine &engine,
                          Services::SettingsClient::SettingsTransport &transport,
                          QString fallbackThemeId, QStringList themeDirectories,
                          QObject *parent = nullptr);
  ~ApplicationTokenSession() override;

  // True once the Tokens singleton exists and one publication succeeded.
  [[nodiscard]] bool published() const noexcept { return m_published; }
  [[nodiscard]] QString lastError() const { return m_lastError; }
  // Null until the controller exists; owned by the session.
  [[nodiscard]] const ApplicationAppearanceController *controller() const noexcept {
    return m_controller.get();
  }
  // The scoped keys, exposed so a test can pin them against schema-v2.
  [[nodiscard]] static QStringList scopedKeys();

Q_SIGNALS:
  void publishedChanged();

private:
  void initialize(Services::SettingsClient::SettingsTransport &transport,
                  QString fallbackThemeId, QStringList themeDirectories);
  void registerTokens();
  void republish();

  QQmlEngine &m_engine;
  // Declaration order is destruction order in reverse: the controller must go
  // before the client, and the client before an owned transport.
  std::unique_ptr<Services::SettingsClient::SettingsTransport> m_ownedTransport;
  std::unique_ptr<Services::SettingsClient::SettingsClient> m_client;
  std::unique_ptr<ApplicationAppearanceController> m_controller;
  // Owned by the engine, which the session's owner keeps alive longer.
  DesignTokens::TokenFacade *m_facade = nullptr;
  QString m_lastError;
  bool m_published = false;
};

} // namespace QindaQt::AppAppearance
