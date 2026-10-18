// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.SettingsApp.DateTime
import QindaQt.SettingsApp.DefaultApplications
import QindaQt.SettingsApp.AboutComputer
import QindaQt.SettingsApp.Startup
import QindaQt.SettingsApp.ScreenSaver
import QindaQt.SettingsApp.LoginScreen
import QindaQt.SettingsApp.Voice
import QindaQt.SettingsApp.Keyring
import QindaQt.SettingsApp.PortalPermissions
import QindaQt.SettingsApp.Printing

// AGENT-CONTRACT: route page `Component`s that would otherwise be declared in
// Main.qml. That file is already over its source-shape limit, and every new
// route has been pushing it further, so routes added from here on declare
// their component here and Main.qml gains one binding instead of a block.
//
// The pre-existing blocks in Main.qml are deliberately left where they are:
// several wave lanes are editing that file concurrently, and moving them now
// would turn their textual merges into manual ones. They belong here, and
// moving them is worth its own small change once those lanes have landed.
QtObject {
    id: root

    // The Date & time route (ADR-0211). Its model comes from the module's own
    // composition singleton, so the window passes nothing in.
    readonly property Component dateTime: Component {
        DateTimePage {
            objectName: "dateTimePage"
            dateTimeSettings: DateTimeRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    // The Default applications route. Same shape as Date & time: the page
    // takes its model from the module's own composition singleton.
    readonly property Component defaultApplications: Component {
        DefaultApplicationsPage {
            objectName: "defaultApplicationsPage"
            defaultApplicationsSettings: DefaultApplicationsRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    // The About this computer route. Same shape as the others: the page takes
    // its model from the module's own composition singleton.
    readonly property Component aboutComputer: Component {
        AboutComputerPage {
            objectName: "aboutComputerPage"
            aboutComputerSettings: AboutComputerRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    // The Startup applications route.
    readonly property Component startup: Component {
        StartupPage {
            objectName: "startupPage"
            startupSettings: StartupRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    // The Screen saver route (ADR-0226). Both models come from the module's
    // own composition singleton: the saver choice/delay/preview model and the
    // shared walk-away lock model.
    readonly property Component screensaver: Component {
        ScreensaverPage {
            objectName: "screensaverPage"
            screensaverSettings: ScreensaverRouteComposition.model
            saverOptions: ScreensaverRouteComposition.saverOptions
            screenLockSettings: ScreensaverRouteComposition.screenLockSettings
            onCloseRequested: root.closeRequested()
        }
    }

    // The Login screen route (ADR-0225). Same shape again: the page takes
    // its model from the module's own composition singleton.
    readonly property Component loginScreen: Component {
        LoginScreenPage {
            objectName: "loginScreenPage"
            loginScreenSettings: LoginScreenRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    // The Voice route. Same shape as the others: the page takes its model
    // from the module's own composition singleton, which owns the Settings1
    // and Voice1 clients for the route.
    readonly property Component voice: Component {
        VoicePage {
            objectName: "voicePage"
            voiceSettings: VoiceRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    readonly property Component keyring: Component {
        KeyringPage {
            objectName: "keyringPage"
            keyringSettings: KeyringRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    readonly property Component portalPermissions: Component {
        PortalPermissionsPage {
            objectName: "portalPermissionsPage"
            permissions: PortalPermissionsRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    readonly property Component printing: Component {
        PrintersScannersPage {
            objectName: "printersScannersPage"
            printingSettings: PrintingRouteComposition.model
            onCloseRequested: root.closeRequested()
        }
    }

    signal closeRequested()
}
