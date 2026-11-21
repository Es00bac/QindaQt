// SPDX-License-Identifier: GPL-3.0-or-later
#include "kwinhybridsession.h"

#include "containerlifetimeledger.h"

#include "hybridchromedragtranslator.h"
#include "hybridchromepointerrouter.h"
#include "hybridcontainerplacement.h"
#include "hybridgroupedgeometryreconciler.h"
#include "hybridiconifycontroller.h"
#include "hybridinteractionruntime.h"
#include "kwinchromemanager.h"
#include "kwindockpreview.h"
#include "kwinhybridgroupstacking.h"
#include "kwinhybridscene.h"
#include "kwininteractionfilter.h"
#include "kwininteractiontargetresolver.h"
#include "kwinmemberpolicy.h"
#include "managedwindowregistry.h"
#include "hybridstackingorder.h"

#include <core/output.h>
#include <window.h>
#include <workspace.h>

#include <QSet>

namespace QindaQt::Compositor::KWinIntegration {
namespace {

void warnRuntimeFailure(QLatin1StringView operation,
                        const HybridRuntimeResult &result)
{
    if (result.status == HybridRuntimeStatus::Rejected
        || result.status == HybridRuntimeStatus::Unsupported
        || result.status == HybridRuntimeStatus::NeedsGeometry) {
        qWarning("QindaQt Hybrid %s failed: %s",
                 qPrintable(QString(operation)), qPrintable(result.message));
    }
}

QString firstWindowId(const Core::LayoutNode &root)
{
    const auto *node = &root;
    while (node->isSplit()) {
        node = node->firstChild();
    }
    return node->windowId();
}

QString activeRepresentative(const Core::WindowContainer &container)
{
    const auto *page = container.page(container.activePageId());
    return page ? firstWindowId(page->root()) : QString{};
}

void collectPageWindowIds(const Core::LayoutNode &node, QStringList *windowIds)
{
    if (node.isLeaf()) {
        windowIds->append(node.windowId());
        return;
    }
    collectPageWindowIds(*node.firstChild(), windowIds);
    collectPageWindowIds(*node.secondChild(), windowIds);
}

} // namespace

qreal KWinHybridSession::containerScale(const QString &containerId) const
{
    const auto *container = m_runtime->topology().container(containerId);
    auto *window = container
        ? m_registry.window(activeRepresentative(*container)) : nullptr;
    return window && window->output() ? window->output()->scale() : 1.0;
}

QRect KWinHybridSession::workArea(const QString &containerId) const
{
    const auto *container = m_runtime->topology().container(containerId);
    auto *window = container
        ? m_registry.window(activeRepresentative(*container)) : nullptr;
    if (!window) {
        return {};
    }
    return KWin::workspace()->clientArea(KWin::MaximizeArea, window)
        .toAlignedRect();
}

QStringList KWinHybridSession::containerStackingOrder() const
{
    QHash<QString, QString> activeMemberOwners;
    const auto containerIds = m_runtime->topology().containerIds();
    for (const auto &containerId : containerIds) {
        const auto layout = m_sceneFactory->committedLayout(containerId);
        if (!layout) {
            continue;
        }
        for (auto member = layout->activePage.members.cbegin();
             member != layout->activePage.members.cend(); ++member) {
            activeMemberOwners.insert(member.key(), containerId);
        }
    }
    QStringList windowsBottomToTop;
    for (auto *window : KWin::workspace()->stackingOrder()) {
        windowsBottomToTop.append(m_registry.windowId(window));
    }
    return topmostActiveMemberContainerOrder(
        windowsBottomToTop, activeMemberOwners, containerIds);
}

std::optional<QRectF> KWinHybridSession::dockTargetFrame(
    const HybridInput::DockTarget &target) const
{
    if (!target.containerId.isEmpty()) {
        const auto layout = m_sceneFactory->committedLayout(target.containerId);
        if (!layout) {
            return std::nullopt;
        }
        if (target.zone != HybridInput::DockZone::Tab) {
            if (target.memberId.isEmpty()) {
                // Container-edge drop: preview half of the whole content area.
                return QRectF(layout->activePage.contentFrame);
            }
            const auto member = layout->activePage.members.constFind(target.memberId);
            if (member != layout->activePage.members.cend()) {
                return QRectF(member->windowFrame);
            }
        }
        // ADR-0463: preview the visible frame, not a hidden title row.
        return QRectF(layout->outerFrame).adjusted(
            0.0, m_placement ? m_placement->maximizedTitleOffset(target.containerId) : 0.0,
            0.0, 0.0);
    }
    const auto frame = m_registry.targetFrame(target.memberId);
    return frame.isValid() ? std::optional<QRectF>(frame) : std::nullopt;
}

void KWinHybridSession::initializeGroupedGeometryReconciliation()
{
    m_groupedGeometryReconciler =
        std::make_unique<HybridGroupedGeometryReconciler>(
            [this] {
                QVector<GroupedWindowGeometry> result;
                QSet<QString> focusOwners;
                if (m_memberPolicy) {
                    for (const auto &state : m_memberPolicy->focusStates()) {
                        focusOwners.insert(state.windowId);
                    }
                }
                for (const auto &windowId : m_registry.windowIds()) {
                    auto *const window = m_registry.window(windowId);
                    if (!window) {
                        continue;
                    }
                    const auto owner = m_registry.owner(windowId);
                    result.append({.windowId = windowId,
                                   .containerId = owner,
                                   .requestedFrame = window->moveResizeGeometry(),
                                   .targetFrame = m_registry.targetFrame(windowId),
                                   .nativeFrameOverride =
                                       m_minimizedContainers.contains(owner)
                                       || (m_placement
                                           && m_placement->isMaximized(owner))
                                       || focusOwners.contains(windowId)});
                }
                return result;
            },
            [this](const QString &windowId, const QRectF &target, QString *error) {
                auto *const window = m_registry.window(windowId);
                if (!window || m_registry.owner(windowId).isEmpty()) {
                    if (error) {
                        *error = QStringLiteral("owned window disappeared");
                    }
                    return false;
                }
                window->moveResize(target);
                if (window->moveResizeGeometry() != target) {
                    if (error) {
                        *error = QStringLiteral("KWin did not accept the target frame");
                    }
                    return false;
                }
                return true;
            });
}

void KWinHybridSession::reconcileWorkAreaGeometry()
{
    if (m_shutdown) {
        return;
    }
    // ADR-0384: forget containers that dissolved since the last publication
    // before refreshing maximize areas, which would otherwise fail for them.
    if (m_runtime) {
        m_containerLedger->reconcile(m_runtime->topology().containerIds());
    }
    if (m_placement) {
        for (const auto &failure : m_placement->refreshMaximizedAreas()) {
            qWarning("QindaQt Hybrid maximize-area refresh failed: %s",
                     qPrintable(failure));
        }
        // AGENT-GUARD: must run before the grouped reconciler below, which
        // reasserts each container's committed target frames. Removing an
        // output leaves any container that lived on it entirely outside every
        // work area, and refreshMaximizedAreas() only re-fits maximized ones,
        // so the stale plan used to survive here and be re-applied -- undoing
        // even a manual KWin-level move of a member. The container's title bar
        // is off-screen too, so the user cannot drag it back.
        for (const auto &failure : m_placement->refreshStrandedContainers()) {
            qWarning("QindaQt Hybrid stranded-container reflow failed: %s",
                     qPrintable(failure));
        }
    }
    // KWin constrains every ordinary client separately after a strut change.
    // Reassert the container solver's target frames only after maximized groups
    // have published their new area-dependent layout.
    if (m_groupedGeometryReconciler) {
        for (const auto &failure : m_groupedGeometryReconciler->reconcile()) {
            qWarning("QindaQt Hybrid grouped geometry reconciliation failed: %s",
                     qPrintable(failure));
        }
    }
    // ADR-0384: last, after every frame Hybrid re-applies: nothing may stay
    // on an output that is gone.
    rescueStrandedWindows();
    synchronizeMinimizedGather();
    synchronizeChrome();
}

// Composes the exact-chord target resolver: chrome hits, live-stack chrome
// exposure, the container-edge band, tab-drag exclusions, and (ADR-0203) the
// iconified chips that stand in for their hidden windows as drag sources.
void KWinHybridSession::initializeTargetResolver()
{
    m_targetResolver = std::make_unique<KWinInteractionTargetResolver>(
        m_registry, m_chromeManager.get(),
        [this](const QString &containerId,
               const QPointF &position,
               const QSet<QString> &excludedWindowIds) {
            return m_groupStacking
                && m_groupStacking->chromeExposedAt(
                    containerId, position, excludedWindowIds);
        },
        [this](const QString &containerId) -> std::optional<QRectF> {
            const auto layout = m_sceneFactory->committedLayout(containerId);
            if (!layout) {
                return std::nullopt;
            }
            return QRectF(layout->activePage.contentFrame);
        },
        [this](const QString &containerId, const QString &pageId) -> QStringList {
            const auto *container = m_runtime->topology().container(containerId);
            const auto *page = container ? container->page(pageId) : nullptr;
            if (!page) {
                return {};
            }
            QStringList members;
            collectPageWindowIds(page->root(), &members);
            return members;
        },
        [this](const QPointF &position) { return iconChipSourceAt(position); });
}

void KWinHybridSession::dispatchIntent(const HybridInput::InteractionIntent &intent)
{
    if (!ready()) {
        return;
    }
    if (intent.kind == HybridInput::InteractionKind::MemberDock && m_iconify
        && m_iconify->isIconified(intent.source.memberId)) {
        // ADR-0203: a chip is a legal exact-chord dock source. A valid drop
        // un-iconifies first (the window becomes a real client at its
        // restore size) and then hands the window to the ordinary docking
        // runtime; a drop outside every target leaves the chip at the drop
        // point; Escape leaves it where it was.
        if (intent.phase == HybridInput::IntentPhase::Cancel) {
            m_dockPreview->clear();
            return;
        }
        if (intent.phase == HybridInput::IntentPhase::Commit && !intent.target.isValid()) {
            const auto record = m_iconify->record(intent.source.memberId);
            QString error;
            if (record
                && !m_iconify->relocateChip(intent.source.memberId,
                                            record->chipFrame.topLeft() + intent.delta,
                                            iconChipBounds(intent.source.memberId), &error)) {
                qWarning("QindaQt chip drop could not move the chip: %s", qPrintable(error));
            }
            if (!publishIconChip(intent.source.memberId, &error)) {
                qWarning("QindaQt chip drop could not republish the chip: %s",
                         qPrintable(error));
            }
            m_dockPreview->clear();
            Q_EMIT shellVisibilityStateChanged();
            return;
        }
        if (intent.phase == HybridInput::IntentPhase::Commit) {
            QString error;
            if (!restoreIconifiedWindow(intent.source.memberId, false, &error)) {
                qWarning("QindaQt chip drop could not unroll '%s': %s",
                         qPrintable(intent.source.memberId), qPrintable(error));
                m_dockPreview->clear();
                return;
            }
        }
    }
    if (intent.phase == HybridInput::IntentPhase::Begin
        && (intent.kind == HybridInput::InteractionKind::ContainerMove
            || intent.kind == HybridInput::InteractionKind::ContainerResize
            || intent.kind == HybridInput::InteractionKind::DividerResize)) {
        // AGENT-GUARD (ADR-0282): a geometry gesture reflows every member, so
        // a zoomed member (focus presentation) must be restored before the
        // first reflow, not at Commit: restoring then replays the pre-drag
        // baseline frames over the moved layout. The modifier chords can start
        // these gestures on a zoomed member, whose group chrome is hidden.
        QString error;
        if (!restoreMemberFocusForContainerAction(intent.source.containerId, &error)) {
            qWarning("QindaQt Hybrid gesture could not leave member focus: %s",
                     qPrintable(error));
            if (m_inputFilter) {
                m_inputFilter->cancel();
            }
            return;
        }
    }
    if (intent.phase == HybridInput::IntentPhase::Commit) {
        QString error;
        if (!restoreMemberFocusForInteraction(&error)) {
            qWarning("QindaQt Hybrid interaction could not leave member focus: %s",
                     qPrintable(error));
            // AGENT-GUARD (ADR-0282): the input layer has already ended its
            // grab, so this gesture must still end in placement/runtime. A
            // Commit that simply returned here left the container's move or
            // resize baseline behind, and before placement learned to
            // supersede it every later drag of that container was refused.
            // Deliver the end as a Cancel: the gesture is undone, not lost.
            auto cancelled = intent;
            cancelled.phase = HybridInput::IntentPhase::Cancel;
            cancelled.target = {};
            warnRuntimeFailure(QLatin1StringView("interaction cancel"),
                               m_runtime->handleIntent(cancelled));
            if (m_dockPreview) {
                m_dockPreview->clear();
            }
            return;
        }
    }
    const auto result = m_runtime->handleIntent(intent);
    warnRuntimeFailure(QLatin1StringView("interaction"), result);
    if (intent.phase == HybridInput::IntentPhase::Commit
        || intent.phase == HybridInput::IntentPhase::Cancel) {
        m_dockPreview->clear();
    }
    if (result.topologyChanged()) {
        synchronizeChrome();
    }
}

void KWinHybridSession::dispatchChromePointerDecision(
    const ChromePointerDecision &decision)
{
    if (!ready()) {
        return;
    }
    if (decision.hoverChanged) {
        m_chromeManager->setPointerHover(decision.hovered);
    }
    for (const auto &containerId : decision.containerRaiseRequests) {
        // AGENT-GUARD: raiseContainer's default activation targets the
        // group's activation representative, which for a shaded container is
        // the content-preserving anchor -- genuinely Window::isHidden() by
        // design, not "a real client" the way its own AGENT-CONTRACT assumes.
        // Activating it anyway (observed via a live nested run) unhid and
        // natively detached the other, plain-hidden member as a side effect.
        // A shaded strip's press still needs the real z-order raise (an
        // occluded strip must come to front), just never the activation.
        const auto raiseActivation = m_placement && m_placement->isShaded(containerId)
            ? RaiseActivation::RaiseOnly
            : RaiseActivation::ActivateRepresentative;
        QString error;
        if (!m_groupStacking->raiseContainer(containerId, raiseActivation, &error)) {
            m_lastGroupStackingFailure = error;
            qWarning("QindaQt Hybrid group raise failed: %s", qPrintable(error));
            // The pointer router captured this press before requesting the
            // raise. Revoke the entire publication and grab before returning;
            // otherwise held-button motion can begin a stale same-ID drag.
            invalidateChromePublication();
            return;
        }
    }
    for (const auto &activation : decision.activations) {
        if (!m_chromeManager->dispatchPointerActivation(activation)) {
            qWarning("QindaQt ignored a stale shared-chrome activation");
        }
    }
    for (const auto &drag : decision.drags) {
        handleChromeDrag(drag.containerId, drag.event);
    }
    for (const auto &request : decision.contextMenus) {
        showGroupContextMenu(request.containerId, request.globalPosition);
    }
    for (const auto &request : decision.shadeRequests) {
        applyWheelShade(request.containerId, request.shade);
    }
    for (const auto &containerId : decision.titleDoubleClicks) {
        applyTitleDoubleClick(containerId);
    }
    for (const auto &request : decision.tabSteps) {
        // ADR-0281: activates the neighbouring page through the same path as
        // a tab click; a step past either end is a silent no-op.
        (void)m_chromeManager->dispatchTabStep(request.containerId, request.step);
    }
}

void KWinHybridSession::applyTitleDoubleClick(const QString &containerId)
{
    switch (m_chromeStyle.titleDoubleClick) {
    case HybridChrome::TitleDoubleClickAction::None:
        return;
    case HybridChrome::TitleDoubleClickAction::RollUp:
        applyWheelShade(containerId, true);
        return;
    case HybridChrome::TitleDoubleClickAction::Minimize:
        handleWindowAction(containerId, HybridChrome::WindowAction::Minimize);
        return;
    case HybridChrome::TitleDoubleClickAction::Maximize:
        handleWindowAction(containerId, isContainerMaximized(containerId)
                                            ? HybridChrome::WindowAction::Restore
                                            : HybridChrome::WindowAction::Maximize);
        return;
    }
}

void KWinHybridSession::handleChromeDrag(
    const QString &containerId,
    const HybridChrome::ChromeDragEvent &event)
{
    if (!ready()) {
        return;
    }
    if (event.target.kind == HybridChrome::HitKind::OuterResize) {
        QString error;
        if (!m_placement->handleOuterResize(containerId, event, &error)) {
            qWarning("QindaQt Hybrid outer resize failed: %s", qPrintable(error));
        }
        return;
    }
    QString error;
    const auto intent = m_dragTranslator->translate(
        m_runtime->topology(), containerId, event, &error);
    if (!intent) {
        qWarning("QindaQt Hybrid chrome drag could not be translated: %s",
                 qPrintable(error));
        return;
    }
    dispatchIntent(*intent);
}

void KWinHybridSession::handleTabActivation(
    const QString &containerId, const QString &pageId)
{
    if (!ready()) {
        return;
    }
    QString error;
    if (!restoreMemberFocusForInteraction(&error)) {
        qWarning("QindaQt Hybrid tab activation could not leave member focus: %s",
                 qPrintable(error));
        return;
    }
    const auto result = m_runtime->activatePage(containerId, pageId);
    warnRuntimeFailure(QLatin1StringView("tab activation"), result);
    if (result.topologyChanged()) {
        synchronizeChrome();
    }
}

} // namespace QindaQt::Compositor::KWinIntegration
