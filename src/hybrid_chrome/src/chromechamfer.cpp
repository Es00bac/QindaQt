// SPDX-License-Identifier: LGPL-3.0-or-later
#include "chromechamfer.h"

#include <QPainter>
#include <QPen>

#include <algorithm>

namespace QindaQt::HybridChrome::Chamfer {
namespace {

constexpr qreal StripeWidth = 4.0;
constexpr qreal InsetLine = 3.5;
constexpr qreal Sqrt2Minus1 = 0.41421356237309503;

} // namespace

QPainterPath rectPath(const QRectF &rect, qreal cutTopLeft, qreal cutTopRight)
{
    QPolygonF polygon;
    if (cutTopLeft > 0.0) {
        polygon << QPointF(rect.left(), rect.top() + cutTopLeft)
                << QPointF(rect.left() + cutTopLeft, rect.top());
    } else {
        polygon << rect.topLeft();
    }
    if (cutTopRight > 0.0) {
        polygon << QPointF(rect.right() - cutTopRight, rect.top())
                << QPointF(rect.right(), rect.top() + cutTopRight);
    } else {
        polygon << rect.topRight();
    }
    polygon << rect.bottomRight() << rect.bottomLeft();
    QPainterPath path;
    path.addPolygon(polygon);
    path.closeSubpath();
    return path;
}

qreal rowCut(const ChromeRenderPlan &plan, qreal cornerRadius)
{
    return std::min(cornerRadius, plan.outerTitleBar.height() / 3.0);
}

QPainterPath splitDeckSilhouette(const ChromeRenderPlan &plan, qreal cornerRadius)
{
    const QRectF frame = plan.outerFrame;
    const qreal rowBottom = plan.outerTitleBar.bottom();
    const qreal cut = rowCut(plan, cornerRadius);
    QPainterPath outline;
    const QRectF bodyRect(frame.left(), rowBottom, frame.width(), frame.bottom() - rowBottom);
    if (bodyRect.height() > 0.0) {
        outline.addRect(bodyRect);
    }
    // Each piece reaches one pixel into the body so no seam survives the union.
    if (plan.titleTab.isValid()) {
        outline = outline.united(rectPath(plan.titleTab.adjusted(0.0, 0.0, 0.0, 1.0), cut, 0.0));
    }
    if (plan.deckPiece.isValid()) {
        outline = outline.united(rectPath(plan.deckPiece.adjusted(0.0, 0.0, 0.0, 1.0), 0.0, cut));
    }
    return outline.simplified();
}

QPainterPath classicFrame(const ChromeRenderPlan &plan, qreal cornerRadius)
{
    return rectPath(plan.outerFrame, rowCut(plan, cornerRadius));
}

void paintNameTabDressing(QPainter &painter, const ChromeRenderPlan &plan, const QRectF &tab,
                          qreal cut, const QColor &ink)
{
    if (plan.containerFocused) {
        const QColor stripeColor = plan.identity.border.isValid()
            ? plan.identity.border : plan.style.material.liveryColor;
        // A hand-built style may ask for the dressing without a colour.
        if (stripeColor.isValid()) {
            QPainterPath stripe;
            stripe.addRect(QRectF(tab.left(), tab.top(), StripeWidth, tab.height()));
            painter.fillPath(rectPath(tab, cut).intersected(stripe), stripeColor);
        }
    }
    QColor line = ink;
    line.setAlphaF(plan.containerFocused ? 0.14F : 0.08F);
    // A focused tab's stripe owns its left edge: the line's left run starts
    // 3 px right of it, and the diagonal stays parallel to the cut.
    const qreal left = tab.left() + InsetLine + (plan.containerFocused ? StripeWidth : 0.0);
    const qreal top = tab.top() + InsetLine;
    const qreal right = tab.right() - InsetLine;
    const qreal bottom = tab.bottom() - 1.0;
    const qreal diagonal = cut + InsetLine * (1.0 + Sqrt2Minus1);
    QPolygonF polyline;
    polyline << QPointF(left, bottom);
    if (cut > 0.0 && diagonal - (left - tab.left()) > InsetLine) {
        polyline << QPointF(left, tab.top() + diagonal - (left - tab.left()))
                 << QPointF(tab.left() + diagonal - InsetLine, top);
    } else {
        polyline << QPointF(left, top);
    }
    polyline << QPointF(right, top) << QPointF(right, bottom);
    painter.save();
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(line, 1.0, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    painter.drawPolyline(polyline);
    painter.restore();
}

} // namespace QindaQt::HybridChrome::Chamfer
