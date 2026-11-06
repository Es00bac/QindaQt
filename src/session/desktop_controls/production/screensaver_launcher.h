// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <qindaqt/session/desktop_controls/screensaver_preferences.h>
#include "saver_activity_gate.h"

#include <QDBusConnection>
#include <QElapsedTimer>
#include <QObject>
#include <QProcess>
#include <QTimer>

namespace QindaQt::Session::DesktopControls {

class ScreensaverCatalog;

// Passive idle visuals, gated by asynchronous current Session1/ScreenSaver
// truth and public Power1 leases/preparing state. The native compositor owns
// locking and the greeter draws its own selected scene after this runner yields.
// Unknown authority stops visuals. No blocking GetActive call runs on idle.
//
// Which program a token means comes from the ScreensaverCatalog (ADR-0226):
// the persisted preference never reaches QProcess directly, and the reserved
// "blank" token arms nothing -- it is a lock-screen appearance, not a
// process. Configuration is the purpose-scoped Settings1 pair
// `power.screensaver` and `power.screensaverMinutes`, edited in Settings ->
// Screen saver. Changing either one re-arms immediately; switching saver
// while one is running replaces it.
class ScreensaverLauncher final : public QObject {
    Q_OBJECT

public:
    ScreensaverLauncher(QDBusConnection sessionBus,
                        ScreensaverPreferencesProvider &preferences,
                        const ScreensaverCatalog &catalog,
                        Power::PowerClient &power, QObject *parent = nullptr);
    ~ScreensaverLauncher() override;

    ScreensaverLauncher(const ScreensaverLauncher &) = delete;
    ScreensaverLauncher &operator=(const ScreensaverLauncher &) = delete;

    void start();

private:
    void applyPreferences(const ScreensaverPreferences &preferences);
    void armIdleTimeout();
    void disarmIdleTimeout();
    void launch();
    void stop();


    QDBusConnection m_bus;
    ScreensaverPreferencesProvider &m_preferences;
    const ScreensaverCatalog &m_catalog;
    ScreensaverPreferences m_current;
    SaverActivityGate m_gate;
    QProcess m_process;
    QTimer m_killTimer;
    QTimer m_relaunchTimer;
    // Guards against a saver that starts and exits immediately (a missing
    // platform plugin, say) turning the relaunch path into a spawn loop.
    QElapsedTimer m_runtime;
    int m_quickExits = 0;
    int m_idleToken = -1;
    bool m_idle = false;

};

} // namespace QindaQt::Session::DesktopControls
