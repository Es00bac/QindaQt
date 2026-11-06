// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/services/portal/appearance_policy.h"
#include <qindaqt/services/portal/foundation_composition.h>
#include "qindaqt/services/portal/appearance_theme_catalog.h"
#include "qindaqt/services/portal/resident_portal_service.h"
#include "qindaqt/services/portal/settings1_appearance_source.h"
#include "qindaqt/services/settings_client/qt_settings_transport.h"
#include "qindaqt/services/settings_client/settings_client.h"

#include <qindaqt/services/secret_portal/secret_portal_adaptor.h>
#include <qindaqt/platform/service_watchdog/systemd_watchdog.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#include <cstdio>

using namespace QindaQt::Services::Portal;
using QindaQt::Services::SettingsClient::QtSettingsTransport;
using QindaQt::Services::SettingsClient::SettingsClient;

namespace {

QStringList themeDirectories()
{
    const QString override = qEnvironmentVariable("QINDAQT_PORTAL_THEME_DIRS");
    if (!override.isEmpty()) {
        return override.split(QDir::listSeparator(), Qt::KeepEmptyParts);
    }
    QStringList paths;
    for (const QString &dataRoot :
         QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        paths.append(QDir(dataRoot).filePath(QStringLiteral("qindaqt/themes")));
    }
    // AGENT-GUARD: /usr/libexec/../share and /usr/share are the same root.
    // Normalize before deduplication or an installed portal rejects its own
    // default theme paths at startup.
    const QString besideExecutable = QDir::cleanPath(
        QDir(QCoreApplication::applicationDirPath())
            .absoluteFilePath(QStringLiteral("../share/qindaqt/themes")));
    if (!paths.contains(besideExecutable)) {
        paths.append(besideExecutable);
    }
    return paths;
}

} // namespace

int main(int argc, char **argv)
{
    struct rlimit cores{0,0};
    if(setrlimit(RLIMIT_CORE,&cores)!=0 || prctl(PR_SET_DUMPABLE,0)!=0) return 2;
    QCoreApplication application(argc, argv);
    // Secret transport may pass through framework marshalling. Keep Qt debug
    // argument dumps out of resident logs; sanitized startup diagnostics below
    // remain available, and no secret is formatted by this process.
    qInstallMessageHandler([](QtMsgType,const QMessageLogContext &,const QString &) {});
    QCoreApplication::setApplicationName(
        QStringLiteral("xdg-desktop-portal-qindaqt"));
    QCoreApplication::setApplicationVersion(QStringLiteral(QINDAQT_VERSION));
    QCoreApplication::setOrganizationDomain(QStringLiteral("qindaqt.org"));

    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    // AGENT-GUARD: One backend process and its Settings1 client belong to the
    // exact daemon that constructed them. Reconnecting after Local.Disconnected
    // would retain a stale comparison baseline under a new portal owner.
    if (!sessionBus.connect(QString{},
                            QStringLiteral("/org/freedesktop/DBus/Local"),
                            QStringLiteral("org.freedesktop.DBus.Local"),
                            QStringLiteral("Disconnected"), &application,
                            SLOT(quit()))) {
        std::fprintf(stderr,
                     "xdg-desktop-portal-qindaqt: cannot observe bus loss\n");
        return 3;
    }

    QString error;
    auto themes = loadPortalAppearanceThemes(themeDirectories(), &error);
    if (!themes.has_value()) {
        std::fprintf(stderr, "xdg-desktop-portal-qindaqt: %s\n",
                     qPrintable(error));
        return 2;
    }
    AppearancePolicyProjector projector(std::move(*themes));
    if (!projector.isValid()) {
        std::fprintf(stderr, "xdg-desktop-portal-qindaqt: %s\n",
                     qPrintable(projector.catalogError()));
        return 2;
    }

    QtSettingsTransport transport(sessionBus);
    SettingsClient client(transport,
                          AppearancePolicyProjector::scopedSettingsKeys());
    Settings1AppearanceSource source(client, projector);
    QindaQt::Services::SecretPortal::QtKeyringPortalBroker secrets(sessionBus);
    ResidentPortalService service(source, sessionBus);
    new QindaQt::Services::SecretPortal::SecretPortalAdaptor(service.backendHost(),secrets,sessionBus);
    const QDir helpers(QCoreApplication::applicationDirPath());
    PortalFoundationComposition foundation(service.backendHost(), sessionBus,
        QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation),
        helpers.filePath(QStringLiteral("qindaqt-portal-consent")),
        helpers.filePath(QStringLiteral("qindaqt-uri-relay")),
        QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation),
        helpers.filePath(QStringLiteral("qindaqt-portal-chooser")),
        helpers.filePath(QStringLiteral("qindaqt-portal-capture")),
        helpers.filePath(QStringLiteral("qindaqt-portal-shortcuts")),
        helpers.filePath(QStringLiteral("qindaqt-portal-misc")));
    foundation.setSelectedSessionOwnerLostHandler([&application] {
        // AGENT-CONTRACT: systemd/D-Bus owns backend activation. Retire the
        // selected first-caller lease with this process at logout so a later
        // graphical session starts with fresh authority.
        application.quit();
    });
    if (!foundation.start()) {
        std::fprintf(stderr, "xdg-desktop-portal-qindaqt: native composition unavailable\n");
        return 3;
    }
    const PortalServiceStartStatus status = service.start(&error);
    if (status != PortalServiceStartStatus::Started) {
        std::fprintf(stderr, "xdg-desktop-portal-qindaqt: %s: %s\n",
                     qPrintable(portalServiceStartStatusName(status)),
                     qPrintable(error));
        return 3;
    }
    // AGENT-CONTRACT (ADR-0445): with WatchdogSec= in this service's unit,
    // systemd restarts the service when this event loop stops pinging, so a
    // hung main thread ends in a restart instead of a silent dead service.
    // Inert without systemd's watchdog contract (activation without a unit,
    // tests). Keep it on the thread that serves the D-Bus requests.
    QindaQt::Platform::ServiceWatchdog::SystemdWatchdog::engage(&application);
    return application.exec();
}
