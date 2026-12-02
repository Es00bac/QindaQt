// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

ColumnLayout {
    id: root

    required property var networkSettings
    Layout.fillWidth: true
    spacing: Tokens.space["2"]

    SectionHeader {
        Layout.fillWidth: true
        title: qsTr("Network devices")
        description: qsTr("Current device and connection status")
    }

    Repeater {
        id: deviceRepeater
        model: LiveRowModel {
            sourceRows: root.networkSettings.devices
            keyRole: "interfaceName"
        }

        delegate: FormSurface {
            id: deviceRow
            required property var rowData
            Layout.fillWidth: true
            padding: Tokens.space["3"]
            Accessible.name: qsTr("%1 device %2, %3")
                .arg(deviceRow.rowData.kindText)
                .arg(deviceRow.rowData.interfaceName)
                .arg(deviceRow.rowData.stateText)

            contentItem: RowLayout {
                spacing: Tokens.space["3"]

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Tokens.space["1"]

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("%1 — %2").arg(deviceRow.rowData.kindText)
                                              .arg(deviceRow.rowData.interfaceName)
                        font.weight: Font.DemiBold
                    }

                    Label {
                        Layout.fillWidth: true
                        text: deviceRow.rowData.activeNetworkName.length > 0
                              ? qsTr("%1 · %2").arg(deviceRow.rowData.stateText)
                                               .arg(deviceRow.rowData.activeNetworkName)
                              : deviceRow.rowData.stateText
                        muted: true
                    }
                }

                Button {
                    objectName: "networkDisconnect_" + deviceRow.rowData.interfaceName
                    visible: deviceRow.rowData.active
                    available: deviceRow.rowData.disconnectAvailable
                    busy: root.networkSettings.busy
                    emphasized: false
                    text: qsTr("Disconnect")
                    accessibleDescription: qsTr("Disconnect device %1")
                        .arg(deviceRow.rowData.interfaceName)
                    onClicked: root.networkSettings.disconnectDevice(
                                   deviceRow.rowData.interfaceName)
                }
            }
        }
    }

    Label {
        Layout.fillWidth: true
        visible: deviceRepeater.count === 0
        text: qsTr("No network devices are currently reported.")
        muted: true
    }
}
