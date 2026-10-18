// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#b9d4a0"
    property string station: "LOCAL"
    readonly property bool board: width/height>3
    Rectangle { anchors.fill: parent; color: "#071007"; opacity: 0.68 }
    Item { anchors.fill: parent; anchors.margins: 10
        Status { id: status; width: parent.width; values: root.values; ink: root.ink; title: "SYSTEM / "+root.station; pointSize: root.board ? 24 : 13 }
        Row { y: status.height+6; spacing: root.board ? 16 : 4
            Repeater { model: root.values.main
                Column {
                    required property var modelData
                    width: (root.width-32)/4; spacing: 2
                    Text { text: parent.modelData.label; color: root.ink; font.family: "monospace"; font.pixelSize: root.board ? 21 : 12; font.letterSpacing: 1.5 }
                    Text { text: parent.modelData.value; color: root.ink; width: parent.width; font.family: "monospace"; font.bold: true; font.pixelSize: root.board ? 41 : 23; fontSizeMode: Text.HorizontalFit; minimumPixelSize: root.board ? 30 : 18 }
                    Text { text: parent.modelData.detail; color: root.ink; width: parent.width; font.family: "monospace"; font.pixelSize: root.board ? 20 : 12; opacity: 0.7 }
                }
            }
        }
        History { y: status.height+(root.board ? 92 : 69); width: parent.width; height: 12; values: root.values; ink: root.ink; visible: !root.board }
        Footer { anchors.bottom: parent.bottom; width: parent.width; values: root.values; ink: root.ink; board: root.board }
    }
}
