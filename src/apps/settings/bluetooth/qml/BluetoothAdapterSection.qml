// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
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
        title: qsTr("Adapters")
        description: qsTr("Turn Bluetooth on and search for nearby devices.")
    }

    Repeater {
        id: adapterRepeater
        model: LiveRowModel {
            sourceRows: root.bluetoothSettings.adapters
            keyRole: "id"
        }

        delegate: FormSurface {
            id: adapterRow
            required property var rowData
            Layout.fillWidth: true
            padding: Tokens.space["3"]
            Accessible.role: Accessible.ListItem
            Accessible.name: adapterRow.rowData.label
            Accessible.description: adapterRow.rowData.accessibleDescription

            contentItem: GridLayout {
                objectName: "bluetoothAdapterLayout_" + adapterRow.rowData.id
                columns: adapterRow.width < 520 ? 1 : 3
                rowSpacing: Tokens.space["3"]
                columnSpacing: Tokens.space["3"]

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Tokens.space["1"]

                    Label {
                        Layout.fillWidth: true
                        text: adapterRow.rowData.label
                        font.weight: Font.DemiBold
                    }

                    Label {
                        Layout.fillWidth: true
                        text: adapterRow.rowData.discovering
                              ? qsTr("Discovering devices")
                              : qsTr("Discovery stopped")
                        muted: true
                    }
                }

                Switch {
                    objectName: "bluetoothPower_" + adapterRow.rowData.id
                    text: qsTr("Power")
                    checked: adapterRow.rowData.powered
                    Layout.fillWidth: adapterRow.width < 520
                    enabled: adapterRow.rowData.powerAvailable
                    accessibleDescription: qsTr("Set power for %1")
                        .arg(adapterRow.rowData.label)
                    onClicked: root.bluetoothSettings.requestAdapterPower(
                                   adapterRow.rowData.id,
                                   !adapterRow.rowData.powered)
                }

                Button {
                    objectName: "bluetoothDiscovery_" + adapterRow.rowData.id
                    available: adapterRow.rowData.discoveryLeaseOwned
                               ? adapterRow.rowData.stopDiscoveryAvailable
                               : adapterRow.rowData.startDiscoveryAvailable
                    busy: root.bluetoothSettings.busy
                    emphasized: false
                    Layout.fillWidth: adapterRow.width < 520
                    text: adapterRow.rowData.discoveryLeaseOwned
                          ? qsTr("Stop discovery") : qsTr("Discover")
                    accessibleDescription: adapterRow.rowData.discoveryLeaseOwned
                        ? qsTr("Stop searching for devices using %1")
                              .arg(adapterRow.rowData.label)
                        : qsTr("Search for nearby devices using %1")
                              .arg(adapterRow.rowData.label)
                    onClicked: root.bluetoothSettings.requestDiscovery(
                                   adapterRow.rowData.id,
                                   !adapterRow.rowData.discoveryLeaseOwned)
                }
            }
        }
    }

    Label {
        Layout.fillWidth: true
        visible: adapterRepeater.count === 0
        text: qsTr("No Bluetooth adapters are currently available.")
        muted: true
        Accessible.name: text
    }
}
