// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <qindaqt/app_appearance/appearance_resolver.h>
#include <qindaqt/themes/theme_spec.h>

#include <qindaqt/design_tokens/accessibility_inputs.h>

#include <QObject>
#include <QStringList>

#include <memory>

namespace QindaQt::Themes { class LiveThemeCatalog; }
class QDBusConnection;

namespace QindaQt::DesignTokens {
class TokenFacade;
}
namespace QindaQt::Services::SettingsClient {
class SettingsClient;
}

namespace QindaQt::AppAppearance {

class DensityPreference;

// Projects the confirmed Settings1 appearance.theme value into one validated
// theme. The SettingsClient is borrowed and must outlive this GUI-thread
// controller. Owner loss retains the last validated theme; malformed or
// missing theme identifiers never replace it. System follows live platform
// color-scheme changes and validated file-definition reloads. An unchanged
// effective definition emits nothing, which also
// prevents palette publication from feeding back into another update.
class ApplicationAppearanceController final : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString iconTheme READ iconTheme NOTIFY appearanceChanged)
public:
  ApplicationAppearanceController(
      Services::SettingsClient::SettingsClient &settings,
      QStringList themeDirectories, QString fallbackThemeId,
      QString explicitThemeOverride = {}, QObject *parent = nullptr);
  ~ApplicationAppearanceController() override;

  [[nodiscard]] const Themes::ThemeSpec &theme() const noexcept {
    return m_theme;
  }
  [[nodiscard]] QString iconTheme() const { return m_theme.iconTheme; }
  [[nodiscard]] const QString &themeId() const noexcept { return m_theme.id; }
  [[nodiscard]] bool hasExplicitOverride() const noexcept {
    return !m_explicitThemeOverride.isEmpty();
  }
  // Confirmed caller preferences, retained on owner loss. Consumers subscribe
  // to these keys explicitly; absent optional keys leave their previous values.
  [[nodiscard]] DesignTokens::AccessibilityInputs accessibilityInputs() const {
    auto result = m_accessibility;
    result.highContrast = result.highContrast || m_theme.variant == QStringLiteral("high-contrast");
    return result;
  }
  [[nodiscard]] QString lastError() const { return m_lastError; }

  // Interface density (ADR-0456), read on a separate purpose-scoped client so
  // an older Settings1 that lacks the key costs only density. Opt-in: call at
  // most once. The first form owns a session transport and client; the second
  // borrows a client scoped to exactly {appearance.density} (tests).
  void followDensity(const QDBusConnection &connection);
  void followDensity(Services::SettingsClient::SettingsClient &densityClient);
  [[nodiscard]] QString densityId() const;

  // Publishes the current validated theme to a facade owned by the caller's
  // QML engine. Re-call from appearanceChanged for live QML updates.
  [[nodiscard]] bool publishTokens(DesignTokens::TokenFacade &facade,
                                   QString *error = nullptr) const;

Q_SIGNALS:
  void appearanceChanged();
  void errorChanged();

private:
  void applySnapshot();
  bool applyIconTheme();
  [[nodiscard]] bool selectTheme(const QString &themeId, QString *error);

  Services::SettingsClient::SettingsClient &m_settings;
  QStringList m_themeDirectories;
  QVector<Themes::ThemeSpec> m_installedThemes;
  Themes::LiveThemeCatalog *m_catalog = nullptr; // QObject-owned validated file definitions
  QString m_explicitThemeOverride;
  Themes::ThemeSpec m_theme;
  QString m_lastError;
  DesignTokens::AccessibilityInputs m_accessibility;
  QString m_iconPreference;
  QString m_authoredIconTheme;
  QString m_fontFamily;
  QString m_monoFontFamily;
  Qt::ColorScheme m_platformScheme = Qt::ColorScheme::Unknown;
  std::unique_ptr<DensityPreference> m_density;
};

[[nodiscard]] QStringList
standardThemeDirectories(const QString &explicitDirectory = {});
// Decoration theme documents (ADR-0207) live beside the color themes:
// `$XDG_DATA_DIRS/qindaqt/decorations`, then beside the installed executable.
[[nodiscard]] QStringList
standardDecorationDirectories(const QString &explicitDirectory = {});

} // namespace QindaQt::AppAppearance
