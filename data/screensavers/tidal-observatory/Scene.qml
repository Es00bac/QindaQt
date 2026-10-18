// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false
    readonly property real time: reducedMotion || configuration.motion === false ? 0 : seconds
    readonly property color light: configuration.palette === "amber" ? "#dfb377" : configuration.palette === "dusk" ? "#bb9cdb" : "#7bd9c9"
    Rectangle { anchors.fill: parent; color: "#090f1b" }
    Item {
        x: root.width * 0.61; y: root.height * 0.44
        Repeater {
            model: 8
            delegate: Shape {
                required property int index
                width: root.width * 0.56; height: root.height * 0.66
                x: -width / 2; y: -height / 2
                rotation: index * 19 + Math.sin(root.time * 0.025) * 12
                opacity: 0.11 + index * 0.045
                ShapePath {
                    strokeColor: root.light; strokeWidth: index === 7 ? 1.7 : 0.8; fillColor: "transparent"
                    startX: 0; startY: height * 0.5
                    PathCubic { x: width; y: height * 0.5; control1X: width * 0.28; control1Y: -height * 0.24; control2X: width * 0.72; control2Y: height * 1.24 }
                    PathCubic { x: 0; y: height * 0.5; control1X: width * 0.72; control1Y: -height * 0.24; control2X: width * 0.28; control2Y: height * 1.24 }
                }
            }
        }
        Rectangle { width: 90; height: 90; radius: 45; x: -45; y: -45; color: "#101e2b"; border.width: 1; border.color: root.light
            Rectangle { anchors.centerIn: parent; width: 9; height: 9; radius: 5; color: root.light }
        }
        Repeater {
            model: 30
            delegate: Rectangle {
                required property int index
                readonly property real angle: index * 2.39996 + root.time * (0.006 + (index % 3) * 0.003)
                readonly property real distance: Math.min(root.width, root.height) * (0.2 + (index % 9) * 0.035)
                x: Math.cos(angle) * distance; y: Math.sin(angle) * distance * 0.7
                width: index % 4 === 0 ? 3 : 1.5; height: width; radius: width / 2
                color: root.light; opacity: 0.35 + index % 5 * 0.1
            }
        }
    }
    Text { anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 32
        text: "TIDAL OBSERVATORY / 01"; font.family: "monospace"; font.pixelSize: 11; font.letterSpacing: 3; color: root.light }
}
