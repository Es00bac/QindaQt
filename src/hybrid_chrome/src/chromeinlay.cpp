// SPDX-License-Identifier: LGPL-3.0-or-later
#include "chromeinlay.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>

namespace QindaQt::HybridChrome::Inlay {
namespace {

QColor inlayAccent(const ChromeRenderPlan &plan)
{
    if (plan.identity.border.isValid()) {
        return plan.identity.border;
    }
    if (plan.style.material.liveryColor.isValid()) {
        return plan.style.material.liveryColor;
    }
    return plan.style.palette.accent;
}

QColor goldFillet(const ChromeRenderPlan &plan)
{
    if (plan.style.material.liveryColor.isValid()) {
        return plan.style.material.liveryColor;
    }
    return plan.style.palette.accent;
}

} // namespace

void paintNameTab(QPainter &painter, const ChromeRenderPlan &plan,
                  const QRectF &titleRow, const QColor &tabFill)
{
    if (titleRow.isEmpty()) {
        return;
    }
    const bool dark = qGray(tabFill.rgb()) < 128;
    painter.save();

    // Soft lacquer sheen across the name tab.
    QLinearGradient sheen(titleRow.topLeft(), titleRow.bottomLeft());
    sheen.setColorAt(0.0, dark ? QColor(255, 246, 232, plan.containerFocused ? 30 : 14)
                               : QColor(255, 255, 255, plan.containerFocused ? 115 : 60));
    sheen.setColorAt(0.5, QColor(255, 255, 255, 0));
    sheen.setColorAt(1.0, dark ? QColor(0, 0, 0, 22) : QColor(28, 20, 14, 14));
    painter.fillRect(titleRow, sheen);

    // Subtle top catch-light.
    const qreal lipInset = std::min(8.0, titleRow.width() * 0.12);
    if (titleRow.width() > lipInset * 2.0) {
        QLinearGradient lip(titleRow.left() + lipInset, 0.0,
                            titleRow.right() - lipInset, 0.0);
        const QColor peak = dark ? QColor(255, 245, 224, plan.containerFocused ? 72 : 28)
                                 : QColor(255, 255, 255, plan.containerFocused ? 155 : 80);
        lip.setColorAt(0.0, QColor(peak.red(), peak.green(), peak.blue(), 0));
        lip.setColorAt(0.2, peak);
        lip.setColorAt(0.8, peak);
        lip.setColorAt(1.0, QColor(peak.red(), peak.green(), peak.blue(), 0));
        painter.fillRect(QRectF(titleRow.left() + lipInset, titleRow.top() + 1.0,
                                titleRow.width() - lipInset * 2.0, 1.0),
                         lip);
    }

    // Tapered metallic inlay bar along the bottom edge of the name tab.
    const QColor railColor = plan.containerFocused ? inlayAccent(plan)
                                                   : goldFillet(plan);
    if (railColor.isValid()) {
        const qreal inset = std::min(8.0, titleRow.width() * 0.08);
        const qreal railWidth = std::max(0.0, titleRow.width() - inset * 2.0);
        if (railWidth > 1.0) {
            QLinearGradient rail(titleRow.left() + inset, 0.0,
                                 titleRow.right() - inset, 0.0);
            QColor edge = railColor;
            edge.setAlpha(plan.containerFocused ? 45 : 18);
            QColor mid = plan.containerFocused ? railColor.lighter(115) : railColor;
            mid.setAlpha(plan.containerFocused ? 245 : 95);
            rail.setColorAt(0.0, edge);
            rail.setColorAt(0.15, mid);
            rail.setColorAt(0.85, mid);
            rail.setColorAt(1.0, edge);
            const qreal thickness = plan.containerFocused ? 2.0 : 1.0;
            painter.fillRect(QRectF(titleRow.left() + inset,
                                    titleRow.bottom() - thickness, railWidth, thickness),
                             rail);
        }
    }
    painter.restore();
}

void paintDeckBackdrop(QPainter &painter, const ChromeRenderPlan &plan,
                       const QRectF &deckRect)
{
    if (deckRect.isEmpty()) {
        return;
    }
    const bool dark = qGray(plan.style.palette.surface.rgb()) < 128;
    painter.save();
    QLinearGradient well(deckRect.topLeft(), deckRect.bottomLeft());
    well.setColorAt(0.0, dark ? QColor(0, 0, 0, 34) : QColor(28, 22, 16, 22));
    well.setColorAt(0.4, QColor(0, 0, 0, 0));
    well.setColorAt(1.0, dark ? QColor(255, 245, 225, 10) : QColor(255, 255, 255, 36));
    painter.fillRect(deckRect, well);
    painter.restore();
}

void paintDeckCard(QPainter &painter, const ChromeRenderPlan &plan,
                   const TabGeometry &tab, const QPainterPath &cardPath,
                   const QColor &fill)
{
    if (tab.rect.isEmpty()) {
        return;
    }
    const bool dark = qGray(fill.rgb()) < 128;
    painter.save();
    painter.setClipPath(cardPath);

    // Subtle lacquer gloss over the card face.
    QLinearGradient cardSheen(tab.rect.topLeft(), tab.rect.bottomLeft());
    cardSheen.setColorAt(0.0, dark ? QColor(255, 248, 232, tab.active ? 32 : 14)
                                   : QColor(255, 255, 255, tab.active ? 120 : 50));
    cardSheen.setColorAt(0.55, QColor(255, 255, 255, 0));
    painter.fillRect(tab.rect, cardSheen);

    // Active card carries a burnished gold top crown inlay.
    const QColor crown = goldFillet(plan);
    if (tab.active && crown.isValid()) {
        const qreal inset = std::min(6.0, tab.rect.width() * 0.14);
        const qreal crownWidth = std::max(0.0, tab.rect.width() - inset * 2.0);
        if (crownWidth > 2.0) {
            QLinearGradient grad(tab.rect.left() + inset, 0.0,
                                 tab.rect.right() - inset, 0.0);
            QColor edge = crown;
            edge.setAlpha(40);
            grad.setColorAt(0.0, edge);
            grad.setColorAt(0.2, crown);
            grad.setColorAt(0.8, crown);
            grad.setColorAt(1.0, edge);
            painter.fillRect(QRectF(tab.rect.left() + inset, tab.rect.top() + 0.5,
                                    crownWidth, 2.0),
                             grad);
        }
    }
    painter.restore();

    if (tab.active && crown.isValid()) {
        painter.save();
        QColor activeRim = crown;
        activeRim.setAlpha(150);
        painter.setPen(QPen(activeRim, std::max(1.0, plan.borderHairline)));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(cardPath);
        painter.restore();
    }
}

void paintActiveFrameFillet(QPainter &painter, const ChromeRenderPlan &plan,
                            const QPainterPath &framePath, bool dropped)
{
    if (dropped || !plan.containerFocused) {
        return;
    }
    const QColor fillet = goldFillet(plan);
    if (!fillet.isValid()) {
        return;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    QColor shimmer = fillet;
    shimmer.setAlpha(72);
    painter.setPen(QPen(shimmer, std::max(1.0, plan.borderHairline)));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(framePath);
    painter.restore();
}

} // namespace QindaQt::HybridChrome::Inlay
