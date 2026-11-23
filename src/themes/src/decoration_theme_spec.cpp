// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/themes/decoration_theme_spec.h"

namespace QindaQt::Themes {

QStringList DecorationThemeTokens::buttonStyles()
{
    // The painter table order: the traffic-light fallback first, then the
    // other shipped styles, then the W19 styles (ADR-0264).
    return {QStringLiteral("traffic-lights"), QStringLiteral("symbols"),
            QStringLiteral("glyph"), QStringLiteral("flat"),
            QStringLiteral("gel"), QStringLiteral("bevel"),
            QStringLiteral("blue-tiles"), QStringLiteral("wide"),
            QStringLiteral("tab"), QStringLiteral("bold"),
            QStringLiteral("minimal"), QStringLiteral("pills"),
            QStringLiteral("dots"), QStringLiteral("outline"),
            QStringLiteral("chunky"), QStringLiteral("keycaps"),
            QStringLiteral("medallions"),
            QStringLiteral("stamps")};
}

QStringList DecorationThemeTokens::memberHandleStyles()
{
    return {QStringLiteral("grip"), QStringLiteral("dots"), QStringLiteral("plain")};
}

QStringList DecorationThemeTokens::containerBadgeStyles()
{
    return {QStringLiteral("pill"), QStringLiteral("square")};
}

QStringList DecorationThemeTokens::containerTitleLayouts()
{
    return {QStringLiteral("classic"), QStringLiteral("split-deck")};
}

QStringList DecorationThemeTokens::cornerStyles()
{
    return {QStringLiteral("round"), QStringLiteral("chamfer"), QStringLiteral("inlay"), QStringLiteral("press")};
}

QStringList DecorationThemeTokens::titleDressings()
{
    return {QStringLiteral("plain"), QStringLiteral("livery"), QStringLiteral("inlay"), QStringLiteral("press")};
}

bool DecorationThemeSpec::hasAuthoredColors() const
{
    return decoration.closeColor.isValid() && decoration.minimizeColor.isValid()
        && decoration.maximizeColor.isValid();
}

QVariantMap DecorationThemeSpec::toVariantMap() const
{
    QVariantMap values = {{QStringLiteral("schemaVersion"), schemaVersion},
                          {QStringLiteral("id"), id},
                          {QStringLiteral("name"), name},
                          {QStringLiteral("buttonPlacement"), decoration.buttonPlacement},
                          {QStringLiteral("tabDirection"), decoration.tabDirection},
                          {QStringLiteral("buttonStyle"), decoration.buttonStyle},
                          {QStringLiteral("hoverGlyphs"), decoration.hoverGlyphs},
                          {QStringLiteral("material"), titleMaterial.toVariantMap()},
                          {QStringLiteral("cornerRadius"), cornerRadius},
                          {QStringLiteral("shadow"),
                           QVariantMap{{QStringLiteral("extent"), shadowExtent},
                                       {QStringLiteral("opacity"), shadowOpacity}}},
                          {QStringLiteral("memberHandle"), memberHandleStyle},
                          {QStringLiteral("containerBadge"), containerBadgeStyle}};
    if (!description.isEmpty()) {
        values.insert(QStringLiteral("description"), description);
    }
    // Optional colors round-trip only when authored, like the theme block.
    const auto optionalColor = [&values](const char *key, const QColor &color) {
        if (color.isValid()) {
            values.insert(QString::fromLatin1(key), color);
        }
    };
    optionalColor("closeColor", decoration.closeColor);
    optionalColor("minimizeColor", decoration.minimizeColor);
    optionalColor("maximizeColor", decoration.maximizeColor);
    optionalColor("restoreColor", decoration.restoreColor);
    optionalColor("titleBarColor", decoration.titleBarColor);
    optionalColor("titleBarInactiveColor", decoration.titleBarInactiveColor);
    // New keys are written only off their defaults so existing documents'
    // round trips gain nothing.
    if (cornerStyle != QLatin1String("round")) {
        values.insert(QStringLiteral("cornerStyle"), cornerStyle);
    }
    if (titleDressing != QLatin1String("plain")) {
        values.insert(QStringLiteral("titleDressing"), titleDressing);
    }
    optionalColor("liveryColor", liveryColor);
    if (!decoration.containerTitleLayout.isEmpty()) {
        values.insert(QStringLiteral("containerTitleLayout"), decoration.containerTitleLayout);
    }
    return values;
}

} // namespace QindaQt::Themes
