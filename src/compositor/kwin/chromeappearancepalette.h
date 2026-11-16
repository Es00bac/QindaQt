// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_painter.h"

#include "qindaqt/hybrid_chrome/chrometypes.h"
#include <QPalette>
#include <QVariantMap>

#include <optional>

namespace QindaQt::Themes {
class ThemeSpec;
}

namespace QindaQt::Compositor::KWinIntegration {

[[nodiscard]] HybridChrome::ChromePalette
chromePaletteForTheme(const Themes::ThemeSpec &theme);

[[nodiscard]] QPalette nativePaletteForTheme(const Themes::ThemeSpec &theme);

[[nodiscard]] QVariantMap
decorationPaletteProperties(const HybridChrome::ChromePalette &palette,
                            const Themes::ThemeSpec &theme);
// The same map with the user's window arrangement applied (ADR-0129).
[[nodiscard]] QVariantMap
decorationPaletteProperties(const HybridChrome::ChromePalette &palette,
                            const Themes::ThemeSpec &theme,
                            const Decoration::ChromePreferences &preferences);
// The same map with the theme's v2 decoration surface, an optional
// decoration document, then the user's arrangement applied (ADR-0207).
[[nodiscard]] QVariantMap decorationPaletteProperties(
    const HybridChrome::ChromePalette &palette, const Themes::ThemeSpec &theme,
    const std::optional<Themes::DecorationThemeSpec> &document,
    const Decoration::ChromePreferences &preferences);

// ADR-0457: the one chrome typeface. `confirmed` is true only once a
// Settings1 snapshot carried fonts.pointSize; before that (or after a rejected
// snapshot) the result is unset and every chrome surface keeps its fallback
// font. The point size is fonts.pointSize x accessibility.textScale, the
// QST-1 body size, so chrome and Tokens-driven apps share one text size.
[[nodiscard]] HybridChrome::ChromeTypeface
chromeTypefaceFor(bool confirmed, const QString &family, double basePointSize,
                  double textScale);
// The decoration map with the typeface keys DecorationChrome decodes; an
// unset typeface leaves the map byte-identical.
[[nodiscard]] QVariantMap
withChromeTypeface(QVariantMap map, const HybridChrome::ChromeTypeface &typeface);

} // namespace QindaQt::Compositor::KWinIntegration
