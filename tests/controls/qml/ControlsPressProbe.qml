// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

Rectangle {
    id: root
    width: 640
    height: 220
    readonly property bool dark: (0.2126 * Tokens.bg.base.r + 0.7152 * Tokens.bg.base.g + 0.0722 * Tokens.bg.base.b) < 0.45
    readonly property color shadowCol: dark ? "#030516" : "#15258F"
    readonly property color coralCol: dark ? "#FF527B" : "#E0214A"
    readonly property color voltCol: dark ? "#CEFF3A" : "#B8F000"
    readonly property color cyanCol: dark ? "#38F2FF" : "#1B3BF5"

    color: Tokens.bg.canvas

    Row {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 18
        spacing: 18

        C.PressPlate {
            width: 185
            height: 112
            fill: Tokens.bg.base
            inkColor: Tokens.outline.divider
            shadowColor: root.shadowCol
            accentColor: root.coralCol
            secondaryAccent: root.voltCol
            tertiaryAccent: root.cyanCol
            radius: 6
            borderWidth: 2
            shadowOffset: 5
            halftone: true
            registrationEdge: "left"

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                text: "FLOATING ISLAND\nLeft Tri-Bar + Halftone"
                color: Tokens.fg.default
                font.bold: true
                font.pixelSize: 12
            }
        }

        C.PressPlate {
            width: 185
            height: 112
            fill: Tokens.bg.raised
            inkColor: Tokens.outline.divider
            shadowColor: root.shadowCol
            accentColor: root.coralCol
            secondaryAccent: root.voltCol
            tertiaryAccent: root.cyanCol
            radius: 6
            borderWidth: 2
            shadowOffset: 5
            halftone: true
            registrationEdge: "top"

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                text: "POSTER CARD\nTop Reg + Offset Shadow"
                color: Tokens.fg.default
                font.bold: true
                font.pixelSize: 12
            }
        }

        C.PressPlate {
            width: 185
            height: 112
            fill: root.voltCol
            inkColor: root.dark ? "#F7F8FC" : "#0D154A"
            shadowColor: root.shadowCol
            accentColor: root.coralCol
            secondaryAccent: root.voltCol
            tertiaryAccent: root.cyanCol
            radius: 6
            borderWidth: 2
            shadowOffset: 5
            pressed: true
            halftone: false
            registrationEdge: "none"

            Text {
                anchors.centerIn: parent
                text: "PRESSED STAMP\nDepressed +2px"
                color: "#090E29"
                font.bold: true
                font.pixelSize: 12
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    C.PressDivider {
        x: 18
        y: 166
        width: 604
        height: 14
        inkColor: Tokens.outline.divider
        accentColor: root.voltCol
        vertical: false
    }
}
