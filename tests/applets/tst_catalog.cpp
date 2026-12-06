// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/applets/manifest_catalog.h"
#include "qindaqt/applets/manifest_loader.h"

#include <QFile>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>

using namespace QindaQt::Applets;

namespace {

QString firstPartyDirectory()
{
    return QStringLiteral(QINDAQT_SOURCE_DIR "/data/applets");
}

bool writeFile(const QString &path, const QByteArray &contents)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate)
        && file.write(contents) == contents.size();
}

} // namespace

class ManifestCatalogTest final : public QObject {
    Q_OBJECT

private slots:
    void loadsRepresentativeFirstPartySet();
    void exposesCapabilityDeclarations();
    void preservesPreviousCatalogOnDuplicateFailure();
    void rejectsEmptyDirectory();
};

void ManifestCatalogTest::loadsRepresentativeFirstPartySet()
{
    ManifestCatalog catalog;
    QString error;
    QVERIFY2(catalog.loadDirectory(firstPartyDirectory(), &error), qPrintable(error));
    QCOMPARE(catalog.manifests().size(), 41);

    const QSet<QString> expected{
        QStringLiteral("agent-usage"),
        // Firewall over public Firewall1 (docs/wiki/shell/firewall-applet.md).
        QStringLiteral("firewall"),
        // QindaLink phone chip (docs/wiki/shell/link-applet.md).
        QStringLiteral("link"),
        // Keyring lock indicator (docs/wiki/shell/keyring-applet.md).
        QStringLiteral("keyring"),
        QStringLiteral("launcher"),
        QStringLiteral("task-list"),
        // ADR-0224: presentations of launcher and task-list under their own
        // names, so a profile can ask for the rail tile and the centred
        // grouped tiles without a second implementation.
        QStringLiteral("application-launcher"),
        QStringLiteral("grouped-task-list"),
        QStringLiteral("centered-task-list"),
        QStringLiteral("global-menu"),
        QStringLiteral("system-tray"),
        QStringLiteral("clock"),
        QStringLiteral("notification-center"),
        QStringLiteral("bluetooth"),
        // Network over public Network1 (docs/wiki/shell/network-applet.md).
        QStringLiteral("network"),
        QStringLiteral("power"),
        QStringLiteral("audio"),
        QStringLiteral("clipboard"),
        QStringLiteral("status-notifier"),
        // Smart lights (docs/wiki/shell/smart-lights-applet.md).
        QStringLiteral("smart-lights"),
        // Voice input (docs/wiki/shell/voice-applet.md).
        QStringLiteral("voice"),
        // OBS (docs/wiki/shell/obs-applet.md).
        QStringLiteral("obs"),
        QStringLiteral("gather-overview"),
        // Desktop controls (docs/wiki/shell/desktop-controls.md).
        QStringLiteral("active-application"),
        QStringLiteral("application-tiles"),
        QStringLiteral("command-hud"),
        QStringLiteral("command-palette"),
        QStringLiteral("dashboard"),
        QStringLiteral("overview-trigger"),
        QStringLiteral("places-menu"),
        QStringLiteral("quick-launch"),
        QStringLiteral("show-desktop"),
        QStringLiteral("system-menu"),
        QStringLiteral("system-status"),
        QStringLiteral("workspace-switcher"),
        QStringLiteral("workspace-tiles"),
        // Worn Luna desktop experience (ADR-0124/ADR-0125).
        QStringLiteral("start-menu"),
        QStringLiteral("desktop-icons"),
        // Desktop-zone date card (ADR-0455).
        QStringLiteral("chapter-card"),
        QStringLiteral("atelier-card"),
        QStringLiteral("kinetica-card"),
    };
    QSet<QString> actual;
    for (const AppletManifest &manifest : catalog.manifests()) {
        actual.insert(manifest.id);
        QVERIFY(manifest.supportsHost(ApiVersion::current()));
    }
    QCOMPARE(actual, expected);
    QVERIFY(catalog.findById(QStringLiteral("clock")) != nullptr);
    QVERIFY(catalog.findById(QStringLiteral("missing")) == nullptr);
}

void ManifestCatalogTest::exposesCapabilityDeclarations()
{
    ManifestCatalog catalog;
    QString error;
    QVERIFY2(catalog.loadDirectory(firstPartyDirectory(), &error), qPrintable(error));

    const AppletManifest *clock = catalog.findById(QStringLiteral("clock"));
    const AppletManifest *taskList = catalog.findById(QStringLiteral("task-list"));
    const AppletManifest *tray = catalog.findById(QStringLiteral("system-tray"));
    const AppletManifest *notificationCenter =
        catalog.findById(QStringLiteral("notification-center"));
    const AppletManifest *bluetooth = catalog.findById(QStringLiteral("bluetooth"));
    const AppletManifest *power = catalog.findById(QStringLiteral("power"));
    const AppletManifest *audio = catalog.findById(QStringLiteral("audio"));
    const AppletManifest *launcher = catalog.findById(QStringLiteral("launcher"));
    const AppletManifest *globalMenu =
        catalog.findById(QStringLiteral("global-menu"));
    const AppletManifest *clipboard =
        catalog.findById(QStringLiteral("clipboard"));
    const AppletManifest *statusNotifier =
        catalog.findById(QStringLiteral("status-notifier"));
    QVERIFY(clock != nullptr);
    QVERIFY(taskList != nullptr);
    QVERIFY(tray != nullptr);
    QVERIFY(notificationCenter != nullptr);
    QVERIFY(bluetooth != nullptr);
    QVERIFY(power != nullptr);
    QVERIFY(audio != nullptr);
    QVERIFY(launcher != nullptr);
    QVERIFY(globalMenu != nullptr);
    QVERIFY(clipboard != nullptr);
    QVERIFY(statusNotifier != nullptr);
    QVERIFY(clock->capabilities.isEmpty());
    QVERIFY(taskList->capabilities.contains(Capability::WindowManage));
    QVERIFY(tray->capabilities.contains(Capability::StatusItemActivate));
    QVERIFY(notificationCenter->capabilities.isEmpty());
    QVERIFY(bluetooth->capabilities
            == QVector<Capability>({Capability::BluetoothRead,
                                    Capability::BluetoothControl}));
    QVERIFY(power->capabilities
            == QVector<Capability>({Capability::PowerRead,
                                    Capability::PowerControl}));
    const AppletManifest *usage = catalog.findById(QStringLiteral("agent-usage"));
    QVERIFY(usage != nullptr);
    QCOMPARE(usage->entryPoint.value, QStringLiteral("qindaqt.applets.agent-usage"));
    QVERIFY(usage->capabilities.contains(Capability::AgentUsageRead));
    QCOMPARE(toString(Capability::AgentUsageRead), QStringLiteral("agent-usage.read"));
    QCOMPARE(capabilityFromString(QStringLiteral("agent-usage.read")),
             std::optional<Capability>{Capability::AgentUsageRead});
    const AppletManifest *network = catalog.findById(QStringLiteral("network"));
    QVERIFY(network != nullptr);
    QCOMPARE(network->entryPoint.value, QStringLiteral("qindaqt.applets.network"));
    QVERIFY(network->capabilities
            == QVector<Capability>({Capability::NetworkRead,
                                    Capability::NetworkControl}));
    QCOMPARE(toString(Capability::NetworkRead), QStringLiteral("network.read"));
    QCOMPARE(capabilityFromString(QStringLiteral("network.control")),
             std::optional<Capability>(Capability::NetworkControl));
    const AppletManifest *firewall = catalog.findById(QStringLiteral("firewall"));
    QVERIFY(firewall != nullptr);
    QCOMPARE(firewall->entryPoint.value, QStringLiteral("qindaqt.applets.firewall"));
    QVERIFY(firewall->capabilities
            == QVector<Capability>({Capability::SecurityRead}));
    QCOMPARE(toString(Capability::SecurityRead), QStringLiteral("security.read"));
    QCOMPARE(capabilityFromString(QStringLiteral("security.read")),
             std::optional<Capability>{Capability::SecurityRead});
    const AppletManifest *card = catalog.findById(QStringLiteral("chapter-card"));
    QVERIFY(card != nullptr);
    QCOMPARE(card->entryPoint.value, QStringLiteral("qindaqt.applets.chapter-card"));
    QVERIFY(card->capabilities.isEmpty());
    QVERIFY(card->placementZones == QVector<PlacementZone>({PlacementZone::Desktop}));
    const AppletManifest *link = catalog.findById(QStringLiteral("link"));
    QVERIFY(link != nullptr);
    QCOMPARE(link->entryPoint.value, QStringLiteral("qindaqt.applets.link"));
    QVERIFY(link->capabilities
            == QVector<Capability>({Capability::PhoneRead, Capability::PhoneControl}));
    QCOMPARE(toString(Capability::PhoneRead), QStringLiteral("phone.read"));
    QCOMPARE(capabilityFromString(QStringLiteral("phone.control")),
             std::optional<Capability>{Capability::PhoneControl});
    const AppletManifest *keyring = catalog.findById(QStringLiteral("keyring"));
    QVERIFY(keyring != nullptr);
    QCOMPARE(keyring->entryPoint.value, QStringLiteral("qindaqt.applets.keyring"));
    QVERIFY(keyring->capabilities
            == QVector<Capability>({Capability::KeyringRead, Capability::KeyringControl}));
    QCOMPARE(toString(Capability::KeyringRead), QStringLiteral("keyring.read"));
    QCOMPARE(capabilityFromString(QStringLiteral("keyring.control")),
             std::optional<Capability>{Capability::KeyringControl});
    QVERIFY(audio->capabilities
            == QVector<Capability>({Capability::AudioRead,
                                    Capability::AudioControl}));
    QVERIFY(launcher->capabilities
            == QVector<Capability>({Capability::ApplicationLaunch}));
    QVERIFY(globalMenu->capabilities
            == QVector<Capability>({Capability::GlobalMenuRead,
                                    Capability::WindowActivate}));
    QVERIFY(clipboard->capabilities
            == QVector<Capability>({Capability::ClipboardRead,
                                    Capability::ClipboardWrite}));
    QVERIFY(statusNotifier->capabilities
            == QVector<Capability>({Capability::StatusItemRead,
                                    Capability::StatusItemActivate}));
    QVERIFY(notificationCenter->placementZones
            == QVector<PlacementZone>({PlacementZone::PanelStart,
                                       PlacementZone::PanelCenter,
                                       PlacementZone::PanelEnd,
                                       PlacementZone::PanelFill}));
    QVERIFY(notificationCenter->orientations
            == QVector<Orientation>({Orientation::Horizontal,
                                     Orientation::Vertical}));
    QCOMPARE(notificationCenter->settingsSchema.value(QStringLiteral("type")).toString(),
             QStringLiteral("object"));
    QVERIFY(notificationCenter->settingsSchema.value(QStringLiteral("properties"))
                .toObject().isEmpty());
}

void ManifestCatalogTest::preservesPreviousCatalogOnDuplicateFailure()
{
    ManifestCatalog catalog;
    QString error;
    QVERIFY2(catalog.loadDirectory(firstPartyDirectory(), &error), qPrintable(error));
    const qsizetype originalSize = catalog.manifests().size();

    const AppletManifest *clock = catalog.findById(QStringLiteral("clock"));
    QVERIFY(clock != nullptr);
    const QByteArray serialized = ManifestLoader::toJson(*clock);
    QTemporaryDir duplicateDirectory;
    QVERIFY(duplicateDirectory.isValid());
    QVERIFY(writeFile(duplicateDirectory.filePath(QStringLiteral("one.json")), serialized));
    QVERIFY(writeFile(duplicateDirectory.filePath(QStringLiteral("two.json")), serialized));

    QVERIFY(!catalog.loadDirectory(duplicateDirectory.path(), &error));
    QVERIFY(error.contains(QStringLiteral("Duplicate")));
    QCOMPARE(catalog.manifests().size(), originalSize);
    QVERIFY(catalog.findById(QStringLiteral("clock")) != nullptr);
}

void ManifestCatalogTest::rejectsEmptyDirectory()
{
    QTemporaryDir emptyDirectory;
    QVERIFY(emptyDirectory.isValid());
    ManifestCatalog catalog;
    QString error;
    QVERIFY(!catalog.loadDirectory(emptyDirectory.path(), &error));
    QVERIFY(error.contains(QStringLiteral("empty")));
}

QTEST_GUILESS_MAIN(ManifestCatalogTest)
#include "tst_catalog.moc"
