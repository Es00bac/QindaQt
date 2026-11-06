// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#b8c294"
    property bool board: false
    property int pointSize: board ? 38 : 22
    Repeater {
        model: root.values.main
        delegate: Item {
            required property var modelData
            required property int index
            x: index*root.width/4; width: root.width/4-3; height: root.height
            Text { text: parent.modelData.label; color: root.ink; opacity: 0.65; font.family: "monospace"; font.pixelSize: root.board ? 21 : 12 }
            Text { y: root.board ? 23 : 15; width: parent.width; text: parent.modelData.value; color: root.ink
                font.family: "monospace"; font.pixelSize: root.pointSize; fontSizeMode: Text.HorizontalFit; minimumPixelSize: root.board ? 30 : 18 }
            Text { y: root.board ? 66 : 41; width: parent.width; text: parent.modelData.detail; color: root.ink; opacity: 0.8
                font.family: "monospace"; font.pixelSize: root.board ? 21 : 12; fontSizeMode: Text.HorizontalFit; minimumPixelSize: root.board ? 18 : 10 }
        }
    }
}
