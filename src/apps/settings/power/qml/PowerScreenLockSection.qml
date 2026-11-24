// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0
import QindaQt.Shell.Icons 1.0 as ShellIcons

ColumnLayout {
    id: root

    required property var screenLockSettings
    readonly property Item firstActionTarget: automaticLock.enabled ? automaticLock : null
    readonly property var timeoutOptions: {
        const minutes = [1, 2, 5, 10, 15, 30, 60, 120, 240]
        const current = root.screenLockSettings.timeoutMinutes
        if (minutes.indexOf(current) < 0) {
            minutes.push(current)
            minutes.sort(function(left, right) { return left - right })
        }
        return minutes.map(function(value) {
            return { "value": value, "label": qsTr("%1 minutes").arg(value) }
        })
    }
    // ADR-0308: grace is a cancellable pre-lock idle delay, never an
    // authentication bypass after native protection is acquired.
    readonly property var graceOptions: {
        const seconds = [
            { "value": 0, "label": qsTr("Immediately") },
            { "value": 5, "label": qsTr("5 seconds") },
            { "value": 30, "label": qsTr("30 seconds") },
            { "value": 60, "label": qsTr("1 minute") },
            { "value": 300, "label": qsTr("5 minutes") }
        ]
        const current = root.screenLockSettings.lockGraceSeconds
        if (seconds.findIndex(function(option) { return option.value === current }) < 0)
            seconds.push({ "value": current,
                           "label": qsTr("%1 seconds").arg(current) })
        seconds.sort(function(left, right) { return left.value - right.value })
        return seconds
    }

    Layout.fillWidth: true
    spacing: Tokens.space["2"]
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Screen lock")

    SectionHeader {
        Layout.fillWidth: true
        title: qsTr("Screen lock")
        description: qsTr("Choose whether inactivity locks this session")
    }

    FormSurface {
        Layout.fillWidth: true
        padding: Tokens.space["3"]

        contentItem: ColumnLayout {
            spacing: Tokens.space["2"]

            Switch {
                id: automaticLock
                objectName: "powerAutomaticScreenLock"
                Layout.fillWidth: true
                text: qsTr("Lock automatically when idle")
                checked: root.screenLockSettings.automaticLock
                enabled: !root.screenLockSettings.busy
                accessibleDescription: checked
                    ? qsTr("The screen locks after the selected idle time")
                    : qsTr("Automatic idle locking is off")
                onToggled: root.screenLockSettings.setAutomaticLock(checked)
            }

            RowLayout {
                Layout.fillWidth: true
                enabled: root.screenLockSettings.automaticLock
                         && !root.screenLockSettings.busy
                spacing: Tokens.space["2"]

                ShellIcons.Icon {
                    objectName: "powerScreenLockTimeoutIcon"
                    name: "chronometer"
                    size: 18
                    fallbackText: qsTr("Idle lock timer")
                    Accessible.ignored: true
                }
                Label {
                    text: qsTr("Lock after")
                    Accessible.name: text
                    muted: !parent.enabled
                }
                ComboBox {
                    id: timeoutSelector
                    objectName: "powerScreenLockTimeoutSelector"
                    Layout.fillWidth: true
                    enabled: parent.enabled
                    model: root.timeoutOptions
                    textRole: "label"
                    valueRole: "value"
                    currentIndex: root.timeoutOptions.findIndex(function(option) {
                        return option.value === root.screenLockSettings.timeoutMinutes
                    })
                    accessibleDescription: qsTr("Choose the automatic idle-lock timeout")
                    // currentIndex follows the persisted model value. Only an
                    // interactive activation changes the setting, so a reload
                    // or live-configure completion cannot write it again.
                    onActivated: index => {
                        if (index >= 0 && index < root.timeoutOptions.length)
                            root.screenLockSettings.setTimeoutMinutes(
                                root.timeoutOptions[index].value)
                        Qt.callLater(function() {
                            timeoutSelector.currentIndex = Qt.binding(function() {
                                return root.timeoutOptions.findIndex(function(option) {
                                    return option.value === root.screenLockSettings.timeoutMinutes
                                })
                            })
                        })
                    }
                }
            }

            Switch {
                id: lockOnResume
                objectName: "powerScreenLockOnResume"
                Layout.fillWidth: true
                text: qsTr("Request a lock after resume")
                checked: root.screenLockSettings.lockOnResume
                enabled: !root.screenLockSettings.busy
                accessibleDescription: checked
                    ? qsTr("Request a lock after every resume. Managed sleep also locks before sleeping.")
                    : qsTr("Managed sleep still locks before sleeping.")
                onToggled: root.screenLockSettings.setLockOnResume(checked)
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Managed sleep locks before sleeping. This setting adds a resume-time lock request.")
                wrapMode: Text.Wrap
                muted: true
            }

            RowLayout {
                Layout.fillWidth: true
                enabled: !root.screenLockSettings.busy
                spacing: Tokens.space["2"]

                ShellIcons.Icon {
                    objectName: "powerScreenLockGraceIcon"
                    name: "user-away"
                    size: 18
                    fallbackText: qsTr("Unlock delay")
                    Accessible.ignored: true
                }
                Label {
                    text: qsTr("Wait after idle before locking")
                    Accessible.name: text
                    muted: !parent.enabled
                }
                ComboBox {
                    id: graceSelector
                    objectName: "powerScreenLockGraceSelector"
                    Layout.fillWidth: true
                    enabled: parent.enabled
                    model: root.graceOptions
                    textRole: "label"
                    valueRole: "value"
                    currentIndex: root.graceOptions.findIndex(function(option) {
                        return option.value === root.screenLockSettings.lockGraceSeconds
                    })
                    T.ToolTip.visible: graceHover.hovered
                    T.ToolTip.delay: 600
                    T.ToolTip.text: qsTr("Activity during this delay cancels locking; authentication is still required after protection is acquired.")
                    accessibleDescription: qsTr("Choose how long to wait after idle before requesting a lock")
                    onActivated: index => {
                        if (index >= 0 && index < root.graceOptions.length)
                            root.screenLockSettings.setLockGraceSeconds(
                                root.graceOptions[index].value)
                        Qt.callLater(function() {
                            graceSelector.currentIndex = Qt.binding(function() {
                                return root.graceOptions.findIndex(function(option) {
                                    return option.value === root.screenLockSettings.lockGraceSeconds
                                })
                            })
                        })
                    }
                    HoverHandler { id: graceHover }
                }
            }

            Label {
                objectName: "powerScreenLockStatus"
                Layout.fillWidth: true
                text: root.screenLockSettings.statusText
                wrapMode: Text.Wrap
                muted: true
                Accessible.name: text
            }
            Label {
                objectName: "powerScreenLockError"
                Layout.fillWidth: true
                visible: text.length > 0
                text: root.screenLockSettings.errorText
                wrapMode: Text.Wrap
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
            }
            Button {
                objectName: "powerScreenLockRetry"
                visible: root.screenLockSettings.errorText.length > 0
                text: qsTr("Try again")
                available: !root.screenLockSettings.busy
                accessibleDescription: qsTr("Retry the failed screen-lock settings step")
                onClicked: root.screenLockSettings.retryLiveApply()
            }
        }

        Accessible.role: Accessible.Grouping
        Accessible.name: qsTr("Automatic screen lock")
    }
}
