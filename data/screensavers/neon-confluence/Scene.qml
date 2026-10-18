// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
import "painted" as Painted
import "scenes" as Scenes
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false
    property var scoreOverride: null
    property bool showGuides: false
    property bool onionSkin: false
    readonly property var score: scoreOverride || authored
    readonly property alias telemetryMount: instrument.screenMount
    clip: true
    AnimationScore { id: authored; source: Qt.resolvedUrl("score.json"); seconds: root.reducedMotion ? 0 : root.seconds }
    Rectangle { anchors.fill: parent; color: "#081b2b"; visible: !root.onionSkin }
    Painted.MarketShot {
        width: 1672; height: 941
        scale: Math.max(root.width/width,root.height/height)
        transformOrigin: Item.TopLeft
        x: (root.width-width*scale)/2; y: (root.height-height*scale)/2
        seconds: root.reducedMotion ? 0 : root.score.localSeconds
        pose: root.score.pose; guides: root.showGuides
        backgroundVisible: !root.onionSkin
    }
    Scenes.InstrumentHousing {
        id: instrument
        x: root.width-width*scale-12; y: root.height-height*scale-10
        scale: Math.min(0.85,root.width/1650)
        transformOrigin: Item.TopLeft
        fontScale: 1/scale
        setting: "market"
        visible: !root.onionSkin
    }
}
