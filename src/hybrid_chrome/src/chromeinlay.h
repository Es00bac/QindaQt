// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/hybrid_chrome/chrometypes.h"

class QColor;
class QPainter;
class QPainterPath;
class QRectF;

// Private to hybrid_chrome: Urushi Lacquer Inlay container chrome helpers
// (ADR-0465). Paints satin lacquer depth, subtle catch-lights, and tapered
// metallic inlay rails on split-deck name tabs, deck cards, and active frames.
namespace QindaQt::HybridChrome::Inlay {

void paintNameTab(QPainter &painter, const ChromeRenderPlan &plan,
                  const QRectF &titleRow, const QColor &tabFill);

void paintDeckBackdrop(QPainter &painter, const ChromeRenderPlan &plan,
                       const QRectF &deckRect);

void paintDeckCard(QPainter &painter, const ChromeRenderPlan &plan,
                   const TabGeometry &tab, const QPainterPath &cardPath,
                   const QColor &fill);

void paintActiveFrameFillet(QPainter &painter, const ChromeRenderPlan &plan,
                            const QPainterPath &framePath, bool dropped);

} // namespace QindaQt::HybridChrome::Inlay
