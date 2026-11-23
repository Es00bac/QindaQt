// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_painter.h"

class QPainter;
class QRectF;

// Private to the decoration painter: Kinetica Chroma Press window titles and
// frames (ADR-0466). Bold 2px architectural ink outlines, left-side tri-color
// printshop registration stripes, procedural Risograph halftone dot-screen
// active title wash, and quiet monochrome draft outlines for inactive windows.
namespace QindaQt::Decoration::Press {

void paintTitle(QPainter &painter, const DecorationChrome &chrome,
                const DecorationFrameVisual &frame, qreal barWidth);

void paintFrameAccent(QPainter &painter, const QRectF &bounds,
                      const DecorationVisualStyle &style);

} // namespace QindaQt::Decoration::Press
