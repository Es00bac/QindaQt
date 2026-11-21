// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "hybridchrometouchpolicy.h"
#include "qindaqt/hybrid_chrome/chrometypes.h"
#include "qindaqt/hybrid_input/interactiontypes.h"
#include "qindaqt/compositor/containerappearance.h"
#include "qindaqt/compositor/shellwindowactions.h"
#include "hybridchromeplanbuilder.h"
#include "hybridcontainerappearance.h"
#include "containeridentityprojection.h"
#include "hybridshadecontroller.h"
#include "hybridtaskidentitypolicy.h"
#include "windowmanagementconfig.h"
#include <qindaqt/window_management/controller.h>

#include <QObject>
#include <QPalette>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QHash>
#include <QPointF>
#include <QRectF>
#include <QSet>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

class QMenu;

namespace KWin {
class Window;
}

namespace QindaQt::WorkspacesApps { class DesktopApplications; }

namespace QindaQt::HybridInput {
class InteractionController;
}

namespace QindaQt::Compositor::KWinIntegration {

class HybridChromeDragTranslator;
class HybridChromeAccessibilityRegistry;
class HybridChromePointerRouter;
class HybridChromeSyncScheduler;
struct ChromePointerDecision;
class ContainerClosePrompt;
enum class ContainerCloseDecision;
class HybridContainerPlacementController;
class HybridGroupedGeometryReconciler;
class HybridIconChipRouter;
class HybridIconifyController;
class HybridIconifyPlatform;
struct IconChipDrag;
struct IconChipPointerDecision;
struct IconChipPointerHit;
class HybridInteractionRuntime;
class HybridShortcutManager;
enum class HybridSemanticCommand;
struct HybridSemanticRequest;
class KWinChromeManager;
class KWinChromeSceneLifecycle;
class KWinDockPreview;
class KWinGroupContextMenu;
class KWinGroupContextManager;
class KWinHybridSceneFactory;
class KWinSemanticWindowPlacement;
class KWinHybridGroupStacking;
class KWinIconChipPresenter;
class KWinMaximizedTitleReveal;
class KWinMinimizedGatherPager;
class MinimizedGatherPagerRouter;
struct MinimizedPagerHit;
class KWinInteractionFilter;
class KWinInteractionTargetResolver;
class KWinMemberPolicyManager;
enum class NativeQuickTileEdge;
class KWinTaskIdentityManager;
class KWinWorkspaceUiPort;
class KWinWorkspaceController;
class KWinTransientManager;
class ManagedWindowRegistry;
class KWinApplicationPlacementServer;
class MemberChromeVisibilityController;
class ContainerLifetimeLedger;

// Owns the production Hybrid collaborator graph for one KWin plugin lifetime.
// The registry is borrowed and must outlive this object. All calls and Qt
// signals are serialized on KWin's compositor/GUI thread.
// One restored slot currently occupied by a File Manager picker window that
// is being replaced by a launched application (ADR-0165).
struct PendingPickerReplacement final
{
    QString containerId;
    QString desktopEntryId;
    QDateTime expiresAt;
    bool launched = false;
};

class KWinHybridSession final : public QObject
{
    Q_OBJECT

public:
    // ADR-0205: the touch policy thresholds the Settings1 touch preferences choose.
    void setTouchPolicyConfig(const TouchPolicyConfig &config);
    explicit KWinHybridSession(ManagedWindowRegistry &registry,
                               QObject *parent = nullptr);
    ~KWinHybridSession() override;

    KWinHybridSession(const KWinHybridSession &) = delete;
    KWinHybridSession &operator=(const KWinHybridSession &) = delete;

    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] bool inputFilterInstalled() const noexcept;
    [[nodiscard]] quint64 topologyRevision() const noexcept;
    [[nodiscard]] qsizetype containerCount() const noexcept;
    [[nodiscard]] bool isContainerMaximized(const QString &containerId) const noexcept;
    [[nodiscard]] bool isContainerShaded(const QString &containerId) const noexcept;
    // ADR-0203: an independent window rolled up to its icon chip. Session-
    // local like shade; never persisted, never a container state.
    [[nodiscard]] bool isWindowIconified(const QString &windowId) const noexcept;
    // Rolls an independent, server-decorated normal window up to a chip
    // anchored at its title bar's leading edge. Rejects grouped members,
    // minimized windows, and windows without a scene item.
    [[nodiscard]] bool iconifyWindow(const QString &windowId, QString *error = nullptr);
    // Explicit unroll at the recorded (chip-following) frame; activate hands
    // the window focus like a title-bar press would.
    [[nodiscard]] bool restoreIconifiedWindow(const QString &windowId,
                                              bool activate,
                                              QString *error = nullptr);
    // Diagnostics: one entry per iconified window with its chip and restore
    // frames (see docs/wiki/reference/compositor-control-v1.md).
    [[nodiscard]] QJsonArray iconifiedWindowsJson() const;
    [[nodiscard]] qsizetype iconifiedWindowCount() const noexcept;
    [[nodiscard]] qsizetype visibleIconChipCount() const noexcept;
    // AGENT-CONTRACT: Public boundary for a future persistence owner
    // (workspaces) to read/write process-local rename/color state. Renaming
    // and recoloring are pure presentation-layer mutations dispatched from
    // the KWin group context menu; see docs/wiki/architecture/hybrid-chrome.md
    // and ops/team/messages for the exact proposed contract.
    [[nodiscard]] Compositor::ContainerAppearance containerAppearance(
        const QString &containerId) const;
    [[nodiscard]] QString containerDisplayName(const QString &containerId) const;
    [[nodiscard]] QString containerIdentityColor(const QString &containerId) const;
    [[nodiscard]] bool renameContainer(const QString &containerId,
                                       const QString &name,
                                       QString *error = nullptr);
    [[nodiscard]] bool setContainerColor(const QString &containerId,
                                         const QString &colorHex,
                                         QString *error = nullptr);
    [[nodiscard]] QJsonObject diagnostics() const;
    // The label a rolled-up container's badge shows and the width it was
    // measured at (ADR-0189). Diagnostics and nested-row evidence only; the
    // layout path gets the same values through HybridChromePlanBuilder.
    [[nodiscard]] HybridChromePlanBuilder::ShadedLabel shadedBadgeLabel(
        const QString &containerId) const;
    [[nodiscard]] QJsonArray publicContainers() const;
    // The maximize area `place` uses for this container; empty when unknown.
    [[nodiscard]] QRect containerWorkArea(const QString &containerId) const {
        return ready() ? workArea(containerId) : QRect{};
    }
    [[nodiscard]] QVector<TaskContainerIdentity> taskIdentityPlans() const;
    [[nodiscard]] std::optional<QJsonObject>
    publicSnapshot(const QString &containerId) const;
    [[nodiscard]] bool executeShellWindowAction(
        const QString &windowId,
        ShellWindowAction action,
        QString *error = nullptr);
    // Native semantic broker dispatch; transport must authenticate opt-in/owner
    // and capture currentness before this synchronous owning-thread admission.
    [[nodiscard]] WindowManagement::Result executeWindowManagementCommand(
        const WindowManagement::Command &command,
        const WindowManagement::ResolvedTarget &target,
        const WindowManagement::ResolvedTarget &destination = {});
    void setChromePalette(const HybridChrome::ChromePalette &palette);
    // Container chrome arrangement plus palette (ADR-0129).
    void setChromeStyle(const HybridChrome::ChromeStyle &style);
    void setNativePalette(const QPalette &palette);
    // ADR-0463: whether maximized windows and maximized containers hide
    // their title bar until the pointer reaches the top of the screen, and
    // how long a bar takes to drop, in milliseconds; 0 is instant. Windows
    // hide their own bar through the decoration; the flag here only lets the
    // reveal coordinator stay idle while neither option is on.
    void setTitleAutoHide(bool windows, bool containers, int motionMs);
    void showSavedWorkspaces(const QString &containerId);

    // Idempotent. Restores every Hybrid-owned client before destroying scene,
    // chrome, input, and shortcut collaborators.
    void shutdown() noexcept;

Q_SIGNALS:
    // Group maximize is compositor-owned placement state and does not change a
    // member Window::maximizeMode. Consumers of public window state must
    // invalidate when this signal fires.
    void shellVisibilityStateChanged();

private:
    struct ActiveKeyboardContext final
    {
        QString windowId;
        QString containerId;
    };

    void dispatchIntent(const HybridInput::InteractionIntent &intent);
    void dispatchChromePointerDecision(const ChromePointerDecision &decision);
    void handleChromeDrag(const QString &containerId,
                          const HybridChrome::ChromeDragEvent &event);
    void initializeGroupedGeometryReconciliation();
    void reconcileWorkAreaGeometry();
    void handleWindowAction(const QString &containerId,
                            HybridChrome::WindowAction action);
    void handleContainerControl(const QString &containerId,
                                HybridChrome::ContainerControl control);
    void initializeApplicationPlacement();
    void shutdownApplicationPlacement() noexcept;
    void initializeMemberChromeSupport();
    void synchronizeMemberChromeVisibility();
    // ADR-0139: publishes the per-window qindaqtMemberIdentity decoration
    // property (container identity color + focused member) from the plans
    // the chrome manager just published.
    void publishMemberChromeIdentity();
    [[nodiscard]] bool memberTitlesVisible(
        const QString &containerId) const noexcept;
    void restoreMemberChromeVisibilityForShutdown() noexcept;
    [[nodiscard]] bool dispatchGroupWindowAction(
        const QString &containerId,
        HybridChrome::WindowAction action,
        QString *error = nullptr);
    [[nodiscard]] bool dispatchContainerControl(
        const QString &containerId,
        HybridChrome::ContainerControl control,
        QString *error = nullptr);
    // Every-container gate for interactions that run a coordinator scene
    // transaction (dock, page moves, release, keyboard grabs).
    [[nodiscard]] bool restoreMemberFocusForInteraction(
        QString *error = nullptr);
    // One-container gate for placement-only actions (group maximize/restore/
    // minimize/shade/raise) that never run a scene transaction. Using the
    // every-container gate here made a shared-chrome button on one container
    // restore and re-activate another container's focused member.
    [[nodiscard]] bool restoreMemberFocusForContainerAction(
        const QString &containerId, QString *error = nullptr);
    [[nodiscard]] bool restoreMemberFocusForLifecycleChange(
        QString *error = nullptr);
    void handleTabActivation(const QString &containerId, const QString &pageId);
    void startKeyboardDock();
    void startKeyboardMove();
    void startKeyboardDividerResize();
    void startKeyboardContainerResize();
    void toggleActiveMemberChrome();
    [[nodiscard]] bool beginArrangeWindows(const QString &containerId,
                                           const QString &windowId,
                                           QString *error = nullptr);
    void initializeTaskIdentityAndShortcuts();
    // ADR-0209: re-reads kwinrc's [QindaQt] group (written live by
    // qindaqt-session) and applies the docking chord and close policy. Runs
    // once at construction and again on every KWin reconfigure.
    void applyWindowManagementConfig();
    void initializeSavedWorkspaces();
    void initializeChromeSceneLifecycle();
    void shutdownSavedWorkspaces() noexcept;
    void synchronizeTaskIdentity();
    void shutdownTaskIdentity() noexcept;
    void dispatchSemanticShortcut(HybridSemanticCommand command);
    [[nodiscard]] bool dispatchSemanticRequest(
        const HybridSemanticRequest &request,
        QString *error = nullptr);
    void synchronizeAccessibility();
    void shutdownAccessibility() noexcept;
    void addManagedWindow(const QString &windowId);
    void forgetManagedWindow(const QString &windowId);
    void handleWindowsChanged();
    // ADR-0383/0384: caption path (kwinhybridtitles.cpp), output-removal
    // rescue (kwinhybridstranded.cpp), per-container forget and hidden-member
    // focus (kwinhybridactivation.cpp).
    void refreshWindowTitles(const QStringList &windowIds);
    void rescueStrandedWindows();
    void forgetContainerState(const QString &containerId);
    void guardHiddenActivation(KWin::Window *window);
public:
    // Workspace picker replacement (ADR-0165): a restored layout may bind a
    // File Manager picker window into a slot; the picker's chosen application
    // replaces it atomically when its window arrives. register/chooser are
    // public because the workspace UI port and the control endpoint call
    // them; correlation and expiry stay private lifecycle details.
    [[nodiscard]] bool registerPickerReplacement(const QString &containerId,
                                                 const QString &pickerWindowId,
                                                 const QString &desktopEntryId,
                                                 QString *error = nullptr);
    // Runs on the compositor thread from the control endpoint. The ACTIVE
    // window must either be a registered picker, or belong to the caller
    // (ADR-0172: a docked window replacing ITSELF with the application its
    // user chose). `callerProcessId` is the bus daemon's credential for the
    // calling connection and is compared against KWin's authenticated client
    // PID; a caller can therefore never name someone else's window. Returns
    // the endpoint JSON payload.
    [[nodiscard]] QByteArray handleWorkspaceChooserRequest(
        const QString &desktopEntryId, qint64 callerProcessId);
    void initializeGroupContextMenu();

private:
    void correlateArrivingWindow(const QString &windowId);
    void purgeExpiredPickerReplacements();
    void forgetPickerReplacement(const QString &pickerWindowId) noexcept;
    void showGroupContextMenu(const QString &containerId,
                              const QPointF &globalPosition);
    // Routes an Aspect Ratio submenu selection ("unlocked", "current", or a
    // preset id) into the placement controller's pin (ADR-0162).
    [[nodiscard]] bool applyAspectRatioSelection(const QString &containerId,
                                                 const QString &selectionId,
                                                 QString *error = nullptr);
    void adoptMemberContext(const QString &containerId,
                            const QString &sourceWindowId);
    void invalidateChromePublication();
    void synchronizeChrome();
    void reconcileMinimizedContainers();
    void ensureShadeController();
    [[nodiscard]] bool shadeContainer(const QString &containerId,
                                      QString *error = nullptr);
    [[nodiscard]] bool unshadeContainer(const QString &containerId,
                                        QString *error = nullptr);
    // Wheel roll-up from shared chrome or a member handlebar (ADR-0131); a
    // no-op when the container already has the requested state.
    void applyWheelShade(const QString &containerId, bool shade);
    // ADR-0264: a double-click on the shared title row runs the chrome
    // style's action through the container's existing maximize/restore,
    // minimize, or roll-up paths; None leaves the row inert.
    void applyTitleDoubleClick(const QString &containerId);
    void forgetShadedContainer(const QString &containerId);
    void restoreShadeForShutdown();
    // Iconified windows (ADR-0203); implemented in kwinhybridiconify.cpp.
    void ensureIconify();
    void initializeIconifyInput();
    // ADR-0282 modifier chords (kwinhybridmodifierchords.cpp).
    void initializeModifierChordInput();
    void initializeTargetResolver();
    [[nodiscard]] std::optional<QString> iconChipSourceAt(const QPointF &position) const;
    [[nodiscard]] std::optional<IconChipPointerHit> iconChipHitAt(
        const QPointF &position) const;
    // True when an exposed chip above the container anchor covers position,
    // so container chrome yields ordinary input to the chip.
    [[nodiscard]] bool iconChipCoversAbove(const QString &anchorWindowId,
                                           const QPointF &position) const;
    [[nodiscard]] std::optional<QString> iconifyWheelTargetAt(
        const QPointF &position) const;
    void dispatchIconChipDecision(const IconChipPointerDecision &decision);
    void handleIconChipDrag(const IconChipDrag &drag);
    void showIconChipMenu(const QString &windowId, const QPointF &globalPosition);
    void handleIconifiedReveal(const QString &windowId);
    void handleIconifiedClosed(const QString &windowId);
    [[nodiscard]] bool publishIconChip(const QString &windowId, QString *error = nullptr);
    void synchronizeIconChips();
    void synchronizeMinimizedGather();
    void changeActiveMinimizedGatherPage(int delta);
    void handleMinimizedPagerHit(const MinimizedPagerHit &hit);
    void releaseIconChipSceneItems() noexcept;
    // ADR-0463 (kwinhybridtitlereveal.cpp).
    void initializeTitleReveal();
    void shutdownTitleReveal() noexcept;
    void releaseTitleRevealSceneItems() noexcept;
    void synchronizeTitleReveal();
    [[nodiscard]] QJsonObject titleRevealDiagnostics() const;
    void restoreIconifiedForShutdown();
    [[nodiscard]] QRectF iconChipBounds(const QString &windowId) const;
    void minimizeContainer(const QString &containerId);
    [[nodiscard]] bool unminimizeContainer(const QString &containerId,
                                           QString *error = nullptr);
    [[nodiscard]] bool requestCloseContainer(const QString &containerId,
                                             QString *error = nullptr);
    [[nodiscard]] bool ungroupContainer(const QString &containerId,
                                        QString *error = nullptr);
    void closeAllMembers(const QString &containerId);
    [[nodiscard]] bool detachNativeMember(const QString &containerId,
                                          const QString &windowId,
                                          QString *error = nullptr);
    // Reactive enforcement seam: a grouped member's native quick-tile request
    // (bare Meta+Arrow) was already reverted by the caller before this runs.
    // Redirects the requested direction through the existing within-container
    // dock commands instead, or is a deterministic no-op when no same-
    // container sibling exists in that direction.
    [[nodiscard]] bool handleNativeMemberQuickTile(const QString &containerId,
                                                   const QString &windowId,
                                                   NativeQuickTileEdge edge,
                                                   QString *error = nullptr);
    void handleCloseDecision(const QString &containerId,
                             ContainerCloseDecision decision);

    [[nodiscard]] qreal containerScale(const QString &containerId) const;
    [[nodiscard]] QRect workArea(const QString &containerId) const;
    [[nodiscard]] QStringList containerStackingOrder() const;
    [[nodiscard]] std::optional<QRectF> dockTargetFrame(
        const HybridInput::DockTarget &target) const;
    [[nodiscard]] std::optional<ActiveKeyboardContext>
    activeKeyboardContext(QLatin1StringView operation) const;

    ManagedWindowRegistry &m_registry;
    std::unique_ptr<KWinHybridSceneFactory> m_sceneFactory;
    std::unique_ptr<HybridInteractionRuntime> m_runtime;
    std::unique_ptr<KWinApplicationPlacementServer> m_applicationPlacement;
    std::unique_ptr<KWinSemanticWindowPlacement> m_semanticWindowPlacement;
    std::unique_ptr<KWinChromeManager> m_chromeManager;
    std::unique_ptr<MemberChromeVisibilityController> m_memberChromeVisibility;
    std::unique_ptr<KWinChromeSceneLifecycle> m_chromeSceneLifecycle;
    std::unique_ptr<KWinHybridGroupStacking> m_groupStacking;
    std::unique_ptr<KWinGroupContextManager> m_groupContext;
    std::unique_ptr<KWinGroupContextMenu> m_groupContextMenu;
    QPalette m_nativePalette;
    std::unique_ptr<HybridChromeSyncScheduler> m_chromeSyncScheduler;
    std::unique_ptr<KWinMemberPolicyManager> m_memberPolicy;
    std::unique_ptr<KWinTaskIdentityManager> m_taskIdentity;
    std::unique_ptr<HybridChromeAccessibilityRegistry> m_accessibility;
    std::unique_ptr<KWinTransientManager> m_transientManager;
    std::unique_ptr<KWinInteractionTargetResolver> m_targetResolver;
    std::unique_ptr<HybridChromeDragTranslator> m_dragTranslator;
    std::unique_ptr<HybridContainerPlacementController> m_placement;
    std::unique_ptr<HybridGroupedGeometryReconciler> m_groupedGeometryReconciler;
    std::unique_ptr<HybridInput::InteractionController> m_interactionController;
    std::unique_ptr<HybridChromePointerRouter> m_chromePointerRouter;
    std::unique_ptr<KWinDockPreview> m_dockPreview;
    std::unique_ptr<KWinInteractionFilter> m_inputFilter;
    std::unique_ptr<HybridShortcutManager> m_shortcuts;
    std::unique_ptr<WorkspacesApps::DesktopApplications> m_workspaceApplications;
    // AGENT-CONTRACT: Keyed by the picker member's window id; entries expire
    // (see PendingPickerReplacement::expiresAt) so a picker that never
    // chooses cannot hold a slot hostage. Every mutation runs on the
    // compositor thread alongside the topology it drives.
    QHash<QString, PendingPickerReplacement> m_pendingPickerReplacements;
    std::unique_ptr<KWinWorkspaceUiPort> m_workspacePort;
    std::unique_ptr<KWinWorkspaceController> m_workspaceController;
    std::unique_ptr<ContainerClosePrompt> m_closePrompt;
    WindowManagementConfig m_windowManagement;
    HybridChrome::ChromeStyle m_chromeStyle = HybridChrome::ChromeStyle::qindaMacOS({});
    bool promptContainerRename(const QString &containerId, QString *error);
    bool promptTabRename(const QString &containerId, const QString &pageId, QString *error);
    void synchronizeContainerIdentities();
    ContainerIdentityProjection m_containerIdentities;
    HybridContainerAppearanceStore m_appearance;
    std::unique_ptr<HybridShadeMemberPlatform> m_shadeMemberPlatform;
    std::unique_ptr<HybridShadeController> m_shadeController;
    std::unique_ptr<HybridIconifyPlatform> m_iconifyPlatform;
    std::unique_ptr<HybridIconifyController> m_iconify;
    std::unique_ptr<HybridIconChipRouter> m_iconChipRouter;
    std::unique_ptr<KWinIconChipPresenter> m_iconChips;
    std::unique_ptr<KWinMaximizedTitleReveal> m_titleReveal;
    bool m_containerTitleAutoHide = false;
    std::unique_ptr<KWinMinimizedGatherPager> m_minimizedGatherPager;
    // AGENT-GUARD: reconciled by every synchronizeChrome(); early forgets go
    // through m_containerLedger->forget(), never the stores directly.
    std::unique_ptr<ContainerLifetimeLedger> m_containerLedger;
    std::unique_ptr<MinimizedGatherPagerRouter> m_minimizedGatherPagerRouter;
    QHash<QString, int> m_minimizedGatherPages;
    std::unique_ptr<QMenu> m_iconChipMenu;
    // Chip top-left at the press that began an ordinary chip drag, keyed by
    // window id; the router reports cumulative deltas against that press.
    QHash<QString, QPointF> m_iconChipDragBaselines;
    QSet<QString> m_minimizedContainers;
    QString m_lastGroupStackingFailure;
    bool m_iconifySceneRefreshPending = false;
    bool m_synchronizingChrome = false;
    bool m_applyingWindowAction = false;
    bool m_shutdown = false;
};

} // namespace QindaQt::Compositor::KWinIntegration
