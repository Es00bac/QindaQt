// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0

// Kinetica graphic-press bar clock (`presentation: "press"`, ADR-0466):
// uppercase date stamp, vivid Volt/Coral square registration mark, and crisp
// tabular monospace time inside an inked badge.
Item {
    id: root
    objectName: "clockPress"

    property string dateText: ""
    property string timeText: ""

    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property bool dark: Tokens.ready
        ? ((0.2126 * Tokens.bg.base.r + 0.7152 * Tokens.bg.base.g + 0.0722 * Tokens.bg.base.b) < 0.45)
        : true
    readonly property color beacon: dark ? "#CEFF3A" : "#C9163E"
    readonly property color badgeInk: dark ? "#090E29" : "#FFFFFF"
    readonly property string monoFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        for (const name of ["JetBrains Mono", "Space Mono", "Hack"]) {
            if (families.indexOf(name) >= 0) return name
        }
        return Tokens.type.monoFamily ?? "monospace"
    }

    implicitWidth: row.implicitWidth + Math.round(12 * growth)
    implicitHeight: Math.round(26 * growth)

    Row {
        id: row
        anchors.centerIn: parent
        spacing: Math.round(7 * root.growth)

        Text {
            objectName: "clockPressDate"
            visible: root.dateText.length > 0
            anchors.verticalCenter: parent.verticalCenter
            text: root.dateText
            color: Tokens.ready ? Tokens.fg.muted : "#BCC6FF"
            font.family: root.monoFace
            font.pointSize: (Tokens.type.caption ?? 8.5) * 0.88
            font.weight: Font.Bold
            font.letterSpacing: 0.7
            font.features: { "tnum": 1 }
        }

        Rectangle {
            id: timeStamp
            anchors.verticalCenter: parent.verticalCenter
            width: timeLabel.implicitWidth + Math.round(14 * root.growth)
            height: Math.round(22 * root.growth)
            radius: 3
            color: root.beacon
            border.width: 1.5
            border.color: root.dark ? "#F7F8FC" : "#0D154A"

            Text {
                id: timeLabel
                objectName: "clockPressTime"
                anchors.centerIn: parent
                text: root.timeText
                color: root.badgeInk
                font.family: root.monoFace
                font.pointSize: (Tokens.type.caption ?? 8.5) * 1.02
                font.weight: Font.Black
                font.features: { "tnum": 1 }
            }
        }
    }
}
