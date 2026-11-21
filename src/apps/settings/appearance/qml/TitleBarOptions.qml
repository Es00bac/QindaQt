// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QindaQt.Tokens 1.0

// Title-bar options for one chrome set (ADR-0264): button size, spacing and
// the title double-click for windows and containers alike, plus the
// window-only title height, corners, title weight, app icon and roll-up
// button. A container bar's height is part of the container layout, so it
// has no height option. Keys are "appearance.<kind>…", as in the schema.
ColumnLayout {
    id: root

    required property var appearanceSettings
    required property bool editable
    // "window" or "container": the Settings1 key family of this set.
    required property string kind
    readonly property bool windows: kind === "window"
    readonly property string keyPrefix: "appearance." + kind
    readonly property string objectPrefix: windows ? "appearanceWindow" : "appearanceContainer"
    readonly property var switchChoices: [
        { token: "hidden", label: qsTr("Hide") },
        { token: "shown", label: qsTr("Show") }
    ]

    Layout.fillWidth: true
    spacing: Tokens.space["3"]

    ChromeChoice {
        label: qsTr("Button size")
        settings: root.appearanceSettings
        canEdit: root.editable
        settingsKey: root.keyPrefix + "ButtonSize"
        choiceObjectName: root.objectPrefix + "ButtonSize"
        hint: qsTr("Smaller or larger buttons")
        choices: [
            { token: "theme", label: qsTr("Theme") },
            { token: "small", label: qsTr("Small") },
            { token: "large", label: qsTr("Large") }
        ]
    }

    ChromeChoice {
        label: qsTr("Button spacing")
        settings: root.appearanceSettings
        canEdit: root.editable
        settingsKey: root.keyPrefix + "ButtonSpacing"
        choiceObjectName: root.objectPrefix + "ButtonSpacing"
        hint: qsTr("How far apart the buttons sit")
        choices: [
            { token: "theme", label: qsTr("Theme") },
            { token: "tight", label: qsTr("Tight") },
            { token: "roomy", label: qsTr("Roomy") }
        ]
    }

    // Window-only rows, built only for windows so the container instance
    // never carries rows (or object names) for keys it does not have.
    Loader {
        Layout.fillWidth: true
        active: root.windows
        visible: active
        sourceComponent: ColumnLayout {
            spacing: Tokens.space["3"]

            ChromeChoice {
                label: qsTr("Title shape")
                settings: root.appearanceSettings
                canEdit: root.editable
                settingsKey: "appearance.windowTitleShape"
                choiceObjectName: "appearanceWindowTitleShape"
                hint: qsTr("Use any theme with a full-width bar or a BeOS title tab. The tab keeps its controls on the left.")
                choices: [
                    { token: "theme", label: qsTr("Theme") },
                    { token: "full-width", label: qsTr("Full width") },
                    { token: "tab", label: qsTr("BeOS tab") }
                ]
            }

            ChromeChoice {
                label: qsTr("Title bar")
                settings: root.appearanceSettings
                canEdit: root.editable
                settingsKey: "appearance.windowTitleHeight"
                choiceObjectName: "appearanceWindowTitleHeight"
                hint: qsTr("How tall title bars are")
                choices: [
                    { token: "theme", label: qsTr("Theme") },
                    { token: "compact", label: qsTr("Compact") },
                    { token: "tall", label: qsTr("Tall") }
                ]
            }

            ChromeChoice {
                label: qsTr("Corners")
                settings: root.appearanceSettings
                canEdit: root.editable
                settingsKey: "appearance.windowCornerRadius"
                choiceObjectName: "appearanceWindowCornerRadius"
                hint: qsTr("How round window corners are")
                choices: [
                    { token: "theme", label: qsTr("Theme") },
                    { token: "square", label: qsTr("Square") },
                    { token: "small", label: qsTr("Small") },
                    { token: "large", label: qsTr("Large") }
                ]
            }

            ChromeChoice {
                label: qsTr("Title weight")
                settings: root.appearanceSettings
                canEdit: root.editable
                settingsKey: "appearance.windowTitleWeight"
                choiceObjectName: "appearanceWindowTitleWeight"
                hint: qsTr("Regular or bold window titles")
                choices: [
                    { token: "theme", label: qsTr("Theme") },
                    { token: "regular", label: qsTr("Regular") },
                    { token: "bold", label: qsTr("Bold") }
                ]
            }

            ChromeChoice {
                label: qsTr("App icon")
                settings: root.appearanceSettings
                canEdit: root.editable
                settingsKey: "appearance.windowAppIcon"
                choiceObjectName: "appearanceWindowAppIcon"
                hint: qsTr("Show the application's icon beside the window title")
                choices: root.switchChoices
            }

            ChromeChoice {
                label: qsTr("Roll-up button")
                settings: root.appearanceSettings
                canEdit: root.editable
                settingsKey: "appearance.windowRollUpButton"
                choiceObjectName: "appearanceWindowRollUpButton"
                hint: qsTr("A button that rolls the window up to its icon")
                choices: root.switchChoices
            }
        }
    }

    // ADR-0463. Both chrome sets have it; the keys are
    // appearance.windowMaximizedTitleBar and appearance.containerMaximizedTitleBar.
    ChromeChoice {
        label: qsTr("When maximized")
        settings: root.appearanceSettings
        canEdit: root.editable
        settingsKey: root.keyPrefix + "MaximizedTitleBar"
        choiceObjectName: root.objectPrefix + "MaximizedTitleBar"
        hint: root.windows
            ? qsTr("Auto-hide gives a maximized window the title bar's space. Move the pointer to the top of the screen and the bar drops down over the window.")
            : qsTr("Auto-hide gives a maximized container the container bar's space. Move the pointer to the top of the screen and the bar drops down over the windows.")
        choices: [
            { token: "shown", label: qsTr("Always show") },
            { token: "auto-hide", label: qsTr("Auto-hide") }
        ]
    }

    ChromeChoice {
        label: qsTr("Double-click")
        settings: root.appearanceSettings
        canEdit: root.editable
        settingsKey: root.keyPrefix + "TitleDoubleClick"
        choiceObjectName: root.objectPrefix + "TitleDoubleClick"
        hint: root.windows ? qsTr("What double-clicking a title bar does")
                           : qsTr("What double-clicking the container bar does")
        // Windows default to the theme's double-click (ADR-0268), else
        // KWin's own (maximize unless the user changed it). A container bar
        // defaults to its theme's container double-click, else nothing
        // (ADR-0281); "Nothing" keeps it inert whatever the theme says.
        choices: root.windows
            ? [{ token: "theme", label: qsTr("Default") },
               { token: "maximize", label: qsTr("Maximize") },
               { token: "roll-up", label: qsTr("Roll up") },
               { token: "minimize", label: qsTr("Minimize") }]
            : [{ token: "theme", label: qsTr("Default") },
               { token: "none", label: qsTr("Nothing") },
               { token: "maximize", label: qsTr("Maximize") },
               { token: "roll-up", label: qsTr("Roll up") },
               { token: "minimize", label: qsTr("Minimize") }]
    }
}
