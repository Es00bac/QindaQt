// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/hybrid_chrome/chrometypes.h"

class QPainter;
class QPainterPath;

namespace QindaQt::HybridChrome::MemberFocus {

// Split-container divider and focused-member visual emphasis. Dividers not
// bordering the focused pane stay quiet so the active pane's seam, header
// rail, and perimeter read unmistakably at a glance without ever painting
// inside a native member's transparent hole.
void paintDividers(QPainter &painter, const ChromeRenderPlan &plan);

void paintActiveMemberCues(QPainter &painter,
                           const ChromeRenderPlan &plan,
                           const QPainterPath &framePath,
                           const QPainterPath &paintClip,
                           bool splitDeck);

void paintActiveTabBeacon(QPainter &painter,
                          const ChromeRenderPlan &plan,
                          const QRectF &tabRect,
                          qreal leftInset);

} // namespace QindaQt::HybridChrome::MemberFocus
