// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "runtimeoptions.h"
#include "shellpreferencevalues.h"
#include "clipboardappletcomposition.h"
#include "statusnotifierappletcomposition.h"
#include "../common/shelliconconfiguration.h"

#include "qindaqt/applet_host/capability_policy.h"
#include "qindaqt/applets/manifest_catalog.h"
#include "qindaqt/profiles/profile_catalog.h"
#include "qindaqt/services/notification_presentation/presentation_access_token.h"
#include "qindaqt/themes/theme_catalog.h"

#include <QObject>
#include <QFileSystemWatcher>
#include <QQmlEngine>
#include <QTimer>

#include <memory>
#include <optional>

namespace QindaQt::Themes { class LiveThemeCatalog; }

class QGuiApplication;
class QScreen;

namespace QindaQt::ShellSurface {
class LayerShellSurfaceBackend;
class PanelSurfaceController;
}

namespace QindaQt::ShellOrchestration {
class PanelInteractionStore;
}

namespace QindaQt::ShellVisibilityClient {
class CompositorVisibilityClient;
class QtCompositorVisibilityTransport;
}

namespace QindaQt::ShellWindowActionsClient {
class QtShellWindowActionsTransport;
class ShellWindowActionsClient;
}

namespace QindaQt::Services::NotificationPresentationClient {
class NotificationPresentationClient;
class QtNotificationPresentationTransport;
}

namespace QindaQt::Services::NotificationPresentationModel {
class NotificationPresentationController;
}

namespace QindaQt::Services::NotificationPresentationPolicy {
class NotificationApplicationPolicy;
class NotificationInterruptionPolicy;
class NotificationPrivacyPolicy;
}
namespace QindaQt::Services::SettingsClient {
class SettingsClient;
class QtSettingsTransport;
}

namespace QindaQt::Shell {

class NativeNotificationLockObserver;

class RuntimePanelWindowFactory;
class AudioAppletComposition;
class ShellAppearanceBridge;
class DesktopControlsComposition;
class DesktopMenuComposition;
namespace DesktopMenu {
class DesktopSurfaceCommands;
}
namespace DesktopSurface {
class DesktopSurfaceController;
}
class BluetoothAppletComposition;
class NetworkAppletComposition;
class AgentUsageAppletComposition;
class FirewallAppletComposition;
class LinkAppletComposition;
class KeyringAppletComposition;
class LinkFocusRelay;
class GlobalMenuAppletComposition;
class GatherOverviewComposition;
class GatherOverviewShortcutProducer;
class KGlobalAccelShortcutRegistrar;
class LauncherShortcutProducer;
class LauncherAppletComposition;
class EdgeGestureSubscriber;
class LiveCustomizationController;
class LiveCustomizationShortcut;
class NotificationCenterAppletAccess;
class NotificationCenterShortcut;
class NotificationWindowController;
class NotificationApplicationSettingsBridge;
class NotificationQuietingSettingsBridge;
class PanelVisibilityRuntime;
class PowerAppletComposition;
class QtCompositorOutputAuthority;
class ShellDevelopmentEvidence;
class SmartLightsAppletComposition;
class VoiceAppletComposition;
class ObsAppletComposition;
class SettingsRouteLauncher;
class ShellTokenPublisher;
class WallpaperController;
class TaskListAppletComposition;
class TaskOrderPersistence;
class PanelQuickConfig;

class ShellRuntimeApplication final : public QObject {
    Q_OBJECT

public:
    explicit ShellRuntimeApplication(QGuiApplication &application);
    ~ShellRuntimeApplication() override;

    int run();

private:
    // ADR-0205: subscribes to the compositor's touch edge announcements.
    void installEdgeGestures();
    [[nodiscard]] bool loadCatalogs(const RuntimeOptions &options, QString *error);
    [[nodiscard]] bool loadPresentationToken(const RuntimeOptions &options,
                                             QString *error);
    void printCatalog() const;
    [[nodiscard]] bool initializeRuntime(const RuntimeOptions &options,
                                         QString *error);
    [[nodiscard]] bool initializeTokens(QString *error);
    [[nodiscard]] bool initializeIcons(QString *error);
    [[nodiscard]] QString effectiveIconTheme() const;
    void refreshIcons();
    [[nodiscard]] bool initializeLauncherRuntime(QString *error);
    // Registers the Meta-key action and points it at the launcher applet.
    // Called only once the composition has started, because it borrows
    // m_launcherApplet->access().
    void initializeLauncherShortcut();
    // The gather overview and its three doors. Called after the task-list
    // composition has started, because it borrows m_taskListApplet->access().
    void initializeGatherOverview();
    void attachAppletSettingsRoutes();
    void initializeServiceAppletCompositions(const Profiles::LayoutProfile &profile);
    void initializeDesktopControls(std::optional<qint64> compositorProcessId);
    void initializeAppearanceBridge(bool explicitThemeSelection);
    void initializeWallpaper();
    void initializeDesktopSurface(const Profiles::LayoutProfile &profile);
    // ADR-0260: the File Manager's menu in the global menu while no
    // application is active. Runs after every collaborator it borrows exists.
    void initializeDesktopMenu(const Profiles::LayoutProfile &profile);
    // Follows the global menu's residency and the layout's hosted popups;
    // called from followGlobalMenuLayout() on startup and every adoption.
    void followDesktopMenuLayout(const Profiles::LayoutProfile &profile);
    // Live customization (Meta+right-click menus, edit mode): the controller
    // hosts the Customize editor trio over the live profile and hands the
    // panel windows and desktop surfaces one borrowed facade.
    void initializeLiveCustomization(const Profiles::LayoutProfile &profile);
    void startSettingsClients();
    void restartWindowActionsIdentity();
    void initializePanelVisibility(const Profiles::LayoutProfile &profile);
    [[nodiscard]] bool startDevelopmentEvidence(const RuntimeOptions &options,
                                                QString *error);
    [[nodiscard]] bool reconcileSurfaces(QString *error);
    // Logs one line per distinct safe-visible cause; see
    // m_lastVisibilityFallback.
    void reportVisibilityFallback(const QString &reason);
    [[nodiscard]] bool settlePanelVisibility(QString *error);
    void startNotificationOutputAuthority();
    // Selected theme map with the confirmed fonts.family preference overlaid;
    // this is the one raw theme value given to panel and notification surfaces.
    [[nodiscard]] QVariantMap effectiveThemeMap() const;
    void propagateThemeToSurfaces();
    void attachOutputSignals(QScreen *screen);
    void scheduleOutputReconcile();
    // ADR-0458: the text growth factor of the confirmed font preference (the
    // startup read until the bridge confirms one). Panels are solved at
    // authored thickness times this; the notes inset follows it too.
    [[nodiscard]] double panelTextGrowth() const;
    void refreshTextGrowth();
    // Live layout adoption: reloads the profile catalog and reconciles the
    // surface set when the saved selection or the user-store copy changes.
    // An empty preferred id adopts content only (keep the selection).
    void adoptLayoutProfile(const QString &preferredProfileId);
    // AppMenu registrar residency follows the resolved layout (ADR-0130);
    // startup and every adoption call this once the selection has settled.
    void followGlobalMenuLayout(const Profiles::LayoutProfile &profile);
    void refreshProfileStoreWatch();
    // The writable user store joins the remembered catalog directories as
    // soon as it exists (it may be created by the first Apply of this
    // session), so a reload can see the copy that shadows a built-in id.
    void ensureUserProfileStoreInCatalog();
    void resetRuntime();

    QGuiApplication &m_application;
    // Confirmed Settings1 preferences captured before the initial surface
    // plan; empty when the service could not be reached at startup.
    std::optional<ShellPreferenceValues> m_startupPreferences;
    Profiles::ProfileCatalog m_profiles;
    Themes::ThemeCatalog m_themes;
    Applets::ManifestCatalog m_applets;
    AppletHost::CapabilityPolicy m_appletPolicy;
    QQmlEngine m_engine;
    ShellDataRoots m_dataRoots;
    std::unique_ptr<ShellTokenPublisher> m_tokenPublisher;
    std::unique_ptr<WallpaperController> m_wallpaper;
    // AGENT-GUARD: the desktop surface borrows m_desktopControls->access()
    // and m_launcherApplet->access(). resetRuntime() destroys it right after
    // the wallpaper and before either borrowed facade; it must never be
    // reset later in that sequence.
    std::unique_ptr<DesktopSurface::DesktopSurfaceController> m_desktopSurface;
    std::unique_ptr<RuntimePanelWindowFactory> m_windowFactory;
    std::unique_ptr<ShellSurface::LayerShellSurfaceBackend> m_backend;
    std::unique_ptr<ShellSurface::PanelSurfaceController> m_controller;
    std::unique_ptr<ShellVisibilityClient::QtCompositorVisibilityTransport>
        m_visibilityTransport;
    std::unique_ptr<ShellVisibilityClient::CompositorVisibilityClient>
        m_visibilityClient;
    std::unique_ptr<ShellWindowActionsClient::QtShellWindowActionsTransport>
        m_windowActionsTransport;
    std::unique_ptr<ShellWindowActionsClient::ShellWindowActionsClient>
        m_windowActionsClient;
    std::unique_ptr<QtCompositorOutputAuthority> m_outputAuthority;
    std::unique_ptr<ShellOrchestration::PanelInteractionStore> m_interactions;
    std::unique_ptr<KGlobalAccelShortcutRegistrar>
        m_panelVisibilityShortcutRegistrar;
    std::unique_ptr<PanelVisibilityRuntime> m_panelVisibility;
    std::optional<Services::NotificationPresentation::PresentationAccessToken>
        m_presentationAccessToken;
    std::unique_ptr<
        Services::NotificationPresentationClient::QtNotificationPresentationTransport>
        m_notificationTransport;
    std::unique_ptr<
        Services::NotificationPresentationClient::NotificationPresentationClient>
        m_notificationClient;
    // AGENT-GUARD: declaration order makes each borrowed dependency outlive
    // its consumer even if a future teardown bypasses resetRuntime. The lock
    // native observer owns its attachment/transport; the client and both
    // policies precede the presentation controller.
    std::unique_ptr<NativeNotificationLockObserver>
        m_sessionLockMonitor;
    std::unique_ptr<Services::NotificationPresentationPolicy::
                        NotificationInterruptionPolicy>
        m_notificationInterruptionPolicy;
    std::unique_ptr<Services::NotificationPresentationPolicy::
                        NotificationApplicationPolicy>
        m_notificationApplicationPolicy;
    std::unique_ptr<Services::NotificationPresentationPolicy::
                        NotificationPrivacyPolicy>
        m_notificationPrivacyPolicy;
    std::unique_ptr<Services::SettingsClient::QtSettingsTransport>
        m_settingsTransport;
    std::unique_ptr<Services::SettingsClient::SettingsClient> m_settingsClient;
    std::unique_ptr<Services::SettingsClient::QtSettingsTransport>
        m_quietingSettingsTransport;
    std::unique_ptr<Services::SettingsClient::SettingsClient>
        m_quietingSettingsClient;
    std::unique_ptr<NotificationQuietingSettingsBridge> m_quietingSettingsBridge;
    std::unique_ptr<NotificationApplicationSettingsBridge>
        m_notificationApplicationSettingsBridge;
    // Purpose-scoped Settings1 client for shell.customization.chord (an
    // absent optional key must never poison the shell's main scope).
    std::unique_ptr<Services::SettingsClient::QtSettingsTransport>
        m_customizationSettingsTransport;
    std::unique_ptr<Services::SettingsClient::SettingsClient>
        m_customizationSettingsClient;
    std::unique_ptr<SettingsRouteLauncher> m_settingsRouteLauncher;
    std::unique_ptr<Services::NotificationPresentationModel::
                        NotificationPresentationController>
        m_notificationPresentation;
    std::unique_ptr<NotificationCenterAppletAccess> m_notificationCenterAccess;
    std::unique_ptr<EdgeGestureSubscriber> m_edgeGestures;
    std::unique_ptr<ShellAppearanceBridge> m_appearanceBridge;
    // AGENT-GUARD: teardown safety comes from ~ShellRuntimeApplication()
    // unconditionally calling resetRuntime(), which tears the window factory
    // down before the applet compositions. Declaration order alone does NOT
    // protect these members: they are declared after m_windowFactory, so
    // reverse-order destruction would destroy the compositions first. Do not
    // make resetRuntime optional or rely on member order for this pair.
    std::unique_ptr<AudioAppletComposition> m_audioApplet;
    std::unique_ptr<BluetoothAppletComposition> m_bluetoothApplet;
    std::unique_ptr<NetworkAppletComposition> m_networkApplet;
    std::unique_ptr<AgentUsageAppletComposition> m_agentUsageApplet;
    std::unique_ptr<FirewallAppletComposition> m_firewallApplet;
    std::unique_ptr<LinkAppletComposition> m_linkApplet;
    std::unique_ptr<KeyringAppletComposition> m_keyringApplet;
    std::unique_ptr<SmartLightsAppletComposition> m_smartLightsApplet;
    std::unique_ptr<VoiceAppletComposition> m_voiceApplet;
    std::unique_ptr<ObsAppletComposition> m_obsApplet;
    std::unique_ptr<ClipboardAppletComposition> m_clipboardApplet;
    std::unique_ptr<PowerAppletComposition> m_powerApplet;
    std::unique_ptr<LauncherAppletComposition> m_launcherApplet;
    // AGENT-GUARD: the producer borrows both the registrar and the launcher
    // access object. resetRuntime() destroys it before either.
    std::unique_ptr<KGlobalAccelShortcutRegistrar> m_launcherShortcutRegistrar;
    std::unique_ptr<LauncherShortcutProducer> m_launcherShortcut;
    std::unique_ptr<GlobalMenuAppletComposition> m_globalMenuApplet;
    QString m_iconTheme;
    std::unique_ptr<TaskListAppletComposition> m_taskListApplet;
    // AGENT-GUARD (ADR-0440): reads m_windowActionsClient and m_taskListApplet, so it stays declared
    // after both and is destroyed first.
    std::unique_ptr<LinkFocusRelay> m_linkFocusRelay;
    // AGENT-GUARD: the overview borrows m_taskListApplet->access() and the
    // registrar below it. Members are destroyed in reverse declaration order,
    // so these must stay after m_taskListApplet - moving them above it makes
    // the overview outlive the controller it reads.
    std::unique_ptr<GatherOverviewComposition> m_gatherOverview;
    std::unique_ptr<KGlobalAccelShortcutRegistrar> m_gatherOverviewRegistrar;
    std::unique_ptr<GatherOverviewShortcutProducer> m_gatherOverviewShortcut;
    std::unique_ptr<TaskOrderPersistence> m_taskOrderPersistence;
    std::unique_ptr<PanelQuickConfig> m_panelQuickConfig;
    std::unique_ptr<LiveCustomizationController> m_liveCustomization;
    std::unique_ptr<LiveCustomizationShortcut> m_liveCustomizationShortcut;
    std::unique_ptr<StatusNotifierAppletComposition> m_statusNotifierApplet;
    std::unique_ptr<DesktopControlsComposition> m_desktopControls;
    // ADR-0260: the desktop menu's channel to the desktop-icons surfaces,
    // lent to both the desktop controls access facade (the surfaces reach it
    // there) and the desktop menu. resetRuntime() releases it only after the
    // desktop menu, the desktop surface, and the desktop controls.
    std::unique_ptr<DesktopMenu::DesktopSurfaceCommands> m_desktopSurfaceCommands;
    // AGENT-GUARD: borrows the global menu facade, the window-actions client,
    // the desktop controls' controllers, the launcher, clipboard, gather
    // overview, Settings routes, the wallpaper's shortcut note, and the
    // surface commands above. resetRuntime() destroys it FIRST.
    std::unique_ptr<DesktopMenuComposition> m_desktopMenu;
    std::unique_ptr<NotificationWindowController> m_notificationWindows;
    std::unique_ptr<ShellDevelopmentEvidence> m_shellDevelopmentEvidence;
    std::unique_ptr<KGlobalAccelShortcutRegistrar> m_globalShortcutRegistrar;
    std::unique_ptr<NotificationCenterShortcut> m_notificationCenterShortcut;
    QTimer m_outputDebounce;
    // Growth the current panel surface set was solved with; a confirmed font
    // change that moves it triggers one reconcile (refreshTextGrowth()).
    double m_appliedTextGrowth = 1.0;
    QTimer m_windowActionsRetry;
    // Catalog directories captured at startup for live layout adoption; the
    // user store participates last, so Apply's saved copy wins on reload.
    QStringList m_profileCatalogDirectories;
    // Theme catalog directories, low to high precedence; named by the saved
    // theme fallback warning so a shadowing directory is visible in the log.
    QStringList m_themeCatalogDirectories;
    std::unique_ptr<Themes::LiveThemeCatalog> m_liveThemes;
    bool m_profileLockedByCli = false;
    QFileSystemWatcher m_profileStoreWatch;
    QTimer m_profileAdoptDebounce;
    // AGENT-GUARD: a rejected visibility generation repeats at reconcile rate
    // (a stuck fallback logged twice a second and wrote ~600 KB an hour to the
    // session log). Report every distinct cause once, plus the recovery, so a
    // persistent fault stays visible without becoming its own load.
    QString m_lastVisibilityFallback;
};

} // namespace QindaQt::Shell
