// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QindaQt.Tokens 1.0

Window {
    id: root

    required property var presentation
    required property var theme
    readonly property var colors: theme.colors ?? ({})
    // ADR-0458: same growth factor the popup surface is planned with.
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)

    visible: false
    color: "transparent"
    title: qsTr("QindaQt notifications")
    flags: Qt.FramelessWindowHint

    Rectangle {
        anchors.fill: parent
        color: "transparent"

        Item {
            id: header
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: Math.round(38 * root.growth)

            NotificationButton {
                id: historyButton
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: Math.round(90 * root.growth)
                height: Math.round(32 * root.growth)
                text: qsTr("History")
                theme: root.theme
                focusPolicy: Qt.TabFocus
                Accessible.name: qsTr("Open notification center")
                onClicked: root.presentation.centerOpen = true
            }

            NotificationOperationStatus {
                anchors.left: parent.left
                anchors.right: historyButton.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                presentation: root.presentation
                theme: root.theme
            }
        }

        ListView {
            id: popupList
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            spacing: 10
            clip: true
            model: root.presentation.popupModel
            boundsBehavior: Flickable.StopAtBounds

            delegate: NotificationCard {
                width: popupList.width
                presentation: root.presentation
                theme: root.theme
                popup: true
            }
        }
    }
}
