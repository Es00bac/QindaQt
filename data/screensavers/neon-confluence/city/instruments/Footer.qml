// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Column {
    id: root
    required property var values
    property color ink: "#b8c294"
    property bool board: false
    property int pointSize: board ? 25 : 15
    spacing: board ? 2 : 1
    Repeater {
        model: root.board ? root.values.boardFooter : root.values.footer
        delegate: Text {
            required property string modelData
            text: modelData; width: root.width; color: root.ink; opacity: 0.87
            height: root.pointSize+3
            font.family: "monospace"; font.pixelSize: root.pointSize
            fontSizeMode: Text.HorizontalFit; minimumPixelSize: Math.max(12,root.pointSize-2)
            elide: Text.ElideRight
        }
    }
}
