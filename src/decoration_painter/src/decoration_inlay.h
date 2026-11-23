// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_painter.h"

class QPainter;
class QRectF;

// Private to the decoration painter: Urushi Lacquer Inlay window titles and
// frames (ADR-0465). Keeps smooth rounded corners and full translucency/blur
// support while painting satin lacquer depth, a subtle top catch-light, and a
// tapered metallic inlay rail across the active title seam.
namespace QindaQt::Decoration::Inlay {

void paintTitle(QPainter &painter, const DecorationChrome &chrome,
                const DecorationFrameVisual &frame, qreal barWidth);

void paintFrameAccent(QPainter &painter, const QRectF &bounds,
                      const DecorationVisualStyle &style);

} // namespace QindaQt::Decoration::Inlay
