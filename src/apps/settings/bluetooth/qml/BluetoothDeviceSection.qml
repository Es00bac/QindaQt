// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

ColumnLayout {
    id: root

    required property var bluetoothSettings
    Layout.fillWidth: true
    spacing: Tokens.space["2"]

    SectionHeader {
        Layout.fillWidth: true
        title: qsTr("Devices")
        description: qsTr("Pair discovered devices and manage paired devices")
    }

    Repeater {
        id: deviceRepeater
        model: LiveRowModel {
            sourceRows: root.bluetoothSettings.devices
            keyRole: "id"
        }

        delegate: FormSurface {
            id: deviceRow
            required property var rowData
            Layout.fillWidth: true
            padding: Tokens.space["3"]
            Accessible.role: Accessible.ListItem
            Accessible.name: deviceRow.rowData.label
            Accessible.description: deviceRow.rowData.accessibleDescription

            contentItem: GridLayout {
                objectName: "bluetoothDeviceLayout_" + deviceRow.rowData.id
                columns: deviceRow.width < 520 ? 1 : 3
                rowSpacing: Tokens.space["3"]
                columnSpacing: Tokens.space["3"]

                T.ToolButton {
                    objectName: "bluetoothClassIcon_" + deviceRow.rowData.id
                    readonly property string deviceIconName: deviceRow.rowData.iconName
                    icon.name: deviceIconName
                    display: T.AbstractButton.IconOnly
                    enabled: false
                    focusPolicy: Qt.NoFocus
                    background: null
                    Accessible.ignored: true
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Tokens.space["1"]

                    Label {
                        Layout.fillWidth: true
                        text: deviceRow.rowData.label
                        font.weight: Font.DemiBold
                    }

                    Label {
                        Layout.fillWidth: true
                        text: deviceRow.rowData.classLabel + " · "
                              + (deviceRow.rowData.paired
                                 ? qsTr("Paired") : qsTr("Not paired"))
                              + " · "
                              + (deviceRow.rowData.connected
                                 ? qsTr("Connected") : qsTr("Disconnected"))
                        muted: true
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: deviceRow.rowData.rssiKnown
                        text: qsTr("Signal %1 dBm").arg(deviceRow.rowData.rssi)
                        muted: true
                        Accessible.name: text
                    }
                }

                Button {
                    objectName: "bluetoothPair_" + deviceRow.rowData.id
                    visible: !deviceRow.rowData.paired
                    available: deviceRow.rowData.pairAvailable
                    busy: root.bluetoothSettings.busy
                    Layout.fillWidth: deviceRow.width < 520
                    text: qsTr("Pair")
                    accessibleDescription: qsTr("Pair with Bluetooth device %1")
                        .arg(deviceRow.rowData.label)
                    onClicked: root.bluetoothSettings.requestPairing(
                                   deviceRow.rowData.id)
                }

                Button {
                    objectName: "bluetoothConnect_" + deviceRow.rowData.id
                    visible: deviceRow.rowData.paired
                             && !deviceRow.rowData.connected
                    available: deviceRow.rowData.connectAvailable
                    busy: root.bluetoothSettings.busy
                    Layout.fillWidth: deviceRow.width < 520
                    text: qsTr("Connect")
                    accessibleDescription: qsTr("Connect paired device %1")
                        .arg(deviceRow.rowData.label)
                    onClicked: root.bluetoothSettings.requestDeviceConnection(
                                   deviceRow.rowData.id, true)
                }

                Button {
                    objectName: "bluetoothTrust_" + deviceRow.rowData.id
                    visible: deviceRow.rowData.paired
                    available: deviceRow.rowData.trustAvailable
                    busy: root.bluetoothSettings.busy
                    Layout.fillWidth: deviceRow.width < 520
                    emphasized: false
                    text: deviceRow.rowData.trusted
                          ? qsTr("Untrust") : qsTr("Trust")
                    accessibleDescription: deviceRow.rowData.trusted
                        ? qsTr("Stop trusting Bluetooth device %1")
                              .arg(deviceRow.rowData.label)
                        : qsTr("Trust Bluetooth device %1")
                              .arg(deviceRow.rowData.label)
                    onClicked: root.bluetoothSettings.requestTrust(
                                   deviceRow.rowData.id,
                                   !deviceRow.rowData.trusted)
                }

                Button {
                    objectName: "bluetoothForget_" + deviceRow.rowData.id
                    visible: deviceRow.rowData.paired
                    available: deviceRow.rowData.forgetAvailable
                    busy: root.bluetoothSettings.busy
                    Layout.fillWidth: deviceRow.width < 520
                    emphasized: false
                    destructive: true
                    text: qsTr("Forget")
                    accessibleDescription: qsTr("Forget Bluetooth device %1")
                        .arg(deviceRow.rowData.label)
                    onClicked: root.bluetoothSettings.requestForget(
                                   deviceRow.rowData.id)
                }

                Button {
                    objectName: "bluetoothDisconnect_" + deviceRow.rowData.id
                    visible: deviceRow.rowData.connected
                    available: deviceRow.rowData.disconnectAvailable
                    busy: root.bluetoothSettings.busy
                    Layout.fillWidth: deviceRow.width < 520
                    emphasized: false
                    text: qsTr("Disconnect")
                    accessibleDescription: qsTr("Disconnect paired device %1")
                        .arg(deviceRow.rowData.label)
                    onClicked: root.bluetoothSettings.requestDeviceConnection(
                                   deviceRow.rowData.id, false)
                }
            }
        }
    }

    Label {
        Layout.fillWidth: true
        visible: deviceRepeater.count === 0
        text: qsTr("No Bluetooth devices are currently reported.")
        muted: true
        Accessible.name: text
    }
}
