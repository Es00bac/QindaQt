// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/decoration_painter/decoration_painter.h"

#include "decoration_chamfer.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>

// Contained-window handlebar (ADR-0131). A container already names its pages
// in its tabs, so a member keeps only a quiet bar to grab, with miniature
// stoplights and a "more" control, instead of a full title bar.
namespace QindaQt::Decoration {

DecorationMemberHandleLayout layoutMemberHandle(const DecorationChrome &chrome,
                                                const QSizeF &size)
{
    DecorationMemberHandleLayout layout;
    const qreal width = std::max(0.0, size.width());
    const qreal cell = DecorationMiniButtonCell;
    const qreal top = (DecorationMemberHandleHeight - cell) / 2.0;
    const bool right = effectiveButtonSide(chrome) == DecorationButtonSide::Right;
    // A handlebar never offers roll-up (ADR-0264): its wheel already rolls
    // the whole container, and a member cannot roll up on its own.
    auto kinds = decorationButtonKinds(chrome);
    kinds.removeAll(DecorationButtonKind::RollUp);
    const auto count = static_cast<qreal>(kinds.size());
    const qreal groupWidth = count * cell + std::max(0.0, count - 1.0) * DecorationMiniButtonSpacing;
    const qreal inset = std::min(
        DecorationMiniButtonInset,
        std::max(0.0, (width - groupWidth - cell) / 2.0));
    qreal x = right ? width - groupWidth - inset : inset;
    QRectF stoplightBounds;
    for (const auto kind : kinds) {
        const QRectF geometry(x, top, cell, cell);
        layout.buttons.append({kind, geometry});
        stoplightBounds = stoplightBounds.isNull()
            ? geometry : stoplightBounds.united(geometry);
        x += cell + DecorationMiniButtonSpacing;
    }
    const qreal moreX = right ? inset : width - cell - inset;
    const QRectF more(moreX, top, cell, cell);
    layout.buttons.append({DecorationButtonKind::More, more});

    const qreal clearLeft = (right ? more : stoplightBounds).right()
        + DecorationMemberControlClearance;
    const qreal clearRight = (right ? stoplightBounds : more).left()
        - DecorationMemberControlClearance;
    layout.dragRegion = QRectF(clearLeft, 0.0,
                              std::max(0.0, clearRight - clearLeft),
                              DecorationMemberHandleHeight);
    layout.supported = width >= DecorationMemberHandleMinimumWidth
        && size.height() >= DecorationMemberHandleHeight;

    const qreal center = width / 2.0;
    if (layout.supported && center >= layout.dragRegion.left()
        && center <= layout.dragRegion.right()) {
        const qreal availableHalf = std::min(
            center - layout.dragRegion.left(), layout.dragRegion.right() - center);
        const qreal gripWidth = std::min(
            {DecorationMemberGripMaximumWidth, width * 0.2, availableHalf * 2.0});
        if (gripWidth >= DecorationMemberGripMinimumWidth) {
            layout.grip = QRectF(center - gripWidth / 2.0,
                                 DecorationMemberHandleHeight / 2.0 - 1.5,
                                 gripWidth, 3.0);
        }
    }
    return layout;
}

QList<DecorationButtonVisual> layoutMemberHandleButtons(
    const DecorationChrome &chrome, const QSizeF &size)
{
    return layoutMemberHandle(chrome, size).buttons;
}

void paintMemberHandle(QPainter &painter, const DecorationChrome &chrome,
                       const DecorationFrameVisual &frame)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const qreal width = frame.size.width();
    const qreal height = DecorationMemberHandleHeight;
    // Chamfer chrome: the handlebar loses only its top-left corner (5 px) and
    // the member frame is square, matching the window tab's language.
    const bool chamfer = chrome.chamfered() && !frame.maximized;
    const qreal radius = frame.maximized || chrome.chamfered() ? 0.0
                                                               : DecorationMemberCornerRadius;
    const qreal cut = chamfer ? DecorationMemberChamferCut : 0.0;
    // ADR-0139: the focused member's handlebar carries its container identity;
    // every other member keeps the neutral title material.
    const bool identityBar = frame.memberFocused && chrome.identityColor.isValid();
    const QColor bar = decorationMemberHandleFillColor(chrome, frame);

    QPainterPath top;
    top.addRoundedRect(QRectF(0.0, 0.0, width, height + radius), radius, radius);
    QPainterPath body;
    body.addRect(QRectF(0.0, 0.0, width, height));
    const QPainterPath handle = chamfer
        ? Chamfer::tabPath(width, height, cut, chrome.chamferTopRight)
        : top.intersected(body);
    const QColor focusAccent = chrome.identityColor.isValid()
        ? chrome.identityColor
        : (chrome.livery.isValid()
               ? chrome.livery
               : (chrome.accent.isValid() ? chrome.accent : chrome.text));

    if (chrome.wornLuna() && !identityBar) {
        // The identity fill stays flat so its chosen color remains legible.
        QLinearGradient sheen(QPointF(0.0, 0.0), QPointF(0.0, height));
        sheen.setColorAt(0.0, bar.lighter(118));
        sheen.setColorAt(1.0, bar.darker(112));
        painter.fillPath(handle, sheen);
    } else {
        painter.fillPath(handle, bar);
    }

    if (frame.memberFocused) {
        // Luminous top focus beacon along the top 2.5 px of the active member's
        // handlebar (leaves row y=7 pure bar/identity color for legibility).
        painter.save();
        painter.setClipPath(handle);
        QColor topBeacon = identityBar ? decorationMemberHandleInkColor(chrome, frame) : focusAccent;
        if (identityBar) {
            topBeacon.setAlphaF(0.30f);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(topBeacon);
        painter.drawRect(QRectF(0.0, 0.0, width, 2.5));
        painter.restore();

        // Crisp 2 px bottom accent divider separating the focused handlebar
        // from its client content.
        QColor bottomRule = identityBar ? decorationMemberHandleInkColor(chrome, frame) : focusAccent;
        if (identityBar) {
            bottomRule.setAlphaF(0.42f);
        }
        painter.setPen(Qt::NoPen);
        painter.setBrush(bottomRule);
        painter.drawRect(QRectF(0.0, height - 2.0, width, 2.0));
    } else {
        painter.setPen(QPen(chrome.border, 0.75));
        painter.drawLine(QPointF(0.0, height - 0.5), QPointF(width, height - 0.5));
    }

    auto style = decorationVisualStyle(
        frame.memberFocused ? focusAccent : chrome.border,
        chrome.surface, frame.maximized);
    style.cornerRadius = radius;
    style.chamferCut = cut;
    style.chamferTopRight = chamfer && chrome.chamferTopRight;
    if (frame.memberFocused) {
        style.frameWidth = 2.5;
        if (chrome.inlayed()) {
            style.inlayFrame = true;
            style.inlayColor = focusAccent;
        }
        if (chrome.pressed()) {
            style.pressFrame = true;
            style.frameWidth = 2.5;
            const QColor volt = chrome.maximize.isValid()
                ? chrome.maximize : focusAccent;
            style.inlayColor = volt;
            painter.setPen(Qt::NoPen);
            painter.setBrush(volt);
            painter.drawRect(QRectF(0.0, 0.0, 8.0, height));
            QColor dotCol = focusAccent;
            dotCol.setAlpha(68);
            painter.setBrush(dotCol);
            for (qreal dx = width - 48.0; dx < width - 6.0; dx += 6.0) {
                for (qreal dy = 4.0; dy < height - 3.0; dy += 6.0) {
                    painter.drawEllipse(QPointF(dx, dy), 1.35, 1.35);
                }
            }
        }
    }
    paintDecorationFrame(painter, QRectF(QPointF(0.0, 0.0), frame.size), style);

    const DecorationMemberHandleLayout layout = layoutMemberHandle(chrome, frame.size);
    if (!layout.grip.isEmpty()) {
        QColor grip = decorationMemberHandleInkColor(chrome, frame);
        if (frame.memberFocused) {
            grip.setAlphaF(0.95f);
            const QRectF activeGrip = layout.grip.adjusted(0.0, -0.5, 0.0, 0.5);
            painter.setPen(Qt::NoPen);
            painter.setBrush(grip);
            painter.drawRoundedRect(activeGrip, 2.0, 2.0);
            // Flanking active beacon pips inside the drag region when wide enough.
            if (activeGrip.left() - 10.0 >= layout.dragRegion.left()
                && activeGrip.right() + 10.0 <= layout.dragRegion.right()) {
                QColor pip = grip;
                pip.setAlphaF(0.75f);
                painter.setBrush(pip);
                const qreal cy = activeGrip.center().y();
                painter.drawEllipse(QPointF(activeGrip.left() - 7.0, cy), 1.8, 1.8);
                painter.drawEllipse(QPointF(activeGrip.right() + 7.0, cy), 1.8, 1.8);
            }
        } else {
            grip.setAlphaF(frame.active || identityBar ? 0.55f : 0.26f);
            painter.setPen(Qt::NoPen);
            painter.setBrush(grip);
            painter.drawRoundedRect(layout.grip, 1.5, 1.5);
        }
    }
    painter.restore();
}

} // namespace QindaQt::Decoration
