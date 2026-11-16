// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QString>
#include <QVariantMap>

namespace QindaQt::DesignTokens {

// Interface density (ADR-0456): `appearance.density` scales the QST-1 space
// grid and publishes control metrics as `Tokens.size`.
//
// AGENT-GUARD: This is a free-function API on purpose. Do NOT add a density
// field to ThemeSpec, AccessibilityInputs or any struct whose layout is public
// in src/design_tokens, src/themes or src/app_appearance: separately packaged
// apps (QindaOffice, QindaStudio, QindaWeb, removable media) link the shared
// libqindaqt_tokens_qml.so and break when a layout shifts (desktop r55).
// AGENT-CONTRACT: Pure, thread-agnostic functions; no state, no I/O.
namespace Density {

inline constexpr auto defaultId = "standard";

// True for compact, standard, comfortable and spacious.
[[nodiscard]] bool isKnown(const QString &id);
// Unknown ids fall back to "standard" so a hostile value never breaks layout.
[[nodiscard]] QString normalized(const QString &id);
// 0.85 / 1.0 / 1.15 / 1.3 for the four ids; 1.0 for anything else.
[[nodiscard]] double factor(const QString &id);
// Returns `space` with every entry multiplied by factor(id). Standard
// returns the input untouched.
[[nodiscard]] QVariantMap scaledSpace(const QVariantMap &space, const QString &id);
// Control metrics for `Tokens.size`: control, compactControl, row, icon,
// largeIcon. Each is literal x factor(id) x max(1, bodyPointSize / 10),
// rounded to whole pixels. Standard density at <= 10 pt yields 40, 32, 32,
// 16, 24.
[[nodiscard]] QVariantMap sizeMetrics(const QString &id, double bodyPointSize);

} // namespace Density
} // namespace QindaQt::DesignTokens
