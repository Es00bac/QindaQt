// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/profiles/layout_profile.h"

#include <QVector>

namespace QindaQt::ShellLayout {

// Text growth for shell geometry (ADR-0458). The authored panel thickness is
// what Customize edits and profiles store; the thickness a panel is actually
// solved, reserved and painted at is the authored value times a growth factor
// derived from the confirmed font preference, so larger text never clips.
//
// AGENT-CONTRACT: the inputs are the same confirmed values QST-1 turns into
// Tokens.type.body (basePointSize * textScale). Callers pass the shell
// runtime's confirmed accessibility inputs; QML never recomputes this.
class PanelTextGrowth final {
public:
    // The QST default base size. Growth is relative to it, so the shipped
    // 10 pt / 1.0 look is the identity and smaller text never shrinks panels.
    static constexpr double referencePointSize = 10.0;

    // max(1.0, body / 10) for body = basePointSize * textScale. Non-finite or
    // non-positive input yields 1.0.
    [[nodiscard]] static double factor(double basePointSize, double textScale);

    // round(authored * growth), clamped to the profile schema's thickness
    // range (20..192) so a solved layout is never rejected for growth alone.
    // A growth of 1.0 returns the authored value untouched.
    [[nodiscard]] static int effectiveThickness(int authored, double growth);

    // Copy of the panels with every thickness replaced by its effective value.
    [[nodiscard]] static QVector<Profiles::PanelSpec>
    apply(const QVector<Profiles::PanelSpec> &panels, double growth);
};

} // namespace QindaQt::ShellLayout
