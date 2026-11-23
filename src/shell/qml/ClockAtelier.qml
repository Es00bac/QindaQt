// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0

// Urushi Atelier panel clock presentation (`presentation: "atelier"`, ADR-0465):
// uppercase date, luminous metallic accent separator dot, and bold tabular time.
Item {
    id: root
    objectName: "clockAtelier"

    property string dateText: ""
    property string timeText: ""

    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property int pad: Math.round(8 * growth)
    readonly property int gap: dateText.length > 0 ? Math.round(7 * growth) : 0
    readonly property int dotSize: Math.max(4, Math.round(4 * growth))

    implicitWidth: Math.ceil(pad * 2
        + (dateLabel.visible ? dateLabel.implicitWidth + gap + dotSize + gap : 0)
        + timeLabel.implicitWidth)
    implicitHeight: Math.max(24, Math.ceil(timeLabel.implicitHeight + 6))

    Text {
        id: dateLabel
        objectName: "clockAtelierDate"
        visible: root.dateText.length > 0
        x: root.pad
        anchors.verticalCenter: parent.verticalCenter
        text: root.dateText
        color: Tokens.ready ? Tokens.fg.muted : "#BDB2C2"
        font.family: Tokens.ready ? Tokens.type.fontFamily : ""
        font.pointSize: (Tokens.type.caption ?? 8.5) * 0.96
        font.weight: Font.Medium
        font.letterSpacing: 0.7
        wrapMode: Text.NoWrap
        Accessible.ignored: true
    }

    Rectangle {
        id: dot
        objectName: "clockAtelierDot"
        visible: dateLabel.visible
        x: dateLabel.x + dateLabel.implicitWidth + root.gap
        anchors.verticalCenter: parent.verticalCenter
        width: root.dotSize
        height: root.dotSize
        radius: width / 2
        color: Tokens.ready ? Tokens.accent.default : "#E8B85A"
        Accessible.ignored: true
    }

    Text {
        id: timeLabel
        objectName: "clockAtelierTime"
        x: dateLabel.visible ? (dot.x + dot.width + root.gap) : root.pad
        anchors.verticalCenter: parent.verticalCenter
        text: root.timeText
        color: Tokens.ready ? Tokens.fg.default : "#F5EFE6"
        font.family: Tokens.ready ? Tokens.type.fontFamily : ""
        font.pointSize: (Tokens.type.body ?? 10) * 0.96
        font.weight: Font.DemiBold
        font.features: { "tnum": 1 }
        wrapMode: Text.NoWrap
        Accessible.ignored: true
    }
}
