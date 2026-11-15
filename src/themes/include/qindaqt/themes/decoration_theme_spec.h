// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/themes/theme_spec.h"

#include <QString>
#include <QVariantMap>

namespace QindaQt::Themes {

// A decoration theme document (ADR-0207): the arrangement and material of
// application window chrome and container chrome, authored separately from
// a color theme so the two can be chosen independently in Appearance. Colors
// are optional: an invalid color defers to the color theme's own decoration
// colors, so one decoration document serves many palettes.
struct DecorationThemeSpec final {
    int schemaVersion = 1;
    QString id;
    QString name;
    QString description;
    // Arrangement and optional colors; `authored` is always true here.
    DecorationSpec decoration;
    // Title-bar / shared-row material (opacity, blur, highlight, border).
    SurfaceMaterialSpec titleMaterial;
    // Window frame radius, 0 to 32 logical pixels.
    int cornerRadius = 10;
    // Nine-patch shadow extent (0 to 48 logical pixels) and opacity (0 to 1).
    double shadowExtent = 12.0;
    double shadowOpacity = 0.30;
    // Contained-window handlebar grip: grip (bars), dots, or plain.
    QString memberHandleStyle = QStringLiteral("grip");
    // Rolled-up container badge: pill or square corners.
    QString containerBadgeStyle = QStringLiteral("pill");
    // Corner language of window and container chrome: `round` (default) or
    // `chamfer` (45 degree cuts; the window body stays square).
    QString cornerStyle = QStringLiteral("round");
    // Title dressing: `plain` (default) or `livery` (stripe on the tab of the
    // window in use plus a fine inset line; the title is painted clean).
    QString titleDressing = QStringLiteral("plain");
    // Livery stripe colour; invalid defers to the colour theme's accent.
    QColor liveryColor;

    [[nodiscard]] QVariantMap toVariantMap() const;
    [[nodiscard]] bool hasAuthoredColors() const;
};

namespace DecorationThemeTokens {
// Every window-button style name a theme or document may author (ADR-0264).
// The decoration painter holds one spec per name; its tests pin the match.
[[nodiscard]] QStringList buttonStyles();
[[nodiscard]] QStringList memberHandleStyles();
[[nodiscard]] QStringList containerBadgeStyles();
// ADR-0281: the container title row arrangements a theme or document names.
[[nodiscard]] QStringList containerTitleLayouts();
// Corner languages (`round`, `chamfer`) and title dressings (`plain`, `livery`).
[[nodiscard]] QStringList cornerStyles();
[[nodiscard]] QStringList titleDressings();
} // namespace DecorationThemeTokens

} // namespace QindaQt::Themes
