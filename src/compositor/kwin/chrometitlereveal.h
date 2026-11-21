// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/hybrid_chrome/chrometypes.h"

#include <QPointF>
#include <QRectF>

#include <algorithm>
#include <optional>

namespace QindaQt::Compositor::KWinIntegration {

// Where one container's shared title row is while its maximized title bar is
// auto-hidden (ADR-0463). Value-only; no KWin, no timers.
//
// AGENT-CONTRACT: the published plan is never rewritten for this. A hidden
// row keeps its plan geometry, `hiddenOffset` logical pixels above the
// maximize area (HybridContainerPlacementController::maximizedTitleOffset()),
// and is painted and hit-tested `hiddenOffset * progress` lower instead. The
// overlay (paint) and KWinChromeManager (input) both read this one value, so
// what is clickable is exactly what is drawn.
struct ChromeTitleReveal final
{
    // 0 means the row is not auto-hidden and everything below is ignored.
    qreal hiddenOffset = 0.0;
    // 0 hidden .. 1 fully dropped down over the content.
    qreal progress = 0.0;

    [[nodiscard]] bool autoHidden() const noexcept { return hiddenOffset > 0.0; }
    // Logical rows of the title row currently painted over the content.
    [[nodiscard]] qreal shownRows() const noexcept
    {
        return autoHidden() ? hiddenOffset * std::clamp(progress, 0.0, 1.0) : 0.0;
    }
    friend bool operator==(const ChromeTitleReveal &, const ChromeTitleReveal &) = default;
};

// The global rectangle a fully dropped title row occupies: the first
// `hiddenOffset` rows of the content. Empty when the row is not auto-hidden.
[[nodiscard]] inline QRectF chromeTitleRevealBand(const HybridChrome::ChromeRenderPlan &plan,
                                                  const ChromeTitleReveal &reveal)
{
    if (!reveal.autoHidden()) {
        return {};
    }
    return {plan.outerFrame.left(), plan.outerFrame.top() + reveal.hiddenOffset,
            plan.outerFrame.width(), reveal.hiddenOffset};
}

// Maps a global pointer position to the plan coordinate it addresses:
//   - above the content, where the hidden row's plan geometry lies: nothing
//     of this container is there (a panel, another output or the screen edge
//     is), so the result is empty;
//   - on the rows of the title row painted over the content: the matching
//     point of the row, `shownRows()` higher;
//   - anywhere else: the position itself.
[[nodiscard]] inline std::optional<QPointF> chromeTitleRevealPlanPosition(
    const HybridChrome::ChromeRenderPlan &plan, const ChromeTitleReveal &reveal,
    const QPointF &position)
{
    if (!reveal.autoHidden()) {
        return position;
    }
    const qreal contentTop = plan.outerFrame.top() + reveal.hiddenOffset;
    if (position.y() < contentTop) {
        return std::nullopt;
    }
    const qreal shown = reveal.shownRows();
    if (shown > 0.0 && position.y() < contentTop + shown
        && position.x() >= plan.outerFrame.left() && position.x() < plan.outerFrame.right()) {
        return QPointF(position.x(), position.y() - shown);
    }
    return position;
}

} // namespace QindaQt::Compositor::KWinIntegration
