// SPDX-License-Identifier: GPL-3.0-or-later
#include "qindaqt/services/settings_service/resident_settings_service.h"
#include "qindaqt/settings/settings_schema.h"
#include <qindaqt/platform/service_watchdog/systemd_watchdog.h>
#include <qindaqt/platform/service_watchdog/bus_loss_exit.h>

#include <QCoreApplication>
#include <QDBusConnectionInterface>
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
    if (!QindaQt::Platform::ServiceWatchdog::exitOnBusLoss(&application, sessionBus)) {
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
    // AGENT-GUARD: a live sibling already serving Settings1 is not a failure
    // of this process. Exit status 3 here would have the unit's
    // Restart=on-failure (StartLimitIntervalSec=0) retry a start that fails
    // the same way for as long as the sibling lives. NameOwnershipConflict
    // also covers an invalid name, so the bus is asked for a real owner.
    if (started.status == SettingsServiceStartStatus::NameOwnershipConflict) {
        const QString owner = sessionBus.interface()
            ? sessionBus.interface()->serviceOwner(QStringLiteral("org.qindaqt.Settings1")).value()
            : QString();
        if (!owner.isEmpty()) {
            std::fprintf(stderr,
                         "qindaqt-settings-service: org.qindaqt.Settings1 is already served by %s; "
                         "this copy stops\n",
                         qPrintable(owner));
            return 0;
        }
    }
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
