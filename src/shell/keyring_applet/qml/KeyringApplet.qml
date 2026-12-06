// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QindaQt.Controls 1.0 as C
import QindaQt.Shell.Icons 1.0 as ShellIcons
import QindaQt.Tokens 1.0

// Panel Keyring applet (docs/wiki/shell/keyring-applet.md, ADR-0467
// "Top-bar indicator"). All truth comes from the shell-private controller over
// the standard Secret Service; this file only presents it. It shows a padlock,
// one sentence of state and three actions. It never shows, asks for or types a
// password: Unlock... hands the owner to the keyring's own unlock window.
Item {
    id: root

    required property var access
    required property var theme
    property bool vertical: false
    readonly property bool available: access !== null
    readonly property string tooltipText: available ? access.tooltip : qsTr("Keyring service unavailable")
    readonly property color iconColor: {
        switch (root.available ? access.iconColorRole : "muted") {
        case "warning": return Tokens.status.warning.foreground
        case "success": return Tokens.status.success.foreground
        default: return Tokens.fg.muted
        }
    }

    objectName: "keyringApplet"
    implicitWidth: 32
    implicitHeight: 28

    C.PanelPopup {
        id: details
        anchorItem: summary
        vertical: root.vertical
        objectName: "keyringAppletPopup"
        width: Math.min(340, Math.max(1, outputWidth() - 24))
        padding: 12

        // A missed D-Bus signal must never leave a stale padlock under the
        // owner's eyes, so opening the popup re-reads the state.
        onAboutToShow: {
            if (root.available) {
                root.access.refresh()
            }
        }
        onClosed: summary.forceActiveFocus(Qt.PopupFocusReason)

        background: Rectangle {
            radius: root.theme.cornerRadius ?? 10
            color: Tokens.bg.raised
            border.color: Tokens.outline.divider
        }

        contentItem: ColumnLayout {
            spacing: 8

            Shortcut {
                sequence: "Escape"
                context: Qt.WindowShortcut
                enabled: details.opened
                onActivated: details.close()
            }

            Label {
                objectName: "keyringAppletHeading"
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: qsTr("Keyring")
                font.bold: true
                color: Tokens.fg.default
                wrapMode: Text.Wrap
                Accessible.role: Accessible.Heading
            }

            Label {
                objectName: "keyringAppletStateText"
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: root.available ? root.access.stateText
                                     : qsTr("The keyring service is not available right now, so there is nothing to lock or unlock.")
                color: Tokens.fg.muted
                wrapMode: Text.Wrap
            }

            Label {
                objectName: "keyringAppletBusyText"
                Layout.fillWidth: true
                visible: root.available && root.access.busy
                textFormat: Text.PlainText
                text: qsTr("Waiting for the keyring. If an unlock window opened, finish there or close it to cancel.")
                color: Tokens.fg.muted
                wrapMode: Text.Wrap
            }

            Label {
                objectName: "keyringAppletErrorText"
                Layout.fillWidth: true
                visible: root.available && root.access.errorText.length > 0
                textFormat: Text.PlainText
                text: root.available ? root.access.errorText : ""
                color: Tokens.danger.default
                wrapMode: Text.Wrap
                Accessible.role: Accessible.AlertMessage
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                // Shown for every state but Locked, so an unreachable keyring
                // presents a disabled Lock now rather than no control at all.
                C.Button {
                    objectName: "keyringAppletLockButton"
                    visible: !root.available || root.access.state !== "locked"
                    available: root.available && root.access.canLock
                    text: qsTr("Lock now")
                    emphasized: false
                    accessibleDescription: qsTr("Lock your keyring so apps must ask before using saved passwords")
                    onClicked: {
                        root.access.lockNow()
                        details.close()
                    }
                }
                C.Button {
                    objectName: "keyringAppletUnlockButton"
                    visible: root.available && root.access.state === "locked"
                    available: root.available && root.access.canUnlock
                    text: qsTr("Unlock…")
                    emphasized: true
                    accessibleDescription: qsTr("Unlock your keyring in the keyring's own window")
                    onClicked: {
                        root.access.unlock()
                        details.close()
                    }
                }
                C.Button {
                    objectName: "keyringAppletOpenButton"
                    available: root.available && root.access.canOpenSettings
                    text: qsTr("Open Passwords & Keys")
                    emphasized: false
                    accessibleDescription: qsTr("Open the Passwords and Keys settings page")
                    onClicked: {
                        root.access.openPasswordsAndKeys()
                        details.close()
                    }
                }
            }
        }
    }

    ToolButton {
        id: summary
        objectName: "keyringAppletSummary"
        anchors.fill: parent
        focusPolicy: Qt.TabFocus
        text: ""
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Keyring: %1").arg(root.tooltipText)
        // AGENT-GUARD: never the attached ToolTip on a panel: it is clamped
        // into the panel band over this button and takes its clicks.
        C.PanelToolTip {
            target: summary
            vertical: root.vertical
            wanted: summary.hovered && !details.visible
            text: root.tooltipText
        }

        function openDetails() {
            if (details.opened) {
                details.close()
            } else {
                details.open()
            }
        }

        onClicked: openDetails()
        Accessible.onPressAction: openDetails()

        contentItem: Item {
            implicitWidth: glyph.implicitWidth
            implicitHeight: glyph.implicitHeight

            ShellIcons.Icon {
                id: glyph
                objectName: "keyringAppletIcon"
                anchors.centerIn: parent
                name: root.available ? root.access.iconName : "object-locked-symbolic"
                size: Math.min(20, root.height - 8)
                color: root.iconColor
                symbolic: true
                fallbackText: qsTr("Keyring")
                Accessible.ignored: true
            }
        }
        background: Item {}
    }
}
