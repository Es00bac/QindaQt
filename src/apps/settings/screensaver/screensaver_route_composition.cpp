// SPDX-License-Identifier: GPL-3.0-or-later
#include "screensaver_route_composition.h"

#include <qindaqt/apps/settings_screen_lock/settings1_screen_lock_settings_model.h>
#include <qindaqt/apps/settings_screensaver/lock_screen_saver_store.h>
#include <qindaqt/apps/settings_screensaver/screensaver_preview.h>
#include <qindaqt/apps/settings_screensaver/screensaver_settings_model.h>
#include <qindaqt/services/settings_client/qt_settings_transport.h>
#include <qindaqt/services/lock_preferences/lock_preferences.h>
#include <qindaqt/session/desktop_controls/screensaver_catalog.h>
#include <qindaqt/session/desktop_controls/settings1_screensaver_preferences.h>

#include <QDBusConnection>
#include <qindaqt/screensaver_runtime/saver_configuration.h>

namespace QindaQt::Apps::SettingsScreensaver {

class ScreensaverRouteComposition::Private final {
public:
    Private()
        : transport(QDBusConnection::sessionBus()),
          client(transport,
                 Session::DesktopControls::Settings1ScreensaverPreferences::scopedKeys()),
          preferences(client, catalog),
          preview(catalog),
          model(preferences, client, catalog, lockScreenSaver, preview),
          lockTransport(QDBusConnection::sessionBus()),
          lockClient(lockTransport, Services::LockPreferences::scopedKeys()),
          lockPreferences(lockClient),
          screenLockSettings(lockClient, lockPreferences),
          optionsTransport(QDBusConnection::sessionBus()),
          optionsClient(optionsTransport, Screensaver::SaverConfiguration::scopedKeys()),
          options(optionsClient, true)
    {
        const auto select = [this] {
            options.setEntry(catalog.entry(model.saver()).value_or(Session::DesktopControls::ScreensaverCatalogEntry{}));
        };
        QObject::connect(&model, &ScreensaverSettingsModel::changed, &options, select);
        select();
        static_cast<void>(optionsClient.start());
        QString error;
        if (!client.start(&error)) {
            qWarning("screensaver settings: preference client failed: %s",
                     qUtf8Printable(error));
        }
        QString lockError;
        if (!lockClient.start(&lockError) && QDBusConnection::sessionBus().isConnected()) {
            qWarning("screensaver settings: lock preference client failed: %s",
                     qUtf8Printable(lockError));
        }
    }

    ~Private() { optionsClient.stop(); lockClient.stop(); client.stop(); }

    Services::SettingsClient::QtSettingsTransport transport;
    Services::SettingsClient::SettingsClient client;
    // The saver set is discovered from the installed desktop entries, not
    // hard-coded (ADR-0226); declared before the provider and model that
    // borrow it.
    Session::DesktopControls::DesktopEntryScreensaverCatalog catalog;
    Session::DesktopControls::Settings1ScreensaverPreferences preferences;
    // The native greeter consumes Settings1 directly; no legacy file is touched.
    NativeLockScreenSaverStore lockScreenSaver;
    ProcessScreensaverPreview preview;
    ScreensaverSettingsModel model;
    Services::SettingsClient::QtSettingsTransport lockTransport;
    Services::SettingsClient::SettingsClient lockClient;
    Services::LockPreferences::PreferencesProvider lockPreferences;
    SettingsScreenLock::Settings1ScreenLockSettingsModel screenLockSettings;
    Services::SettingsClient::QtSettingsTransport optionsTransport;
    Services::SettingsClient::SettingsClient optionsClient;
    Screensaver::SaverConfiguration options;
};

ScreensaverRouteComposition::ScreensaverRouteComposition(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
}

ScreensaverRouteComposition::~ScreensaverRouteComposition() = default;

QObject *ScreensaverRouteComposition::model() const
{
    return &d->model;
}

QObject *ScreensaverRouteComposition::saverOptions() const { return &d->options; }

QObject *ScreensaverRouteComposition::screenLockSettings() const
{
    return &d->screenLockSettings;
}

} // namespace QindaQt::Apps::SettingsScreensaver
