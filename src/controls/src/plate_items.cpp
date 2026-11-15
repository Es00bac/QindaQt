// SPDX-License-Identifier: LGPL-3.0-or-later
#include "plate_items.h"

#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>
#include <cmath>

namespace QindaQt::Controls {
namespace {

// The outline of a rectangle with the chosen corners cut at 45 degrees. The cut
// is clamped so two cuts on one side can never cross.
QPolygonF chamferOutline(const QRectF &rect, qreal cut, ChamferPlateItem::Corners corners)
{
    const qreal limit = std::max<qreal>(0.0, std::min(rect.width(), rect.height()) / 2.0);
    const qreal c = std::clamp<qreal>(cut, 0.0, limit);
    const bool tl = c > 0.0 && corners.testFlag(ChamferPlateItem::TopLeft);
    const bool tr = c > 0.0 && corners.testFlag(ChamferPlateItem::TopRight);
    const bool br = c > 0.0 && corners.testFlag(ChamferPlateItem::BottomRight);
    const bool bl = c > 0.0 && corners.testFlag(ChamferPlateItem::BottomLeft);
    QPolygonF outline;
    if (tl) {
        outline << QPointF(rect.left(), rect.top() + c) << QPointF(rect.left() + c, rect.top());
    } else {
        outline << rect.topLeft();
    }
    if (tr) {
        outline << QPointF(rect.right() - c, rect.top()) << QPointF(rect.right(), rect.top() + c);
    } else {
        outline << rect.topRight();
    }
    if (br) {
        outline << QPointF(rect.right(), rect.bottom() - c)
                << QPointF(rect.right() - c, rect.bottom());
    } else {
        outline << rect.bottomRight();
    }
    if (bl) {
        outline << QPointF(rect.left() + c, rect.bottom()) << QPointF(rect.left(), rect.bottom() - c);
    } else {
        outline << rect.bottomLeft();
    }
    return outline;
}

bool paints(const QColor &color)
{
    return color.isValid() && color.alpha() > 0;
}

template <typename T, typename Item>
bool assign(T &field, const T &value, Item *item)
{
    if (field == value) {
        return false;
    }
    field = value;
    item->update();
    Q_EMIT item->changed();
    return true;
}

}

ChamferPlateItem::ChamferPlateItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void ChamferPlateItem::setColor(const QColor &value) { assign(m_color, value, this); }
void ChamferPlateItem::setBorderColor(const QColor &value) { assign(m_borderColor, value, this); }
void ChamferPlateItem::setBorderWidth(qreal value)
{
    assign(m_borderWidth, std::max<qreal>(0.0, value), this);
}
void ChamferPlateItem::setChamfer(qreal value)
{
    assign(m_chamfer, std::max<qreal>(0.0, value), this);
}
void ChamferPlateItem::setCorners(Corners value) { assign(m_corners, value, this); }
void ChamferPlateItem::setInsetColor(const QColor &value) { assign(m_insetColor, value, this); }
void ChamferPlateItem::setInsetMargin(qreal value)
{
    assign(m_insetMargin, std::max<qreal>(0.0, value), this);
}
void ChamferPlateItem::setStripeColor(const QColor &value) { assign(m_stripeColor, value, this); }
void ChamferPlateItem::setStripeWidth(qreal value)
{
    assign(m_stripeWidth, std::max<qreal>(0.0, value), this);
}
void ChamferPlateItem::setStripeEdge(Edge value) { assign(m_stripeEdge, value, this); }

void ChamferPlateItem::paint(QPainter *painter)
{
    const QRectF bounds(0.0, 0.0, width(), height());
    if (bounds.isEmpty()) {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing, true);
    const qreal half = m_borderWidth / 2.0;
    const QRectF body = bounds.adjusted(half, half, -half, -half);
    QPainterPath shape;
    shape.addPolygon(chamferOutline(body, m_chamfer, m_corners));
    shape.closeSubpath();

    if (paints(m_color)) {
        painter->fillPath(shape, m_color);
    }
    if (paints(m_stripeColor) && m_stripeWidth > 0.0) {
        QRectF stripe = body;
        switch (m_stripeEdge) {
        case LeftEdge: stripe.setWidth(m_stripeWidth); break;
        case TopEdge: stripe.setHeight(m_stripeWidth); break;
        case RightEdge: stripe.setLeft(body.right() - m_stripeWidth); break;
        case BottomEdge: stripe.setTop(body.bottom() - m_stripeWidth); break;
        }
        painter->save();
        // AGENT-GUARD: clip to the plate so the stripe follows a cut corner
        // instead of poking a square end past it.
        painter->setClipPath(shape);
        painter->fillRect(stripe, m_stripeColor);
        painter->restore();
    }
    if (paints(m_insetColor) && m_insetMargin > 0.0
        && body.width() > 2.0 * m_insetMargin + 2.0 && body.height() > 2.0 * m_insetMargin + 2.0) {
        const QRectF inner = body.adjusted(m_insetMargin + 0.5, m_insetMargin + 0.5,
                                           -m_insetMargin - 0.5, -m_insetMargin - 0.5);
        // A 45 degree cut moved inward by d shortens by d * (2 - sqrt 2).
        const qreal innerCut = std::max<qreal>(0.0, m_chamfer - m_insetMargin * (2.0 - M_SQRT2));
        QPainterPath line;
        line.addPolygon(chamferOutline(inner, innerCut, m_corners));
        line.closeSubpath();
        painter->strokePath(line, QPen(m_insetColor, 1.0));
    }
    if (paints(m_borderColor) && m_borderWidth > 0.0) {
        QPen pen(m_borderColor, m_borderWidth);
        pen.setJoinStyle(Qt::MiterJoin);
        painter->strokePath(shape, pen);
    }
}

StitchSeamItem::StitchSeamItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void StitchSeamItem::setColor(const QColor &value) { assign(m_color, value, this); }
void StitchSeamItem::setOrientation(Qt::Orientation value) { assign(m_orientation, value, this); }
void StitchSeamItem::setStitches(int value) { assign(m_stitches, std::clamp(value, 0, 12), this); }
void StitchSeamItem::setStitchGap(qreal value)
{
    assign(m_stitchGap, std::max<qreal>(1.0, value), this);
}

void StitchSeamItem::paint(QPainter *painter)
{
    if (!paints(m_color) || width() <= 0.0 || height() <= 0.0) {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing, false);
    const bool horizontal = m_orientation == Qt::Horizontal;
    const qreal length = horizontal ? width() : height();
    const qreal across = horizontal ? height() : width();
    // The seam runs along the middle of the cross axis; stitches span it.
    const qreal middle = std::floor(across / 2.0);
    QColor rule = m_color;
    rule.setAlphaF(m_color.alphaF() * 0.55F);
    if (horizontal) {
        painter->fillRect(QRectF(0.0, middle, length, 1.0), rule);
    } else {
        painter->fillRect(QRectF(middle, 0.0, 1.0, length), rule);
    }
    for (int index = 0; index < m_stitches; ++index) {
        const qreal offset = m_stitchGap * (index + 1);
        if (offset + 1.0 >= length) {
            break;
        }
        if (horizontal) {
            painter->fillRect(QRectF(offset, 0.0, 1.0, across), m_color);
        } else {
            painter->fillRect(QRectF(0.0, offset, across, 1.0), m_color);
        }
    }
}

LabelTapeItem::LabelTapeItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void LabelTapeItem::setColor(const QColor &value) { assign(m_color, value, this); }
void LabelTapeItem::setEdgeColor(const QColor &value) { assign(m_edgeColor, value, this); }
void LabelTapeItem::setNotch(qreal value) { assign(m_notch, std::max<qreal>(0.0, value), this); }

void LabelTapeItem::paint(QPainter *painter)
{
    const QRectF bounds(0.0, 0.0, width(), height());
    if (bounds.isEmpty() || !paints(m_color)) {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing, true);
    const qreal notch = std::min(m_notch, std::min(bounds.width() / 4.0, bounds.height() / 2.0));
    const qreal middle = bounds.center().y();
    QPolygonF tape;
    tape << bounds.topLeft() << bounds.topRight()
         << QPointF(bounds.right() - notch, middle) << bounds.bottomRight()
         << bounds.bottomLeft() << QPointF(bounds.left() + notch, middle);
    QPainterPath shape;
    shape.addPolygon(tape);
    shape.closeSubpath();
    painter->fillPath(shape, m_color);
    if (paints(m_edgeColor) && bounds.height() >= 6.0) {
        painter->save();
        painter->setClipPath(shape);
        painter->setRenderHint(QPainter::Antialiasing, false);
        // The raised lip of an embossing tape: a light line under the top edge.
        painter->fillRect(QRectF(bounds.left(), bounds.top() + 1.0, bounds.width(), 1.0),
                          m_edgeColor);
        painter->restore();
    }
}

}
