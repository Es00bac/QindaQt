// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/hybrid_chrome/chrometypes.h"

class QPainter;
class QPainterPath;
class QRectF;

// Private to hybrid_chrome: Kinetica Chroma Press container painting (ADR-0466).
// Paints bold architectural ink outlines, tri-color printshop registration
// stripes, procedural Risograph halftone dot-screen header washes, and crisp
// high-contrast active tab markers on SplitDeck containers.
namespace QindaQt::HybridChrome::Press {

void paintNameTab(QPainter &painter, const ChromeRenderPlan &plan, const QRectF &tabRect);
void paintDeckBackdrop(QPainter &painter, const ChromeRenderPlan &plan, const QRectF &deckRect);
void paintDeckCard(QPainter &painter, const ChromeRenderPlan &plan,
                   const TabGeometry &tab, const QPainterPath &cardPath);
void paintActiveFrameAccent(QPainter &painter, const ChromeRenderPlan &plan,
                            const QPainterPath &framePath, bool dropped);

} // namespace QindaQt::HybridChrome::Press
