// SPDX-License-Identifier: GPL-3.0-or-later
#include "decoration_medallion_painter.h"
#include "decoration_keycap_painter.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPen>

#include <algorithm>

namespace QindaQt::Decoration {
namespace {

QColor medallionCoreColor(const DecorationChrome &chrome, DecorationButtonKind kind,
                          bool restoreGlyph)
{
    switch (kind) {
    case DecorationButtonKind::Close:
        return chrome.close;
    case DecorationButtonKind::Minimize:
        return chrome.minimize;
    case DecorationButtonKind::Maximize:
        if (restoreGlyph && chrome.restore.isValid()) {
            return chrome.restore;
        }
        return chrome.maximize;
    case DecorationButtonKind::RollUp:
    case DecorationButtonKind::More:
        return chrome.accent.isValid() ? chrome.accent : chrome.textMuted;
    }
    return chrome.maximize;
}

} // namespace

void paintMedallionButton(QPainter &painter, const DecorationButtonStyle &style,
                          const DecorationChrome &chrome, const DecorationStyledButton &button)
{
    const bool engaged = button.hovered || button.pressed;
    const qreal diameter = std::max(6.0, std::min(button.geometry.width(),
                                                  button.geometry.height()) - 2.0);
    const QPointF center = button.geometry.center()
        + QPointF(0.0, button.pressed ? 0.75 : 0.0);
    const QRectF well(center.x() - diameter / 2.0, center.y() - diameter / 2.0,
                      diameter, diameter);
    const QColor baseCore = medallionCoreColor(chrome, button.kind, button.restoreGlyph);
    const QColor core = button.pressed ? baseCore.darker(118)
        : button.hovered               ? baseCore.lighter(114)
                                       : baseCore;
    const bool darkSurface = qGray(chrome.surfaceRaised.rgb()) < 128;
    const QColor bezelFill = darkSurface ? QColor(12, 9, 14, 210) : QColor(42, 34, 38, 64);
    QColor metallicRim = chrome.livery.isValid() ? chrome.livery
        : (chrome.accent.isValid() ? chrome.accent : chrome.border);
    metallicRim.setAlpha(engaged ? 225 : (button.active ? 150 : 90));

    painter.save();
    if (!button.active) {
        painter.setOpacity(painter.opacity() * 0.52);
    }

    // Hover halo behind the bezel well.
    if (engaged) {
        QColor halo = core;
        halo.setAlpha(button.pressed ? 55 : 85);
        painter.setPen(Qt::NoPen);
        painter.setBrush(halo);
        painter.drawEllipse(well.adjusted(-1.0, -1.0, 1.0, 1.0));
    }

    // Recessed bezel well + fine metallic ring.
    painter.setBrush(bezelFill);
    painter.setPen(QPen(metallicRim, engaged ? 1.25 : 1.0));
    painter.drawEllipse(well);

    // Enamel core with subtle top-to-bottom satin depth.
    const QRectF jewel = well.adjusted(2.0, 2.0, -2.0, -2.0);
    if (jewel.width() > 2.0 && jewel.height() > 2.0) {
        QLinearGradient enamel(jewel.topLeft(), jewel.bottomLeft());
        enamel.setColorAt(0.0, core.lighter(116));
        enamel.setColorAt(0.55, core);
        enamel.setColorAt(1.0, core.darker(118));
        painter.setPen(Qt::NoPen);
        painter.setBrush(enamel);
        painter.drawEllipse(jewel);

        // Specular catch-light crescent across the top lip of the jewel.
        const QRectF gloss = jewel.adjusted(1.5, 0.8, -1.5, -jewel.height() * 0.55);
        if (gloss.width() > 1.0 && gloss.height() > 0.5) {
            painter.setBrush(QColor(255, 252, 245, engaged ? 95 : 68));
            painter.drawEllipse(gloss);
        }
    }

    if (button.glyphVisible) {
        const QColor ink = qGray(core.rgb()) >= 145
            ? QColor(0x16, 0x11, 0x18) : QColor(0xFD, 0xFA, 0xF4);
        auto centered = button;
        centered.geometry = jewel.isValid() ? jewel : well;
        paintStyledGlyph(painter, style, centered, centered.geometry, ink);
    }
    painter.restore();
}

} // namespace QindaQt::Decoration
