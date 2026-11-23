// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// Full-featured secondary controls inside SystemStatus's StatusLaneRow (ADR-0465):
// audio output picker & mic mute, paired Bluetooth quick connect/disconnect,
// active network quick toggle, keyboard backlight slider, and Settings shortcut.
ColumnLayout {
    id: root
    objectName: "statusLaneExpandedControls"

    required property string laneId
    required property var facade
    property bool available: false
    property bool controlGranted: false

    readonly property var outputDevices: {
        if (laneId !== "audio" || !available || !facade || !facade.deviceRows)
            return []
        const out = []
        for (const row of facade.deviceRows)
            if (row.isOutput && out.length < 4)
                out.push(row)
        return out
    }
    readonly property var defaultInput: {
        if (laneId !== "audio" || !available || !facade || !facade.deviceRows)
            return null
        for (const row of facade.deviceRows)
            if (!row.isOutput && row.isDefault)
                return row
        return null
    }
    readonly property var pairedBluetooth: {
        if (laneId !== "bluetooth" || !available || !facade || !facade.deviceRows)
            return []
        const out = []
        for (const row of facade.deviceRows)
            if (row.paired && out.length < 4)
                out.push(row)
        return out
    }
    readonly property var keyboardBacklight:
        laneId === "power" && available && facade && facade.keyboardRows
        && facade.keyboardRows.length > 0 ? facade.keyboardRows[0] : null
    readonly property bool canOpenSettings:
        available && facade !== null && Boolean(facade.canOpenSettings)
        && typeof facade.openSettings === "function"

    spacing: Tokens.ready ? Tokens.space["1"] : 4
    visible: available && (outputDevices.length > 1 || defaultInput !== null
                           || pairedBluetooth.length > 0 || keyboardBacklight !== null
                           || canOpenSettings)

    // Audio: quick output device selector when multiple outputs exist.
    Flow {
        objectName: "statusLaneOutputPicker"
        visible: root.outputDevices.length > 1
        Layout.fillWidth: true
        spacing: Tokens.ready ? Tokens.space["1"] : 4

        Repeater {
            model: root.outputDevices
            delegate: C.Button {
                required property var modelData
                objectName: "statusLaneOutputButton"
                text: String(modelData.label ?? qsTr("Output"))
                emphasized: Boolean(modelData.isDefault)
                enabled: root.controlGranted && !Boolean(modelData.pending)
                implicitHeight: 28
                onClicked: root.facade.requestDefault(modelData.serial)
            }
        }
    }

    // Audio: microphone quick mute.
    C.Switch {
        objectName: "statusLaneMicMuteSwitch"
        visible: root.defaultInput !== null
        text: qsTr("Mute microphone")
        enabled: root.controlGranted && root.defaultInput !== null
                 && Boolean(root.defaultInput.canSetMute) && !Boolean(root.defaultInput.pending)
        checked: root.defaultInput !== null && Boolean(root.defaultInput.muteKnown)
                 && Boolean(root.defaultInput.muted)
        onToggled: root.facade.requestMute(root.defaultInput.serial, false, checked)
    }

    // Bluetooth: quick connect / disconnect for paired devices.
    Flow {
        objectName: "statusLaneBluetoothDevices"
        visible: root.pairedBluetooth.length > 0
        Layout.fillWidth: true
        spacing: Tokens.ready ? Tokens.space["1"] : 4

        Repeater {
            model: root.pairedBluetooth
            delegate: C.Button {
                required property var modelData
                objectName: "statusLaneBluetoothDeviceButton"
                text: Boolean(modelData.connected)
                    ? qsTr("%1 · Connected").arg(String(modelData.label ?? ""))
                    : String(modelData.label ?? "")
                emphasized: Boolean(modelData.connected)
                enabled: root.controlGranted && !Boolean(modelData.pending)
                         && !Boolean(root.facade.operationPending)
                         && (Boolean(modelData.connected) ? Boolean(modelData.canDisconnect)
                                                          : Boolean(modelData.canConnect))
                implicitHeight: 28
                onClicked: root.facade.requestDeviceConnection(
                    String(modelData.id), !Boolean(modelData.connected))
            }
        }
    }

    // Power: keyboard backlight slider when hardware supports it.
    RowLayout {
        objectName: "statusLaneKeyboardBacklight"
        visible: root.keyboardBacklight !== null
        Layout.fillWidth: true
        spacing: Tokens.ready ? Tokens.space["2"] : 8

        C.Label {
            text: qsTr("Keyboard light")
            muted: true
        }
        C.Slider {
            Layout.fillWidth: true
            from: 0
            to: root.keyboardBacklight ? Number(root.keyboardBacklight.maximum ?? 100) : 100
            value: root.keyboardBacklight ? Number(root.keyboardBacklight.current ?? 0) : 0
            enabled: root.controlGranted && root.keyboardBacklight !== null
                     && Boolean(root.keyboardBacklight.adjustable)
                     && !Boolean(root.facade.operationPending)
            Accessible.name: qsTr("Keyboard backlight")
            onMoved: root.facade.requestKeyboardBrightness(
                String(root.keyboardBacklight.controlId), Math.round(value))
        }
    }

    // Direct open Settings link for this service lane.
    C.Button {
        objectName: "statusLaneOpenSettings"
        visible: root.canOpenSettings
        Layout.alignment: Qt.AlignRight
        text: qsTr("Settings…")
        emphasized: false
        implicitHeight: 28
        onClicked: root.facade.openSettings()
    }
}
