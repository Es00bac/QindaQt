// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
Item {
    id: root
    required property var values
    property color ink: "#b8c294"
    property bool grid: false
    Repeater { model: root.grid ? 4 : 0
        Rectangle { required property int index; y: index*root.height/3; width: root.width; height: 1; color: root.ink; opacity: 0.13 }
    }
    Shape { anchors.fill: parent
        ShapePath {
            strokeColor: root.ink; strokeWidth: 1.4; fillColor: "transparent"
            PathPolyline { path: {
                const points=[],h=root.values.history
                for (let i=0;i<h.length;++i) if (root.values.known(h[i]))
                    points.push(Qt.point(i*root.width/59,root.height*(1-Math.max(0,Math.min(100,h[i]))/100)))
                return points.length>1 ? points : []
            } }
        }
    }
    Text { anchors.centerIn: parent; visible: root.values.history.length<2; text: "CPU HISTORY / SAMPLING"; color: root.ink; font.pixelSize: 11; font.family: "monospace"; opacity: 0.65 }
}
