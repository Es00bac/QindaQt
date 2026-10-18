// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#cfb07e"
    property string station: "LOCAL"
    readonly property bool board: width/height>3
    Rectangle { anchors.fill: parent; color: "#110e06"; opacity: 0.5 }
    Item { anchors.fill: parent; anchors.margins: 10
        Status { id: status; width: parent.width; values: root.values; ink: root.ink; title: "HOST LOAD / "+root.station; pointSize: root.board ? 24 : 13 }
        Row { y: status.height+4
            Repeater { model: root.values.main
                Gauge { required property var modelData; width: (root.width-20)/4; label: modelData.label; value: modelData.percent; ink: root.ink }
            }
        }
        Text { y: status.height+67; width: parent.width; text: "CPU "+root.values.main[0].detail+" / GPU "+root.values.main[1].detail+" / RAM "+root.values.main[2].value+" / BAT "+root.values.main[3].detail
            color: root.ink; font.family: "monospace"; font.pixelSize: root.board ? 24 : 14; fontSizeMode: Text.HorizontalFit; minimumPixelSize: 12 }
        Footer { anchors.bottom: parent.bottom; width: parent.width; values: root.values; ink: root.ink; board: root.board; pointSize: 14 }
    }
}
