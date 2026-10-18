// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
import "painted" as Painted
import "scenes" as Scenes
import "animation/Motion.js" as Motion
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false
    property var scoreOverride: null
    property bool showGuides: false
    property bool onionSkin: false
    readonly property var score: scoreOverride || authored
    readonly property bool bridge: score.shot.scene === "bridge"
    readonly property real stageSeconds: reducedMotion ? 0 : Motion.value(score.pose,"scene.seconds",0)
    readonly property bool environmentView: Motion.value(score.pose,"scene.view",0) > 0.5
    readonly property bool rainy: configuration.weather !== "clear"
    readonly property bool busy: configuration.traffic !== "quiet"
    readonly property real zoom: Math.max(1,Math.min(4,Motion.value(score.pose,"camera.zoom",1)))
    readonly property real framing: Math.max(0.001,Math.max(width/1672,height/941)*zoom)
    readonly property real focusX: Math.max(width/(2*framing),Math.min(1672-width/(2*framing),Motion.value(score.pose,"camera.x",836)))
    readonly property real focusY: Math.max(height/(2*framing),Math.min(941-height/(2*framing),Motion.value(score.pose,"camera.y",470.5)))
    readonly property alias telemetryMount: instrument.screenMount
    readonly property bool assetsReady: market.ready && bridgeShot.ready && instrument.ready
    readonly property string assetStatus: JSON.stringify({market:market.assetState,bridge:bridgeShot.assetState,instrument:instrument.ready})
    clip: true
    AnimationScore {
        id: authored; objectName: "director.score"; source: Qt.resolvedUrl("score.json")
        seconds: root.reducedMotion ? 0 : root.seconds
        setting: root.configuration.setting || "cycle"
    }
    AnimationScore {
        id: acting; objectName: "director.acting"; source: Qt.resolvedUrl("market-acting.json")
        seconds: Math.min(6.999,root.stageSeconds)
    }
    Rectangle { anchors.fill: parent; color: "#081b2b"; visible: !root.onionSkin }
    Item {
        objectName: "director.stage"
        width: 1672; height: 941
        scale: root.framing; transformOrigin: Item.TopLeft
        x: root.width/2-root.focusX*scale
        y: root.height/2-root.focusY*scale
        Painted.MarketShot {
            id: market
            visible: !root.bridge
            seconds: root.stageSeconds; pose: acting.pose; guides: root.showGuides
            actorsVisible: !root.environmentView
            rainy: root.rainy; backgroundVisible: !root.onionSkin
        }
        Painted.BridgeShot {
            id: bridgeShot
            visible: root.bridge
            seconds: root.stageSeconds; city: root.environmentView; guides: root.showGuides
            rainy: root.rainy; busy: root.busy; backgroundVisible: !root.onionSkin
        }
    }
    Scenes.InstrumentHousing {
        id: instrument
        x: root.width-width*scale-12; y: root.height-height*scale+38
        scale: Math.min(0.85,root.width/1650)
        transformOrigin: Item.TopLeft
        fontScale: 1/scale
        setting: root.bridge ? "bridge" : "market"
        visible: !root.onionSkin && !root.showGuides
    }
}
