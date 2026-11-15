// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0
import "../../../../src/shell/qml" as Shell

// Review-scene stand-in for an applet chip: the real AppletChipPlate (or, with
// plate off, the pre-plate raised Rectangle) behind a placeholder glyph or a
// text label. The real AppletChip needs the whole shell runtime to load.
Item {
    id: root
    property string label: ""
    property bool hovered: false
    property bool chosen: false
    property bool plate: true
    implicitWidth: label.length > 0 ? textItem.implicitWidth + 16 : 28
    implicitHeight: 24

    Rectangle {
        visible: !root.plate
        anchors.fill: parent
        radius: 8
        color: root.hovered || root.chosen ? Tokens.state.hover : Tokens.bg.raised
    }
    Shell.AppletChipPlate {
        visible: root.plate && (root.hovered || root.chosen)
        anchors.fill: parent
        chosen: root.chosen
    }
    Rectangle {
        visible: root.label.length === 0
        anchors.centerIn: parent
        width: 14
        height: 10
        radius: 2
        color: Tokens.fg.default
        opacity: 0.85
    }
    Text {
        id: textItem
        visible: root.label.length > 0
        anchors.centerIn: parent
        text: root.label
        color: Tokens.fg.default
        font.family: Tokens.type.fontFamily
        font.pixelSize: 12
    }
}
