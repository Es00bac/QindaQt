// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#a9d0df"
    property string station: "LOCAL"
    readonly property bool board: width/height>3
    Rectangle { anchors.fill: parent; color: "#06131a"; opacity: 0.65 }
    Item { anchors.fill: parent; anchors.margins: 10
        Status { id: status; width: parent.width; values: root.values; ink: root.ink; title: "CONTROL / "+root.station; pointSize: root.board ? 24 : 13 }
        Rectangle { y: status.height+5; width: parent.width; height: root.board ? 42 : 25; color: root.ink; opacity: 0.15 }
        Text { y: status.height+7; x: 5; width: parent.width-10; text: root.values.mode; color: root.ink; font.family: "monospace"; font.pixelSize: root.board ? 30 : 19; font.bold: true
            fontSizeMode: Text.HorizontalFit; minimumPixelSize: root.board ? 25 : 16 }
        Primary { y: status.height+(root.board ? 50 : 32); width: parent.width; height: root.board ? 81 : 57; values: root.values; ink: root.ink; board: root.board }
        Footer { anchors.bottom: parent.bottom; width: parent.width; values: root.values; ink: root.ink; board: root.board; pointSize: 14 }
    }
}
