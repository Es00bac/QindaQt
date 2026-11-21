// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// The user's window and container chrome arrangement (ADR-0129, ADR-0207):
// the stable Settings1 keys, ChromePreferences, and the resolvers that layer
// theme, decoration document and preferences into a DecorationChrome or a
// container ChromeStyle. Split out of decoration_painter.h to keep it under
// the source-shape limit; decoration_painter.h includes this header at its end,
// so existing includers still see every declaration.
// AGENT-NOTE: the include cycle is deliberate and safe under #pragma once:
// whichever header is included first, DecorationChrome is complete before the
// declarations below are parsed.
#include "qindaqt/decoration_painter/decoration_painter.h"

namespace QindaQt::Decoration {

// Stable Settings1 keys for the two chrome sets (ADR-0129). They mirror
// data/settings/schema-v2.json and are part of the Appearance route scope.
namespace ChromePreferenceKeys {
// Decoration theme document ids for windows and containers (ADR-0207);
// "theme" follows the color theme's own pairing. Scoped by their own
// purpose-scoped client, never added to settingsKeys(): an older resident
// Settings1 that does not know them must cost only the decoration choice.
inline constexpr QLatin1String WindowDecoration{"appearance.windowDecoration"};
inline constexpr QLatin1String ContainerDecoration{"appearance.containerDecoration"};
inline constexpr QLatin1String WindowButtonStyle{"appearance.windowButtonStyle"};
inline constexpr QLatin1String WindowButtonSide{"appearance.windowButtonSide"};
inline constexpr QLatin1String WindowButtons{"appearance.windowButtons"};
inline constexpr QLatin1String WindowTitleAlignment{"appearance.windowTitleAlignment"};
inline constexpr QLatin1String ContainerButtonStyle{"appearance.containerButtonStyle"};
inline constexpr QLatin1String ContainerButtonSide{"appearance.containerButtonSide"};
inline constexpr QLatin1String ContainerTabOrder{"appearance.containerTabOrder"};
inline constexpr QLatin1String ContainerButtonGlyphs{"appearance.containerButtonGlyphs"};
// Title-bar options (ADR-0264).
inline constexpr QLatin1String WindowButtonSize{"appearance.windowButtonSize"};
inline constexpr QLatin1String WindowButtonSpacing{"appearance.windowButtonSpacing"};
inline constexpr QLatin1String WindowTitleHeight{"appearance.windowTitleHeight"};
inline constexpr QLatin1String WindowCornerRadius{"appearance.windowCornerRadius"};
inline constexpr QLatin1String WindowTitleWeight{"appearance.windowTitleWeight"};
inline constexpr QLatin1String WindowAppIcon{"appearance.windowAppIcon"};
inline constexpr QLatin1String WindowRollUpButton{"appearance.windowRollUpButton"};
inline constexpr QLatin1String WindowTitleDoubleClick{"appearance.windowTitleDoubleClick"};
inline constexpr QLatin1String ContainerButtonSize{"appearance.containerButtonSize"};
inline constexpr QLatin1String ContainerButtonSpacing{"appearance.containerButtonSpacing"};
inline constexpr QLatin1String ContainerTitleDoubleClick{"appearance.containerTitleDoubleClick"};
// Container title row arrangement (ADR-0281).
inline constexpr QLatin1String ContainerTitleLayout{"appearance.containerTitleLayout"};
inline constexpr QLatin1String WindowTitleShape{"appearance.windowTitleShape"};
// Maximized title bars (ADR-0463): "shown" or "auto-hide". Like the document
// ids they ride their own purpose-scoped client and are never added to
// settingsKeys(), so an older resident Settings1 costs only this option.
inline constexpr QLatin1String WindowMaximizedTitleBar{"appearance.windowMaximizedTitleBar"};
inline constexpr QLatin1String ContainerMaximizedTitleBar{
    "appearance.containerMaximizedTitleBar"};
} // namespace ChromePreferenceKeys

// The user's arrangement for application window decorations and container
// chrome. "theme" defers to the resolved theme, and every default reproduces
// the chrome that shipped before these preferences existed.
struct ChromePreferences {
    QString windowButtonStyle = QStringLiteral("theme");
    QString windowButtonSide = QStringLiteral("theme");
    QString windowButtons = QStringLiteral("all");
    QString windowTitleAlignment = QStringLiteral("center");
    QString containerButtonStyle = QStringLiteral("theme");
    QString containerButtonSide = QStringLiteral("theme");
    QString containerTabOrder = QStringLiteral("theme");
    QString containerButtonGlyphs = QStringLiteral("theme");
    // Decoration document ids (ADR-0207): "theme" or a document id.
    QString windowDecoration = QStringLiteral("theme");
    QString containerDecoration = QStringLiteral("theme");
    // Title-bar options (ADR-0264). "theme" keeps what the theme and its
    // decoration document resolved; the window double-click "theme" leaves
    // KWin's own action where the theme authors none. The container
    // double-click "theme" is the theme's containerTitleDoubleClick, else
    // inert (ADR-0281), and "none" keeps the row inert whatever the theme.
    QString windowButtonSize = QStringLiteral("theme");
    QString windowButtonSpacing = QStringLiteral("theme");
    QString windowTitleHeight = QStringLiteral("theme");
    QString windowCornerRadius = QStringLiteral("theme");
    QString windowTitleWeight = QStringLiteral("theme");
    QString windowAppIcon = QStringLiteral("hidden");
    QString windowRollUpButton = QStringLiteral("hidden");
    QString windowTitleDoubleClick = QStringLiteral("theme");
    QString containerButtonSize = QStringLiteral("theme");
    QString containerButtonSpacing = QStringLiteral("theme");
    QString containerTitleDoubleClick = QStringLiteral("theme");
    // ADR-0281: "theme" keeps the theme's (or decoration document's) row;
    // "classic" and "split-deck" override it.
    QString containerTitleLayout = QStringLiteral("theme");
    QString windowTitleShape = QStringLiteral("theme");
    // ADR-0463: "shown" keeps a maximized title bar where it always was;
    // "auto-hide" gives its rows to the content and drops the bar down over
    // the content while the pointer is at the top of the screen. Behaviour,
    // not look: choosing a theme never resets these two.
    QString windowMaximizedTitleBar = QStringLiteral("shown");
    QString containerMaximizedTitleBar = QStringLiteral("shown");

    [[nodiscard]] static QStringList settingsKeys();
    // The two decoration-document keys, scoped separately (see above).
    [[nodiscard]] static QStringList decorationKeys();
    // The two maximized-title keys (ADR-0463), scoped separately too.
    [[nodiscard]] static QStringList maximizedTitleKeys();
    [[nodiscard]] bool windowTitleAutoHides() const
    {
        return windowMaximizedTitleBar == QLatin1String("auto-hide");
    }
    [[nodiscard]] bool containerTitleAutoHides() const
    {
        return containerMaximizedTitleBar == QLatin1String("auto-hide");
    }
    // Allowed tokens for one key, default first; empty for an unknown key.
    [[nodiscard]] static QStringList tokens(const QString &key);
    // Tolerant: a missing, mistyped, or unknown value keeps its default.
    [[nodiscard]] static ChromePreferences fromSettingsValues(const QVariantMap &values);
    [[nodiscard]] QVariantMap toSettingsValues() const;
    [[nodiscard]] QString token(const QString &key) const;
    // Returns false and leaves the field unchanged for an unknown key or token.
    bool setToken(const QString &key, const QString &token);
    [[nodiscard]] bool operator==(const ChromePreferences &) const = default;
};

[[nodiscard]] DecorationChrome applyWindowPreferences(DecorationChrome chrome,
                                                      const ChromePreferences &preferences);
[[nodiscard]] DecorationChrome resolveWindowChrome(const Themes::ThemeSpec &theme,
                                                   const ChromePreferences &preferences);
// Container chrome follows a theme that authors a `decoration` block and
// keeps the Qinda macOS arrangement otherwise, then applies preferences.
[[nodiscard]] HybridChrome::ChromeStyle
resolveContainerStyle(const Themes::ThemeSpec &theme, const ChromePreferences &preferences);

// Theming v2 (ADR-0207): a decoration theme document layered over the color
// theme. The document's arrangement, material, radius, shadow, and handle
// style replace the theme's; its colors apply only where authored, so a
// neutral document keeps the palette's own button colors.
[[nodiscard]] DecorationChrome applyDecorationTheme(DecorationChrome chrome,
                                                    const Themes::DecorationThemeSpec &document);
[[nodiscard]] HybridChrome::ChromeStyle
applyDecorationTheme(HybridChrome::ChromeStyle style,
                     const Themes::DecorationThemeSpec &document);
// The document a preference token selects: the named document when it is
// installed, else the color theme's own `decorationTheme` pairing, else none.
// "theme" (or any unknown id) means "follow the color theme".
[[nodiscard]] std::optional<Themes::DecorationThemeSpec>
selectDecorationTheme(const Themes::ThemeSpec &theme,
                      const QVector<Themes::DecorationThemeSpec> &installed,
                      const QString &preference);
// Full resolution: theme, optional document, then the user's arrangement.
[[nodiscard]] DecorationChrome
resolveWindowChrome(const Themes::ThemeSpec &theme,
                    const std::optional<Themes::DecorationThemeSpec> &document,
                    const ChromePreferences &preferences);
// The same layering over an already-derived chrome (the compositor derives
// its window chrome from the shared chrome palette): the theme's own v2
// decoration surface, then the document, then the user's arrangement.
[[nodiscard]] DecorationChrome
decorateWindowChrome(DecorationChrome chrome, const Themes::ThemeSpec &theme,
                     const std::optional<Themes::DecorationThemeSpec> &document,
                     const ChromePreferences &preferences);
[[nodiscard]] HybridChrome::ChromeStyle
resolveContainerStyle(const Themes::ThemeSpec &theme,
                      const std::optional<Themes::DecorationThemeSpec> &document,
                      const ChromePreferences &preferences);
// The color theme's own material for container chrome (schema v2 surfaces),
// applied by the resolvers above before any document.
[[nodiscard]] HybridChrome::ChromeMaterial
containerMaterialForTheme(const Themes::ThemeSpec &theme);
[[nodiscard]] QVariantMap containerStyleToVariantMap(const HybridChrome::ChromeStyle &style);
// Tolerant: absent or mistyped keys keep ChromeStyle's defaults.
[[nodiscard]] HybridChrome::ChromeStyle containerStyleFromVariantMap(const QVariantMap &map);

} // namespace QindaQt::Decoration
