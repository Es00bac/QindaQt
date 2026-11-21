// SPDX-License-Identifier: GPL-3.0-or-later
//
// Whole-container maximize for HybridContainerPlacementController: maximize,
// restore, following the maximize area, and leaving maximize implicitly by
// moving, resizing, or dragging a rolled-up strip (ADR-0282).
//
// AGENT-NOTE: a further translation unit of the same class, split out of
// hybridcontainerplacement.cpp (at its shape limit) the same way
// hybridcontainershade.cpp and hybridcontainerrescue.cpp are. The state it
// owns is m_maximizeRestoreFrames; the drag bookkeeping it touches
// (m_moveDrags, FrameDrag::resumeMaximizeRestore) is shared with the move and
// resize state machines in hybridcontainerplacement.cpp.

#include "hybridcontainerplacement.h"

#include <QtMath>
#include <qindaqt/window_management/command.h>

#include <algorithm>
#include <utility>

namespace QindaQt::Compositor::KWinIntegration {
namespace {

// Where a maximized container lands when a title drag pulls it out of
// maximize: its restore size, keeping the press point at the same fraction
// of the title width and the title row at the same height, the way every
// other desktop "drag to unmaximize" works. A press that is not on the
// maximized frame at all (no pointer position, e.g. an injected intent) centers
// the restored frame horizontally instead of flinging it to the press point.
[[nodiscard]] QRect restoredFrameUnderPress(const QRect &maximized,
                                            const QSize &restoreSize,
                                            const QPointF &press)
{
    if (!QRectF(maximized).contains(press)) {
        return QRect(QPoint(maximized.x() + (maximized.width() - restoreSize.width()) / 2,
                            maximized.y()),
                     restoreSize);
    }
    const qreal fraction = maximized.width() > 0
        ? std::clamp((press.x() - maximized.x()) / qreal(maximized.width()), 0.0, 1.0)
        : 0.5;
    return QRect(QPoint(qRound(press.x() - fraction * restoreSize.width()), maximized.y()),
                 restoreSize);
}

} // namespace

std::optional<QRect> HybridContainerPlacementController::maximizedFrame(
    const QString &containerId) const
{
    return maximizedFrameFor(containerId, m_maximizeFractions.value(containerId, 1.0));
}

std::optional<QRect> HybridContainerPlacementController::maximizedFrameFor(
    const QString &containerId, double fraction) const
{
    auto frame = WindowManagement::regionalFrame(
        m_workArea ? m_workArea(containerId) : QRect{},
        WindowManagement::insetRegion(fraction));
    // AGENT-GUARD (ADR-0463): only a full maximize hides its title row. An
    // inset maximize floats inside the work area, where rows above the frame
    // would be an unreachable title in plain sight rather than a hidden one.
    if (frame && fraction == 1.0 && m_maximizedTitleOffset > 0) {
        frame->setTop(frame->top() - m_maximizedTitleOffset);
    }
    return frame;
}

void HybridContainerPlacementController::setMaximizedTitleOffset(int offset) noexcept
{
    m_maximizedTitleOffset = std::max(0, offset);
}

int HybridContainerPlacementController::maximizedTitleOffset(
    const QString &containerId) const noexcept
{
    return m_maximizedTitleOffset > 0 && isMaximized(containerId) && !isShaded(containerId)
            && m_maximizeFractions.value(containerId, 1.0) == 1.0
        ? m_maximizedTitleOffset : 0;
}

bool HybridContainerPlacementController::maximize(
    const QString &containerId, QString *error)
{
    return maximizeFraction(containerId,1.0,error);
}

bool HybridContainerPlacementController::maximizeFraction(
    const QString &containerId, double fraction, QString *error)
{
    const auto target=maximizedFrameFor(containerId,fraction);
    const auto current=m_layout ? m_layout(containerId) : std::nullopt;
    if(!target || !current || isShaded(containerId)
        || m_moveDrags.contains(containerId) || m_resizeDrags.contains(containerId)) {
        assignError(error,QStringLiteral("container cannot be maximized in its current placement state"));
        return false;
    }
    const bool wasMaximized=isMaximized(containerId);
    const auto oldFraction=m_maximizeFractions.value(containerId,1.0);
    if(wasMaximized && oldFraction==fraction && current->outerFrame==*target) return true;
    if(!wasMaximized) m_maximizeRestoreFrames.insert(containerId,current->outerFrame);
    m_maximizeFractions.insert(containerId,fraction);
    if(!reflow(containerId,*target,error)) {
        if(wasMaximized) m_maximizeFractions.insert(containerId,oldFraction);
        else { m_maximizeRestoreFrames.remove(containerId); m_maximizeFractions.remove(containerId); }
        return false;
    }
    return true;
}

bool HybridContainerPlacementController::placeFrame(
    const QString &containerId, const QRect &frame, QString *error)
{
    if(!frame.isValid() || isShaded(containerId) || m_moveDrags.contains(containerId)
        || m_resizeDrags.contains(containerId)) {
        assignError(error,QStringLiteral("container cannot be placed in its current state"));
        return false;
    }
    const auto restore=m_maximizeRestoreFrames.take(containerId);
    const auto fraction=m_maximizeFractions.take(containerId);
    if(!reflow(containerId,frame,error)) {
        if(restore.isValid()) { m_maximizeRestoreFrames.insert(containerId,restore); m_maximizeFractions.insert(containerId,fraction); }
        return false;
    }
    return true;
}

bool HybridContainerPlacementController::restore(
    const QString &containerId, QString *error)
{
    const auto found = m_maximizeRestoreFrames.constFind(containerId);
    if (found == m_maximizeRestoreFrames.cend()) {
        assignError(error, QStringLiteral("container has no maximize restore frame"));
        return false;
    }
    const auto frame = *found;
    const auto fraction = m_maximizeFractions.value(containerId,1.0);
    // AGENT-GUARD: a rolled-up container's members are never reflowed
    // (ADR-0099). Restoring while rolled up only re-targets the unroll: the
    // strip moves to the restore position and unshade() brings back the
    // restore size there.
    if (const auto strip = m_shadeStripFrames.find(containerId);
        strip != m_shadeStripFrames.end()) {
        m_maximizeRestoreFrames.remove(containerId);
        m_maximizeFractions.remove(containerId);
        strip->moveTopLeft(frame.topLeft());
        m_shadeRestoreSizes.insert(containerId, frame.size());
        if (m_changed) {
            m_changed();
        }
        return true;
    }
    m_maximizeRestoreFrames.erase(found);
    m_maximizeFractions.remove(containerId);
    if (!reflow(containerId, frame, error)) {
        m_maximizeRestoreFrames.insert(containerId, frame);
        m_maximizeFractions.insert(containerId,fraction);
        return false;
    }
    return true;
}

QStringList HybridContainerPlacementController::refreshMaximizedAreas()
{
    QStringList failures;
    auto containerIds = m_maximizeRestoreFrames.keys();
    containerIds.sort();
    for (const auto &containerId : std::as_const(containerIds)) {
        // A rolled-up maximized container is never reflowed while rolled up;
        // unshade() re-resolves the maximize area when it unrolls.
        if (isShaded(containerId)) {
            continue;
        }
        const auto current = m_layout ? m_layout(containerId) : std::nullopt;
        const auto workArea = maximizedFrame(containerId).value_or(QRect{});
        if (!current || !workArea.isValid()) {
            failures.append(QStringLiteral("container '%1' has no valid maximize area")
                                .arg(containerId));
            continue;
        }
        if (current->outerFrame == workArea) {
            continue;
        }
        QString error;
        if (!reflow(containerId, workArea, &error)) {
            failures.append(QStringLiteral("container '%1': %2")
                                .arg(containerId, error));
        }
    }
    return failures;
}

DirectInteractionResult HybridContainerPlacementController::beginMaximizedMove(
    const QString &containerId, const HybridInput::InteractionIntent &intent)
{
    const auto current = m_layout ? m_layout(containerId) : std::nullopt;
    const auto restoreFrame = m_maximizeRestoreFrames.value(containerId);
    const auto fraction=m_maximizeFractions.value(containerId,1.0);
    if (!container(containerId) || !current || !current->outerFrame.isValid()
        || !restoreFrame.isValid()) {
        m_refusedGestures.insert(containerId);
        return DirectInteractionResult::rejected(
            QStringLiteral("maximized container has no placement to restore"));
    }
    // AGENT-GUARD: this used to refuse the whole gesture ("restore a
    // maximized container before moving it"), silently. A maximized group
    // then could not be moved -- nor rolled up -- by any pointer gesture,
    // which users read as a container that had stopped working (ADR-0282).
    const QRect maximized = current->outerFrame;
    // ADR-0463: with the title row hidden above the maximize area the press
    // landed on the row dropped down over the content, so the restored row
    // starts where that one is painted, not at the frame's own top.
    const QRect baseline = restoredFrameUnderPress(
        maximized.adjusted(0, maximizedTitleOffset(containerId), 0, 0),
        restoreFrame.size(), intent.position - intent.delta);
    const QRect applied = baseline.translated(qRound(intent.delta.x()),
                                              qRound(intent.delta.y()));
    m_moveDrags.remove(containerId);
    m_maximizeRestoreFrames.remove(containerId);
    m_maximizeFractions.remove(containerId);
    QString error;
    if (!reflow(containerId, applied, &error)) {
        m_maximizeRestoreFrames.insert(containerId, restoreFrame);
        m_maximizeFractions.insert(containerId,fraction);
        m_refusedGestures.insert(containerId);
        return DirectInteractionResult::rejected(std::move(error));
    }
    m_moveDrags.insert(containerId, FrameDrag{.baseline = baseline,
                                              .applied = applied,
                                              .edges = {},
                                              .resumeMaximizeRestore = restoreFrame,
                                              .cancelFrame = maximized,
                                              .resumeMaximizeFraction = fraction});
    return DirectInteractionResult::handled();
}

DirectInteractionResult HybridContainerPlacementController::cancelMaximizedDrag(
    const QString &containerId, const FrameDrag &drag)
{
    // The caller already erased the drag. Reinstate maximize first so a
    // failed reflow still leaves the container reporting the state its frame
    // is closest to, and a later work-area refresh can retry the fit.
    m_maximizeRestoreFrames.insert(containerId, *drag.resumeMaximizeRestore);
    m_maximizeFractions.insert(containerId,drag.resumeMaximizeFraction);
    const auto workArea = maximizedFrame(containerId).value_or(QRect{});
    const QRect target = workArea.isValid() ? workArea : drag.cancelFrame;
    QString error;
    if (drag.applied != target && !reflow(containerId, target, &error)) {
        return DirectInteractionResult::rejected(std::move(error));
    }
    return DirectInteractionResult::handled();
}

} // namespace QindaQt::Compositor::KWinIntegration
