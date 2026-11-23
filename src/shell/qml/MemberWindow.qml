// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0

Rectangle {
    id: root

    required property string title
    required property string detail
    required property string glyph
    required property var theme
    property bool terminal: false
    property bool active: false
    readonly property var colors: theme.colors ?? ({})
    readonly property bool pressMode: String(theme?.cornerStyle ?? "") === "press"
    readonly property bool dark: String(colors.canvas ?? "#101742").toLowerCase().startsWith("#0")
                              || String(colors.canvas ?? "#101742").toLowerCase().startsWith("#1")
    readonly property color pressBeacon: dark ? "#CEFF3A" : "#E0214A"
    readonly property color pressBeaconInk: dark ? "#090E29" : "#FFFFFF"

    color: terminal ? Qt.darker(colors.canvas ?? "#171a18", 1.08) : colors.surface ?? "#222624"
    border.color: root.active
        ? (pressMode ? pressBeacon : (colors.accent ?? "#e8b85a"))
        : (colors.border ?? "#3c433f")
    border.width: root.active ? (pressMode ? 3 : 2) : (pressMode ? 1.5 : 1)

    Rectangle {
        id: memberHeader
        width: parent.width
        height: Math.round((root.pressMode ? 34 : 30) * Math.max(1, (Tokens.type.body ?? 10) / 10))
        color: root.active
            ? (root.pressMode ? root.pressBeacon : (root.colors.accent ?? "#e8b85a"))
            : (root.colors.surfaceRaised ?? "#2c312e")
        border.color: root.colors.border ?? "#3c433f"
        border.width: root.pressMode ? 1.5 : 1

        Rectangle {
            visible: root.pressMode && root.active
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 7
            color: root.dark ? "#FF527B" : "#15258F"
        }

        Text {
            anchors.left: parent.left
            anchors.leftMargin: root.pressMode && root.active ? 15 : 10
            anchors.verticalCenter: parent.verticalCenter
            text: root.pressMode && root.active ? root.title.toUpperCase() : root.title
            color: root.active
                ? (root.pressMode ? root.pressBeaconInk : (root.colors.accentText ?? "#171318"))
                : (root.colors.text ?? "white")
            font.weight: root.active ? Font.Black : Font.Normal
            font.letterSpacing: root.pressMode && root.active ? 0.6 : 0
            font.pointSize: (Tokens.type.caption ?? 8.5)
        }

        Rectangle {
            visible: root.pressMode && root.active
            anchors.right: memberControls.left
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            width: activeTag.implicitWidth + 10
            height: activeTag.implicitHeight + 4
            radius: 2
            color: root.dark ? "#090E29" : "#FFFFFF"

            Text {
                id: activeTag
                anchors.centerIn: parent
                text: "ACTIVE"
                color: root.dark ? "#CEFF3A" : "#C9163E"
                font.family: root.theme.monoFontFamily ?? "monospace"
                font.pixelSize: 9
                font.bold: true
                font.letterSpacing: 1.0
            }
        }

        Text {
            id: memberControls
            anchors.right: parent.right
            anchors.rightMargin: 9
            anchors.verticalCenter: parent.verticalCenter
            text: "⋮  ×"
            color: root.active
                ? (root.pressMode ? root.pressBeaconInk : (root.colors.accentText ?? "#171318"))
                : (root.colors.textMuted ?? "#a9afa9")
        }
    }

    Text {
        anchors.fill: parent
        anchors.topMargin: memberHeader.height + 22
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        text: root.glyph + "

" + root.detail
        color: root.colors.text ?? "white"
        font.family: root.terminal ? root.theme.monoFontFamily : root.theme.fontFamily
        font.pointSize: root.terminal ? (Tokens.type.body ?? 10) * 0.975 : (Tokens.type.subtitle ?? 12.5)
        wrapMode: Text.Wrap
    }
}
