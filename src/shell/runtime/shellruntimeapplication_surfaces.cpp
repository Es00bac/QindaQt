// SPDX-License-Identifier: GPL-3.0-or-later
#include "shellruntimeapplication.h"

#include "notificationoutputselector.h"
#include "notificationwindowcontroller.h"
#include "panelreservationinsets.h"
#include "panelvisibilityruntime.h"
#include "qtcompositoroutputauthority.h"
#include "shellappearancebridge.h"
#include "shortcutnotecontroller.h"
#include "wallpapercontroller.h"

#include "desktopcontrolscomposition.h"
#include "launcherappletcomposition.h"
#include "livecustomizationcontroller.h"
#include "launcher_applet_controller.h"
#include "qindaqt/shell/desktop_controls/desktop_controls_access.h"
#include "qindaqt/shell/desktop_surface/desktop_surface_controller.h"

#include "qindaqt/shell_layout/panel_layout_solver.h"
#include "qindaqt/shell_layout/panel_text_growth.h"
#include "qindaqt/shell_orchestration/output_inventory_matcher.h"
#include "qindaqt/shell_orchestration/panel_interaction_store.h"
#include "qindaqt/shell_orchestration/panel_profile_output_filter.h"
#include "qindaqt/shell_orchestration/panel_runtime_plan_assembler.h"
#include "qindaqt/shell_orchestration/panel_visibility_inventory_assembler.h"
#include "qindaqt/shell_surface/panel_surface_configuration_planner.h"
#include "qindaqt/shell_surface/panel_surface_controller.h"
#include "qindaqt/shell_surface/qt_output_inventory.h"
#include "qindaqt/shell_visibility_client/compositor_visibility_client.h"

#include <QDebug>
#include <QHash>
#include <QScreen>
#include <QSet>

#include <utility>

namespace QindaQt::Shell {
namespace {

QVector<ShellLayout::LogicalOutput> logicalOutputs(
    const ShellVisibility::CompositorVisibilitySnapshot &snapshot)
{
    QVector<ShellLayout::LogicalOutput> result;
    result.reserve(snapshot.outputs.size());
    for (const auto &output : snapshot.outputs) {
        result.append({output.id, output.geometry, output.scale});
    }
    return result;
}

// AGENT-CONTRACT: LogicalOutput::scale becomes PanelSurfaceConfiguration::
// outputScale, which LayerShellSurfaceBackend compares against
// QScreen::devicePixelRatio() before it will prepare or keep a surface. The
// compositor's wl_output scale is a different ruler and may be fractional, so
// adopting it verbatim would make every panel fail preparation on a
// fractionally scaled output. Adopt the compositor's authoritative logical
// geometry - what the visibility policy actually intersects - and keep Qt's
// render scale for the surface path.
QVector<ShellLayout::LogicalOutput> adoptCompositorGeometry(
    const QVector<ShellLayout::LogicalOutput> &compositorOutputs,
    const QVector<ShellLayout::LogicalOutput> &qtOutputs)
{
    QHash<QString, qreal> renderScales;
    renderScales.reserve(qtOutputs.size());
    for (const auto &output : qtOutputs) {
        renderScales.insert(output.id, output.scale);
    }
    QVector<ShellLayout::LogicalOutput> result;
    result.reserve(compositorOutputs.size());
    for (const auto &output : compositorOutputs) {
        result.append({output.id, output.geometry,
                       renderScales.value(output.id, output.scale)});
    }
    return result;
}

QScreen *notificationScreen(
    const QtCompositorOutputAuthority *authority,
    const ShellVisibility::CompositorVisibilitySnapshot *visibility,
    const QVector<ShellLayout::LogicalOutput> &qtOutputs)
{
    const std::optional<CompositorOutputAuthorityFrame> noAuthority;
    const auto selection = NotificationOutputSelector::select(
        authority != nullptr ? authority->frame() : noAuthority,
        visibility, qtOutputs);
    if (!selection.ok()) {
        if (authority != nullptr && authority->frame().has_value()
            && visibility != nullptr) {
            qWarning().noquote()
                << "QindaQt shell withheld notification surfaces:"
                << selection.message;
        }
        return nullptr;
    }
    QString error;
    QScreen *const screen =
        ShellSurface::QtOutputInventory::screenForId(selection.outputId, &error);
    if (screen == nullptr) {
        qWarning().noquote()
            << "QindaQt shell withheld notification surfaces:" << error;
    }
    return screen;
}

} // namespace

void ShellRuntimeApplication::initializeDesktopSurface(
    const Profiles::LayoutProfile &profile)
{
    // AGENT-NOTE: the desktop surface starts only after the wallpaper
    // controller has shown its background windows. LayerShellQt offers no
    // within-layer ordering request and same-layer surfaces stack by map
    // order, so creating these windows last keeps the icon surface above the
    // wallpaper on every output. Its facades are borrowed from the desktop
    // controls and launcher compositions; the controller is constructed even
    // for profiles without a `desktop` section and then creates zero windows
    // (strictly additive behavior).
    m_desktopSurface =
        std::make_unique<DesktopSurface::DesktopSurfaceController>(
            m_application, m_engine,
            DesktopSurface::DesktopSurfaceController::BorrowedFacades{
                m_desktopControls->access(), m_launcherApplet->access()});
    m_desktopSurface->adoptProfile(profile, m_applets, m_appletPolicy);
    m_desktopSurface->setCustomizationAccess(m_liveCustomization.get());
    m_desktopSurface->start();
}

void ShellRuntimeApplication::startNotificationOutputAuthority()
{
    m_outputAuthority = std::make_unique<QtCompositorOutputAuthority>();
    connect(m_outputAuthority.get(), &QtCompositorOutputAuthority::stateChanged,
            this, &ShellRuntimeApplication::scheduleOutputReconcile);
    QString error;
    if (!m_outputAuthority->start(&error)) {
        // Notification windows stay absent until a complete, public
        // Compositor1 output order can be joined to shell visibility.
        qWarning().noquote()
            << "QindaQt shell could not start notification output authority:"
            << error;
    }
}

void ShellRuntimeApplication::reportVisibilityFallback(const QString &reason)
{
    if (m_lastVisibilityFallback == reason) {
        return;
    }
    m_lastVisibilityFallback = reason;
    qWarning().noquote() << "QindaQt shell is using" << reason;
}

bool ShellRuntimeApplication::reconcileSurfaces(QString *error)
{
    const auto inventory = ShellSurface::QtOutputInventory::read();
    if (!inventory.ok()) {
        *error = inventory.error;
        return false;
    }
    const int profileIndex = m_profiles.currentIndex();
    if (profileIndex < 0
        || static_cast<qsizetype>(profileIndex) >= m_profiles.profiles().size()) {
        *error = QStringLiteral(
            "selected profile disappeared during surface reconciliation");
        return false;
    }

    const auto &profile = m_profiles.profiles().at(profileIndex);
    QVector<ShellLayout::LogicalOutput> selectedOutputs = inventory.outputs;
    const ShellVisibility::CompositorVisibilitySnapshot *visibilitySnapshot = nullptr;
    if (m_visibilityClient && !m_visibilityClient->safeVisibleRequired()
        && m_visibilityClient->snapshot()) {
        const auto compositorOutputs = logicalOutputs(*m_visibilityClient->snapshot());
        const auto outputMatch = ShellOrchestration::OutputInventoryMatcher::match(
            compositorOutputs, inventory.outputs);
        if (outputMatch.ok()) {
            selectedOutputs =
                adoptCompositorGeometry(compositorOutputs, inventory.outputs);
            visibilitySnapshot = &*m_visibilityClient->snapshot();
        } else {
            // AGENT-GUARD: Qt and compositor output generations can cross
            // during hotplug. A mixed generation is never evaluated; keeping
            // every panel visible is the fail-safe policy until they converge.
            reportVisibilityFallback(
                QStringLiteral("safe-visible output fallback: %1")
                    .arg(outputMatch.message));
        }
    }

    Profiles::LayoutProfile presentProfile =
        ShellOrchestration::PanelProfileOutputOccupancy::presentOutputsOnly(
            profile, selectedOutputs);
    // AGENT-CONTRACT (ADR-0458): the one place authored thickness becomes
    // surface geometry. Solve, exclusive zone, visibility inventory and the
    // painted panel all read this grown copy; the stored profile and the
    // Customize editor keep the authored value.
    m_appliedTextGrowth = panelTextGrowth();
    presentProfile.panels =
        ShellLayout::PanelTextGrowth::apply(presentProfile.panels, m_appliedTextGrowth);
    const auto layout = ShellLayout::PanelLayoutSolver::solve(presentProfile.panels,
                                                               selectedOutputs);
    if (!layout.ok()) {
        *error = layout.error.message;
        return false;
    }
    if (!m_controller) {
        *error = QStringLiteral("panel surface controller is not initialized");
        return false;
    }
    const auto basePlan =
        ShellSurface::PanelSurfaceConfigurationPlanner::plan(layout);
    if (!basePlan.ok()) {
        *error = basePlan.error.message;
        return false;
    }
    if (!m_interactions) {
        *error = QStringLiteral("panel interaction store is not initialized");
        return false;
    }
    QVector<ShellVisibility::PanelSurfaceIdentity> identities;
    identities.reserve(basePlan.surfaces.size());
    for (const auto &surface : basePlan.surfaces) {
        identities.append({surface.identity.panelId, surface.identity.outputId});
    }
    QString interactionError;
    if (!m_interactions->setIdentities(identities, &interactionError)) {
        *error = std::move(interactionError);
        return false;
    }
    if (visibilitySnapshot != nullptr && m_panelVisibility) {
        (void)m_panelVisibility->observeForeground(*visibilitySnapshot);
    }

    ShellOrchestration::PanelRuntimeAssemblyResult runtime;
    if (visibilitySnapshot != nullptr) {
        const auto visibility =
            ShellOrchestration::PanelVisibilityInventoryAssembler::assemble(
                presentProfile, layout, *visibilitySnapshot,
                m_interactions->snapshot());
        if (visibility.ok()) {
            if (!m_lastVisibilityFallback.isEmpty()) {
                qInfo().noquote()
                    << "QindaQt shell resumed live panel visibility after:"
                    << m_lastVisibilityFallback;
                m_lastVisibilityFallback.clear();
            }
            runtime = ShellOrchestration::PanelRuntimePlanAssembler::fromEvaluation(
                basePlan, visibility.evaluation);
        } else {
            reportVisibilityFallback(
                QStringLiteral("rejected live visibility and kept panels"
                               " visible: %1")
                    .arg(visibility.error.message));
            runtime =
                ShellOrchestration::PanelRuntimePlanAssembler::safeVisible(basePlan);
        }
    } else {
        runtime = ShellOrchestration::PanelRuntimePlanAssembler::safeVisible(basePlan);
    }
    if (!runtime.ok()) {
        *error = runtime.error.message;
        return false;
    }
    const auto result = m_controller->reconcilePlan(std::move(runtime.plan));
    if (!result.ok()) {
        *error = result.message;
        return false;
    }
    // AGENT-CONTRACT (ADR-0261): the desktop lays its icons out inside what
    // the accepted panel plan leaves free. Publish after every accepted plan -
    // a hotplug, a profile adoption, a panel mapping or unmapping all land
    // here - and never from a rejected one, which keeps the prior surfaces
    // and therefore the prior reservations. The controller ignores repeats.
    if (m_wallpaper && m_wallpaper->shortcutNote() != nullptr) {
        int topInset = 0;
        int rightInset = 0;
        for (const Profiles::PanelSpec &panel : presentProfile.panels) {
            if (panel.edge == Profiles::Edge::Top) {
                topInset = std::max(topInset, panel.thickness);
            } else if (panel.edge == Profiles::Edge::Right) {
                rightInset = std::max(rightInset, panel.thickness);
            }
        }
        m_wallpaper->shortcutNote()->setPanelInsets(topInset, rightInset);
    }
    if (m_desktopSurface) {
        m_desktopSurface->setOutputReservations(
            PanelReservationInsets::fromPlan(m_controller->currentPlan()));
    }
    if (m_notificationWindows) {
        QScreen *const screen = notificationScreen(
            m_outputAuthority.get(), visibilitySnapshot, inventory.outputs);
        m_notificationWindows->setTextGrowth(m_appliedTextGrowth);
        if (!m_notificationWindows->reconcile(screen, error)) {
            return false;
        }
    }
    return true;
}

void ShellRuntimeApplication::attachOutputSignals(QScreen *screen)
{
    if (screen == nullptr) {
        return;
    }
    const auto schedule = [this] { scheduleOutputReconcile(); };
    connect(screen, &QScreen::geometryChanged, this, schedule);
    connect(screen, &QScreen::physicalDotsPerInchChanged, this, schedule);
    connect(screen, &QScreen::logicalDotsPerInchChanged, this, schedule);
    connect(screen, &QScreen::orientationChanged, this, schedule);
}

void ShellRuntimeApplication::scheduleOutputReconcile()
{
    m_outputDebounce.start();
}

double ShellRuntimeApplication::panelTextGrowth() const
{
    const auto &preferences = m_appearanceBridge && m_appearanceBridge->lastConfirmed()
        ? m_appearanceBridge->lastConfirmed() : m_startupPreferences;
    const DesignTokens::AccessibilityInputs inputs = preferences
        ? preferences->accessibility.normalized() : DesignTokens::AccessibilityInputs{};
    return ShellLayout::PanelTextGrowth::factor(inputs.basePointSize, inputs.textScale);
}

void ShellRuntimeApplication::refreshTextGrowth()
{
    if (!qFuzzyCompare(panelTextGrowth(), m_appliedTextGrowth)) {
        scheduleOutputReconcile();
    }
}

} // namespace QindaQt::Shell
