// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindadecoration.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationButtonGroup>

#include <QRegion>

namespace QindaQt::Decoration {

void QindaDecoration::updateGeometry()
{
    const bool maximized = window()->isMaximized();
    // AGENT-CONTRACT: The compositor's member policy owns this process-local
    // marker (qindaqtContainerMember). Grouped members expose no resize grip
    // because their frames change only through container reflow; the veto in
    // KWinMemberPolicyManager is the enforcement side of the same contract.
    const bool member = containerMember();
    const auto chrome = chromeState();
    // Grouped leaves keep a native handlebar for ordinary detach and
    // per-window controls (ADR-0131): tall enough to grab, never a full title.
    // A window's title follows its button style and height option (ADR-0264).
    const qreal titleHeight = member ? DecorationMemberHandleHeight
                                     : decorationTitleHeight(chrome);
    // AGENT-CONTRACT (ADR-0463): a maximized window whose title bar is
    // auto-hidden reserves no border, so the client fills the maximize area.
    // The compositor (KWinWindowTitleOverlay) reads qindaqtTitleOverlayHeight
    // to know the bar it must paint over the client by calling paint(), and
    // sets qindaqtTitleOverlayRevealed while that bar is shown. KWin itself
    // neither paints nor routes input to a decoration without borders.
    const bool overlay = maximized && !member && chrome.maximizedTitleAutoHide;
    const bool overlayRevealed = overlay && property("qindaqtTitleOverlayRevealed").toBool();
    const QVariant overlayHeight = overlay ? QVariant(titleHeight) : QVariant();
    if (property("qindaqtTitleOverlayHeight") != overlayHeight) {
        // Before setBorders(): its bordersChanged is what the compositor
        // observes, and this value must already be current then.
        setProperty("qindaqtTitleOverlayHeight", overlayHeight);
    }
    setBorders(maximized ? QMarginsF(0.0, overlay ? 0.0 : titleHeight, 0.0, 0.0)
                         : QMarginsF(1.0, titleHeight, 1.0, 1.0));
    setResizeOnlyBorders(decorationResizeOnlyBorders(maximized, member));
    setBorderRadius(KDecoration3::BorderRadius(
        maximized ? 0.0
                  : member ? (chrome.chamfered() ? 0.0 : DecorationMemberCornerRadius)
                           : decorationFrameRadius(chrome, false)));
    // A translucent title material asks the compositor to blur what shows
    // through it (ADR-0207); opaque documents keep an empty region.
    setBlurRegion(!member && !overlay && chrome.titleBlur && chrome.titleOpacity < 1.0
                      ? QRegion(QRect(0, 0, qRound(size().width()), qRound(titleHeight)))
                      : QRegion());

    if (member) {
        setProperty("qindaqtTransparentDecorationRegion", QRegion{});
        const bool right = effectiveButtonSide(chrome)
            == DecorationButtonSide::Right;
        const DecorationMemberHandleLayout layout = layoutMemberHandle(chrome, size());
        // AGENT-GUARD: expose only the shared button-free rectangle as native
        // title drag; widening this reintroduces control/drag overlap.
        setTitleBar(layout.dragRegion);
        auto *stoplights = right ? m_rightButtons : m_leftButtons;
        auto *more = right ? m_leftButtons : m_rightButtons;
        const QSizeF cell(DecorationMiniButtonCell, DecorationMiniButtonCell);
        for (auto *group : {stoplights, more}) {
            if (group == nullptr) {
                continue;
            }
            group->setSpacing(DecorationMiniButtonSpacing);
            for (auto *button : group->buttons()) {
                button->setGeometry(QRectF(QPointF(0.0, 0.0), cell));
            }
        }
        QRectF stoplightBounds;
        QRectF moreBounds;
        for (const auto &button : layout.buttons) {
            if (button.kind == DecorationButtonKind::More) {
                moreBounds = button.geometry;
            } else {
                stoplightBounds = stoplightBounds.isNull()
                    ? button.geometry : stoplightBounds.united(button.geometry);
            }
        }
        // Live groups skip unavailable actions. Align the smaller group to the
        // shared cluster edge while retaining the conservative clear region.
        if (stoplights != nullptr) {
            stoplights->setPos(right
                ? QPointF(stoplightBounds.right()
                              - stoplights->geometry().width(),
                          stoplightBounds.top())
                : stoplightBounds.topLeft());
        }
        if (more != nullptr) {
            more->setPos(moreBounds.topLeft());
        }
        updateVisualStyle();
        return;
    }

    // AGENT-CONTRACT: the patched KWin 6.6.6 input shape subtracts this
    // region when titleBarChanged fires. The same painter calculation sets
    // both the visible tab edge and the click-through area beside it.
    const auto frame = frameState();
    const qreal tabWidth = decorationTitleTabWidth(chrome, frame);
    setProperty("qindaqtTransparentDecorationRegion",
                overlay ? QRegion() : decorationTransparentTitleRegion(chrome, frame));
    // AGENT-GUARD (ADR-0463): a hidden bar has no title rectangle. The
    // compositor's wheel roll-up and touch pick-up read titleBar(); leaving
    // it in place would let a wheel over the client's own top rows roll the
    // window up.
    setTitleBar(overlay && !overlayRevealed ? QRectF()
                                             : QRectF(0.0, 0.0, tabWidth, titleHeight));

    // Button geometry comes from the shared painter's layout so the preview
    // and the live decoration place every cluster identically (ADR-0129).
    const auto layout = layoutDecorationButtons(chrome, size());
    auto *group = m_leftButtons != nullptr ? m_leftButtons : m_rightButtons;
    if (group != nullptr && !layout.isEmpty()) {
        const QSizeF extent = layout.constFirst().geometry.size();
        // The layout's own gap and edge inset (ADR-0264), so the live group
        // sits exactly where the Settings preview draws it.
        group->setSpacing(layout.size() > 1
                              ? layout.at(1).geometry.left() - layout.at(0).geometry.right()
                              : 0.0);
        for (auto *button : group->buttons()) {
            button->setGeometry(QRectF(QPointF(0.0, 0.0), extent));
        }
        if (group == m_rightButtons) {
            // The live group width skips hidden actions, so the cluster stays
            // flush with the right inset.
            const qreal inset = size().width() - layout.constLast().geometry.right();
            group->setPos(QPointF(size().width() - group->geometry().width() - inset,
                                  layout.constFirst().geometry.top()));
        } else {
            group->setPos(layout.constFirst().geometry.topLeft());
        }
    }
    updateVisualStyle();
}

} // namespace QindaQt::Decoration
