// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#a5d6dc"
    property string station: "LOCAL"
    readonly property var lines: [
        "CPU "+values.main[0].value+" "+values.main[0].detail+" "+values.number(values.readings.cpuFrequencyMHz,"MHz")+" | GPU0 "+values.main[1].value+" "+values.main[1].detail+" | RAM "+values.main[2].value+"/"+values.bytes(values.readings.memoryTotalBytes)+" | BAT "+values.main[3].value+" "+values.main[3].detail,
        values.network+" | "+values.storage,
        values.device+" | "+values.mode+" SCALE "+values.number(values.display.scale,"×",2),
        "RENDER "+values.number(values.display.renderFramesPerSecond,"fps",1)+" "+values.buffer+" | "+(values.readings.batteryState || "POWER —")
    ]
    Rectangle { anchors.fill: parent; color: "#081111"; opacity: 0.6 }
    Item { anchors.fill: parent; anchors.margins: 6
        Status { width: parent.width; values: root.values; ink: root.ink; title: "SYSTEM / "+root.station; pointSize: 11 }
        Column { y: 22; width: parent.width; spacing: 2
            Repeater { model: root.lines
                Text { required property string modelData
                    text: modelData; width: parent.width; height: 18; color: root.ink
                    font.family: "monospace"; font.pixelSize: 15; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 13
                }
            }
        }
    }
}
