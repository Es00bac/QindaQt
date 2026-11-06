// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#a2dbcc"
    property string station: "LOCAL"
    readonly property bool board: width/height>3
    Rectangle { anchors.fill: parent; color: "#031510"; opacity: 0.55 }
    Item { anchors.fill: parent; anchors.margins: 10
        Status { id: status; width: parent.width; values: root.values; ink: root.ink; title: "HOST / "+root.station; pointSize: root.board ? 24 : 13 }
        History { id: trace; y: status.height+4; width: parent.width; height: Math.max(12,root.height-footer.height-status.height-primary.height-34); values: root.values; ink: root.ink; grid: true
            Text { anchors.right: parent.right; text: "CPU % / LAST 60 SAMPLES"; color: root.ink; opacity: 0.65; font.family: "monospace"; font.pixelSize: root.board ? 17 : 9 }
        }
        Primary { id: primary; y: trace.y+trace.height+4; width: parent.width; height: root.board ? 81 : 57; values: root.values; ink: root.ink; board: root.board }
        Footer { id: footer; anchors.bottom: parent.bottom; width: parent.width; values: root.values; ink: root.ink; board: root.board }
    }
}
