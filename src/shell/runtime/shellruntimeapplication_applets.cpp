// SPDX-License-Identifier: GPL-3.0-or-later
#include "shellruntimeapplication.h"

#include "livecustomizationcontroller.h"
#include "settingsroutelauncher.h"

#include "audioappletcomposition.h"
#include "bluetoothappletcomposition.h"
#include "networkappletcomposition.h"
#include "agentusageappletcomposition.h"
#include "firewallappletcomposition.h"
#include "linkappletcomposition.h"
#include "keyringappletcomposition.h"
#include "linkfocusrelay.h"
#include "agent_usage_applet_controller.h"
#include "smartlightsappletcomposition.h"
#include "voiceappletcomposition.h"
#include "obsappletcomposition.h"
#include "gatheroverviewcomposition.h"
#include "gatheroverviewshortcut.h"
#include "globalmenuappletcomposition.h"
#include "launcherappletcomposition.h"
#include "launcher_applet_controller.h"
#include "launchershortcut.h"
#include "kglobalaccelshortcutregistrar.h"
#include "../common/shelliconconfiguration.h"
#include "launcher_persistence.h"
#include "powerappletcomposition.h"
#include "tasklistappletcomposition.h"
#include "taskorderpersistence.h"

#include "qindaqt/shell/task_list/applet/task_list_applet_controller.h"

#include "qindaqt/services/settings_client/qt_settings_transport.h"
#include "qindaqt/services/notification_presentation_policy/notification_application_policy.h"
#include "qindaqt/services/settings_client/settings_client.h"
#include "qindaqt/services/voice_protocol/voice_settings_keys.h"
#include "qindaqt/shell_window_actions_client/qt_shell_window_actions_transport.h"
#include "qindaqt/shell_window_actions_client/shell_window_actions_client.h"
#include "qindaqt/shell/icons/icon_runtime.h"

#include <QDBusConnection>
#include <QDebug>
#include <QStandardPaths>

#include <utility>

namespace QindaQt::Shell {

void ShellRuntimeApplication::attachAppletSettingsRoutes()
{
    m_voiceApplet->attachRoutes(m_settingsRouteLauncher.get());
    m_networkApplet->attachRoutes(m_settingsRouteLauncher.get());
    m_audioApplet->attachRoutes(m_settingsRouteLauncher.get());
    m_bluetoothApplet->attachRoutes(m_settingsRouteLauncher.get());
    m_powerApplet->attachRoutes(m_settingsRouteLauncher.get());
    m_keyringApplet->attachRoutes(m_settingsRouteLauncher.get());
}

bool ShellRuntimeApplication::initializeLauncherRuntime(QString *error)
{
    QStringList launcherRoots;
    if (!m_dataRoots.dataHome.isEmpty()) {
        launcherRoots.append(m_dataRoots.dataHome);
    }
    for (const QString &directory : m_dataRoots.dataDirectories) {
        if (!launcherRoots.contains(directory)) {
            launcherRoots.append(directory);
        }
    }
    m_settingsTransport =
        std::make_unique<Services::SettingsClient::QtSettingsTransport>(
            QDBusConnection::sessionBus());
    QStringList shellScope{QStringLiteral("accessibility.reducedMotion"),
                           QStringLiteral("panels.autoHideDelayMs"),
                           QStringLiteral("panels.configuration"),
                           QStringLiteral("services.clipboardHistory"),
                           QString::fromLatin1(
                               Services::Voice::kVoicePanelTranscriptSettingsKey),
                           QString::fromLatin1(
                               Services::Voice::kVoiceInputSettingsKey),
                           Launcher::LauncherPersistenceController::pinnedKey(),
                           Launcher::LauncherPersistenceController::recentKey(),
                           // ADR-0265: the dock value the pins now live in.
                           Launcher::LauncherPersistenceController::dockItemsKey()};
    // The appearance bridge and token publisher consume the confirmed
    // preference scope; all keys are declared in settings schema v2.
    for (const QString &key : ShellPreferenceValues::scopedKeys()) {
        if (!shellScope.contains(key)) {
            shellScope.append(key);
        }
    }
    m_settingsClient = std::make_unique<Services::SettingsClient::SettingsClient>(
        *m_settingsTransport, shellScope);
    // AGENT-CONTRACT: Settings1 rejects an entire scoped snapshot when any
    // requested key is unknown. Notification presentation therefore owns a
    // purpose-scoped client so optional applet keys cannot turn its DND,
    // schedule, or per-app policy values into "unavailable".
    m_quietingSettingsTransport =
        std::make_unique<Services::SettingsClient::QtSettingsTransport>(
            QDBusConnection::sessionBus());
    m_quietingSettingsClient =
        std::make_unique<Services::SettingsClient::SettingsClient>(
            *m_quietingSettingsTransport,
            // ADR-0212 and ADR-0255 keep schedule and per-app policy on the
            // same purpose-scoped client as DND. Every key has a schema
            // default, so the complete authoritative snapshot is atomic.
            QStringList{QStringLiteral("services.doNotDisturb"),
                        QStringLiteral("services.doNotDisturbSchedule"),
                        QStringLiteral("services.doNotDisturbStartMinutes"),
                        QStringLiteral("services.doNotDisturbEndMinutes"),
                        QString::fromLatin1(Services::NotificationPresentationPolicy::
                                                NotificationPoliciesSettingsKey)});
    m_customizationSettingsTransport =
        std::make_unique<Services::SettingsClient::QtSettingsTransport>(
            QDBusConnection::sessionBus());
    m_customizationSettingsClient =
        std::make_unique<Services::SettingsClient::SettingsClient>(
            *m_customizationSettingsTransport,
            QStringList{LiveCustomizationController::chordSettingsKey()});
    // AGENT-CONTRACT: the terminal launch policy. A `Terminal=true` desktop
    // entry runs inside QQ_Term (gui-apps/qqterm), whose `-e PROGRAM ARG...`
    // form takes the command verbatim and never shell-interprets it, which is
    // exactly the shape LaunchExecutor appends to this prefix. Leaving the
    // prefix empty is what made every Terminal=true entry refuse to launch.
    // QQ_Term is a runtime dependency of the desktop package, not a build
    // dependency of this shell: if it is absent the spawn fails with a
    // truthful diagnostic rather than falling back to some other terminal.
    m_launcherApplet = std::make_unique<LauncherAppletComposition>(
        m_applets, m_appletPolicy, std::move(launcherRoots),
        *m_settingsClient, QDBusConnection::sessionBus(),
        QStringList{QStringLiteral("qqterm"), QStringLiteral("-e")});
    if (!m_launcherApplet->start(error)) {
        return false;
    }
    initializeLauncherShortcut();
    return true;
}

void ShellRuntimeApplication::initializeLauncherShortcut()
{
    auto *access = m_launcherApplet->access();
    if (access == nullptr) {
        // A preview or a policy-denied launcher has no controller; the panel
        // shows its disabled fallback and the key has nothing to open.
        return;
    }
    m_launcherShortcutRegistrar = std::make_unique<KGlobalAccelShortcutRegistrar>();
    m_launcherShortcut =
        std::make_unique<LauncherShortcutProducer>(*m_launcherShortcutRegistrar);
    connect(m_launcherShortcut.get(), &LauncherShortcutProducer::openRequested,
            access, &Launcher::LauncherAppletController::requestOpen);
    if (!m_launcherShortcut->registrationRequestAccepted()) {
        qWarning().noquote()
            << "QindaQt shell could not submit the launcher shortcut;"
               " the panel button and the dock entry remain available";
    }
}

// The gather overview (the arrangement the upper-left corner used to raise in
// KWin). Mirrors initializeLauncherShortcut: the composition borrows the
// task-list access object, so this runs only after that composition started.
void ShellRuntimeApplication::initializeGatherOverview()
{
    auto *taskList = m_taskListApplet ? m_taskListApplet->access() : nullptr;
    if (taskList == nullptr) {
        // Fail-closed by construction: with no task-list controller there are
        // no windows to gather and no authority to act on them. The panel
        // button shows its disabled fallback and the key opens nothing.
        return;
    }
    m_gatherOverview = std::make_unique<GatherOverviewComposition>(
        m_application, m_engine, m_taskListApplet->iconNameResolver());
    m_gatherOverview->setTaskListAccess(taskList);
    m_gatherOverview->start();

    m_gatherOverviewRegistrar = std::make_unique<KGlobalAccelShortcutRegistrar>();
    m_gatherOverviewShortcut = std::make_unique<GatherOverviewShortcutProducer>(
        *m_gatherOverviewRegistrar);
    connect(m_gatherOverviewShortcut.get(),
            &GatherOverviewShortcutProducer::toggleRequested,
            m_gatherOverview.get(), &GatherOverviewComposition::toggle);
    if (!m_gatherOverviewShortcut->registrationRequestAccepted()) {
        qWarning().noquote()
            << "QindaQt shell could not submit the gather overview shortcut;"
               " the panel button remains available";
    } else if (!m_gatherOverviewShortcut->activeBindingPresent()) {
        // AGENT-GUARD: accepted and unbound are different outcomes, and only
        // the second one is quiet. KGlobalAccel accepts a registration whose
        // default key another component already owns and simply leaves the
        // active binding empty, so the key does nothing while everything
        // looks fine. Say so - this is how Meta+G shipped dead once.
        qWarning().noquote()
            << "QindaQt shell registered the gather overview action but it has"
               " no active key binding ("
            << GatherOverviewShortcutProducer::defaultShortcut().toString()
            << "is likely taken); the panel button and the upper-left corner"
               " still work";
    }
}

void ShellRuntimeApplication::initializeServiceAppletCompositions(
    const Profiles::LayoutProfile &profile)
{
    m_audioApplet =
        std::make_unique<AudioAppletComposition>(m_applets, m_appletPolicy);
    m_bluetoothApplet =
        std::make_unique<BluetoothAppletComposition>(m_applets, m_appletPolicy);
    m_agentUsageApplet = std::make_unique<AgentUsageAppletComposition>(m_applets, m_appletPolicy);
    m_networkApplet =
        std::make_unique<NetworkAppletComposition>(m_applets, m_appletPolicy);
    m_firewallApplet =
        std::make_unique<FirewallAppletComposition>(m_applets, m_appletPolicy);
    m_linkApplet =
        std::make_unique<LinkAppletComposition>(m_applets, m_appletPolicy);
    // The launcher runtime is initialized before this function (see
    // ShellRuntimeApplication::initialize); "Open QindaLink" borrows it.
    m_linkApplet->attachLauncher(m_launcherApplet->access());
    m_keyringApplet =
        std::make_unique<KeyringAppletComposition>(m_applets, m_appletPolicy);
    m_smartLightsApplet =
        std::make_unique<SmartLightsAppletComposition>(m_applets, m_appletPolicy);
    m_obsApplet =
        std::make_unique<ObsAppletComposition>(m_applets, m_appletPolicy);
    m_powerApplet =
        std::make_unique<PowerAppletComposition>(m_applets, m_appletPolicy);
    const QDBusConnection sessionBus = QDBusConnection::sessionBus();
    m_voiceApplet = std::make_unique<VoiceAppletComposition>(
        m_applets, m_appletPolicy, *m_settingsClient, sessionBus);
    m_clipboardApplet = std::make_unique<ClipboardAppletComposition>(
        m_applets, m_appletPolicy, *m_settingsClient, sessionBus);
    m_windowActionsTransport = std::make_unique<
        ShellWindowActionsClient::QtShellWindowActionsTransport>(sessionBus);
    m_windowActionsClient = std::make_unique<
        ShellWindowActionsClient::ShellWindowActionsClient>(
            *m_windowActionsTransport);
    m_globalMenuApplet = std::make_unique<GlobalMenuAppletComposition>(
        m_applets, m_appletPolicy, sessionBus, *m_windowActionsClient);
    // ADR-0230: the Wine PE-icon cache root rides last in the task list's
    // confined icon roots so every real themed icon still wins.
    const QStringList taskListIconRoots =
        Icons::IconRuntime::freedesktopIconRoots(
            m_dataRoots.dataHome, m_dataRoots.dataDirectories)
        + QStringList{Icons::IconRuntime::wineCacheIconRoot()};
    m_taskListApplet = std::make_unique<TaskListAppletComposition>(
        m_applets, m_appletPolicy, sessionBus, *m_windowActionsClient,
        Icons::IconRuntime::freedesktopApplicationRoots(
            m_dataRoots.dataHome, m_dataRoots.dataDirectories),
        taskListIconRoots,
        QStringList{effectiveIconTheme()});
    QString taskListError;
    if (!m_taskListApplet->start(&taskListError)) {
        qWarning().noquote()
            << "QindaQt shell could not start Task List facts:" << taskListError;
    }
    // ADR-0440: tell the link service which window has focus (shell-only Focus.Publish).
    m_linkFocusRelay = std::make_unique<LinkFocusRelay>(sessionBus, [this] {
        return LinkFocusRelay::factJson(
            m_windowActionsClient->identitySnapshot(),
            [this](const QString &windowId, QString *appId, QString *title) {
                return m_taskListApplet->windowFacts(windowId, appId, title);
            });
    });
    connect(m_windowActionsClient.get(),
            &ShellWindowActionsClient::ShellWindowActionsClient::identityChanged,
            m_linkFocusRelay.get(), [this] { m_linkFocusRelay->refresh(); });
    m_linkFocusRelay->start();
    // Borrowed settings/controller wiring for the persisted user task order;
    // both collaborators are owned above and outlive this helper.
    if (m_taskListApplet->access() != nullptr) {
        m_taskListApplet->access()->installPreviewProvider(&m_engine);
        m_taskOrderPersistence =
            std::make_unique<TaskOrderPersistence>(*m_settingsClient,
                                                   *m_taskListApplet->access());
        m_taskOrderPersistence->start();
    }
    initializeGatherOverview();

    // The tray's icon-theme lookup roots are the freedesktop icon locations
    // beneath every generic data root; the renderer canonicalizes and
    // confines every candidate beneath these injected roots.
    QStringList statusNotifierIconRoots;
    const auto dataRoots =
        QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation);
    statusNotifierIconRoots.reserve(dataRoots.size());
    for (const QString &base : dataRoots) {
        statusNotifierIconRoots.append(base + QStringLiteral("/icons"));
    }
    m_statusNotifierApplet = std::make_unique<StatusNotifierAppletComposition>(
        m_applets, m_appletPolicy, sessionBus, statusNotifierIconRoots);
    followGlobalMenuLayout(profile);
    connect(m_windowActionsClient.get(),
            &ShellWindowActionsClient::ShellWindowActionsClient::identityChanged,
            this, [this] {
                if (m_windowActionsClient->identitySnapshot()) {
                    m_windowActionsRetry.stop();
                } else {
                    m_windowActionsRetry.start();
                }
            });
}

void ShellRuntimeApplication::followGlobalMenuLayout(
    const Profiles::LayoutProfile &profile)
{
    if (!m_globalMenuApplet) {
        return;
    }
    const bool wasResident = m_globalMenuApplet->registrarResident();
    m_globalMenuApplet->followLayout(
        GlobalMenuAppletComposition::layoutHostsGlobalMenu(
            profile, m_applets, m_appletPolicy));
    const bool resident = m_globalMenuApplet->registrarResident();
    if (resident != wasResident) {
        qInfo().noquote()
            << (resident
                    ? "QindaQt shell owns the AppMenu registrar for layout"
                    : "QindaQt shell released the AppMenu registrar;"
                      " applications keep in-window menus in layout")
            << profile.id;
    }
    followDesktopMenuLayout(profile);
}

void ShellRuntimeApplication::startSettingsClients()
{
    QString settingsError;
    if (!m_settingsClient->start(&settingsError)) {
        qWarning().noquote()
            << "QindaQt shell could not start Settings1; launcher persistence"
               " and clipboard settings remain unavailable:"
            << settingsError;
    }
    QString customizationError;
    if (!m_customizationSettingsClient->start(&customizationError)) {
        qWarning().noquote()
            << "QindaQt shell could not start the Settings1 customization"
               " chord scope; the default chord holds:"
            << customizationError;
    }
    QString quietingError;
    if (!m_quietingSettingsClient->start(&quietingError)) {
        qWarning().noquote()
            << "QindaQt shell could not start the Settings1 notification"
               " quieting scope:"
            << quietingError;
    }
}

} // namespace QindaQt::Shell
