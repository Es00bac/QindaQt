// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/app_appearance/application_appearance_controller.h>

#include <qindaqt/app_appearance/density_preference.h>
#include <qindaqt/services/settings_client/settings_client.h>
#include <qindaqt/themes/live_theme_catalog.h>
#include <algorithm>
#include <qindaqt/themes/icon_theme_catalog.h>
#include <QIcon>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStyleHints>
#include <cmath>

namespace QindaQt::AppAppearance {
namespace {
constexpr auto ThemeKey = "appearance.theme";
constexpr auto SchemeKey = "appearance.colorScheme";

} // namespace

QStringList standardDecorationDirectories(const QString &explicitDirectory) {
  QStringList result;
  if (!explicitDirectory.isEmpty()) {
    result.append(QFileInfo(explicitDirectory).absoluteFilePath());
  }
  result.append(QStandardPaths::locateAll(QStandardPaths::GenericDataLocation,
                                          QStringLiteral("qindaqt/decorations"),
                                          QStandardPaths::LocateDirectory));
  result.append(
      QDir(QCoreApplication::applicationDirPath())
          .absoluteFilePath(QStringLiteral("../share/qindaqt/decorations")));
  result.removeDuplicates();
  return result;
}

QStringList standardThemeDirectories(const QString &explicitDirectory) {
  QStringList result;
  if (!explicitDirectory.isEmpty()) {
    result.append(QFileInfo(explicitDirectory).absoluteFilePath());
  }
  result.append(QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation))
                    .filePath(QStringLiteral("qindaqt/themes")));
  result.append(QStandardPaths::locateAll(QStandardPaths::GenericDataLocation,
                                          QStringLiteral("qindaqt/themes"),
                                          QStandardPaths::LocateDirectory));
  result.append(
      QDir(QCoreApplication::applicationDirPath())
          .absoluteFilePath(QStringLiteral("../share/qindaqt/themes")));
  result.removeDuplicates();
  return result;
}

ApplicationAppearanceController::ApplicationAppearanceController(
    Services::SettingsClient::SettingsClient &settings,
    QStringList themeDirectories, QString fallbackThemeId,
    QString explicitThemeOverride, QObject *parent)
    : QObject(parent), m_settings(settings),
      m_themeDirectories(std::move(themeDirectories)),
      m_explicitThemeOverride(std::move(explicitThemeOverride)) {
  if (QGuiApplication::styleHints())
    m_platformScheme = QGuiApplication::styleHints()->colorScheme();
  m_catalog = new Themes::LiveThemeCatalog(m_themeDirectories, this);
  m_installedThemes = m_catalog->themes();
  m_lastError = m_catalog->error();
  connect(m_catalog, &Themes::LiveThemeCatalog::changed, this, [this] {
    m_installedThemes = m_catalog->themes();
    if (!m_explicitThemeOverride.isEmpty() || !m_settings.snapshot()) {
      QString error;
      if (!selectTheme(m_explicitThemeOverride.isEmpty() ? m_theme.id : m_explicitThemeOverride, &error)) {
        m_lastError = error; Q_EMIT errorChanged();
      }
    } else applySnapshot();
  });
  connect(m_catalog, &Themes::LiveThemeCatalog::errorChanged, this, [this] {
    m_lastError = m_catalog->error(); Q_EMIT errorChanged();
  });
  QString error;
  const QString initial = m_explicitThemeOverride.isEmpty()
                              ? std::move(fallbackThemeId)
                              : m_explicitThemeOverride;
  if (!selectTheme(initial, &error)) {
    m_lastError = error;
  }
  connect(&m_settings,
          &Services::SettingsClient::SettingsClient::snapshotChanged, this,
          &ApplicationAppearanceController::applySnapshot);
  if (QGuiApplication::styleHints()) {
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, [this](Qt::ColorScheme scheme) {
              m_platformScheme = scheme;
              applySnapshot();
            });
  }
  applySnapshot();
}

ApplicationAppearanceController::~ApplicationAppearanceController() = default;

bool ApplicationAppearanceController::selectTheme(const QString &themeId,
                                                  QString *error) {
  const auto selected = std::find_if(m_installedThemes.cbegin(), m_installedThemes.cend(),
      [&themeId](const auto &theme) { return theme.id == themeId; });
  if (selected == m_installedThemes.cend()) {
    if (error) *error = QStringLiteral("Theme '%1' was not found").arg(themeId);
    return false;
  }
  // AGENT-GUARD: compare the complete effective definition, including user
  // fonts/icons, not only its id. Same-id file edits must repaint; identical
  // preference feedback must not publish another palette generation.
  auto next = *selected;
  m_authoredIconTheme = next.iconTheme;
  next.iconTheme = Themes::resolveIconTheme(m_iconPreference, m_authoredIconTheme,
                                           Themes::standardIconThemeRoots());
  if (!m_fontFamily.isEmpty()) next.fontFamily = m_fontFamily;
  if (!m_monoFontFamily.isEmpty()) next.monoFontFamily = m_monoFontFamily;
  if (QIcon::themeName() != next.iconTheme) QIcon::setThemeName(next.iconTheme);
  if (next.toVariantMap() == m_theme.toVariantMap()) return true;
  m_theme = std::move(next);
  emit appearanceChanged();
  return true;
}

bool ApplicationAppearanceController::applyIconTheme() {
  const QString selected = Themes::resolveIconTheme(m_iconPreference, m_authoredIconTheme,
                                                    Themes::standardIconThemeRoots());
  const bool changed = m_theme.iconTheme != selected;
  m_theme.iconTheme = selected;
  if (QIcon::themeName() != selected) QIcon::setThemeName(selected);
  return changed;
}

void ApplicationAppearanceController::applySnapshot() {
  if (!m_settings.snapshot()) return;
  const auto &values = m_settings.snapshot()->values;
  const QVariant icon = values.value(QStringLiteral("appearance.iconTheme"));
  if (icon.metaType().id() == QMetaType::QString
      && (icon.toString().isEmpty() || Themes::safeIconThemeId(icon.toString()))) {
    m_iconPreference = icon.toString();
    if (applyIconTheme()) emit appearanceChanged();
  }
  auto inputs = m_accessibility;
  const auto number = [&values](const char *key, double &target) {
    const auto value = values.value(QLatin1String(key));
    if (value.typeId() != QMetaType::Double && value.typeId() != QMetaType::Int
        && value.typeId() != QMetaType::LongLong) return;
    const double n = value.toDouble();
    if (std::isfinite(n)) target = n;
  };
  const auto flag = [&values](const char *key, bool &target) {
    const auto value = values.value(QLatin1String(key));
    if (value.typeId() == QMetaType::Bool) target = value.toBool();
  };
  number("fonts.pointSize", inputs.basePointSize);
  number("accessibility.textScale", inputs.textScale);
  flag("accessibility.reducedMotion", inputs.reducedMotion);
  flag("accessibility.reducedTransparency", inputs.reducedTransparency);
  flag("accessibility.highContrast", inputs.highContrast);
  inputs = inputs.normalized();
  bool changed = inputs != m_accessibility;
  m_accessibility = inputs;
  const auto family = [&values, &changed](const char *key, QString &stored, QString &themeValue) {
    const auto value = values.value(QLatin1String(key));
    if (value.typeId() != QMetaType::QString) return;
    const QString name = value.toString().trimmed();
    if (name.isEmpty() || name.size() > 256 || name == stored) return;
    stored = name;
    themeValue = name;
    changed = true;
  };
  family("fonts.family", m_fontFamily, m_theme.fontFamily);
  family("fonts.monospaceFamily", m_monoFontFamily, m_theme.monoFontFamily);
  // A theme override locks palette choice, not the user's readability needs.
  if (changed) emit appearanceChanged();
  if (!m_explicitThemeOverride.isEmpty()) return;
  const QString requested = m_settings.snapshot()
                                ->values.value(QString::fromLatin1(ThemeKey))
                                .toString();
  const auto scheme =
      colorSchemeFromToken(m_settings.snapshot()
                               ->values.value(QString::fromLatin1(SchemeKey))
                               .toString());
  if (requested.isEmpty() || !scheme)
    return;
  const auto resolved = resolveAppearanceTheme(
      m_installedThemes, {.themeId = requested, .colorScheme = *scheme},
      m_platformScheme);
  if (!resolved)
    return;
  QString error;
  if (selectTheme(resolved->id, &error)) {
    const auto catalogError = m_catalog->error();
    if (m_lastError != catalogError) {
      m_lastError = catalogError; emit errorChanged();
    }
    return;
  }
  if (error != m_lastError) {
    m_lastError = error;
    emit errorChanged();
  }
}

} // namespace QindaQt::AppAppearance
