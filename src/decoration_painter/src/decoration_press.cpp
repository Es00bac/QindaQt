// SPDX-License-Identifier: GPL-3.0-or-later
#include "decoration_press.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace QindaQt::Decoration::Press {
namespace {

bool isDark(const QColor &color)
{
    return (0.2126 * color.redF() + 0.7152 * color.greenF() + 0.0722 * color.blueF()) < 0.45;
}

void paintHalftoneWash(QPainter &painter, const QRectF &bar, const QColor &dotBase)
{
    if (bar.width() < 60.0 || bar.height() < 14.0) {
        return;
    }
    QColor dot = dotBase;
    dot.setAlpha(62);
    painter.setPen(Qt::NoPen);
    painter.setBrush(dot);

    const qreal fieldW = std::min(bar.width() * 0.44, 150.0);
    const qreal startX = bar.right() - fieldW;
    const qreal pitch = 6.0;
    for (qreal y = bar.top() + 3.5; y < bar.bottom() - 3.0; y += pitch) {
        const int row = static_cast<int>((y - bar.top()) / pitch);
        const qreal shift = (row % 2) ? pitch * 0.5 : 0.0;
        for (qreal x = startX + shift; x < bar.right() - 4.0; x += pitch) {
            const qreal t = std::clamp((x - startX) / std::max(fieldW, 1.0), 0.0, 1.0);
            const qreal r = 0.7 + 1.3 * t;
            painter.drawEllipse(QPointF(x, y), r, r);
        }
    }
}

} // namespace

void paintTitle(QPainter &painter, const DecorationChrome &chrome,
                const DecorationFrameVisual &frame, qreal barWidth)
{
    const qreal titleHeight = decorationTitleHeight(chrome);
    const QRectF bar(0.0, 0.0, barWidth, titleHeight);
    const qreal radius = frame.maximized ? 0.0 : std::min(chrome.cornerRadius, 6.0);
    const QColor base = decorationTitleColor(chrome, frame.active);

    QPainterPath titlePath;
    if (radius > 0.0) {
        titlePath.addRoundedRect(bar.adjusted(0.0, 0.0, 0.0, radius), radius, radius);
        QPainterPath clip;
        clip.addRect(bar);
        titlePath = titlePath.intersected(clip);
    } else {
        titlePath.addRect(bar);
    }

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setClipPath(titlePath);

    painter.fillRect(bar, base);

    if (frame.active) {
        const bool dark = isDark(base);
        const QColor coral = chrome.close.isValid()
            ? chrome.close : QColor(QStringLiteral("#FF4D6D"));
        const QColor volt = chrome.maximize.isValid()
            ? chrome.maximize : QColor(QStringLiteral("#CEFF3A"));
        const QColor cyan = chrome.minimize.isValid()
            ? chrome.minimize : QColor(QStringLiteral("#38F2FF"));

        const qreal regW = 5.0;
        const qreal segH = titleHeight / 3.0;
        painter.setPen(Qt::NoPen);
        painter.setBrush(coral);
        painter.drawRect(QRectF(0.0, 0.0, regW, segH + 0.5));
        painter.setBrush(volt);
        painter.drawRect(QRectF(0.0, segH, regW, segH + 0.5));
        painter.setBrush(cyan);
        painter.drawRect(QRectF(0.0, segH * 2.0, regW, segH + 0.5));

        paintHalftoneWash(painter, bar, dark ? coral : chrome.border);

        const QColor ruleInk = dark ? QColor(QStringLiteral("#F7F8FC")) : chrome.border;
        painter.setBrush(ruleInk);
        painter.drawRect(QRectF(0.0, titleHeight - 2.0, barWidth, 2.0));
        painter.setBrush(volt);
        painter.drawRect(QRectF(regW, titleHeight - 2.0, std::min(68.0, barWidth * 0.24), 2.0));
    } else {
        QColor seam = chrome.border;
        seam.setAlphaF(0.65f);
        painter.setPen(QPen(seam, 1.25));
        painter.drawLine(QPointF(0.0, titleHeight - 0.6), QPointF(barWidth, titleHeight - 0.6));
    }
    painter.restore();
}

void paintFrameAccent(QPainter &painter, const QRectF &bounds,
                      const DecorationVisualStyle &style)
{
    if (!style.pressFrame || bounds.isEmpty()) {
        return;
    }
    const QColor tick = style.inlayColor.isValid() ? style.inlayColor : style.frameColor;
    painter.save();
    painter.setPen(QPen(tick, 2.0, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
    const qreal arm = 10.0;
    const qreal inset = 2.0;
    painter.drawLine(QPointF(bounds.left() + inset, bounds.bottom() - inset),
                     QPointF(bounds.left() + inset + arm, bounds.bottom() - inset));
    painter.drawLine(QPointF(bounds.left() + inset, bounds.bottom() - inset),
                     QPointF(bounds.left() + inset, bounds.bottom() - inset - arm));
    painter.drawLine(QPointF(bounds.right() - inset, bounds.bottom() - inset),
                     QPointF(bounds.right() - inset - arm, bounds.bottom() - inset));
    painter.drawLine(QPointF(bounds.right() - inset, bounds.bottom() - inset),
                     QPointF(bounds.right() - inset, bounds.bottom() - inset - arm));
    painter.restore();
}

} // namespace QindaQt::Decoration::Press
