// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/hybrid_chrome/chromerenderer.h"

#include "chromechamfer.h"
#include "chromeinlay.h"
#include "chromepress.h"
#include "chromememberfocus.h"

#include "qindaqt/hybrid_chrome/chromeshadedbadge.h"
#include "qindaqt/hybrid_chrome/chromesplitdeck.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QTransform>

#include <algorithm>

namespace QindaQt::HybridChrome {
namespace {

bool targetMatchesButton(const ChromeHitTarget &target, WindowAction action)
{
    return target.kind == HitKind::WindowButton && target.action && *target.action == action;
}

bool targetMatchesControl(const ChromeHitTarget &target, ContainerControl control)
{
    return target.kind == HitKind::ContainerControl
        && target.containerControl && *target.containerControl == control;
}

void paintContainerControlGlyph(QPainter &painter,
                                const ContainerControlGeometry &control,
                                const ChromeRenderPlan &plan)
{
    const auto center = control.rect.center();
    const qreal radius = control.rect.width() * 0.28;
    QPen pen(control.checked ? plan.style.palette.accent
                             : plan.style.palette.textMuted);
    pen.setWidthF(std::max(plan.borderHairline, 1.2));
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    if (control.control == ContainerControl::ToggleMemberTitles) {
        const QRectF frame(center.x() - radius, center.y() - radius,
                           radius * 2.0, radius * 2.0);
        painter.drawRect(frame);
        painter.drawLine(frame.topLeft(), frame.topRight());
        return;
    }
    if (control.control == ContainerControl::ToggleShade) {
        // A short chevron: pointing up (roll up) when not yet shaded, down
        // (unroll) when checked/shaded, mirroring the outer window's own
        // maximize-or-restore glyph convention.
        const qreal dy = control.checked ? -radius * 0.5 : radius * 0.5;
        painter.drawLine(QPointF(center.x() - radius, center.y() - dy),
                         QPointF(center.x(), center.y() + dy));
        painter.drawLine(QPointF(center.x() + radius, center.y() - dy),
                         QPointF(center.x(), center.y() + dy));
        return;
    }
    const qreal dotRadius = std::max(1.0, plan.borderHairline);
    painter.setPen(Qt::NoPen);
    painter.setBrush(plan.style.palette.text);
    for (const qreal offset : {-radius, 0.0, radius}) {
        painter.drawEllipse(QPointF(center.x() + offset, center.y()),
                            dotRadius, dotRadius);
    }
}

void paintActionGlyph(QPainter &painter,
                      const WindowButtonGeometry &button,
                      const ChromeRenderPlan &plan)
{
    const auto center = button.rect.center();
    const qreal radius = button.rect.width() * 0.22;
    QPen pen(plan.style.palette.text);
    pen.setWidthF(std::max(plan.borderHairline, 1.2));
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    switch (button.action) {
    case WindowAction::Close:
        painter.drawLine(QPointF(center.x() - radius, center.y() - radius),
                         QPointF(center.x() + radius, center.y() + radius));
        painter.drawLine(QPointF(center.x() + radius, center.y() - radius),
                         QPointF(center.x() - radius, center.y() + radius));
        break;
    case WindowAction::Minimize:
        painter.drawLine(QPointF(center.x() - radius, center.y() + radius * 0.55),
                         QPointF(center.x() + radius, center.y() + radius * 0.55));
        break;
    case WindowAction::Maximize:
        painter.drawRect(QRectF(center.x() - radius, center.y() - radius,
                                radius * 2.0, radius * 2.0));
        break;
    case WindowAction::Restore:
        painter.drawRect(QRectF(center.x() - radius * 0.75, center.y() - radius * 0.35,
                                radius * 1.45, radius * 1.45));
        painter.drawRect(QRectF(center.x() - radius * 0.35, center.y() - radius * 0.75,
                                radius * 1.45, radius * 1.45));
        break;
    }
}

void paintLabel(QPainter &painter,
                const QRectF &rect,
                const QString &text,
                const QColor &color)
{
    painter.setPen(color);
    const QFontMetricsF metrics(painter.font());
    const auto elided = metrics.elidedText(text, Qt::ElideRight,
                                           std::max(0, qRound(rect.width() - 12.0)));
    painter.drawText(rect.adjusted(6.0, 0.0, -6.0, 0.0), Qt::AlignCenter, elided);
}

// Theming v2 material helpers (ADR-0207).
QColor withMaterialOpacity(QColor color, const ChromeMaterial &material)
{
    color.setAlphaF(static_cast<float>(color.alphaF()
                                       * std::clamp(material.opacity, 0.0, 1.0)));
    return color;
}

QColor materialTint(const ChromeMaterial &material)
{
    QColor tint = material.tint;
    if (tint.alphaF() >= 1.0F) {
        tint.setAlphaF(0.35F);
    }
    return tint;
}

// The title row and tab strip fills. A translucent row repaints its rect
// from transparent (inside the frame clip, so corners stay round) instead of
// stacking on the frame fill, which would double the alpha wherever rows
// overlap; the catch light sits directly under the three-row identity
// stripe that paintIdentityFrame lays along the title row's top edge.
void paintMaterialRows(QPainter &painter, const ChromeRenderPlan &plan, qreal frameRadius)
{
    const auto &material = plan.style.material;
    const auto fillRow = [&](const QRectF &rect, const QColor &color) {
        if (material.opacity < 1.0) {
            painter.setCompositionMode(QPainter::CompositionMode_Source);
            painter.fillRect(rect, Qt::transparent);
            painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
            if (material.tint.isValid()) {
                painter.fillRect(rect, materialTint(material));
            }
        }
        painter.fillRect(rect, withMaterialOpacity(color, material));
    };
    fillRow(plan.outerTitleBar, plan.style.palette.surfaceRaised);
    if (plan.tabStrip.isValid() && !plan.tabStrip.isEmpty()) {
        fillRow(plan.tabStrip, plan.style.palette.surface);
    }
    if (material.highlight && plan.outerTitleBar.height() > 4.0) {
        const QColor raised = plan.style.palette.surfaceRaised;
        painter.fillRect(QRectF(plan.outerTitleBar.left() + frameRadius / 2.0,
                                plan.outerTitleBar.top() + 3.0,
                                plan.outerTitleBar.width() - frameRadius, 1.0),
                         QColor(255, 255, 255, qGray(raised.rgb()) < 128 ? 46 : 120));
    }
}

qreal identityFrameThickness(const ChromeRenderPlan &plan)
{
    return plan.containerFocused && !plan.shaded ? std::max(plan.borderHairline * 3.0, 3.0)
                                                 : std::max(plan.borderHairline * 2.0, 2.0);
}

// The rows a title row dropped from the top of the screen occupies: the outer
// frame's top border and the row itself (ADR-0463 hides exactly these).
QRectF droppedRowSpan(const ChromeRenderPlan &plan)
{
    return {plan.outerFrame.left(), plan.outerFrame.top(), plan.outerFrame.width(),
            plan.outerTitleBar.bottom() - plan.outerFrame.top()};
}

// ADR-0464: the outline of a dropped row is the attached outline's part above
// the body turned upside down about the middle of `row`, so the rounded or cut
// corners face the content and the square edge faces the screen edge. A
// split-deck row also gets a rail one frame line thick along the top: it takes
// the place of the body's top edge, which joined the two pieces across the
// gap while the row stood on the frame.
QPainterPath droppedRowOutline(const QPainterPath &attached, const QRectF &row, bool splitDeck,
                               qreal railHeight)
{
    QPainterPath region;
    region.addRect(row);
    const QTransform flip(1.0, 0.0, 0.0, -1.0, 0.0, row.top() + row.bottom());
    QPainterPath outline = flip.map(attached.intersected(region));
    if (splitDeck) {
        QPainterPath rail;
        rail.addRect(QRectF(row.left(), row.top(), row.width(),
                            std::min(railHeight, row.height())));
        outline = outline.united(rail);
    }
    return outline.simplified();
}

// Identity frame, focus glow, title-row stripe, and the keyboard selection
// chip (ADR-0139). Called after the row content so the stripe stays crisp.
// A dropped row's top corners are square (ADR-0464), so its stripe runs the
// full width of each painted piece.
void paintIdentityFrame(QPainter &painter, const ChromeRenderPlan &plan,
                        const QPainterPath &framePath, bool dropped)
{
    painter.setBrush(Qt::NoBrush);
    const qreal frameThickness = identityFrameThickness(plan);
    // The material's border strength scales the identity frame's alpha
    // (ADR-0207); 1.0 keeps the shipped frame.
    QColor frameColor = plan.containerFocused || plan.shaded
        ? plan.identity.border : plan.identity.borderDimmed;
    frameColor.setAlphaF(static_cast<float>(
        frameColor.alphaF() * std::clamp(plan.style.material.border, 0.0, 1.0)));
    painter.setPen(QPen(frameColor, frameThickness));
    painter.drawPath(framePath);
    if (plan.containerFocused && !plan.shaded) {
        auto glowPen = QPen(plan.identity.glow, std::max(frameThickness * 2.0, 6.0));
        glowPen.setJoinStyle(Qt::RoundJoin);
        painter.setPen(glowPen);
        painter.drawPath(framePath);
    }

    if (!plan.shaded) {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.setPen(Qt::NoPen);
        painter.setBrush(plan.identity.border);
        const qreal radius = dropped ? 0.0 : plan.metrics.cornerRadius;
        const QRectF stripe(plan.outerTitleBar.left() + radius, plan.outerTitleBar.top(),
                            plan.outerTitleBar.width() - radius * 2.0,
                            std::min(3.0, plan.outerTitleBar.height()));
        if (plan.style.titleLayout == ContainerTitleLayout::SplitDeck) {
            // ADR-0281: the stripe runs only over the two painted pieces.
            for (const auto &piece : {plan.titleTab, plan.deckPiece}) {
                const QRectF over(std::max(stripe.left(), piece.left() + radius / 2.0),
                                  stripe.top(),
                                  std::min(stripe.right(), piece.right() - radius / 2.0)
                                      - std::max(stripe.left(), piece.left() + radius / 2.0),
                                  stripe.height());
                if (over.width() > 0.0) {
                    painter.drawRect(over);
                }
            }
        } else {
            painter.drawRect(stripe);
        }
        painter.restore();
    }

    if (plan.indexBadgeRect.isValid()) {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(plan.identity.border);
        painter.drawRoundedRect(plan.indexBadgeRect, 9.0, 9.0);
        painter.setPen(plan.identity.indexBadgeInk);
        painter.drawText(plan.indexBadgeRect, Qt::AlignCenter,
                         QString::number(plan.indexBadge));
        painter.restore();
    }
}

// The group-control boxes (maximize/shade/more cluster). Cut-corner chrome
// draws square boxes with a 3 px top-left cut; hit geometry is the same rect.
void paintControls(QPainter &painter, const ChromeRenderPlan &plan,
                   const ChromePaintState &state)
{
    const bool cutCorners = plan.style.material.cutCorners;
    for (const auto &control : plan.controls) {
        const bool highlighted = targetMatchesControl(state.hoveredTarget,
                                                       control.control)
            || targetMatchesControl(state.pressedTarget, control.control);
        painter.setPen(QPen(highlighted ? plan.style.palette.accent
                                       : plan.style.palette.border,
                            plan.borderHairline));
        painter.setBrush(highlighted ? plan.style.palette.surfaceRaised
                                     : plan.style.palette.surface);
        if (cutCorners) {
            // Workshop issue: square boxes with a 3 px top-left cut.
            painter.drawPath(Chamfer::rectPath(control.rect, 3.0));
        } else {
            painter.drawRoundedRect(control.rect, 4.0, 4.0);
        }
        paintContainerControlGlyph(painter, control, plan);
    }
}

// The outline the renderer fills, clips to and strokes.
QPainterPath frameOutline(const ChromeRenderPlan &plan, qreal frameRadius, bool splitDeck,
                          bool dropped)
{
    QPainterPath framePath;
    if (splitDeck) {
        framePath = ChromeSplitDeck::silhouette(plan, frameRadius);
    } else if (plan.style.material.cutCorners && !plan.shaded) {
        framePath = Chamfer::classicFrame(plan, frameRadius);
    } else {
        framePath.addRoundedRect(plan.outerFrame, frameRadius, frameRadius);
    }
    if (dropped) {
        // AGENT-GUARD: every paint of a dropped row is clipped to this outline
        // or skipped, which is what keeps the rows below it untouched. A new
        // unclipped paint step must check `dropped`.
        framePath = droppedRowOutline(framePath, droppedRowSpan(plan), splitDeck,
                                      identityFrameThickness(plan));
    }
    return framePath;
}

// Dividers, the identity frame and the focused-member cue: the strokes that
// ride on the frame and member edges, painted after the row content.
void paintFrameEdges(QPainter &painter, const ChromeRenderPlan &plan,
                     const QPainterPath &framePath, const QPainterPath &paintClip,
                     bool splitDeck, bool dropped)
{
    painter.setClipping(false);
    // Divider visuals intentionally bridge the transparent native-window
    // holes. They are the shared seam between adjacent members, not a fill
    // over either member's decoration or client surface. They separate
    // members below the row, so a dropped row has none.
    if (!dropped) {
        MemberFocus::paintDividers(painter, plan);
    }
    if (splitDeck || dropped) {
        // Elsewhere the image edge clips the outer half of the frame stroke
        // and glow; the gap, and the content under a dropped row, need the
        // same clip or they would be painted into.
        painter.setClipPath(framePath);
    }
    paintIdentityFrame(painter, plan, framePath, dropped);
    if (plan.style.material.pressChrome) {
        Press::paintActiveFrameAccent(painter, plan, framePath, dropped);
    } else if (plan.style.material.inlayChrome) {
        Inlay::paintActiveFrameFillet(painter, plan, framePath, dropped);
    }
    painter.setClipping(false);
    if (dropped) {
        // The focused member cue rings a member, and no member is under a
        // dropped row: the content it hangs over is the member itself.
        return;
    }

    // AGENT-CONTRACT: A focused member cue is clipped to the paintable side
    // of its native frame. This keeps client content and KDecoration pixels
    // transparent while still identifying one tiled member when titles are
    // hidden or visually compressed.
    MemberFocus::paintActiveMemberCues(painter, plan, framePath, paintClip, splitDeck);
}

} // namespace

void ChromeRenderer::paint(QPainter &painter,
                           const ChromeRenderPlan &plan,
                           const ChromePaintState &state)
{
    paint(painter, plan, state, ChromeTitleRowPlacement::Attached);
}

void ChromeRenderer::paint(QPainter &painter,
                           const ChromeRenderPlan &plan,
                           const ChromePaintState &state,
                           ChromeTitleRowPlacement placement)
{
    // A rolled-up container has no body for its row to leave.
    const bool dropped = placement == ChromeTitleRowPlacement::DroppedFromTop && !plan.shaded;
    painter.save();
    // ADR-0457: every row, tab and badge below reads painter.font(); the plan's
    // typeface is the same one the caller measured titles and labels with.
    if (plan.style.typeface.isSet()) {
        painter.setFont(plan.style.typeface.font());
    }
    // AGENT-GUARD: Scene chrome is an ARGB image that can be reused after a
    // reflow. Clear with Source before painting so pixels that become member
    // holes cannot retain an opaque surface from the previous plan.
    painter.setCompositionMode(QPainter::CompositionMode_Source);
    painter.fillRect(dropped ? droppedRowSpan(plan) : plan.outerFrame, Qt::transparent);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setRenderHint(QPainter::Antialiasing, true);
    // Theming v2 material (ADR-0207): the surface carries the document's
    // opacity and optional tint; a square badge style flattens the shaded
    // frame. Defaults reproduce the shipped chrome pixel for pixel.
    const auto &material = plan.style.material;
    const qreal frameRadius = plan.shaded && material.squareBadge
        ? std::min<qreal>(3.0, plan.metrics.cornerRadius) : plan.metrics.cornerRadius;
    // ADR-0281: a split-deck row paints only its title tab and deck; the gap
    // between them stays transparent, and the frame stroke follows the same
    // outline.
    const bool splitDeck = !plan.shaded
        && plan.style.titleLayout == ContainerTitleLayout::SplitDeck;
    const QPainterPath framePath = frameOutline(plan, frameRadius, splitDeck, dropped);
    QPainterPath paintClip = framePath;
    for (const auto &member : plan.members) {
        QPainterPath nativeWindow;
        nativeWindow.addRect(member.windowRect);
        paintClip = paintClip.subtracted(nativeWindow);
    }
    // AGENT-CONTRACT: Every native member frame is a complete transparent
    // hole. The scene item may cover the group's whole outer geometry, but it
    // must never blend over application content or KDecoration pixels.
    painter.setClipPath(paintClip);
    if (material.tint.isValid() && material.opacity < 1.0) {
        painter.fillPath(framePath, materialTint(material));
    }
    painter.fillPath(framePath, withMaterialOpacity(plan.style.palette.surface, material));
    if (splitDeck) {
        ChromeSplitDeck::paint(painter, plan, state);
    } else if (!plan.shaded) {
        paintMaterialRows(painter, plan, frameRadius);
        // AGENT-CONTRACT: containerTitle is the container's own name (ADR-0281:
        // the user's rename, else the default name, never a page title); it
        // paints in the leftover outer-title drag region beside tabs and
        // controls, in muted ink while it is the default. Empty is a silent
        // no-op for callers that pass no name.
        if (!plan.containerTitle.isEmpty() && plan.outerTitleDragRect.width() > 0.0) {
            paintLabel(painter, plan.outerTitleDragRect, plan.containerTitle,
                       plan.containerTitleIsGenerated ? plan.style.palette.textMuted
                                                      : plan.identity.textOnFill);
        }
    }

    if (splitDeck) {
        // The deck painted its cards above.
    } else if (!plan.shaded) {
        for (const auto &tab : plan.tabs) {
            const auto fill = tab.active ? plan.identity.tabTint
                                         : plan.style.palette.surface;
            // An inactive pill is the strip's own surface color: invisible
            // on an opaque strip, and on a translucent one it would only
            // stack alpha, so it is skipped there. The active pill keeps its
            // opaque identity tint.
            if (tab.active || material.opacity >= 1.0) {
                QColor activeOutline = plan.identity.border;
                activeOutline.setAlphaF(0.65f);
                painter.setPen(tab.active && plan.tabs.size() > 1
                                   ? QPen(activeOutline, std::max(plan.borderHairline, 1.0))
                                   : Qt::NoPen);
                painter.setBrush(fill);
                const QRectF pill = tab.rect.adjusted(0.0, 2.0, 0.0, -2.0);
                if (material.cutCorners) {
                    painter.drawPath(Chamfer::rectPath(pill, std::min(5.0, pill.height() / 2.0)));
                } else {
                    painter.drawRoundedRect(pill, 6.0, 6.0);
                }
                if (tab.active && !material.cutCorners) {
                    MemberFocus::paintActiveTabBeacon(painter, plan, tab.rect, 10.0);
                }
            }
            paintLabel(painter, tab.rect, tab.title,
                       tab.active ? plan.identity.textOnFill
                                  : plan.style.palette.textMuted);
            // AGENT-CONTRACT: The active page underline derives from the same
            // identity shades as the frame and stripe (ADR-0139). Keep it
            // inside the tab geometry so native member frames remain
            // transparent and KWin owns focus/input.
            if (tab.active) {
                const qreal inset = std::min(4.0, tab.rect.width() / 4.0);
                const qreal thickness = std::min(3.0, tab.rect.height());
                if (tab.rect.width() > inset * 2.0 && thickness > 0.0) {
                    painter.save();
                    painter.setRenderHint(QPainter::Antialiasing, false);
                    painter.setBrush(plan.identity.border);
                    painter.drawRect(QRectF(tab.rect.left() + inset,
                                           tab.rect.bottom() - thickness,
                                           tab.rect.width() - inset * 2.0,
                                           thickness));
                    painter.restore();
                }
            }
        }
    } else {
        // ADR-0139: the shaded plan's tabs are the badge pills.
        ChromeShadedBadge::paint(painter, plan);
    }

    // AGENT-GUARD: Member title bars are painted by KDecoration. Drawing the
    // plan's locator here duplicates captions and obscures native close,
    // minimize, maximize/restore, and decoration drag handling.
    for (const auto &button : plan.buttons) {
        const bool hovered = targetMatchesButton(state.hoveredTarget, button.action);
        const bool pressed = targetMatchesButton(state.pressedTarget, button.action);
        const bool glyphVisible = button.glyphVisibleWhenIdle || state.controlsHovered
            || hovered || pressed;
        if (plan.style.buttonPainter) {
            // ADR-0264: a named style paints through the decoration painter.
            plan.style.buttonPainter(painter, plan, button, hovered, pressed, glyphVisible);
            continue;
        }
        painter.setPen(QPen(plan.style.palette.border, plan.borderHairline));
        painter.setBrush(button.fillColor);
        if (plan.style.buttonStyle == ButtonStyle::TrafficLights) {
            painter.drawEllipse(button.rect);
        } else {
            painter.drawRoundedRect(button.rect, 3.0, 3.0);
        }
        if (glyphVisible) {
            paintActionGlyph(painter, button, plan);
        }
    }
    paintControls(painter, plan, state);

    paintFrameEdges(painter, plan, framePath, paintClip, splitDeck, dropped);
    painter.restore();
}

} // namespace QindaQt::HybridChrome
