// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: the clock as a strip of embossed label tape (ADR-0455), the
// `presentation: "tape"` of ClockApplet. It only lays out text that the clock
// has already formatted; the clock keeps the timer, format settings, click
// behaviour and accessible identity. Light letters on dark tape in either
// theme: the tape takes the darker of the two surface roles.
Item {
    id: root
    objectName: "clockTape"

    // Already upper-cased by the clock; empty hides the date and its gap.
    property string dateText: ""
    property string timeText: ""

    // Decided once per instance: the signage face when it is installed,
    // otherwise the theme's own face.
    readonly property string signageFace:
        Qt.fontFamilies().includes("Barlow") ? "Barlow" : Tokens.type.fontFamily
    readonly property bool darkPlate: Qt.color(Tokens.bg.raised).hslLightness < 0.5
    readonly property color tapeColor: darkPlate ? Tokens.bg.base : Tokens.fg.default
    readonly property color inkColor: darkPlate ? Tokens.fg.default : Tokens.bg.raised
    // Tokens.type.caption is a point size; the shell's logical unit is 96 dpi.
    // Before the theme publishes, Tokens.type.caption is undefined and the
    // rounded NaN became pixelSize 0 ("QFont::setPixelSize: Pixel size <= 0").
    readonly property int captionPixels: Math.max(1, Math.round((Tokens.type.caption ?? 8.5) * 96 / 72))
    // ADR-0458: the tape grows with the text, like the panel that holds it.
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property real tapeHeight: Math.round(20 * growth)
    readonly property real padding: Math.round(10 * growth)
    readonly property real gap: dateText.length > 0 ? Math.round(8 * growth) : 0

    implicitWidth: Math.ceil(padding * 2 + dateLabel.implicitWidth + gap + timeLabel.implicitWidth)
    implicitHeight: tapeHeight

    C.LabelTape {
        id: tape
        objectName: "clockTapeBody"
        anchors.verticalCenter: parent.verticalCenter
        width: root.implicitWidth
        height: root.tapeHeight
        color: root.tapeColor
        edgeColor: Qt.alpha(root.inkColor, 0.18)
        notch: 3
    }

    Text {
        id: dateLabel
        objectName: "clockTapeDate"
        visible: root.dateText.length > 0
        x: tape.x + root.padding
        anchors.verticalCenter: tape.verticalCenter
        text: root.dateText
        color: root.inkColor
        font.family: root.signageFace
        font.pixelSize: root.captionPixels
        font.weight: Font.DemiBold
        font.letterSpacing: root.captionPixels * 0.06
        wrapMode: Text.NoWrap
    }

    Text {
        id: timeLabel
        objectName: "clockTapeTime"
        x: tape.x + root.padding + (dateLabel.visible ? dateLabel.implicitWidth : 0) + root.gap
        anchors.verticalCenter: tape.verticalCenter
        text: root.timeText
        color: root.inkColor
        font.family: root.signageFace
        font.pixelSize: root.captionPixels + 1
        font.weight: Font.Bold
        font.features: { "tnum": 1 }
        wrapMode: Text.NoWrap
    }
}
