// SPDX-License-Identifier: GPL-3.0-or-later
#include "decoration_chamfer.h"

#include <QImage>
#include <QPainter>
#include <QPen>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace QindaQt::Decoration::Chamfer {
namespace {

constexpr qreal kInsetLine = 3.5;  // pixel column 3: 3 px in from the edge
constexpr qreal kSqrt2Minus1 = 0.41421356237309503;

qreal segmentDistance(const QPointF &point, const QPointF &a, const QPointF &b)
{
    const QPointF ab = b - a;
    const qreal lengthSquared = ab.x() * ab.x() + ab.y() * ab.y();
    const qreal t = lengthSquared <= 0.0
        ? 0.0 : std::clamp(QPointF::dotProduct(point - a, ab) / lengthSquared, 0.0, 1.0);
    const QPointF delta = point - (a + ab * t);
    return std::hypot(delta.x(), delta.y());
}

// 0 inside the polygon, else the true distance to its nearest edge, so the
// shadow falls off evenly around a cut corner.
qreal polygonDistance(const QPointF &point, const QPolygonF &polygon)
{
    if (polygon.containsPoint(point, Qt::OddEvenFill)) {
        return 0.0;
    }
    qreal best = std::numeric_limits<qreal>::max();
    for (qsizetype index = 0; index < polygon.size(); ++index) {
        best = std::min(best, segmentDistance(point, polygon.at(index),
                                              polygon.at((index + 1) % polygon.size())));
    }
    return best;
}

QColor shadowPixel(const DecorationVisualStyle &style, qreal distance)
{
    const qreal progress = 1.0 - distance / style.shadowExtent;
    const qreal falloff = progress * progress * (3.0 - 2.0 * progress);
    QColor pixel = style.shadowColor;
    pixel.setAlpha(qRound(255.0 * std::clamp(style.shadowOpacity * falloff, 0.0, 1.0)));
    return pixel;
}

DecorationShadowTexture paintShadowImage(const DecorationVisualStyle &style,
                                         const QPolygonF &silhouette, int width, int height,
                                         int extent, const QRectF &innerRect)
{
    QImage texture(QSize(width + 2 * extent, height + 2 * extent),
                   QImage::Format_ARGB32_Premultiplied);
    texture.fill(Qt::transparent);
    for (int y = 0; y < texture.height(); ++y) {
        for (int x = 0; x < texture.width(); ++x) {
            const qreal distance = polygonDistance(QPointF(x + 0.5 - extent, y + 0.5 - extent),
                                                   silhouette);
            if (distance <= 0.0 || distance >= style.shadowExtent) {
                continue;
            }
            texture.setPixelColor(x, y, shadowPixel(style, distance));
        }
    }
    return {texture, QMarginsF(extent, extent, extent, extent), innerRect};
}

} // namespace

QPolygonF outline(const QSizeF &frame, qreal titleHeight, qreal tabWidth, qreal cut,
                  bool topRight, qreal inset)
{
    const qreal left = inset;
    const qreal top = inset;
    const qreal right = frame.width() - inset;
    const qreal bottom = frame.height() - inset;
    const bool hasTab = tabWidth < frame.width();
    const qreal tabRight = (hasTab ? tabWidth : frame.width()) - inset;
    // A diagonal edge parallel to the outer cut sits further along each axis.
    const qreal along = cut > 0.0 ? cut + inset * kSqrt2Minus1 : 0.0;
    QPolygonF polygon;
    if (cut > 0.0) {
        polygon << QPointF(left, along) << QPointF(along, top);
    } else {
        polygon << QPointF(left, top);
    }
    if (topRight && cut > 0.0) {
        // Mirror of the top-left cut: measured from the unshrunk right edge.
        polygon << QPointF(tabRight + inset - along, top) << QPointF(tabRight, along);
    } else {
        polygon << QPointF(tabRight, top);
    }
    if (hasTab) {
        polygon << QPointF(tabRight, titleHeight - inset) << QPointF(right, titleHeight - inset);
    }
    polygon << QPointF(right, bottom) << QPointF(left, bottom);
    return polygon;
}

QPainterPath tabPath(qreal tabWidth, qreal titleHeight, qreal cut, bool topRight)
{
    QPolygonF polygon;
    if (cut > 0.0) {
        polygon << QPointF(0.0, cut) << QPointF(cut, 0.0);
    } else {
        polygon << QPointF(0.0, 0.0);
    }
    if (topRight && cut > 0.0) {
        polygon << QPointF(tabWidth - cut, 0.0) << QPointF(tabWidth, cut);
    } else {
        polygon << QPointF(tabWidth, 0.0);
    }
    polygon << QPointF(tabWidth, titleHeight) << QPointF(0.0, titleHeight);
    QPainterPath path;
    path.addPolygon(polygon);
    path.closeSubpath();
    return path;
}

void paintTitle(QPainter &painter, const DecorationChrome &chrome,
                const DecorationFrameVisual &frame, qreal tabWidth)
{
    const qreal titleHeight = decorationTitleHeight(chrome);
    const qreal cut = decorationChamferCut(chrome, frame.maximized);
    const bool topRight = chrome.chamferTopRight;
    const auto style = decorationVisualStyleFor(chrome, frame.maximized);
    const qreal width = std::min(tabWidth, frame.size.width());
    const QPainterPath tab = tabPath(width, titleHeight, cut, topRight);

    // Flat enamel: opaque fill, no gradient, no catch light, no wear.
    const QColor title = decorationTitleColor(chrome, frame.active);
    QColor fill = title;
    fill.setAlphaF(static_cast<float>(std::clamp(chrome.titleOpacity, 0.0, 1.0)
                                      * title.alphaF()));
    if (chrome.titleTint.isValid() && chrome.titleOpacity < 1.0) {
        QColor tint = chrome.titleTint;
        if (tint.alphaF() >= 1.0F) {
            tint.setAlphaF(0.35F);
        }
        painter.fillPath(tab, tint);
    }
    painter.fillPath(tab, fill);

    // Border: one closed outline (tab over square body) plus the seam where
    // the tab meets the client area.
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(chrome.border, style.frameWidth, Qt::SolidLine, Qt::FlatCap,
                        Qt::MiterJoin));
    if (style.framed && style.frameColor.isValid()) {
        painter.drawPolygon(outline(frame.size, titleHeight, width, cut, topRight,
                                    style.frameWidth / 2.0));
    }
    const qreal seamY = titleHeight - style.frameWidth / 2.0;
    painter.drawLine(QPointF(style.frameWidth / 2.0, seamY),
                     QPointF(width - style.frameWidth / 2.0, seamY));

    if (!chrome.liveryDressing()) {
        return;
    }
    // Livery stripe: the window in use only, clipped to the tab outline so it
    // follows the cut.
    if (frame.active) {
        QPainterPath stripe;
        stripe.addRect(QRectF(0.0, 0.0, DecorationLiveryStripeWidth, titleHeight));
        painter.fillPath(tab.intersected(stripe), chrome.livery);
    }
    // Inset line: 3 px in from the left, top and right edges, following the
    // cut; open along the bottom where the tab joins the body.
    QColor ink = decorationCaptionColor(chrome, frame.active);
    ink.setAlphaF(frame.active ? 0.14F : 0.08F);
    const qreal along = cut > 0.0 ? cut + kInsetLine * kSqrt2Minus1 : kInsetLine;
    const qreal lineRight = width - kInsetLine;
    // On an active tab the stripe owns the left edge: the line's left run
    // starts 3 px right of it. The diagonal stays parallel to the cut, on the
    // line x + y = cut + kInsetLine * sqrt(2).
    const qreal lineLeft = frame.active ? DecorationLiveryStripeWidth + kInsetLine : kInsetLine;
    const qreal diagonal = cut + kInsetLine * (1.0 + kSqrt2Minus1);
    QPolygonF line;
    line << QPointF(lineLeft, titleHeight - 1.0);
    if (cut > 0.0 && diagonal - lineLeft > kInsetLine) {
        line << QPointF(lineLeft, diagonal - lineLeft) << QPointF(diagonal - kInsetLine, kInsetLine);
    } else {
        line << QPointF(lineLeft, kInsetLine);
    }
    if (topRight && cut > 0.0) {
        line << QPointF(width - along, kInsetLine) << QPointF(lineRight, along);
    } else {
        line << QPointF(lineRight, kInsetLine);
    }
    line << QPointF(lineRight, titleHeight - 1.0);
    painter.setPen(QPen(ink, 1.0, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    painter.drawPolyline(line);
}

void paintFrame(QPainter &painter, const QRectF &bounds, const DecorationVisualStyle &style)
{
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(style.frameColor, style.frameWidth, Qt::SolidLine, Qt::FlatCap,
                        Qt::MiterJoin));
    painter.translate(bounds.topLeft());
    painter.drawPolygon(outline(bounds.size(), 0.0, bounds.width(), style.chamferCut,
                                style.chamferTopRight, style.frameWidth / 2.0));
}

DecorationShadowTexture shadowTexture(const DecorationVisualStyle &style)
{
    const int extent = std::max(1, qCeil(style.shadowExtent));
    const int span = qCeil(style.chamferCut) * 2 + 1;
    const QPolygonF box = outline(QSizeF(span, span), 0.0, span, style.chamferCut,
                                  style.chamferTopRight, 0.0);
    const int size = span + extent * 2;
    return paintShadowImage(style, box, span, span, extent,
                            QRectF(QPoint(size / 2, size / 2), QSizeF(1.0, 1.0)));
}

DecorationShadowTexture shadowTexture(const DecorationVisualStyle &style, const QSizeF &frame,
                                      qreal titleHeight, qreal tabWidth)
{
    const int extent = std::max(1, qCeil(style.shadowExtent));
    const int width = qCeil(frame.width());
    // AGENT-GUARD: keep the whole horizontal silhouette in the fixed corner
    // cells and stretch one opaque body row vertically, exactly like the round
    // tab texture: a generic nine-patch would invent shadow above the strip
    // beside the tab. The square body needs only a short run of rows below it.
    const int stretchRow = qCeil(titleHeight) + 1;
    const int height = std::max(1, std::min(qCeil(frame.height()), qCeil(titleHeight) + 3));
    const QPolygonF silhouette = outline(QSizeF(width, height), titleHeight, tabWidth,
                                         style.chamferCut, style.chamferTopRight, 0.0);
    return paintShadowImage(style, silhouette, width, height, extent,
                            QRectF(extent + width / 2,
                                   extent + std::clamp(stretchRow, 0, height - 1), 1.0, 1.0));
}

} // namespace QindaQt::Decoration::Chamfer
