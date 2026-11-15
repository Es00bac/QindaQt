// SPDX-License-Identifier: GPL-3.0-or-later
#include "decoration_keycap_painter.h"

#include <QPainter>
#include <QPainterPath>

namespace QindaQt::Decoration {

// The plate is the cell inset by 1 px. Its skirt-coloured outline is a 1 px rim
// round the face plus a 2 px heavier bottom edge; a pressed key's top edge drops
// 1 px, so the face is 1 px lower and only a 1 px skirt remains below it. The
// face is always plate height - 3 (rim above, skirt below) and everything stays
// inside the cell, so geometry and hit areas are unchanged.
// AGENT-GUARD: skirt and face are disjoint paths, not a face over a plate: an
// inactive key is drawn at 55 percent opacity and overlapping fills would
// stack to about 80.
void paintKeycapButton(QPainter &painter, const DecorationButtonStyle &style,
                       const DecorationChrome &chrome, const DecorationStyledButton &button)
{
    const bool engaged = button.hovered || button.pressed;
    const QRectF plate = button.geometry.adjusted(1.0, button.pressed ? 2.0 : 1.0, -1.0, -1.0);
    QColor face = style.face;
    QColor skirt = style.skirt;
    if (engaged) {
        face = decorationButtonFill(chrome, button.kind, true);
        skirt = face.darker(140);
    }
    painter.save();
    if (!button.active) {
        painter.setOpacity(painter.opacity() * 0.55);
    }
    const QRectF faceRect(plate.left() + 1.0, plate.top() + 1.0, plate.width() - 2.0,
                          button.geometry.height() - 5.0);
    QPainterPath platePath;
    platePath.addRoundedRect(plate, style.radius, style.radius);
    QPainterPath facePath;
    facePath.addRoundedRect(faceRect, style.radius - 1.0, style.radius - 1.0);
    painter.setPen(Qt::NoPen);
    painter.fillPath(platePath.subtracted(facePath), skirt);
    painter.fillPath(facePath, face);
    if (button.glyphVisible) {
        auto onFace = button;
        onFace.geometry = faceRect;
        paintStyledGlyph(painter, style, onFace, faceRect, style.legend);
    }
    painter.restore();
}

} // namespace QindaQt::Decoration
