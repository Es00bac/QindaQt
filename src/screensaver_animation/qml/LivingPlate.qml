// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
Item {
    id: root
    property url source
    property real seconds: 0
    property rect waterRegion: Qt.rect(0,0,0,0)
    property rect breathingRegion: Qt.rect(0,0,0,0)
    property real waterStrength: 1
    property real breathingStrength: 1
    property rect scanRegion: Qt.rect(0,0,0,0)
    property rect driftingRegion: Qt.rect(0,0,0,0)
    property point drift: Qt.point(0,0)
    readonly property bool ready: plate.status === Image.Ready
    readonly property bool failed: plate.status === Image.Error
    readonly property bool software: GraphicsInfo.api === GraphicsInfo.Software
    // Secondary movement only, never a substitute for acting/drawn poses.
    // Physical rotating parts and foreground occlusion have separate paintings;
    // do not warp machine housings or approximate a painted contour with a quad.
    Image { id: plate; anchors.fill: parent; source: root.source; asynchronous: true; cache: false; visible: root.software }
    ShaderEffect {
        anchors.fill: parent; visible: !root.software
        property var sourceImage: plate
        // All shader angular rates are integer hundredths. Their shared200π
        // period permits a seamless wrap, retaining float precision over long
        // idle sessions. Revisit the period when changing a shader frequency.
        property vector4d clock: Qt.vector4d(root.seconds%(200*Math.PI),Math.max(1,width),Math.max(1,height),0)
        property vector4d water: Qt.vector4d(root.waterRegion.x/width,root.waterRegion.y/height,root.waterRegion.width/width,root.waterRegion.height/height)
        property vector4d breathing: Qt.vector4d(root.breathingRegion.x/width,root.breathingRegion.y/height,root.breathingRegion.width/width,root.breathingRegion.height/height)
        property vector4d strengths: Qt.vector4d(Math.max(0,Math.min(2,root.waterStrength)),Math.max(0,Math.min(2,root.breathingStrength)),0,0)
        property vector4d scan: Qt.vector4d(root.scanRegion.x/width,root.scanRegion.y/height,root.scanRegion.width/width,root.scanRegion.height/height)
        property vector4d drifting: Qt.vector4d(root.driftingRegion.x/width,root.driftingRegion.y/height,root.driftingRegion.width/width,root.driftingRegion.height/height)
        property vector4d drift: Qt.vector4d(root.drift.x/width,root.drift.y/height,0,0)
        fragmentShader: "qrc:/qindaqt/animation/shaders/living_plate.frag.qsb"
    }
}
