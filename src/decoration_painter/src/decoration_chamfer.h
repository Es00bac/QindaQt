// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/decoration_painter/decoration_painter.h"
#include "qindaqt/decoration_painter/decoration_shadow.h"

#include <QPainterPath>
#include <QPolygonF>

// Private to the decoration painter: the cut-corner ("chamfer") geometry of
// the Qind Qompany workshop-issue chrome. Window tab fill, frame outline,
// livery stripe, inset line, shadow silhouette and the member handle all take
// their outline from here so they cannot disagree.
//
// AGENT-CONTRACT: a chamfer window has a square body (KWin cannot clip client
// content to a cut corner; setBorderRadius is 0). Only the title tab (or a
// full-width bar) loses its top-left corner, and its top-right one when
// DecorationVisualStyle::chamferTopRight is set. Round chrome never calls in
// here, so its pixels stay byte-identical.
namespace QindaQt::Decoration::Chamfer {

// The silhouette of tab + square body in frame coordinates (y down), shrunk
// by `inset` on every side so a stroke centred on the polygon stays inside
// the silhouette (inset 0 is the outer silhouette used by the shadow). The
// step between a narrower tab and the body sits at `titleHeight - inset`.
// A tab as wide as the frame (or wider) gives the plain frame outline.
[[nodiscard]] QPolygonF outline(const QSizeF &frame, qreal titleHeight, qreal tabWidth,
                                qreal cut, bool topRight, qreal inset);

// The tab alone: (0,0)-(tabWidth,titleHeight) with its top corners cut.
[[nodiscard]] QPainterPath tabPath(qreal tabWidth, qreal titleHeight, qreal cut, bool topRight);

// The full title tab: fill, border outline and seam, livery stripe (active
// window only) and inset line (livery dressing). Replaces the round title
// branch of paintDecorationTitle for a chamfer chrome.
void paintTitle(QPainter &painter, const DecorationChrome &chrome,
                const DecorationFrameVisual &frame, qreal tabWidth);

// A closed frame outline with the style's cut corners (no tab step).
void paintFrame(QPainter &painter, const QRectF &bounds, const DecorationVisualStyle &style);

// Shadow textures for a chamfer silhouette (see decoration_shadow.h for the
// nine-patch contract): a generic cut box, and the tab-plus-body union.
[[nodiscard]] DecorationShadowTexture shadowTexture(const DecorationVisualStyle &style);
[[nodiscard]] DecorationShadowTexture shadowTexture(const DecorationVisualStyle &style,
                                                    const QSizeF &frame, qreal titleHeight,
                                                    qreal tabWidth);

} // namespace QindaQt::Decoration::Chamfer
