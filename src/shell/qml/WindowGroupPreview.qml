// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QindaQt.Shell

Item {
    id: root

    required property var theme
    required property var profile
    readonly property var colors: theme.colors ?? ({})
    readonly property bool pressMode: String(theme?.cornerStyle ?? "") === "press"
    readonly property bool dark: String(colors.canvas ?? "#101742").toLowerCase().startsWith("#0")
                              || String(colors.canvas ?? "#101742").toLowerCase().startsWith("#1")
    z: 2

    // Solid hard-edge diagonal offset block shadow in Kinetica pressMode.
    Rectangle {
        visible: root.pressMode
        x: 8
        y: 8
        width: parent.width - 8
        height: parent.height - 8
        radius: root.theme.cornerRadius ?? 4
        color: root.dark ? "#030516" : "#15258F"
    }

    Rectangle {
        id: windowBody
        x: 0
        y: 0
        width: root.pressMode ? parent.width - 8 : parent.width
        height: root.pressMode ? parent.height - 8 : parent.height
        radius: root.theme.cornerRadius ?? 10
        color: root.colors.surface ?? "#222624"
        border.color: root.colors.border ?? "#3c433f"
        border.width: root.pressMode ? 2.5 : 1
        clip: true

        Column {
            anchors.fill: parent

            Rectangle {
                id: containerTitleBar

                width: parent.width
                height: root.pressMode ? 42 : 38
                color: root.colors.surfaceRaised ?? "#2c312e"
                border.color: root.colors.border ?? "#3c433f"
                border.width: root.pressMode ? 2 : 1

                // Leading tri-color printshop registration stripe in Kinetica pressMode.
                Column {
                    visible: root.pressMode
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: 6
                    Rectangle { width: 6; height: parent.height / 3; color: root.dark ? "#FF527B" : "#E0214A" }
                    Rectangle { width: 6; height: parent.height / 3; color: root.dark ? "#CEFF3A" : "#B8F000" }
                    Rectangle { width: 6; height: parent.height / 3; color: root.dark ? "#38F2FF" : "#1B3BF5" }
                }

                DecorationButtons {
                    id: windowButtons

                    anchors.left: root.theme.decoration?.buttonPlacement === "left" ? parent.left : undefined
                    anchors.right: root.theme.decoration?.buttonPlacement === "left" ? undefined : parent.right
                    anchors.leftMargin: root.pressMode ? 14 : 8
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    theme: root.theme
                }

                ContainerTabStrip {
                    anchors.left: root.theme.decoration?.buttonPlacement === "left"
                                  ? windowButtons.right : parent.left
                    anchors.right: root.theme.decoration?.buttonPlacement === "left"
                                   ? parent.right : windowButtons.left
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    theme: root.theme
                }
            }

            SplitView {
                width: parent.width
                height: parent.height - containerTitleBar.height
                orientation: Qt.Horizontal

                MemberWindow {
                    SplitView.preferredWidth: parent.width * 0.42
                    title: qsTr("Files — QindaQt")
                    detail: qsTr("src   docs   data   tests   tools")
                    glyph: "▦"
                    theme: root.theme
                }

                MemberWindow {
                    SplitView.fillWidth: true
                    title: qsTr("Terminal — agent workspace")
                    detail: qsTr("$ explain and build the active module

Command preview required before execution")
                    glyph: ">_"
                    theme: root.theme
                    terminal: true
                    active: true
                }
            }
        }
    }
}
