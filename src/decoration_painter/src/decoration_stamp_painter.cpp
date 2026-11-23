// SPDX-License-Identifier: GPL-3.0-or-later
#include "decoration_stamp_painter.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace QindaQt::Decoration {
namespace {

bool isDarkSurface(const QColor &color)
{
    const qreal luma = 0.2126 * color.redF() + 0.7152 * color.greenF() + 0.0722 * color.blueF();
    return luma < 0.45;
}

QColor stampFillColor(const DecorationChrome &chrome, const DecorationStyledButton &button)
{
    if (!button.active && !button.hovered && !button.pressed) {
        return Qt::transparent;
    }
    switch (button.kind) {
    case DecorationButtonKind::Close:
        return chrome.close.isValid() ? chrome.close : QColor(QStringLiteral("#FF4D6D"));
    case DecorationButtonKind::Minimize:
        return chrome.minimize.isValid() ? chrome.minimize : QColor(QStringLiteral("#38F2FF"));
    case DecorationButtonKind::Maximize:
        if (button.restoreGlyph && chrome.restore.isValid()) {
            return chrome.restore;
        }
        return chrome.maximize.isValid() ? chrome.maximize : QColor(QStringLiteral("#CEFF3A"));
    case DecorationButtonKind::RollUp:
        return chrome.restore.isValid() ? chrome.restore : QColor(QStringLiteral("#7B8CFF"));
    case DecorationButtonKind::More:
        return chrome.surfaceRaised.isValid() ? chrome.surfaceRaised : chrome.surface;
    }
    return chrome.livery;
}

QColor stampGlyphInk(const QColor &fill, const DecorationChrome &chrome, bool active)
{
    if (!active || fill.alpha() == 0) {
        QColor muted = chrome.textMuted.isValid() ? chrome.textMuted : chrome.border;
        muted.setAlphaF(0.75f);
        return muted;
    }
    return isDarkSurface(fill) ? QColor(QStringLiteral("#F7F8FC")) : QColor(QStringLiteral("#090E29"));
}

void drawBauhausGlyph(QPainter &painter, const DecorationStyledButton &button,
                      const QRectF &face, const QColor &ink)
{
    const qreal side = std::min(face.width(), face.height());
    const qreal arm = std::max(2.6, side * 0.24);
    const QPointF c = face.center();
    QPen pen(ink, std::max(1.8, side * 0.12), Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (button.kind) {
    case DecorationButtonKind::Close:
        painter.drawLine(QPointF(c.x() - arm, c.y() - arm), QPointF(c.x() + arm, c.y() + arm));
        painter.drawLine(QPointF(c.x() + arm, c.y() - arm), QPointF(c.x() - arm, c.y() + arm));
        break;
    case DecorationButtonKind::Minimize:
        painter.drawLine(QPointF(c.x() - arm, c.y() + arm * 0.55),
                         QPointF(c.x() + arm, c.y() + arm * 0.55));
        break;
    case DecorationButtonKind::Maximize:
        if (button.restoreGlyph) {
            const qreal r = arm * 0.78;
            painter.drawRect(QRectF(c.x() - r * 0.55, c.y() - r * 0.95, r * 1.5, r * 1.5));
            painter.drawRect(QRectF(c.x() - r * 0.95, c.y() - r * 0.45, r * 1.5, r * 1.5));
        } else {
            painter.drawRect(QRectF(c.x() - arm * 0.85, c.y() - arm * 0.85,
                                    arm * 1.7, arm * 1.7));
        }
        break;
    case DecorationButtonKind::RollUp: {
        const qreal dir = button.restoreGlyph ? 1.0 : -1.0;
        painter.drawLine(QPointF(c.x() - arm, c.y() - dir * arm * 0.3),
                         QPointF(c.x(), c.y() + dir * arm * 0.5));
        painter.drawLine(QPointF(c.x(), c.y() + dir * arm * 0.5),
                         QPointF(c.x() + arm, c.y() - dir * arm * 0.3));
        break;
    }
    case DecorationButtonKind::More:
        painter.setPen(Qt::NoPen);
        painter.setBrush(ink);
        for (const qreal dy : {-arm * 0.7, 0.0, arm * 0.7}) {
            painter.drawRect(QRectF(c.x() - 1.1, c.y() + dy - 1.1, 2.2, 2.2));
        }
        break;
    }
}

} // namespace

void paintStampButton(QPainter &painter, const DecorationButtonStyle &style,
                      const DecorationChrome &chrome, const DecorationStyledButton &button)
{
    Q_UNUSED(style);
    if (button.geometry.isEmpty()) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const bool dark = isDarkSurface(chrome.surface);
    const QColor inkOutline = button.active
        ? (dark ? QColor(QStringLiteral("#F7F8FC")) : QColor(QStringLiteral("#0D154A")))
        : chrome.border;
    const QColor shadowColor = dark ? QColor(QStringLiteral("#030516"))
                                    : QColor(QStringLiteral("#15258F"));

    const qreal shadowOff = button.active ? 2.0 : 1.0;
    const qreal shift = button.pressed ? shadowOff : (button.hovered ? -0.5 : 0.0);
    const QRectF base = button.geometry.adjusted(0.5, 0.5, -(shadowOff + 0.5), -(shadowOff + 0.5));
    const QRectF face = base.translated(shift, shift);
    const qreal rad = 3.0;

    if (!button.pressed && button.active) {
        const QRectF sh = base.translated(shadowOff, shadowOff);
        painter.setPen(Qt::NoPen);
        painter.setBrush(shadowColor);
        painter.drawRoundedRect(sh, rad, rad);
    }

    QColor fill = stampFillColor(chrome, button);
    if (fill.alpha() > 0) {
        if (button.pressed) {
            fill = fill.darker(115);
        } else if (button.hovered) {
            fill = fill.lighter(110);
        }
    }
    painter.setBrush(fill.alpha() > 0 ? QBrush(fill) : QBrush(Qt::NoBrush));
    painter.setPen(QPen(inkOutline, button.active ? 1.6 : 1.15, Qt::SolidLine,
                        Qt::SquareCap, Qt::MiterJoin));
    painter.drawRoundedRect(face, rad, rad);

    if (button.glyphVisible || button.active) {
        drawBauhausGlyph(painter, button, face,
                         stampGlyphInk(fill, chrome, button.active || button.hovered));
    }
    painter.restore();
}

} // namespace QindaQt::Decoration
