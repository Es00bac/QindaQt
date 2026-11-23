// SPDX-License-Identifier: GPL-3.0-or-later
#include "decoration_inlay.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>

namespace QindaQt::Decoration::Inlay {

void paintTitle(QPainter &painter, const DecorationChrome &chrome,
                const DecorationFrameVisual &frame, qreal barWidth)
{
    const qreal titleHeight = decorationTitleHeight(chrome);
    const qreal radius = decorationFrameRadius(chrome, frame.maximized);
    const QColor base = decorationTitleColor(chrome, frame.active);
    const bool dark = qGray(base.rgb()) < 128;

    QColor fill = base;
    fill.setAlphaF(static_cast<float>(std::clamp(chrome.titleOpacity, 0.0, 1.0)
                                      * base.alphaF()));

    QPainterPath titlePath;
    titlePath.addRoundedRect(QRectF(0.0, 0.0, barWidth, titleHeight + radius),
                             radius, radius);
    QPainterPath titleClip;
    titleClip.addRect(QRectF(0.0, 0.0, barWidth, titleHeight));
    titlePath = titlePath.intersected(titleClip);

    painter.save();
    painter.setClipPath(titlePath);

    if (chrome.titleTint.isValid() && chrome.titleOpacity < 1.0) {
        QColor tint = chrome.titleTint;
        if (tint.alphaF() >= 1.0F) {
            tint.setAlphaF(0.32F);
        }
        painter.fillRect(QRectF(0.0, 0.0, barWidth, titleHeight), tint);
    }

    // Smoked lacquer fill with a delicate top-down satin sheen.
    painter.fillRect(QRectF(0.0, 0.0, barWidth, titleHeight), fill);
    QLinearGradient sheen(0.0, 0.0, 0.0, titleHeight);
    sheen.setColorAt(0.0, dark ? QColor(255, 246, 230, frame.active ? 28 : 14)
                               : QColor(255, 255, 255, frame.active ? 115 : 65));
    sheen.setColorAt(0.45, QColor(255, 255, 255, 0));
    sheen.setColorAt(1.0, dark ? QColor(0, 0, 0, frame.active ? 24 : 16)
                               : QColor(30, 22, 16, frame.active ? 14 : 10));
    painter.fillRect(QRectF(0.0, 0.0, barWidth, titleHeight), sheen);

    // Subtle specular top lip catch-light.
    if (chrome.titleHighlight) {
        const qreal lipInset = std::max(4.0, radius * 0.55);
        if (barWidth > lipInset * 2.0) {
            QLinearGradient catchLight(lipInset, 0.0, barWidth - lipInset, 0.0);
            const QColor peak = dark ? QColor(255, 244, 220, frame.active ? 68 : 28)
                                     : QColor(255, 255, 255, frame.active ? 165 : 95);
            catchLight.setColorAt(0.0, QColor(peak.red(), peak.green(), peak.blue(), 0));
            catchLight.setColorAt(0.18, peak);
            catchLight.setColorAt(0.82, peak);
            catchLight.setColorAt(1.0, QColor(peak.red(), peak.green(), peak.blue(), 0));
            painter.fillRect(QRectF(lipInset, 1.0, barWidth - lipInset * 2.0, 1.0), catchLight);
        }
    }

    // Burnished metallic inlay rail along the active title seam.
    const QColor inlay = chrome.livery.isValid() ? chrome.livery : chrome.accent;
    if (frame.active && inlay.isValid()) {
        const qreal inset = std::min(10.0, barWidth * 0.08);
        QLinearGradient rail(inset, 0.0, std::max(inset + 1.0, barWidth - inset), 0.0);
        QColor fade = inlay;
        fade.setAlpha(40);
        QColor glow = inlay.lighter(115);
        rail.setColorAt(0.0, fade);
        rail.setColorAt(0.12, inlay);
        rail.setColorAt(0.50, glow);
        rail.setColorAt(0.88, inlay);
        rail.setColorAt(1.0, fade);
        painter.fillRect(QRectF(inset, titleHeight - 2.0,
                                std::max(0.0, barWidth - inset * 2.0), 2.0),
                         rail);
    } else {
        QColor calmSeam = chrome.border;
        calmSeam.setAlpha(dark ? 110 : 125);
        painter.fillRect(QRectF(0.0, titleHeight - 1.0, barWidth, 1.0), calmSeam);
    }

    painter.restore();

    // Full-width base divider under a tab title so the body edge reads cleanly.
    if (barWidth < frame.size.width()) {
        QColor seamColor = frame.active && inlay.isValid() ? inlay : chrome.border;
        seamColor.setAlpha(frame.active ? 95 : 80);
        painter.setPen(QPen(seamColor, 0.75));
        painter.drawLine(QPointF(barWidth, titleHeight - 0.5),
                         QPointF(frame.size.width(), titleHeight - 0.5));
    }
}

void paintFrameAccent(QPainter &painter, const QRectF &bounds,
                      const DecorationVisualStyle &style)
{
    if (!style.inlayFrame || !style.inlayColor.isValid() || bounds.isEmpty()) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    QColor rim = style.inlayColor;
    rim.setAlpha(96);
    painter.setPen(QPen(rim, 1.0));
    painter.setBrush(Qt::NoBrush);
    const QRectF inner = bounds.adjusted(1.5, 1.5, -1.5, -1.5);
    const qreal radius = std::max(0.0, style.cornerRadius - 1.5);
    painter.drawRoundedRect(inner, radius, radius);
    painter.restore();
}

} // namespace QindaQt::Decoration::Inlay
