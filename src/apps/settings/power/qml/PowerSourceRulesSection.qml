// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

ColumnLayout {
    id: root
    required property var policy
    required property bool lidPresent
    readonly property Item firstActionTarget: sourceCards.count > 0 && sourceCards.itemAt(0)
        && sourceCards.itemAt(0).firstActionTarget.enabled ? sourceCards.itemAt(0).firstActionTarget : null
    Layout.fillWidth: true
    spacing: Tokens.space["3"]
    readonly property var sleepModes: [
        { value: "suspend", label: qsTr("Suspend") },
        { value: "suspend-then-hibernate", label: qsTr("Suspend, then hibernate") },
        { value: "hybrid-sleep", label: qsTr("Hybrid sleep") },
        { value: "hibernate", label: qsTr("Hibernate") }
    ]
    readonly property var lidActions: [
        { value: "suspend", label: qsTr("Sleep using this power setting") },
        { value: "hibernate", label: qsTr("Hibernate") },
        { value: "lock", label: qsTr("Lock") },
        { value: "screen-off", label: qsTr("Turn displays off") },
        { value: "none", label: qsTr("Do nothing") },
        { value: "power-off", label: qsTr("Shut down") }
    ]
    SectionHeader {
        Layout.fillWidth: true
        title: qsTr("Sleep and power rules")
        description: qsTr("Choose behavior separately for AC, battery and low battery.")
    }
    Label {
        objectName: "powerNativePolicyStatus"
        Layout.fillWidth: true
        text: root.policy.statusText
        wrapMode: Text.Wrap
        Accessible.name: text
    }
    Switch {
        objectName: "powerAutomaticProfilesEnabled"
        Layout.fillWidth: true
        text: qsTr("Switch power profiles automatically")
        checked: root.policy.profilesEnabled
        enabled: root.policy.available && !root.policy.busy
        onClicked: root.policy.setProfilesEnabled(!root.policy.profilesEnabled)
        accessibleDescription: qsTr("Off preserves your manual power profile. Automatic holds never cancel other applications' holds.")
    }
    Repeater {
        id: sourceCards
        model: ["ac", "battery", "lowBattery"]
        delegate: FormSurface {
            id: card
            required property int index
            required property string modelData
            readonly property var row: root.policy.sourceRows[index] ?? ({})
            readonly property Item firstActionTarget: modeSelector
            readonly property bool editable: root.policy.available && !root.policy.busy && row.confirmed === true
            Layout.fillWidth: true
            padding: Tokens.space["3"]
            contentItem: ColumnLayout {
                spacing: Tokens.space["2"]
                Label {
                    Layout.fillWidth: true
                    text: card.row.active ? qsTr("%1 · active").arg(card.row.label) : (card.row.label || card.modelData)
                    font.weight: Font.DemiBold
                }
                Label { Layout.fillWidth: true; text: qsTr("Sleep mode"); muted: true }
                ComboBox {
                    id: modeSelector
                    objectName: "powerSleepMode_" + card.modelData
                    Layout.fillWidth: true
                    model: root.sleepModes
                    textRole: "label"; valueRole: "value"
                    enabled: card.editable
                    currentIndex: root.sleepModes.findIndex(choice => choice.value === card.row.sleepMode)
                    onActivated: index => {
                        root.policy.setPreference(card.modelData, "sleepMode", root.sleepModes[index].value)
                        Qt.callLater(function() {
                            modeSelector.currentIndex = Qt.binding(function() {
                                return root.sleepModes.findIndex(choice => choice.value === card.row.sleepMode)
                            })
                        })
                    }
                    accessibleDescription: qsTr("Mode used by Sleep, idle sleep and a custom Sleep lid rule. Availability is checked before dispatch.")
                }
                Switch {
                    objectName: "powerCustomLid_" + card.modelData
                    visible: root.lidPresent
                    Layout.fillWidth: true
                    text: qsTr("Use custom lid rules")
                    checked: card.row.lidEnabled === true
                    enabled: card.editable
                    onClicked: root.policy.setPreference(card.modelData, "lidEnabled", !card.row.lidEnabled)
                    accessibleDescription: qsTr("Off leaves the lid with system policy. On uses the two actions below.")
                }
                Label {
                    visible: root.lidPresent && card.row.lidEnabled !== true
                    Layout.fillWidth: true
                    text: qsTr("System policy handles the lid for this power setting.")
                    wrapMode: Text.Wrap; muted: true
                }
                Repeater {
                    model: root.lidPresent && card.row.lidEnabled === true ? ["lidAction", "dockedAction"] : []
                    delegate: ColumnLayout {
                        id: lidRow
                        required property string modelData
                        Layout.fillWidth: true
                        Label {
                            Layout.fillWidth: true
                            text: lidRow.modelData === "lidAction" ? qsTr("When the lid closes") : qsTr("When docked")
                            muted: true
                        }
                        ComboBox {
                            id: lidSelector
                            objectName: "powerNativeLid_" + card.modelData + "_" + lidRow.modelData
                            Layout.fillWidth: true
                            model: root.lidActions; textRole: "label"; valueRole: "value"
                            enabled: card.editable
                            currentIndex: root.lidActions.findIndex(choice => choice.value === card.row[lidRow.modelData])
                            onActivated: index => {
                                root.policy.setPreference(card.modelData, lidRow.modelData, root.lidActions[index].value)
                                Qt.callLater(function() {
                                    lidSelector.currentIndex = Qt.binding(function() {
                                        return root.lidActions.findIndex(choice => choice.value === card.row[lidRow.modelData])
                                    })
                                })
                            }
                        }
                    }
                }
                Label { Layout.fillWidth: true; text: qsTr("After inactivity"); muted: true }
                ComboBox {
                    id: idleActionSelector
                    objectName: "powerIdleSleep_" + card.modelData
                    Layout.fillWidth: true
                    readonly property var choices: [
                        { value: "none", label: qsTr("Stay awake") },
                        { value: "suspend", label: qsTr("Sleep using this power setting") },
                        { value: "hibernate", label: qsTr("Hibernate") }
                    ]
                    model: choices; textRole: "label"; valueRole: "value"
                    enabled: card.editable
                    currentIndex: choices.findIndex(choice => choice.value === card.row.idleAction)
                    onActivated: index => {
                        root.policy.setPreference(card.modelData, "idleAction", choices[index].value)
                        Qt.callLater(function() {
                            idleActionSelector.currentIndex = Qt.binding(function() {
                                return choices.findIndex(choice => choice.value === card.row.idleAction)
                            })
                        })
                    }
                }
                RowLayout {
                    visible: card.row.confirmed === true && card.row.idleAction !== "none"
                    Layout.fillWidth: true
                    Label { text: qsTr("Sleep after (seconds)"); Layout.fillWidth: true }
                    T.SpinBox {
                        objectName: "powerIdleSleepSeconds_" + card.modelData
                        from: 0; to: 14400; stepSize: 60; editable: true
                        value: card.row.idleSeconds ?? 1
                        enabled: card.editable
                        onValueModified: root.policy.setSeconds(card.modelData, "idleSeconds", value)
                    }
                }
                Switch {
                    Layout.fillWidth: true
                    text: qsTr("Dim before turning displays off")
                    checked: card.row.dimEnabled === true
                    enabled: card.editable
                    onClicked: root.policy.setPreference(card.modelData, "dimEnabled", !card.row.dimEnabled)
                }
                RowLayout {
                    visible: card.row.dimEnabled === true
                    Layout.fillWidth: true
                    Label { text: qsTr("Dim after (seconds)"); Layout.fillWidth: true }
                    T.SpinBox {
                        from: 0; to: 14400; stepSize: 60; editable: true
                        value: card.row.dimSeconds ?? 1
                        enabled: card.editable
                        onValueModified: root.policy.setSeconds(card.modelData, "dimSeconds", value)
                    }
                }
                Switch {
                    Layout.fillWidth: true
                    text: qsTr("Lock before turning displays off")
                    checked: card.row.lockBeforeDisplayOff === true
                    enabled: card.editable
                    onClicked: root.policy.setPreference(card.modelData, "lockBeforeDisplayOff", !card.row.lockBeforeDisplayOff)
                }
                Label {
                    visible: root.policy.profilesEnabled
                    Layout.fillWidth: true; text: qsTr("Automatic power profile"); muted: true
                }
                ComboBox {
                    id: profileSelector
                    visible: root.policy.profilesEnabled
                    Layout.fillWidth: true
                    readonly property var choices: [
                        { value: "none", label: qsTr("Keep the manual profile") },
                        { value: "power-saver", label: qsTr("Power saver") },
                        { value: "performance", label: qsTr("Performance") },
                        { value: "balanced", label: qsTr("Keep the manual profile (legacy balanced rule)") }
                    ]
                    model: choices; textRole: "label"; valueRole: "value"
                    enabled: card.editable
                    currentIndex: choices.findIndex(choice => choice.value === card.row.profile)
                    onActivated: index => {
                        root.policy.setPreference(card.modelData, "profile", choices[index].value)
                        Qt.callLater(function() {
                            profileSelector.currentIndex = Qt.binding(function() {
                                return choices.findIndex(choice => choice.value === card.row.profile)
                            })
                        })
                    }
                }
            }
        }
    }
    SectionHeader {
        Layout.fillWidth: true
        title: qsTr("Critical battery")
        description: qsTr("A cancellable action when the battery becomes critical. System emergency battery protection still applies.")
    }
    ComboBox {
        id: criticalActionSelector
        objectName: "powerCriticalAction"
        Layout.fillWidth: true
        readonly property var choices: [
            { value: "none", label: qsTr("No additional action") },
            { value: "suspend", label: qsTr("Suspend") },
            { value: "hibernate", label: qsTr("Hibernate") },
            { value: "power-off", label: qsTr("Shut down") }
        ]
        model: choices; textRole: "label"; valueRole: "value"
        enabled: root.policy.available && !root.policy.busy
        currentIndex: choices.findIndex(choice => choice.value === root.policy.criticalRules.action)
        onActivated: index => {
            root.policy.setCriticalAction(choices[index].value)
            Qt.callLater(function() {
                criticalActionSelector.currentIndex = Qt.binding(function() {
                    return choices.findIndex(choice => choice.value === root.policy.criticalRules.action)
                })
            })
        }
    }
    RowLayout {
        visible: typeof root.policy.criticalRules.action === "string" && root.policy.criticalRules.action !== "none"
        Layout.fillWidth: true
        Label { Layout.fillWidth: true; text: qsTr("Warning countdown (seconds)") }
        T.SpinBox {
            from: 5; to: 300; stepSize: 5; editable: true
            value: root.policy.criticalRules.seconds ?? 30
            enabled: root.policy.available && !root.policy.busy
            onValueModified: root.policy.setCriticalSeconds(value)
        }
    }
    Label {
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.policy.errorText
        wrapMode: Text.Wrap
        Accessible.role: Accessible.AlertMessage
    }
}
