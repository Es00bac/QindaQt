// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/hybrid_chrome/chrometypes.h"

#include <QPainterPath>

class QPainter;

// Private to the hybrid chrome module: the cut-corner outlines of the
// Qind Qompany "workshop issue" container chrome (ChromeMaterial::cutCorners).
// AGENT-CONTRACT: every function here is reached only when the style asks for
// cut corners; default styles keep their rounded code paths untouched, which
// tst_renderer and tst_splitdeck pin pixel for pixel. The window-side twin of
// this geometry is src/decoration_painter/src/decoration_chamfer.cpp; the two
// share the 45 degree cut language but not code (module boundary).
namespace QindaQt::HybridChrome::Chamfer {

// A rectangle with its top-left (and optionally top-right) corner cut by the
// given leg lengths; a zero cut leaves that corner square.
[[nodiscard]] QPainterPath rectPath(const QRectF &rect, qreal cutTopLeft, qreal cutTopRight = 0.0);

// The cut of the title row's outer corners: the frame radius, but never more
// than a third of the row, the same clamp the rounded split deck uses.
[[nodiscard]] qreal rowCut(const ChromeRenderPlan &plan, qreal cornerRadius);

// Square body plus the name tab (top-left cut) and the card deck (top-right
// cut). The classic frame is the whole outer rectangle with one cut corner.
[[nodiscard]] QPainterPath splitDeckSilhouette(const ChromeRenderPlan &plan, qreal cornerRadius);
[[nodiscard]] QPainterPath classicFrame(const ChromeRenderPlan &plan, qreal cornerRadius);

// Livery dressing of the name tab: the identity-coloured 4 px stripe while the
// container is focused, then the inset line in `ink` at 14 percent (8 percent
// unfocused). `tab` is the painted tab rectangle; `cut` its top-left cut.
void paintNameTabDressing(QPainter &painter, const ChromeRenderPlan &plan, const QRectF &tab,
                          qreal cut, const QColor &ink);

} // namespace QindaQt::HybridChrome::Chamfer
