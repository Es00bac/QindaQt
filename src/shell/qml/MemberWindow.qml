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

    color: terminal ? Qt.darker(colors.canvas ?? "#171a18", 1.08) : colors.surface ?? "#222624"
    border.color: root.active ? (colors.accent ?? "#e8b85a") : (colors.border ?? "#3c433f")
    border.width: root.active ? 2 : 1

    Rectangle {
        id: memberHeader
        width: parent.width
        height: Math.round(30 * Math.max(1, (Tokens.type.body ?? 10) / 10))
        color: root.active ? (root.colors.accent ?? "#e8b85a") : (root.colors.surfaceRaised ?? "#2c312e")
        border.color: root.colors.border ?? "#3c433f"

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: root.title
            color: root.active ? (root.colors.accentText ?? "#171318") : (root.colors.text ?? "white")
            font.weight: root.active ? Font.DemiBold : Font.Normal
            font.pointSize: (Tokens.type.caption ?? 8.5)
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: 9
            anchors.verticalCenter: parent.verticalCenter
            text: "⋮  ×"
            color: root.active ? (root.colors.accentText ?? "#171318") : (root.colors.textMuted ?? "#a9afa9")
        }
    }

    Text {
        anchors.fill: parent
        anchors.topMargin: memberHeader.height + 22
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        text: root.glyph + "\n\n" + root.detail
        color: root.colors.text ?? "white"
        font.family: root.terminal ? root.theme.monoFontFamily : root.theme.fontFamily
        font.pointSize: root.terminal ? (Tokens.type.body ?? 10) * 0.975 : (Tokens.type.subtitle ?? 12.5)
        wrapMode: Text.Wrap
    }
}
