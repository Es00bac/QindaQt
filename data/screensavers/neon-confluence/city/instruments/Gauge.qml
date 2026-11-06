// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
Item {
    id: root
    property string label: "CPU"
    property var value: undefined
    property color ink: "#cfb07e"
    readonly property bool known: typeof value==="number" && isFinite(value)
    readonly property real percent: known ? Math.max(0,Math.min(100,value)) : 0
    width: 90; height: 70
    Shape { anchors.fill: parent
        ShapePath { strokeColor: root.ink; strokeWidth: 1; fillColor: "transparent"
            PathAngleArc { centerX: root.width/2; centerY: 40; radiusX: 25; radiusY: 25; startAngle: 200; sweepAngle: 140 }
        }
    }
    Repeater { model: 11
        Item {
            required property int index
            x: root.width/2; y: 40; rotation: -70+index*14
            Rectangle { x:-0.5; y:-26; width:1; height: parent.index%5===0 ? 6 : 3; color:root.ink; opacity:0.6 }
        }
    }
    Rectangle { objectName: "instrument.needle"; x: root.width/2-0.7; y: 15; width: 1.4; height: 25; color: root.ink; rotation: -70+root.percent*1.4
        transformOrigin: Item.Bottom; visible: root.known }
    Text { anchors.horizontalCenter: parent.horizontalCenter; y: 0; text: root.label; color: root.ink; font.family: "monospace"; font.pixelSize: 11 }
    Text { anchors.horizontalCenter: parent.horizontalCenter; y: 43; text: root.known ? Math.round(root.value)+"%" : "—"; color: root.ink; font.family: "monospace"; font.pixelSize: 16 }
}
