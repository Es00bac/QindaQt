// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/applet_host/capability_policy_loader.h"
#include "qindaqt/applet_runtime/applet_instance_resolver.h"
#include "qindaqt/applet_runtime/builtin_applet_registry.h"
#include "qindaqt/applets/manifest_catalog.h"
#include "qindaqt/profiles/profile_catalog.h"

#include <QtTest>

using namespace QindaQt;

namespace {

struct Fixture {
    Applets::ManifestCatalog catalog;
    AppletHost::CapabilityPolicy policy;
    AppletRuntime::BuiltinAppletRegistry registry =
        AppletRuntime::BuiltinAppletRegistry::firstParty();

    bool load(QString *error)
    {
        if (!catalog.loadDirectory(
                QStringLiteral(QINDAQT_SOURCE_DIR "/data/applets"), error)) {
            return false;
        }
        const auto loaded = AppletHost::CapabilityPolicyLoader::fromFile(
            QStringLiteral(QINDAQT_SOURCE_DIR "/data/applet-policy/default.json"));
        if (!loaded.ok) {
            *error = loaded.error;
            return false;
        }
        policy = loaded.policy;
        return true;
    }
};

Profiles::AppletSpec instance(QString plugin)
{
    return {.id = QStringLiteral("instance"),
            .plugin = std::move(plugin),
            .settings = {{QStringLiteral("zone"), QStringLiteral("start")}}};
}

} // namespace

class AppletInstanceResolverTests final : public QObject {
    Q_OBJECT

private slots:
    void resolvesAuditedBuiltinsAndCapabilities();
    void resolvesNotificationCenterForEveryPanelPlacement();
    void resolvesLegacySystemTrayThroughCompiledRenderer();
    void rejectsMissingManifestsAndUnsupportedPlacements();
    void requiresTheCompiledImplementationRegistry();
    void exposesCapabilitiesOnlyForRegisteredImplementations();
    void carriesDeniedCapabilitiesWithoutInventingAuthority();
    void stockProfilesPlaceOneResolvedLauncher();
    void stockProfilesPlaceOneResolvedClipboardInUtilitySlot();
    void stockProfilesPlaceOneResolvedKeyringBesideTheClipboard();
    void stockProfilesPlaceHostedTaskListWhereWorkflowExposesTasks();
    void stockProfilesPlaceOneResolvedStatusNotifier();
    void resolvesDesktopZoneWithoutAPanelEdge();
    void globalMenuUsesLeastAuthorityAndStockTopPanels();
    void globalMenuResolvesOnVerticalPanelsWithLeastAuthority();
    void desktopControlsResolveReadyInEveryStockPlacement();
    void networkAppletResolvesInStockAndVerticalPlacements();
    void agentUsageResolvesBesideStatusAcrossAllProfiles();
    void firewallAppletResolvesWithSecurityReadOnly();
    void linkAppletResolvesWithPhoneTokens();
    void keyringAppletResolvesWithKeyringTokens();
};

void AppletInstanceResolverTests::resolvesAuditedBuiltinsAndCapabilities()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));

    const auto clock = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("clock")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(clock.ready(), qPrintable(clock.diagnostic));
    QCOMPARE(clock.entryPoint, QStringLiteral("qindaqt.applets.clock"));
    QVERIFY(clock.grantedCapabilities.isEmpty());
    QCOMPARE(clock.toVariantMap().value(QStringLiteral("runtime"))
                 .toMap().value(QStringLiteral("status")).toString(),
             QStringLiteral("ready"));

    const QStringList expectedEntryPoints{
        QStringLiteral("qindaqt.applets.active-application"),
        QStringLiteral("qindaqt.applets.agent-usage"),
        QStringLiteral("qindaqt.applets.application-tiles"),
        QStringLiteral("qindaqt.applets.atelier-card"),
        QStringLiteral("qindaqt.applets.audio"),
        QStringLiteral("qindaqt.applets.bluetooth"),
        // Desktop-zone date card (ADR-0455); sorted position.
        QStringLiteral("qindaqt.applets.chapter-card"),
        QStringLiteral("qindaqt.applets.clipboard"),
        QStringLiteral("qindaqt.applets.clock"),
        QStringLiteral("qindaqt.applets.command-hud"),
        QStringLiteral("qindaqt.applets.command-palette"),
        QStringLiteral("qindaqt.applets.dashboard"),
        // Worn Luna desktop experience (ADR-0124/ADR-0125); sorted position.
        QStringLiteral("qindaqt.applets.desktop-icons"),
        // Firewall over public Firewall1 (ADR-0431); sorted position.
        QStringLiteral("qindaqt.applets.firewall"),
        // The gather overview (ADR-0232); sorted position.
        QStringLiteral("qindaqt.applets.gather-overview"),
        QStringLiteral("qindaqt.applets.global-menu"),
        // Keyring lock indicator (ADR-0467); sorted position.
        QStringLiteral("qindaqt.applets.keyring"),
        QStringLiteral("qindaqt.applets.kinetica-card"),
        QStringLiteral("qindaqt.applets.launcher"),
        // QindaLink phone chip (ADR-0437); sorted position.
        QStringLiteral("qindaqt.applets.link"),
        // Network over public Network1 (ADR-0258); sorted position.
        QStringLiteral("qindaqt.applets.network"),
        QStringLiteral("qindaqt.applets.notification-center"),
        // Streaming control surface (ADR-0198/ADR-0199); sorted position.
        QStringLiteral("qindaqt.applets.obs"),
        QStringLiteral("qindaqt.applets.overview-trigger"),
        QStringLiteral("qindaqt.applets.places-menu"),
        QStringLiteral("qindaqt.applets.power"),
        QStringLiteral("qindaqt.applets.quick-launch"),
        QStringLiteral("qindaqt.applets.show-desktop"),
        QStringLiteral("qindaqt.applets.smart-lights"),
        QStringLiteral("qindaqt.applets.start-menu"),
        QStringLiteral("qindaqt.applets.status-notifier"),
        QStringLiteral("qindaqt.applets.system-menu"),
        QStringLiteral("qindaqt.applets.system-status"),
        QStringLiteral("qindaqt.applets.task-list"),
        // The desktop's voice contract consumer (ADR-0233); sorted position.
        QStringLiteral("qindaqt.applets.voice"),
        QStringLiteral("qindaqt.applets.workspace-switcher"),
        QStringLiteral("qindaqt.applets.workspace-tiles")};
    QCOMPARE(fixture.registry.entryPoints(), expectedEntryPoints);

    const auto audio = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("audio")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(audio.ready(), qPrintable(audio.diagnostic));
    QCOMPARE(audio.entryPoint, QStringLiteral("qindaqt.applets.audio"));
    QCOMPARE(audio.grantedCapabilities,
             QStringList({QStringLiteral("audio.control"),
                          QStringLiteral("audio.read")}));

    const auto power = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("power")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(power.ready(), qPrintable(power.diagnostic));
    QCOMPARE(power.entryPoint, QStringLiteral("qindaqt.applets.power"));
    QCOMPARE(power.grantedCapabilities,
             QStringList({QStringLiteral("power.control"),
                          QStringLiteral("power.read")}));

    const auto bluetooth = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("bluetooth")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(bluetooth.ready(), qPrintable(bluetooth.diagnostic));
    QCOMPARE(bluetooth.entryPoint, QStringLiteral("qindaqt.applets.bluetooth"));
    QCOMPARE(bluetooth.grantedCapabilities,
             QStringList({QStringLiteral("bluetooth.control"),
                          QStringLiteral("bluetooth.read")}));

    const auto clipboard = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("clipboard")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(clipboard.ready(), qPrintable(clipboard.diagnostic));
    QCOMPARE(clipboard.entryPoint, QStringLiteral("qindaqt.applets.clipboard"));
    QCOMPARE(clipboard.grantedCapabilities,
             QStringList({QStringLiteral("clipboard.read"),
                          QStringLiteral("clipboard.write")}));

    const auto taskList = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("task-list")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(taskList.ready(), qPrintable(taskList.diagnostic));
    QCOMPARE(taskList.entryPoint, QStringLiteral("qindaqt.applets.task-list"));
    QCOMPARE(taskList.grantedCapabilities,
             QStringList({QStringLiteral("windows.activate"),
                          QStringLiteral("windows.manage"),
                          QStringLiteral("windows.read")}));
    const auto statusNotifier = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("status-notifier")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(statusNotifier.ready(), qPrintable(statusNotifier.diagnostic));
    QCOMPARE(statusNotifier.entryPoint, QStringLiteral("qindaqt.applets.status-notifier"));
    QCOMPARE(statusNotifier.grantedCapabilities,
             QStringList({QStringLiteral("status-items.activate"),
                          QStringLiteral("status-items.read")}));
}

void AppletInstanceResolverTests::resolvesLegacySystemTrayThroughCompiledRenderer()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    const auto legacy = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("system-tray")), Profiles::Edge::Bottom,
        fixture.catalog, fixture.policy, fixture.registry);
    const auto current = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("status-notifier")), Profiles::Edge::Bottom,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(legacy.ready(), qPrintable(legacy.diagnostic));
    QVERIFY(current.ready());
    QCOMPARE(legacy.entryPoint, current.entryPoint);
    QCOMPARE(legacy.grantedCapabilities, current.grantedCapabilities);
}

void AppletInstanceResolverTests::resolvesNotificationCenterForEveryPanelPlacement()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));

    const QList<Profiles::Edge> edges{Profiles::Edge::Top,
                                      Profiles::Edge::Bottom,
                                      Profiles::Edge::Left,
                                      Profiles::Edge::Right};
    const QStringList zones{QStringLiteral("start"),
                            QStringLiteral("center"),
                            QStringLiteral("end"),
                            QStringLiteral("fill")};
    for (const Profiles::Edge edge : edges) {
        for (const QString &zone : zones) {
            auto notificationCenter = instance(QStringLiteral("notification-center"));
            notificationCenter.settings[QStringLiteral("zone")] = zone;
            const auto resolved = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                notificationCenter, edge, fixture.catalog, fixture.policy,
                fixture.registry);
            QVERIFY2(resolved.ready(), qPrintable(resolved.diagnostic));
            QCOMPARE(resolved.entryPoint,
                     QStringLiteral("qindaqt.applets.notification-center"));
            QVERIFY(resolved.grantedCapabilities.isEmpty());
        }
    }
}

void AppletInstanceResolverTests::rejectsMissingManifestsAndUnsupportedPlacements()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));

    const auto missing = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("weather-forecast")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QCOMPARE(AppletRuntime::toString(missing.status),
             QStringLiteral("missing-manifest"));
    QVERIFY(!missing.diagnostic.isEmpty());

    const auto verticalControl = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("active-application")), Profiles::Edge::Left,
        fixture.catalog, fixture.policy, fixture.registry);
    QCOMPARE(AppletRuntime::toString(verticalControl.status),
             QStringLiteral("placement-rejected"));
    QCOMPARE(verticalControl.entryPoint,
             QStringLiteral("qindaqt.applets.active-application"));

    auto badZone = instance(QStringLiteral("clock"));
    badZone.settings[QStringLiteral("zone")] = QStringLiteral("diagonal");
    const auto rejectedZone = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        badZone, Profiles::Edge::Top, fixture.catalog, fixture.policy,
        fixture.registry);
    QCOMPARE(AppletRuntime::toString(rejectedZone.status),
             QStringLiteral("placement-rejected"));

    const auto invalidEdge = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("clock")), static_cast<Profiles::Edge>(99),
        fixture.catalog, fixture.policy, fixture.registry);
    QCOMPARE(AppletRuntime::toString(invalidEdge.status),
             QStringLiteral("placement-rejected"));
}

void AppletInstanceResolverTests::requiresTheCompiledImplementationRegistry()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    const AppletRuntime::BuiltinAppletRegistry empty(QStringList{});

    const auto rejected = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("notification-center")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, empty);

    QCOMPARE(AppletRuntime::toString(rejected.status),
             QStringLiteral("implementation-unavailable"));
}

void AppletInstanceResolverTests::exposesCapabilitiesOnlyForRegisteredImplementations()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));

    // The first-party registry now contains the launcher (L1); an
    // implementation missing from the evaluated registry still fails closed.
    const AppletRuntime::BuiltinAppletRegistry withoutLauncher(
        QStringList{QStringLiteral("qindaqt.applets.clock")});
    const auto unavailable = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("launcher")), Profiles::Edge::Bottom,
        fixture.catalog, fixture.policy, withoutLauncher);
    QCOMPARE(AppletRuntime::toString(unavailable.status),
             QStringLiteral("implementation-unavailable"));
    QVERIFY(unavailable.grantedCapabilities.isEmpty());

    const auto registered = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("launcher")), Profiles::Edge::Bottom,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(registered.ready(), qPrintable(registered.diagnostic));
    QCOMPARE(registered.grantedCapabilities,
             QStringList{QStringLiteral("applications.launch")});
}

void AppletInstanceResolverTests::carriesDeniedCapabilitiesWithoutInventingAuthority()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    fixture.policy.auditedBuiltinDefault =
        AppletHost::CapabilityDisposition::Deny;
    const AppletRuntime::BuiltinAppletRegistry registry(
        QStringList{QStringLiteral("qindaqt.applets.launcher")});

    const auto launcher = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("launcher")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, registry);

    QVERIFY2(launcher.ready(), qPrintable(launcher.diagnostic));
    QVERIFY(launcher.grantedCapabilities.isEmpty());
}

void AppletInstanceResolverTests::resolvesDesktopZoneWithoutAPanelEdge()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));

    // The desktop-icons instance anchors to the desktop surface (ADR-0125):
    // it resolves without a panel edge through the dedicated desktop gate.
    auto desktopInstance = instance(QStringLiteral("desktop-icons"));
    desktopInstance.settings[QStringLiteral("zone")] = QStringLiteral("desktop");
    const auto resolved = AppletRuntime::AppletInstanceResolver::resolveDesktopBuiltin(
        desktopInstance, fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(resolved.ready(), qPrintable(resolved.diagnostic));
    QCOMPARE(resolved.entryPoint, QStringLiteral("qindaqt.applets.desktop-icons"));
    QCOMPARE(resolved.grantedCapabilities,
             QStringList{QStringLiteral("applications.launch")});

    // ADR-0455: the chapter card is a desktop-only applet with no authority.
    const auto card = AppletRuntime::AppletInstanceResolver::resolveDesktopBuiltin(
        instance(QStringLiteral("chapter-card")), fixture.catalog, fixture.policy,
        fixture.registry);
    QVERIFY2(card.ready(), qPrintable(card.diagnostic));
    QCOMPARE(card.entryPoint, QStringLiteral("qindaqt.applets.chapter-card"));
    QVERIFY(card.grantedCapabilities.isEmpty());
    // Desktop only: a panel placement is rejected.
    const auto onPanel = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("chapter-card")), Profiles::Edge::Top, fixture.catalog,
        fixture.policy, fixture.registry);
    QCOMPARE(AppletRuntime::toString(onPanel.status), QStringLiteral("placement-rejected"));

    // Fail closed: a panel applet has no desktop zone in its manifest, so the
    // desktop resolver rejects it instead of hosting it on the surface.
    const auto rejected = AppletRuntime::AppletInstanceResolver::resolveDesktopBuiltin(
        instance(QStringLiteral("clock")), fixture.catalog, fixture.policy,
        fixture.registry);
    QCOMPARE(AppletRuntime::toString(rejected.status),
             QStringLiteral("placement-rejected"));
}

void AppletInstanceResolverTests::stockProfilesPlaceOneResolvedLauncher()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));
    // One stock profile per distinct feel: Classic Taskbar, Centered Taskbar,
    // Minimal, Menu and Dock, XFCE, Unity, GNOME overview, NeXT dock, Corner
    // Bar, Program Groups (ADR-0268), the QindaQt signature layout, and the
    // Harmony line's Neon Confluence profile with its vertical Shelf variant
    // (neon-confluence, neon-confluence-shelf).
    QCOMPARE(profiles.profiles().size(), 16);

    for (const auto &profile : profiles.profiles()) {
        // AGENT-NOTE: the menu slot is the launcher by default, but the Bliss
        // profile opts its menu instance into the start-menu presentation
        // (ADR-0124). Exactly one resolved menu applet per stock profile.
        int menuAppletCount = 0;
        for (const auto &panel : profile.panels) {
            for (const auto &applet : panel.applets) {
                // ADR-0224: application-launcher is the launcher under its
                // own manifest name, so a rail profile can ask for the large
                // square tile. It is still the one menu slot.
                const bool isMenuApplet =
                    applet.plugin == QLatin1String("launcher")
                    || applet.plugin == QLatin1String("application-launcher")
                    || applet.plugin == QLatin1String("start-menu");
                if (!isMenuApplet) {
                    continue;
                }
                ++menuAppletCount;
                const auto resolved =
                    AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                        applet, panel.edge, fixture.catalog, fixture.policy,
                        fixture.registry);
                QVERIFY2(resolved.ready(),
                         qPrintable(profile.id + QStringLiteral(": ")
                                    + resolved.diagnostic));
                QCOMPARE(resolved.entryPoint,
                         QStringLiteral("qindaqt.applets.")
                             + (applet.plugin == QLatin1String("start-menu")
                                    ? QStringLiteral("start-menu")
                                    : QStringLiteral("launcher")));
                QCOMPARE(resolved.grantedCapabilities,
                         QStringList{QStringLiteral("applications.launch")});
            }
        }
        QCOMPARE(menuAppletCount, 1);
    }
}

void AppletInstanceResolverTests::stockProfilesPlaceOneResolvedClipboardInUtilitySlot()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));

    for (const auto &profile : profiles.profiles()) {
        int clipboardCount = 0;
        for (const auto &panel : profile.panels) {
            QString notificationZone;
            QString clipboardZone;
            for (const auto &applet : panel.applets) {
                const QString zone = applet.settings
                    .value(QStringLiteral("zone"), QStringLiteral("start"))
                    .toString();
                if (applet.plugin == QLatin1String("notification-center")) {
                    notificationZone = zone;
                }
                if (applet.plugin != QLatin1String("clipboard")) {
                    continue;
                }
                ++clipboardCount;
                clipboardZone = zone;
                const auto resolved =
                    AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                        applet, panel.edge, fixture.catalog, fixture.policy,
                        fixture.registry);
                QVERIFY2(resolved.ready(), qPrintable(profile.id + QStringLiteral(": ")
                                                       + resolved.diagnostic));
                QCOMPARE(resolved.entryPoint,
                         QStringLiteral("qindaqt.applets.clipboard"));
                QCOMPARE(resolved.grantedCapabilities,
                         QStringList({QStringLiteral("clipboard.read"),
                                      QStringLiteral("clipboard.write")}));
            }
            if (!clipboardZone.isEmpty()) {
                QVERIFY2(!notificationZone.isEmpty(), qPrintable(profile.id));
                QCOMPARE(clipboardZone, notificationZone);
            }
        }
        // AGENT-NOTE: qinda-bliss deliberately ships without a clipboard tray
        // slot — the XP taskbar it reproduces has no utility chip there
        // (ADR-0124). Every other stock profile keeps exactly one.
        const int expectedClipboardCount =
            profile.id == QLatin1String("qinda-bliss") ? 0 : 1;
        QCOMPARE(clipboardCount, expectedClipboardCount);
    }
}

void AppletInstanceResolverTests::stockProfilesPlaceOneResolvedKeyringBesideTheClipboard()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));

    for (const auto &profile : profiles.profiles()) {
        int keyringCount = 0;
        for (const auto &panel : profile.panels) {
            for (qsizetype index = 0; index < panel.applets.size(); ++index) {
                const auto &applet = panel.applets.at(index);
                if (applet.plugin != QLatin1String("keyring")) {
                    continue;
                }
                ++keyringCount;
                const auto resolved =
                    AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                        applet, panel.edge, fixture.catalog, fixture.policy,
                        fixture.registry);
                QVERIFY2(resolved.ready(), qPrintable(profile.id + QStringLiteral(": ")
                                                       + resolved.diagnostic));
                QCOMPARE(resolved.entryPoint, QStringLiteral("qindaqt.applets.keyring"));
                QCOMPARE(resolved.grantedCapabilities,
                         QStringList({QStringLiteral("keyring.control"),
                                      QStringLiteral("keyring.read")}));
                // Beside the clipboard: the keyring lock sits directly before
                // it, in the same zone, so the two utility chips stay together.
                QVERIFY2(index + 1 < panel.applets.size(), qPrintable(profile.id));
                const auto &next = panel.applets.at(index + 1);
                QCOMPARE(next.plugin, QStringLiteral("clipboard"));
                QCOMPARE(next.settings.value(QStringLiteral("zone")),
                         applet.settings.value(QStringLiteral("zone")));
            }
        }
        // AGENT-NOTE: qinda-bliss ships no utility chips (ADR-0124), so it
        // carries neither a clipboard nor a keyring slot. Every other stock
        // profile keeps exactly one keyring lock beside its clipboard.
        const int expected = profile.id == QLatin1String("qinda-bliss") ? 0 : 1;
        QCOMPARE(keyringCount, expected);
    }
}

void AppletInstanceResolverTests::stockProfilesPlaceHostedTaskListWhereWorkflowExposesTasks()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));

    for (const auto &profile : profiles.profiles()) {
        int taskListCount = 0;
        for (const auto &panel : profile.panels) {
            for (const auto &applet : panel.applets) {
                // ADR-0224: grouped-task-list and centered-task-list are the
                // task list under their own manifest names, so a rail or a
                // centred taskbar can ask for its own tile shape. Each still
                // counts as the one hosted task list.
                if (applet.plugin != QLatin1String("task-list")
                    && applet.plugin != QLatin1String("grouped-task-list")
                    && applet.plugin != QLatin1String("centered-task-list")) {
                    continue;
                }
                ++taskListCount;
                const auto resolved =
                    AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                        applet, panel.edge, fixture.catalog, fixture.policy,
                        fixture.registry);
                QVERIFY2(resolved.ready(), qPrintable(profile.id
                                                       + QStringLiteral(": ")
                                                       + resolved.diagnostic));
                QCOMPARE(resolved.entryPoint,
                         QStringLiteral("qindaqt.applets.task-list"));
                QCOMPARE(resolved.grantedCapabilities,
                         QStringList({QStringLiteral("windows.activate"),
                                      QStringLiteral("windows.manage"),
                                      QStringLiteral("windows.read")}));
            }
        }
        const bool panelTasksExpected = profile.workflow.taskList
                != QLatin1String("hidden")
            && profile.workflow.taskList != QLatin1String("overview-only");
        QCOMPARE(taskListCount, panelTasksExpected ? 1 : 0);
    }
}

void AppletInstanceResolverTests::stockProfilesPlaceOneResolvedStatusNotifier()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));

    for (const auto &profile : profiles.profiles()) {
        int statusNotifierCount = 0;
        for (const auto &panel : profile.panels) {
            for (const auto &applet : panel.applets) {
                if (applet.plugin != QLatin1String("status-notifier")) {
                    continue;
                }
                ++statusNotifierCount;
                const auto resolved =
                    AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                        applet, panel.edge, fixture.catalog, fixture.policy,
                        fixture.registry);
                QVERIFY2(resolved.ready(), qPrintable(profile.id + QStringLiteral(": ")
                                                       + resolved.diagnostic));
                QCOMPARE(resolved.entryPoint,
                         QStringLiteral("qindaqt.applets.status-notifier"));
                QCOMPARE(resolved.grantedCapabilities,
                         QStringList({QStringLiteral("status-items.activate"),
                                      QStringLiteral("status-items.read")}));
            }
        }
        QCOMPARE(statusNotifierCount, 1);
    }
}

void AppletInstanceResolverTests::globalMenuUsesLeastAuthorityAndStockTopPanels()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));

    int enabledFamilies = 0;
    for (const auto &profile : profiles.profiles()) {
        int menuCount = 0;
        for (const auto &panel : profile.panels) {
            for (const auto &applet : panel.applets) {
                if (applet.plugin != QLatin1String("global-menu")) {
                    continue;
                }
                ++menuCount;
                QCOMPARE(static_cast<int>(panel.edge),
                         static_cast<int>(Profiles::Edge::Top));
                const auto resolved =
                    AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                        applet, panel.edge, fixture.catalog, fixture.policy,
                        fixture.registry);
                QVERIFY2(resolved.ready(), qPrintable(resolved.diagnostic));
                QCOMPARE(resolved.entryPoint,
                         QStringLiteral("qindaqt.applets.global-menu"));
                QCOMPARE(resolved.grantedCapabilities,
                         QStringList{QStringLiteral("global-menu.read")});
            }
        }
        QCOMPARE(menuCount, profile.workflow.globalMenu ? 1 : 0);
        if (profile.workflow.globalMenu) {
            ++enabledFamilies;
        }
    }
    // Menu and Dock, Unity, QindaQt, both Neon Confluence profiles, and Qind
    // Qompany (ADR-0455) opt
    // into the global menu workflow.
    QCOMPARE(enabledFamilies, 8);
}

void AppletInstanceResolverTests::globalMenuResolvesOnVerticalPanelsWithLeastAuthority()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    const auto resolveMenu = [&fixture](const QString &zone, Profiles::Edge edge) {
        auto menu = instance(QStringLiteral("global-menu"));
        menu.settings[QStringLiteral("zone")] = zone;
        return AppletRuntime::AppletInstanceResolver::resolveBuiltin(
            menu, edge, fixture.catalog, fixture.policy, fixture.registry);
    };
    const auto top = resolveMenu(QStringLiteral("start"), Profiles::Edge::Top);
    QVERIFY2(top.ready(), qPrintable(top.diagnostic));
    // A user-authored side panel hosts the compiled vertical layout with the same
    // entry point; policy still grants only global-menu.read.
    for (const Profiles::Edge edge : {Profiles::Edge::Left, Profiles::Edge::Right}) {
        for (const QString &zone : {QStringLiteral("start"), QStringLiteral("center"),
                                    QStringLiteral("fill")}) {
            const auto resolved = resolveMenu(zone, edge);
            QVERIFY2(resolved.ready(), qPrintable(zone + QStringLiteral(": ") + resolved.diagnostic));
            QCOMPARE(resolved.entryPoint, top.entryPoint);
            QCOMPARE(resolved.grantedCapabilities, QStringList{QStringLiteral("global-menu.read")});
        }
        for (const QString &zone : {QStringLiteral("end"), QStringLiteral("diagonal")}) {
            QCOMPARE(AppletRuntime::toString(resolveMenu(zone, edge).status),
                     QStringLiteral("placement-rejected"));
        }
    }
    QCOMPARE(AppletRuntime::toString(
                 resolveMenu(QStringLiteral("start"), static_cast<Profiles::Edge>(99)).status),
             QStringLiteral("placement-rejected"));
}

void AppletInstanceResolverTests::desktopControlsResolveReadyInEveryStockPlacement()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));

    // AGENT-CONTRACT: these are the thirteen stock plugin ids the desktop
    // controls lane owns (docs/wiki/shell/desktop-controls.md). Every stock
    // instance of each must pass all five gates in its own panel placement.
    const QStringList desktopControls{
        QStringLiteral("active-application"), QStringLiteral("application-tiles"),
        QStringLiteral("command-hud"),
        QStringLiteral("command-palette"), QStringLiteral("dashboard"),
        QStringLiteral("overview-trigger"), QStringLiteral("places-menu"),
        QStringLiteral("quick-launch"), QStringLiteral("show-desktop"),
        QStringLiteral("system-menu"), QStringLiteral("system-status"),
        QStringLiteral("workspace-switcher"), QStringLiteral("workspace-tiles")};
    QSet<QString> seen;
    for (const auto &profile : profiles.profiles()) {
        for (const auto &panel : profile.panels) {
            for (const auto &applet : panel.applets) {
                if (!desktopControls.contains(applet.plugin)) {
                    continue;
                }
                const auto resolved = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                    applet, panel.edge, fixture.catalog, fixture.policy, fixture.registry);
                QVERIFY2(resolved.ready(),
                         qPrintable(QStringLiteral("%1/%2/%3: %4")
                                        .arg(profile.id, panel.id, applet.plugin,
                                             resolved.diagnostic)));
                QCOMPARE(resolved.entryPoint,
                         QStringLiteral("qindaqt.applets.") + applet.plugin);
                seen.insert(applet.plugin);
            }
        }
    }
    for (const QString &plugin : desktopControls) {
        QVERIFY2(seen.contains(plugin),
                 qPrintable(QStringLiteral("no stock profile places %1").arg(plugin)));
    }

    // Least authority: the workspace controls never receive window activation
    // and the HUD receives only menu observation.
    const auto switcher = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("workspace-switcher")), Profiles::Edge::Left,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(switcher.ready(), qPrintable(switcher.diagnostic));
    QCOMPARE(switcher.grantedCapabilities,
             QStringList({QStringLiteral("windows.manage"), QStringLiteral("windows.read")}));
    const auto hud = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("command-hud")), Profiles::Edge::Top,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(hud.ready(), qPrintable(hud.diagnostic));
    QCOMPARE(hud.grantedCapabilities, QStringList{QStringLiteral("global-menu.read")});
    // ADR-0265: the dock reads running windows for its indicators and brings a
    // running pinned application forward; it never manages windows.
    const auto dock = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("quick-launch")), Profiles::Edge::Bottom,
        fixture.catalog, fixture.policy, fixture.registry);
    QVERIFY2(dock.ready(), qPrintable(dock.diagnostic));
    QCOMPARE(dock.grantedCapabilities,
             QStringList({QStringLiteral("applications.launch"),
                          QStringLiteral("windows.activate"), QStringLiteral("windows.read")}));
    const auto activeApplication = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
        instance(QStringLiteral("active-application")), Profiles::Edge::Left,
        fixture.catalog, fixture.policy, fixture.registry);
    QCOMPARE(AppletRuntime::toString(activeApplication.status),
             QStringLiteral("placement-rejected"));
}

void AppletInstanceResolverTests::agentUsageResolvesBesideStatusAcrossAllProfiles()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    for (const auto edge : {Profiles::Edge::Top, Profiles::Edge::Bottom,
                            Profiles::Edge::Left, Profiles::Edge::Right}) {
        const auto usage = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
            instance(QStringLiteral("agent-usage")), edge, fixture.catalog,
            fixture.policy, fixture.registry);
        QVERIFY2(usage.ready(), qPrintable(usage.diagnostic));
        QCOMPARE(usage.entryPoint, QStringLiteral("qindaqt.applets.agent-usage"));
        QCOMPARE(usage.grantedCapabilities, QStringList{QStringLiteral("agent-usage.read")});
    }
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));
    int hosted = 0;
    for (const auto &profile : profiles.profiles()) {
        int count = 0;
        for (const auto &panel : profile.panels)
            for (const auto &applet : panel.applets)
                if (applet.plugin == QLatin1StringView("agent-usage")) {
                    ++count;
                    const auto resolved = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                        applet, panel.edge, fixture.catalog, fixture.policy, fixture.registry);
                    QVERIFY2(resolved.ready(), qPrintable(resolved.diagnostic));
                }
        QCOMPARE(count, 1);
        ++hosted;
    }
    // One Agent Usage placement per stock profile (14; see
    // stockProfilesPlaceOneResolvedLauncher).
    QCOMPARE(hosted, 16);
}

void AppletInstanceResolverTests::firewallAppletResolvesWithSecurityReadOnly()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    for (const auto edge : {Profiles::Edge::Top, Profiles::Edge::Bottom,
                            Profiles::Edge::Left, Profiles::Edge::Right}) {
        const auto firewall = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
            instance(QStringLiteral("firewall")), edge, fixture.catalog,
            fixture.policy, fixture.registry);
        QVERIFY2(firewall.ready(), qPrintable(firewall.diagnostic));
        QCOMPARE(firewall.entryPoint, QStringLiteral("qindaqt.applets.firewall"));
        QCOMPARE(firewall.grantedCapabilities, QStringList{QStringLiteral("security.read")});
    }
}

void AppletInstanceResolverTests::linkAppletResolvesWithPhoneTokens()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    for (const auto edge : {Profiles::Edge::Top, Profiles::Edge::Bottom,
                            Profiles::Edge::Left, Profiles::Edge::Right}) {
        const auto link = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
            instance(QStringLiteral("link")), edge, fixture.catalog,
            fixture.policy, fixture.registry);
        QVERIFY2(link.ready(), qPrintable(link.diagnostic));
        QCOMPARE(link.entryPoint, QStringLiteral("qindaqt.applets.link"));
        QCOMPARE(link.grantedCapabilities,
                 (QStringList{QStringLiteral("phone.control"), QStringLiteral("phone.read")}));
    }
}

void AppletInstanceResolverTests::keyringAppletResolvesWithKeyringTokens()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    for (const auto edge : {Profiles::Edge::Top, Profiles::Edge::Bottom,
                            Profiles::Edge::Left, Profiles::Edge::Right}) {
        const auto keyring = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
            instance(QStringLiteral("keyring")), edge, fixture.catalog,
            fixture.policy, fixture.registry);
        QVERIFY2(keyring.ready(), qPrintable(keyring.diagnostic));
        QCOMPARE(keyring.entryPoint, QStringLiteral("qindaqt.applets.keyring"));
        QCOMPARE(keyring.grantedCapabilities,
                 (QStringList{QStringLiteral("keyring.control"), QStringLiteral("keyring.read")}));
    }
}

void AppletInstanceResolverTests::networkAppletResolvesInStockAndVerticalPlacements()
{
    Fixture fixture;
    QString error;
    QVERIFY2(fixture.load(&error), qPrintable(error));
    const QStringList expectedGrants{QStringLiteral("network.control"),
                                     QStringLiteral("network.read")};
    for (const Profiles::Edge edge : {Profiles::Edge::Top, Profiles::Edge::Bottom,
                                      Profiles::Edge::Left, Profiles::Edge::Right}) {
        const auto network = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
            instance(QStringLiteral("network")), edge, fixture.catalog, fixture.policy,
            fixture.registry);
        QVERIFY2(network.ready(), qPrintable(network.diagnostic));
        QCOMPARE(network.entryPoint, QStringLiteral("qindaqt.applets.network"));
        QCOMPARE(network.grantedCapabilities, expectedGrants);
    }

    // ADR-0258: the default profile places the applet beside Bluetooth and
    // Power, and every stock System Status also aggregates the network lane.
    Profiles::ProfileCatalog profiles;
    QVERIFY2(profiles.loadDirectory(
                 QStringLiteral(QINDAQT_SOURCE_DIR "/data/profiles"), &error),
             qPrintable(error));
    bool defaultPlacesNetwork = false;
    int statusInstances = 0;
    for (const auto &profile : profiles.profiles()) {
        for (const auto &panel : profile.panels) {
            for (const auto &applet : panel.applets) {
                if (applet.plugin != QLatin1StringView("network")
                    && applet.plugin != QLatin1StringView("system-status")) {
                    continue;
                }
                const auto resolved = AppletRuntime::AppletInstanceResolver::resolveBuiltin(
                    applet, panel.edge, fixture.catalog, fixture.policy, fixture.registry);
                QVERIFY2(resolved.ready(),
                         qPrintable(QStringLiteral("%1/%2/%3: %4")
                                        .arg(profile.id, panel.id, applet.plugin,
                                             resolved.diagnostic)));
                if (applet.plugin == QLatin1StringView("network")) {
                    QCOMPARE(resolved.grantedCapabilities, expectedGrants);
                    defaultPlacesNetwork = defaultPlacesNetwork
                        || profile.id == QLatin1StringView("qindaqt");
                } else {
                    ++statusInstances;
                    QVERIFY(resolved.grantedCapabilities.contains(
                        QStringLiteral("network.read")));
                    QVERIFY(resolved.grantedCapabilities.contains(
                        QStringLiteral("network.control")));
                }
            }
        }
    }
    QVERIFY(defaultPlacesNetwork);
    QVERIFY(statusInstances >= 4);
}

QTEST_GUILESS_MAIN(AppletInstanceResolverTests)
#include "tst_applet_instance_resolver.moc"
