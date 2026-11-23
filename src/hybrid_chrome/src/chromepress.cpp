// SPDX-License-Identifier: LGPL-3.0-or-later
#include "chromepress.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace QindaQt::HybridChrome::Press {
namespace {

bool isDark(const QColor &color)
{
    return (0.2126 * color.redF() + 0.7152 * color.greenF() + 0.0722 * color.blueF()) < 0.45;
}

QColor voltAccent(const ChromeRenderPlan &plan)
{
    return isDark(plan.style.palette.surface)
        ? QColor(QStringLiteral("#CEFF3A"))
        : QColor(QStringLiteral("#B8F000"));
}

QColor cyanAccent(const ChromeRenderPlan &plan)
{
    return isDark(plan.style.palette.surface)
        ? QColor(QStringLiteral("#38F2FF"))
        : QColor(QStringLiteral("#1B3BF5"));
}

void paintHalftone(QPainter &painter, const QRectF &rect, const QColor &color, int alpha)
{
    if (rect.width() < 36.0 || rect.height() < 12.0) {
        return;
    }
    QColor dot = color;
    dot.setAlpha(alpha);
    painter.setPen(Qt::NoPen);
    painter.setBrush(dot);
    const qreal fieldW = std::min(rect.width() * 0.46, 110.0);
    const qreal startX = rect.right() - fieldW;
    const qreal pitch = 6.0;
    for (qreal y = rect.top() + 3.5; y < rect.bottom() - 2.5; y += pitch) {
        const int row = static_cast<int>((y - rect.top()) / pitch);
        const qreal shift = (row % 2) ? pitch * 0.5 : 0.0;
        for (qreal x = startX + shift; x < rect.right() - 3.0; x += pitch) {
            const qreal t = std::clamp((x - startX) / std::max(fieldW, 1.0), 0.0, 1.0);
            const qreal r = 0.65 + 1.25 * t;
            painter.drawEllipse(QPointF(x, y), r, r);
        }
    }
}

} // namespace

void paintNameTab(QPainter &painter, const ChromeRenderPlan &plan, const QRectF &tabRect)
{
    if (tabRect.isEmpty()) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setClipRect(tabRect);

    const QColor coral = plan.identity.border.isValid()
        ? plan.identity.border : plan.style.palette.accent;
    const QColor volt = voltAccent(plan);
    const QColor cyan = cyanAccent(plan);

    if (plan.containerFocused) {
        const qreal regW = 5.0;
        const qreal segH = tabRect.height() / 3.0;
        painter.setPen(Qt::NoPen);
        painter.setBrush(coral);
        painter.drawRect(QRectF(tabRect.left(), tabRect.top(), regW, segH + 0.5));
        painter.setBrush(volt);
        painter.drawRect(QRectF(tabRect.left(), tabRect.top() + segH, regW, segH + 0.5));
        painter.setBrush(cyan);
        painter.drawRect(QRectF(tabRect.left(), tabRect.top() + segH * 2.0, regW, segH + 0.5));

        paintHalftone(painter, tabRect, coral, 58);

        painter.setBrush(volt);
        painter.drawRect(QRectF(tabRect.left() + regW, tabRect.bottom() - 2.5,
                                tabRect.width() - regW, 2.5));
    }

    painter.setPen(QPen(plan.style.palette.border, 2.0, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(tabRect.adjusted(1.0, 1.0, -1.0, -1.0));
    painter.restore();
}

void paintDeckBackdrop(QPainter &painter, const ChromeRenderPlan &plan, const QRectF &deckRect)
{
    if (deckRect.isEmpty()) {
        return;
    }
    painter.save();
    painter.setPen(Qt::NoPen);
    QColor rule = plan.style.palette.border;
    rule.setAlphaF(plan.containerFocused ? 0.9f : 0.45f);
    painter.setBrush(rule);
    painter.drawRect(QRectF(deckRect.left(), deckRect.bottom() - 2.0, deckRect.width(), 2.0));
    painter.restore();
}

void paintDeckCard(QPainter &painter, const ChromeRenderPlan &plan,
                   const TabGeometry &tab, const QPainterPath &cardPath)
{
    if (tab.rect.isEmpty()) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setClipPath(cardPath);

    if (tab.active && plan.containerFocused) {
        const QColor volt = voltAccent(plan);
        const QColor coral = plan.identity.border.isValid()
            ? plan.identity.border : plan.style.palette.accent;
        paintHalftone(painter, tab.rect, coral, 44);
        painter.setPen(Qt::NoPen);
        painter.setBrush(volt);
        painter.drawRect(QRectF(tab.rect.left(), tab.rect.top(), tab.rect.width(), 3.0));
        painter.setBrush(coral);
        painter.drawRect(QRectF(tab.rect.left(), tab.rect.top(), 4.0, tab.rect.height()));
    }
    painter.restore();

    painter.save();
    const QColor edge = tab.active && plan.containerFocused
        ? (isDark(plan.style.palette.surface) ? QColor(QStringLiteral("#F7F8FC")) : plan.style.palette.border)
        : plan.style.palette.border;
    painter.setPen(QPen(edge, tab.active ? 2.0 : 1.25, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(cardPath);
    painter.restore();
}

void paintActiveFrameAccent(QPainter &painter, const ChromeRenderPlan &plan,
                            const QPainterPath &framePath, bool dropped)
{
    if (dropped || !plan.containerFocused) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(plan.style.palette.border, 2.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(framePath);
    painter.restore();
}

} // namespace QindaQt::HybridChrome::Press
