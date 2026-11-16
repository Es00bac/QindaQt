// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_painter.h"
#include "qindaqt/services/wallpaper_assignments/wallpaper_assignments.h"

#include <QLatin1String>
#include <QMetaType>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <optional>

namespace QindaQt::Apps::SettingsAppearance {

// AGENT-CONTRACT: These key constants and their schema definitions
// (data/settings/schema-v2.json) must stay in sync. The Settings1 repository
// rejects unknown keys, so a key renamed here without the schema (or vice
// versa) makes every appearance commit fail as UnknownKey.
namespace AppearanceKeys {
inline constexpr QLatin1String Theme{"appearance.theme"};
inline constexpr QLatin1String IconTheme{"appearance.iconTheme"};
inline constexpr QLatin1String ColorScheme{"appearance.colorScheme"};
inline constexpr QLatin1String Wallpaper{"appearance.wallpaper"};
inline constexpr QLatin1String WallpaperMode{"appearance.wallpaperMode"};
// ADR-0286: per-display and per-desktop wallpaper choices (object value; the
// shared codec in QindaQt::Services::WallpaperAssignments owns its shape).
inline constexpr QLatin1String WallpaperAssignments{"appearance.wallpaperAssignments"};
inline constexpr QLatin1String UiScale{"appearance.uiScale"};
// ADR-0456: compact | standard | comfortable | spacious. Consumers other than
// this route read it on their own purpose-scoped client.
inline constexpr QLatin1String Density{"appearance.density"};
inline constexpr QLatin1String FontFamily{"fonts.family"};
inline constexpr QLatin1String FontMonospaceFamily{"fonts.monospaceFamily"};
inline constexpr QLatin1String FontPointSize{"fonts.pointSize"};
inline constexpr QLatin1String FontAntialiasing{"fonts.antialiasing"};
inline constexpr QLatin1String FontHinting{"fonts.hinting"};
inline constexpr QLatin1String FontSubpixelOrder{"fonts.subpixelOrder"};
// Accessibility switches shared with the Accessibility route (ADR-0206): the
// Appearance route offers them beside the translucent materials they govern,
// and the preview derives its tokens from the same draft.
inline constexpr QLatin1String ReducedTransparency{"accessibility.reducedTransparency"};
inline constexpr QLatin1String ReducedMotion{"accessibility.reducedMotion"};

// Deterministic commit order; also the SettingsClient scope for the route.
// The chrome arrangement keys (ADR-0129) and title-bar options (ADR-0264)
// follow the appearance keys.
[[nodiscard]] QStringList scopedKeys();
} // namespace AppearanceKeys

enum class ColorSchemePreference { System, Light, Dark };
enum class WallpaperMode { Scaled, Centered, Tiled };
enum class FontHinting { None, Slight, Medium, Full };
enum class SubpixelOrder { None, Rgb, Bgr, Vrgb, Vbgr };

[[nodiscard]] QString colorSchemeToken(ColorSchemePreference scheme);
[[nodiscard]] std::optional<ColorSchemePreference>
colorSchemeFromToken(const QString &token);
[[nodiscard]] QString wallpaperModeToken(WallpaperMode mode);
[[nodiscard]] std::optional<WallpaperMode>
wallpaperModeFromToken(const QString &token);
[[nodiscard]] QString fontHintingToken(FontHinting hinting);
[[nodiscard]] std::optional<FontHinting>
fontHintingFromToken(const QString &token);
[[nodiscard]] QString subpixelOrderToken(SubpixelOrder order);
[[nodiscard]] std::optional<SubpixelOrder>
subpixelOrderFromToken(const QString &token);

// One validated appearance preference set. Field defaults equal the shipped
// schema-v2 system defaults so a Loading model can preview deterministically
// before the first authoritative baseline arrives.
struct AppearanceValues final {
    QString themeId{QStringLiteral("qinda-dark")};
    QString iconTheme;
    ColorSchemePreference colorScheme{ColorSchemePreference::System};
    QString wallpaper;
    WallpaperMode wallpaperMode{WallpaperMode::Scaled};
    double uiScale = 1.0;
    // ADR-0456 interface density token; "standard" reproduces today's layout.
    QString density{QStringLiteral("standard")};
    QString fontFamily{QStringLiteral("Noto Sans")};
    QString fontMonospaceFamily{QStringLiteral("Noto Sans Mono")};
    double fontPointSize = 10.0;
    bool fontAntialiasing = true;
    FontHinting fontHinting{FontHinting::Slight};
    SubpixelOrder fontSubpixelOrder{SubpixelOrder::Rgb};
    // Window decoration and container chrome arrangement (ADR-0129) and the
    // decoration document pairing (ADR-0207).
    Decoration::ChromePreferences chrome;
    // Reduce transparency / reduce motion (accessibility domain).
    bool reducedTransparency = false;
    bool reducedMotion = false;
    // ADR-0286: choices beyond the everywhere `wallpaper`. Decoding is
    // tolerant here (absent or unreadable reads as none) so one bad stored
    // value never makes the whole route unavailable; the route model reports
    // unreadable choices separately and edits always go through the strict
    // codec.
    Services::WallpaperAssignments::WallpaperAssignments wallpaperAssignments;

    [[nodiscard]] bool operator==(const AppearanceValues &) const = default;

    // Total decode of one scoped Settings1 snapshot. Schema system defaults
    // guarantee every scoped key exists, so a missing or wrong-typed value
    // fails the complete decode instead of partially trusting authority.
    [[nodiscard]] static std::optional<AppearanceValues>
    fromVariantMap(const QVariantMap &values, QString *error = nullptr);

    // Canonical wire shape used for draft/confirmed diffs and commit values.
    [[nodiscard]] QVariantMap toVariantMap() const;
};

struct AppearanceValidation final {
    bool valid = true;
    // Draft field key -> human-readable problem; empty when valid.
    QVariantMap fieldErrors;
};

// Draft-level validation that complements the service schema: it adds the
// installed-theme requirement and rejects embedded NUL before an optimistic
// commit can fail as ValidationFailed. Pure and catalog-driven.
[[nodiscard]] AppearanceValidation
validateAppearanceDraft(const AppearanceValues &values,
                        const QSet<QString> &installedThemeIds,
                        const QStringList &installedMonospaceFamilies = {});

} // namespace QindaQt::Apps::SettingsAppearance
