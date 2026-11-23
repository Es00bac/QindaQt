// SPDX-License-Identifier: LGPL-3.0-or-later
#include "chromememberfocus.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

namespace QindaQt::HybridChrome::MemberFocus {
namespace {

const MemberGeometry *focusedMemberOf(const ChromeRenderPlan &plan)
{
    if (!plan.containerFocused) {
        return nullptr;
    }
    for (const auto &member : plan.members) {
        if (member.focused) {
            return &member;
        }
    }
    return nullptr;
}

QColor luminousCore(const ChromeRenderPlan &plan)
{
    QColor core = identityInk(plan.identity.border, plan.style.palette.text);
    core.setAlphaF(0.45f);
    return core;
}

struct DividerContact {
    bool touches = false;
    bool focusedOnNegativeSide = false; // left for vertical, top for horizontal
    QRectF overlapRect;
};

DividerContact dividerContactFor(const DividerGeometry &divider,
                                 const MemberGeometry &member,
                                 qreal tolerance)
{
    DividerContact result;
    const QRectF &v = divider.visualRect;
    const QRectF &m = member.windowRect;
    if (divider.orientation == DividerOrientation::Vertical) {
        const qreal cx = v.center().x();
        const bool touchesRight = std::abs(m.right() - cx) <= tolerance;
        const bool touchesLeft = std::abs(m.left() - cx) <= tolerance;
        if (!touchesRight && !touchesLeft) {
            return result;
        }
        const qreal top = std::max(v.top(), m.top());
        const qreal bottom = std::min(v.bottom(), m.bottom());
        if (bottom <= top + 1.0) {
            return result;
        }
        result.touches = true;
        result.focusedOnNegativeSide = touchesRight;
        result.overlapRect = QRectF(v.left(), top, v.width(), bottom - top);
        return result;
    }
    const qreal cy = v.center().y();
    const bool touchesBottom = std::abs(m.bottom() - cy) <= tolerance;
    const bool touchesTop = std::abs(m.top() - cy) <= tolerance;
    if (!touchesBottom && !touchesTop) {
        return result;
    }
    const qreal left = std::max(v.left(), m.left());
    const qreal right = std::min(v.right(), m.right());
    if (right <= left + 1.0) {
        return result;
    }
    result.touches = true;
    result.focusedOnNegativeSide = touchesBottom;
    result.overlapRect = QRectF(left, v.top(), right - left, v.height());
    return result;
}

} // namespace

void paintDividers(QPainter &painter, const ChromeRenderPlan &plan)
{
    if (plan.dividers.isEmpty()) {
        return;
    }
    const MemberGeometry *focused = focusedMemberOf(plan);
    const qreal tolerance = plan.metrics.dividerVisualThickness + 4.0;
    const QColor quietDivider = plan.style.palette.border;
    const bool darkSurf = (0.2126 * plan.style.palette.surface.redF()
                           + 0.7152 * plan.style.palette.surface.greenF()
                           + 0.0722 * plan.style.palette.surface.blueF()) < 0.45;
    const QColor activeDivider = plan.style.material.pressChrome
        ? (darkSurf ? QColor(QStringLiteral("#CEFF3A")) : QColor(QStringLiteral("#E0214A")))
        : plan.identity.border;
    const QColor core = luminousCore(plan);

    painter.save();
    painter.setPen(Qt::NoPen);
    for (const auto &divider : plan.dividers) {
        // Keep dividers between inactive panes calm and recessed so the seam
        // bordering the focused pane stands out immediately.
        painter.setBrush(quietDivider);
        painter.drawRect(divider.visualRect);

        if (!focused) {
            continue;
        }
        const DividerContact contact = dividerContactFor(divider, *focused, tolerance);
        if (!contact.touches) {
            continue;
        }
        painter.setBrush(activeDivider);
        painter.drawRect(contact.overlapRect);

        // Directional luminous inner sheen on the side facing the active pane.
        const qreal sheenThickness = std::min(1.0, std::max(plan.borderHairline, 1.0));
        QRectF sheenRect;
        if (divider.orientation == DividerOrientation::Vertical) {
            const qreal x = contact.focusedOnNegativeSide
                ? contact.overlapRect.left()
                : contact.overlapRect.right() - sheenThickness;
            sheenRect = QRectF(x, contact.overlapRect.top(),
                               sheenThickness, contact.overlapRect.height());
        } else {
            const qreal y = contact.focusedOnNegativeSide
                ? contact.overlapRect.top()
                : contact.overlapRect.bottom() - sheenThickness;
            sheenRect = QRectF(contact.overlapRect.left(), y,
                               contact.overlapRect.width(), sheenThickness);
        }
        painter.setBrush(core);
        painter.drawRect(sheenRect);

        // Centered grab beacon along the active pane's divider span.
        if (divider.orientation == DividerOrientation::Vertical
            && contact.overlapRect.height() >= 48.0) {
            const qreal pillHeight = std::min(36.0, contact.overlapRect.height() * 0.16);
            const QRectF pill(contact.overlapRect.left(),
                              contact.overlapRect.center().y() - pillHeight / 2.0,
                              contact.overlapRect.width(), pillHeight);
            painter.setBrush(core);
            painter.drawRoundedRect(pill, pill.width() / 2.0, pill.width() / 2.0);
        } else if (divider.orientation == DividerOrientation::Horizontal
                   && contact.overlapRect.width() >= 48.0) {
            const qreal pillWidth = std::min(36.0, contact.overlapRect.width() * 0.16);
            const QRectF pill(contact.overlapRect.center().x() - pillWidth / 2.0,
                              contact.overlapRect.top(),
                              pillWidth, contact.overlapRect.height());
            painter.setBrush(core);
            painter.drawRoundedRect(pill, pill.height() / 2.0, pill.height() / 2.0);
        }
    }
    painter.restore();
}

void paintActiveMemberCues(QPainter &painter,
                           const ChromeRenderPlan &plan,
                           const QPainterPath &framePath,
                           const QPainterPath &paintClip,
                           bool splitDeck)
{
    const MemberGeometry *focused = focusedMemberOf(plan);
    if (!focused) {
        return;
    }

    painter.save();
    painter.setPen(Qt::NoPen);

    // 1. In a multi-pane split, tone down outer frame edges that border only
    // unfocused siblings so the focused pane's glowing perimeter reads clearly.
    if (plan.members.size() > 1) {
        const qreal edgeBand = std::max(plan.borderHairline * 4.0, 4.0);
        QColor dimmed = plan.identity.borderDimmed;
        dimmed.setAlphaF(static_cast<float>(
            dimmed.alphaF() * std::clamp(plan.style.material.border, 0.0, 1.0)));
        const QRectF outer = plan.outerFrame;
        for (const auto &sibling : plan.members) {
            if (sibling.focused) {
                continue;
            }
            const QRectF &r = sibling.windowRect;
            QPainterPath siblingEdges;
            if (r.left() <= plan.contentRect.left() + 2.0) {
                siblingEdges.addRect(QRectF(outer.left(), r.top(), edgeBand, r.height()));
            }
            if (r.right() >= plan.contentRect.right() - 2.0) {
                siblingEdges.addRect(QRectF(outer.right() - edgeBand, r.top(),
                                            edgeBand, r.height()));
            }
            if (r.bottom() >= plan.contentRect.bottom() - 2.0) {
                siblingEdges.addRect(QRectF(r.left(), outer.bottom() - edgeBand,
                                            r.width(), edgeBand));
            }
            if (!siblingEdges.isEmpty()) {
                const QPainterPath clipped = siblingEdges.intersected(paintClip)
                                                         .intersected(framePath);
                painter.setBrush(plan.style.palette.surface);
                painter.fillPath(clipped, plan.style.palette.surface);
                painter.fillPath(clipped, dimmed);
            }
        }
    }

    // 2. Crisp active-member perimeter ring strictly on the paintable chrome
    // side of the native frame hole (never over client/KDecoration pixels).
    const qreal ring = std::max(plan.borderHairline * 4.0, 4.0);
    QPainterPath ringPath;
    ringPath.addRect(focused->windowRect.adjusted(-ring, -ring, ring, ring));
    QPainterPath nativeFrame;
    nativeFrame.addRect(focused->windowRect);
    painter.fillPath(ringPath.subtracted(nativeFrame).intersected(paintClip),
                     plan.identity.border);

    // 3. In a multi-pane split, paint a bold luminous top focus rail along the
    // bottom seam of the shared chrome header directly above a top-row focused
    // pane (visible even when member titlebars are hidden or for CSD windows).
    if (plan.members.size() > 1
        && focused->windowRect.top() <= plan.contentRect.top() + 2.0) {
        const qreal railHeight = splitDeck ? 3.5 : 4.0;
        const QRectF railRect(focused->windowRect.left(),
                              focused->windowRect.top() - railHeight,
                              focused->windowRect.width(),
                              railHeight);
        QPainterPath railPath;
        railPath.addRect(railRect);
        const QPainterPath clippedRail = railPath.intersected(paintClip);
        if (!clippedRail.isEmpty()) {
            painter.fillPath(clippedRail, plan.identity.border);
            QPainterPath sheenPath;
            sheenPath.addRect(QRectF(railRect.left(), railRect.top(),
                                     railRect.width(), 1.0));
            painter.fillPath(sheenPath.intersected(clippedRail), luminousCore(plan));
        }
    }

    painter.restore();
}

void paintActiveTabBeacon(QPainter &painter,
                          const ChromeRenderPlan &plan,
                          const QRectF &tabRect,
                          qreal leftInset)
{
    if (plan.tabs.size() <= 1 || tabRect.width() < 96.0 || tabRect.height() < 12.0) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QPointF center(tabRect.left() + leftInset, tabRect.center().y());
    QColor halo = plan.identity.border;
    halo.setAlphaF(0.32f);
    painter.setPen(Qt::NoPen);
    painter.setBrush(halo);
    painter.drawEllipse(center, 4.5, 4.5);
    painter.setBrush(plan.identity.border);
    painter.drawEllipse(center, 2.5, 2.5);
    painter.restore();
}

} // namespace QindaQt::HybridChrome::MemberFocus
