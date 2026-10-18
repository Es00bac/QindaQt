// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: part
    property url atlas
    property rect crop: Qt.rect(0,0,1,1)
    property point firstPin: Qt.point(0,0)
    property point secondPin: Qt.point(0,100)
    property point firstTarget: Qt.point(0,0)
    property point secondTarget: Qt.point(0,100)
    property bool guides: false
    readonly property bool ready: painting.status === Image.Ready
    readonly property real referenceLength: Math.hypot(secondPin.x-firstPin.x,secondPin.y-firstPin.y)
    readonly property real targetLength: Math.hypot(secondTarget.x-firstTarget.x,secondTarget.y-firstTarget.y)
    readonly property real uniformScale: referenceLength > 0.01 ? targetLength / referenceLength : 1
    x: firstTarget.x; y: firstTarget.y
    rotation: (Math.atan2(secondTarget.y-firstTarget.y,secondTarget.x-firstTarget.x)-Math.atan2(secondPin.y-firstPin.y,secondPin.x-firstPin.x))*180/Math.PI
    scale: uniformScale; transformOrigin: Item.TopLeft
    Image {
        id: painting
        x: -part.firstPin.x; y: -part.firstPin.y; width: part.crop.width; height: part.crop.height
        source: part.atlas; sourceClipRect: part.crop
        // All cells decode during layout, not on the exposure edge. Drawing
        // changes select resident items; no per-frame image editing or IO.
        asynchronous: true; cache: true; smooth: true
    }
    Rectangle { visible: part.guides; x: -4; y: -4; width: 8; height: 8; radius: 4; color: "#c7f5d2" }
    Rectangle { visible: part.guides; x: part.secondPin.x-part.firstPin.x-4; y: part.secondPin.y-part.firstPin.y-4; width: 8; height: 8; radius: 4; color: "#f3bf86" }
}
