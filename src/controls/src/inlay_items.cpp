// SPDX-License-Identifier: LGPL-3.0-or-later
#include "inlay_items.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>

namespace QindaQt::Controls {

InlayPlateItem::InlayPlateItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setRenderTarget(QQuickPaintedItem::FramebufferObject);
}

#define INLAY_SETTER(Name, Type, Field)                                                             \
    void InlayPlateItem::set##Name(Type value)                                                      \
    {                                                                                               \
        if (Field == value) {                                                                       \
            return;                                                                                 \
        }                                                                                           \
        Field = value;                                                                              \
        update();                                                                                   \
        Q_EMIT changed();                                                                           \
    }

INLAY_SETTER(Color, const QColor &, m_color)
INLAY_SETTER(BorderColor, const QColor &, m_borderColor)
INLAY_SETTER(BorderWidth, qreal, m_borderWidth)
INLAY_SETTER(Radius, qreal, m_radius)
INLAY_SETTER(SheenColor, const QColor &, m_sheenColor)
INLAY_SETTER(InsetColor, const QColor &, m_insetColor)
INLAY_SETTER(InsetMargin, qreal, m_insetMargin)
INLAY_SETTER(InlayColor, const QColor &, m_inlayColor)
INLAY_SETTER(InlayWidth, qreal, m_inlayWidth)
INLAY_SETTER(InlayEdge, Edge, m_inlayEdge)

#undef INLAY_SETTER

void InlayPlateItem::paint(QPainter *painter)
{
    const qreal w = width();
    const qreal h = height();
    if (w <= 0.0 || h <= 0.0) {
        return;
    }

    const qreal r = std::clamp(m_radius, 0.0, std::min(w, h) / 2.0);
    const QRectF bounds(0.0, 0.0, w, h);
    QPainterPath body;
    if (r > 0.0) {
        body.addRoundedRect(bounds, r, r);
    } else {
        body.addRect(bounds);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setClipPath(body);

    if (m_color.alpha() > 0) {
        painter->fillPath(body, m_color);
    }

    if (m_sheenColor.alpha() > 0) {
        QLinearGradient sheen(0.0, 0.0, 0.0, h);
        sheen.setColorAt(0.0, m_sheenColor);
        sheen.setColorAt(0.55, QColor(m_sheenColor.red(), m_sheenColor.green(),
                                      m_sheenColor.blue(), 0));
        painter->fillRect(bounds, sheen);
    }

    if (m_inlayColor.alpha() > 0 && m_inlayWidth > 0.0) {
        const qreal thickness = std::min(m_inlayWidth, std::min(w, h));
        const bool horizontalBar = (m_inlayEdge == TopEdge || m_inlayEdge == BottomEdge);
        const qreal span = horizontalBar ? w : h;
        const qreal inset = std::min(std::max(3.0, r * 0.5), span * 0.16);
        const qreal barLen = std::max(0.0, span - inset * 2.0);
        if (barLen > 1.0) {
            QColor edgeFade = m_inlayColor;
            edgeFade.setAlpha(static_cast<int>(m_inlayColor.alpha() * 0.18));
            QRectF barRect;
            QLinearGradient grad;
            if (horizontalBar) {
                const qreal y = m_inlayEdge == TopEdge ? 0.0 : h - thickness;
                barRect = QRectF(inset, y, barLen, thickness);
                grad = QLinearGradient(barRect.left(), 0.0, barRect.right(), 0.0);
            } else {
                const qreal x = m_inlayEdge == LeftEdge ? 0.0 : w - thickness;
                barRect = QRectF(x, inset, thickness, barLen);
                grad = QLinearGradient(0.0, barRect.top(), 0.0, barRect.bottom());
            }
            grad.setColorAt(0.0, edgeFade);
            grad.setColorAt(0.18, m_inlayColor);
            grad.setColorAt(0.82, m_inlayColor);
            grad.setColorAt(1.0, edgeFade);
            painter->setPen(Qt::NoPen);
            painter->setBrush(grad);
            painter->drawRoundedRect(barRect, thickness / 2.0, thickness / 2.0);
        }
    }

    if (m_insetColor.alpha() > 0 && m_insetMargin > 0.0
        && w > m_insetMargin * 2.0 + 1.0 && h > m_insetMargin * 2.0 + 1.0) {
        const QRectF insetRect = bounds.adjusted(m_insetMargin, m_insetMargin,
                                                 -m_insetMargin, -m_insetMargin);
        const qreal insetR = std::max(0.0, r - m_insetMargin);
        painter->setPen(QPen(m_insetColor, 1.0));
        painter->setBrush(Qt::NoBrush);
        if (insetR > 0.0) {
            painter->drawRoundedRect(insetRect, insetR, insetR);
        } else {
            painter->drawRect(insetRect);
        }
    }

    painter->restore();

    if (m_borderColor.alpha() > 0 && m_borderWidth > 0.0) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        const qreal half = m_borderWidth / 2.0;
        const QRectF strokeRect = bounds.adjusted(half, half, -half, -half);
        const qreal strokeR = std::max(0.0, r - half);
        painter->setPen(QPen(m_borderColor, m_borderWidth));
        painter->setBrush(Qt::NoBrush);
        if (strokeR > 0.0) {
            painter->drawRoundedRect(strokeRect, strokeR, strokeR);
        } else {
            painter->drawRect(strokeRect);
        }
        painter->restore();
    }
}

InlayDividerItem::InlayDividerItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setRenderTarget(QQuickPaintedItem::FramebufferObject);
}

void InlayDividerItem::setColor(const QColor &value)
{
    if (m_color == value) {
        return;
    }
    m_color = value;
    update();
    Q_EMIT changed();
}

void InlayDividerItem::setOrientation(Qt::Orientation value)
{
    if (m_orientation == value) {
        return;
    }
    m_orientation = value;
    update();
    Q_EMIT changed();
}

void InlayDividerItem::setKnot(bool value)
{
    if (m_knot == value) {
        return;
    }
    m_knot = value;
    update();
    Q_EMIT changed();
}

void InlayDividerItem::paint(QPainter *painter)
{
    const qreal w = width();
    const qreal h = height();
    if (w <= 0.0 || h <= 0.0 || m_color.alpha() <= 0) {
        return;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QColor clear = m_color;
    clear.setAlpha(0);
    if (m_orientation == Qt::Horizontal) {
        const qreal cy = h / 2.0;
        QLinearGradient grad(0.0, cy, w, cy);
        grad.setColorAt(0.0, clear);
        grad.setColorAt(0.22, m_color);
        grad.setColorAt(0.78, m_color);
        grad.setColorAt(1.0, clear);
        painter->setPen(QPen(QBrush(grad), 1.0));
        painter->drawLine(QPointF(0.0, cy), QPointF(w, cy));
    } else {
        const qreal cx = w / 2.0;
        QLinearGradient grad(cx, 0.0, cx, h);
        grad.setColorAt(0.0, clear);
        grad.setColorAt(0.22, m_color);
        grad.setColorAt(0.78, m_color);
        grad.setColorAt(1.0, clear);
        painter->setPen(QPen(QBrush(grad), 1.0));
        painter->drawLine(QPointF(cx, 0.0), QPointF(cx, h));
    }

    if (m_knot && std::min(w, h) >= 3.0) {
        const qreal cx = w / 2.0;
        const qreal cy = h / 2.0;
        const qreal half = std::min(2.2, std::min(w, h) * 0.36);
        QPolygonF diamond;
        diamond << QPointF(cx, cy - half) << QPointF(cx + half, cy)
                << QPointF(cx, cy + half) << QPointF(cx - half, cy);
        painter->setPen(Qt::NoPen);
        painter->setBrush(m_color);
        painter->drawPolygon(diamond);
    }
    painter->restore();
}

} // namespace QindaQt::Controls
