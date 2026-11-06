// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/services/settings_service/resident_settings_service.h"
#include "qindaqt/settings/settings_schema.h"
#include <qindaqt/platform/service_watchdog/systemd_watchdog.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#include <cstdio>

using namespace QindaQt::Services::SettingsService;

namespace {
QString schemaDirectory()
{
    const QString overridePath = qEnvironmentVariable("QINDAQT_SETTINGS_SCHEMA_DIR");
    if (!overridePath.isEmpty()) {
        return overridePath;
    }
    const QString installed = QDir(QCoreApplication::applicationDirPath())
                                  .absoluteFilePath(QStringLiteral("../share/qindaqt/settings"));
    if (QFileInfo::exists(installed + QStringLiteral("/schema-v2.json"))) {
        return installed;
    }
    return QStringLiteral(QINDAQT_SOURCE_SETTINGS_DIR);
}
}

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("qindaqt-settings-service"));
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    // AGENT-GUARD: One resident process owns one bus-daemon lineage and one
    // epoch. A disconnected process cannot reconnect without retaining stale
    // repository authority, so it must exit and let D-Bus activate a fresh
    // process. See ADR-0012 and the process-level private-daemon regression.
    if (!sessionBus.connect(
            QString(), QStringLiteral("/org/freedesktop/DBus/Local"),
            QStringLiteral("org.freedesktop.DBus.Local"), QStringLiteral("Disconnected"),
            &application, SLOT(quit()))) {
        std::fprintf(stderr,
                     "qindaqt-settings-service: cannot observe session-bus disconnect\n");
        return 3;
    }
    const QString schemas = schemaDirectory();
    QString error;
    auto active = QindaQt::Settings::SettingsSchema::fromFile(
        schemas + QStringLiteral("/schema-v2.json"), nullptr, &error);
    auto legacy = QindaQt::Settings::SettingsSchema::fromFile(
        schemas + QStringLiteral("/schema-v1.json"), nullptr, &error, 1);
    if (!active || !legacy) {
        std::fprintf(stderr, "qindaqt-settings-service: %s\n", qPrintable(error));
        return 2;
    }
    const QString storage = QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
                                .filePath(QStringLiteral("qindaqt/settings-v2.json"));
    const QString profileDefaults = schemas
                                    + QStringLiteral("/profile-defaults/qindaqt.json");
    const QString powerDevilPreferences =
        QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
            .filePath(QStringLiteral("powerdevilrc"));
    ResidentSettingsService service(sessionBus, std::move(*active),
                                    std::move(*legacy), profileDefaults, storage,
                                    powerDevilPreferences,
                                    QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
                                        .filePath(QStringLiteral("kscreenlockerrc")));
    const auto started = service.start();
    if (!started.ok()) {
        std::fprintf(stderr, "qindaqt-settings-service: %s: %s\n",
                     qPrintable(settingsServiceStartStatusName(started.status)),
                     qPrintable(started.message));
        return 3;
    }
    for (const auto &issue : started.ignoredUserOverrides.issues()) {
        std::fprintf(stderr, "qindaqt-settings-service: ignored-user-override: %s: %s: %s\n",
                     qPrintable(storage), qPrintable(issue.key), qPrintable(issue.message));
    }
    // AGENT-CONTRACT (ADR-0445): with WatchdogSec= in this service's unit,
    // systemd restarts the service when this event loop stops pinging, so a
    // hung main thread ends in a restart instead of a silent dead service.
    // Inert without systemd's watchdog contract (activation without a unit,
    // tests). Keep it on the thread that serves the D-Bus requests.
    QindaQt::Platform::ServiceWatchdog::SystemdWatchdog::engage(&application);
    return application.exec();
}
