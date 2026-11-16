// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QFont>
#include <QFontMetricsF>
#include <QString>

#include <algorithm>

namespace QindaQt::HybridChrome {

// The interface font container chrome paints and measures with (ADR-0457).
//
// AGENT-CONTRACT: the compositor resolves fonts.family x fonts.pointSize x
// accessibility.textScale once and hands the result to every chrome surface
// through ChromeStyle (and the icon-chip request), so the width a title tab
// reserves, the strip a badge is sized for and the text the renderer paints
// always come from one font. A zero pointSize means "no confirmed preference
// yet": font() is then the plain application default, exactly the font the
// chrome used before this value existed.
struct ChromeTypeface final
{
    QString family;
    qreal pointSize = 0.0;

    [[nodiscard]] bool isSet() const { return pointSize > 0.0; }
    [[nodiscard]] QFont font() const
    {
        QFont font;
        if (isSet()) {
            if (!family.isEmpty()) {
                font.setFamily(family);
            }
            font.setPointSizeF(pointSize);
        }
        return font;
    }

    // The largest typeface not above this one whose line height fits
    // `lineLimit` logical pixels (never below 6 pt). Container rows have a
    // fixed authored thickness that the scene solver bakes into member frames
    // (ADR-0457), so their text shrinks to fit rather than clip.
    [[nodiscard]] ChromeTypeface fittedTo(qreal lineLimit) const
    {
        ChromeTypeface fitted = *this;
        for (int pass = 0; pass < 6 && fitted.isSet() && fitted.pointSize > 6.0; ++pass) {
            const qreal height = QFontMetricsF(fitted.font()).height();
            if (height <= lineLimit || height <= 0.0) {
                break;
            }
            fitted.pointSize = std::max(6.0, fitted.pointSize * lineLimit / height);
        }
        return fitted;
    }

    friend bool operator==(const ChromeTypeface &, const ChromeTypeface &) = default;
};

} // namespace QindaQt::HybridChrome
