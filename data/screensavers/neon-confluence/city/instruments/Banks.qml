// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#b5cbaa"
    property string station: "LOCAL"
    readonly property bool board: width/height>3
    readonly property var memory: values.ratio(values.readings.memoryUsedBytes,values.readings.memoryTotalBytes)
    Rectangle { anchors.fill: parent; color: "#081210"; opacity: 0.6 }
    Item { anchors.fill: parent; anchors.margins: 10
        Status { id: status; width: parent.width; values: root.values; ink: root.ink; title: "BANK / "+root.station; pointSize: root.board ? 24 : 13 }
        Row { y: status.height+5; spacing: 2
            Repeater { model: 64
                Rectangle { required property int index; width: (root.width-148)/64; height: root.board ? 18 : 11
                    color: root.ink; opacity: root.values.known(root.memory) && index<root.memory*0.64 ? 0.85 : 0.12 }
            }
        }
        Primary { y: status.height+(root.board ? 30 : 23); width: parent.width; height: root.board ? 81 : 57; values: root.values; ink: root.ink; board: root.board }
        Footer { anchors.bottom: parent.bottom; width: parent.width; values: root.values; ink: root.ink; board: root.board }
    }
}
