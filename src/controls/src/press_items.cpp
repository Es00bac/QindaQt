// SPDX-License-Identifier: LGPL-3.0-or-later
#include "press_items.h"

#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace QindaQt::Controls {

PressPlate::PressPlate(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setOpaquePainting(false);
}

#define PRESS_SETTER(Name, Type, Member)     void PressPlate::set##Name(Type value)     {         if (Member == value) {             return;         }         Member = value;         Q_EMIT changed();         update();     }

PRESS_SETTER(Fill, const QColor &, m_fill)
PRESS_SETTER(InkColor, const QColor &, m_inkColor)
PRESS_SETTER(ShadowColor, const QColor &, m_shadowColor)
PRESS_SETTER(AccentColor, const QColor &, m_accentColor)
PRESS_SETTER(SecondaryAccent, const QColor &, m_secondaryAccent)
PRESS_SETTER(TertiaryAccent, const QColor &, m_tertiaryAccent)
PRESS_SETTER(Radius, qreal, m_radius)
PRESS_SETTER(BorderWidth, qreal, m_borderWidth)
PRESS_SETTER(ShadowOffset, qreal, m_shadowOffset)
PRESS_SETTER(Halftone, bool, m_halftone)
PRESS_SETTER(Pressed, bool, m_pressed)
PRESS_SETTER(RegistrationEdge, const QString &, m_registrationEdge)
#undef PRESS_SETTER

void PressPlate::paint(QPainter *painter)
{
    const qreal w = width();
    const qreal h = height();
    if (w <= 4.0 || h <= 4.0) {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing, true);

    const qreal off = std::clamp(m_shadowOffset, 0.0, std::min(w, h) * 0.25);
    const qreal pressShift = m_pressed ? std::min(off, 2.0) : 0.0;
    const qreal bw = std::max(1.0, m_borderWidth);
    const qreal half = bw * 0.5;
    const qreal rad = std::clamp(m_radius, 0.0, std::min(w - off, h - off) * 0.5);

    const QRectF body(pressShift + half, pressShift + half,
                      std::max(1.0, w - off - bw), std::max(1.0, h - off - bw));

    // 1. Solid hard-edge diagonal offset graphic shadow.
    if (off > 0.5 && m_shadowColor.alpha() > 0) {
        const QRectF shadowRect(off + half, off + half, body.width(), body.height());
        QPainterPath shadowPath;
        shadowPath.addRoundedRect(shadowRect, rad, rad);
        painter->setPen(Qt::NoPen);
        painter->setBrush(m_shadowColor);
        painter->drawPath(shadowPath);
    }

    // 2. Main opaque plate body.
    QPainterPath bodyPath;
    bodyPath.addRoundedRect(body, rad, rad);
    painter->setPen(Qt::NoPen);
    painter->setBrush(m_fill);
    painter->drawPath(bodyPath);

    // 3. Clipped interior details: procedural Risograph halftone dots + tri-color registration bar.
    painter->save();
    painter->setClipPath(bodyPath);

    if (m_halftone && m_accentColor.alpha() > 0 && body.width() > 24.0 && body.height() > 16.0) {
        QColor dotColor = m_accentColor;
        dotColor.setAlpha(46);
        painter->setBrush(dotColor);
        const qreal pitch = 6.0;
        const qreal fieldW = std::min(body.width() * 0.45, 92.0);
        const qreal startX = body.right() - fieldW;
        for (qreal y = body.top() + 3.0; y < body.bottom() - 2.0; y += pitch) {
            const int row = static_cast<int>((y - body.top()) / pitch);
            const qreal shift = (row % 2) ? pitch * 0.5 : 0.0;
            for (qreal x = startX + shift; x < body.right() - 2.0; x += pitch) {
                const qreal t = std::clamp((x - startX) / std::max(fieldW, 1.0), 0.0, 1.0);
                const qreal dotR = 0.65 + 1.25 * t;
                painter->drawEllipse(QPointF(x, y), dotR, dotR);
            }
        }
    }

    if (m_registrationEdge != QLatin1String("none")) {
        const QColor swatches[3] = {m_accentColor, m_secondaryAccent, m_tertiaryAccent};
        if (m_registrationEdge == QLatin1String("left") && body.height() >= 18.0) {
            const qreal stripW = 4.0;
            const qreal segH = body.height() / 3.0;
            for (int i = 0; i < 3; ++i) {
                painter->setBrush(swatches[i]);
                painter->drawRect(QRectF(body.left(), body.top() + i * segH, stripW, segH + 0.5));
            }
        } else if (m_registrationEdge == QLatin1String("top") && body.width() >= 24.0) {
            const qreal stripH = 4.0;
            const qreal segW = body.width() / 3.0;
            for (int i = 0; i < 3; ++i) {
                painter->setBrush(swatches[i]);
                painter->drawRect(QRectF(body.left() + i * segW, body.top(), segW + 0.5, stripH));
            }
        } else if (m_registrationEdge == QLatin1String("bottom") && body.width() >= 24.0) {
            const qreal stripH = 3.5;
            const qreal segW = body.width() / 3.0;
            for (int i = 0; i < 3; ++i) {
                painter->setBrush(swatches[i]);
                painter->drawRect(QRectF(body.left() + i * segW, body.bottom() - stripH, segW + 0.5, stripH));
            }
        }
    }
    painter->restore();

    // 4. Bold 2px graphic ink border.
    painter->setPen(QPen(m_inkColor, bw, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(bodyPath);
}

PressDivider::PressDivider(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setOpaquePainting(false);
}

void PressDivider::setInkColor(const QColor &value)
{
    if (m_inkColor == value) {
        return;
    }
    m_inkColor = value;
    Q_EMIT changed();
    update();
}

void PressDivider::setAccentColor(const QColor &value)
{
    if (m_accentColor == value) {
        return;
    }
    m_accentColor = value;
    Q_EMIT changed();
    update();
}

void PressDivider::setVertical(bool value)
{
    if (m_vertical == value) {
        return;
    }
    m_vertical = value;
    Q_EMIT changed();
    update();
}

void PressDivider::paint(QPainter *painter)
{
    const qreal w = width();
    const qreal h = height();
    if (w <= 0.0 || h <= 0.0) {
        return;
    }
    painter->setRenderHint(QPainter::Antialiasing, true);
    QPen rule(m_inkColor, 1.5);
    rule.setDashPattern({4.0, 3.0});
    painter->setPen(rule);

    const QPointF center(w * 0.5, h * 0.5);
    if (m_vertical) {
        painter->drawLine(QPointF(center.x(), 2.0), QPointF(center.x(), h - 2.0));
    } else {
        painter->drawLine(QPointF(2.0, center.y()), QPointF(w - 2.0, center.y()));
    }

    // Central registration square knot.
    const qreal half = 2.6;
    painter->setPen(QPen(m_inkColor, 1.2));
    painter->setBrush(m_accentColor);
    painter->drawRect(QRectF(center.x() - half, center.y() - half, half * 2.0, half * 2.0));
}

} // namespace QindaQt::Controls
