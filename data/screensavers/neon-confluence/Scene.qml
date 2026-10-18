// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
import "city" as City
import "city/SceneIndex.js" as Catalogue
import "city/Framing.js" as Framing
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false
    property var scoreOverride: null
    property bool showGuides: false
    property bool onionSkin: false
    // AGENT-CONTRACT: SaverSurface and Studio supply plain value snapshots.
    // Scenes never own samplers, service clients, authentication or clocks.
    property var telemetryReadings: ({})
    property var displayReadings: ({})
    property bool telemetryFresh: false
    property bool telemetryPreviewVisible: true
    property int loadRevision: 0
    readonly property var score: scoreOverride || authored
    readonly property string selectedSetting: {
        const requested=configuration.setting || "All scenes"
        if (requested==="cycle" || requested==="All scenes") return "cycle"
        if (requested==="market") return Catalogue.scenes[0].id
        if (requested==="bridge") return Catalogue.scenes[2].id
        for (let i=0;i<Catalogue.scenes.length;++i)
            if (Catalogue.scenes[i].id===requested || Catalogue.scenes[i].title===requested) return Catalogue.scenes[i].id
        return "cycle"
    }
    readonly property bool cycling: selectedSetting==="cycle"
    readonly property string sceneId: score.shot.scene || Catalogue.scenes[0].id
    readonly property int sceneIndex: {
        for (let i=0;i<Catalogue.scenes.length;++i) if (Catalogue.scenes[i].id===sceneId) return i
        return 0
    }
    readonly property var definition: Catalogue.scenes[sceneIndex]
    readonly property int activeSlot: cycling ? sceneIndex%2 : 0
    readonly property var activeShot: { loadRevision; return shots.itemAt(activeSlot) }
    readonly property var nextShot: { loadRevision; return shots.itemAt(1-activeSlot) }
    // Future decoding must never blank a complete current shot. Export/entry
    // readiness concerns only the picture being shown; prefetch is diagnostic.
    readonly property bool assetsReady: !!activeShot && activeShot.ready
    readonly property bool prefetchReady: !cycling || (!!nextShot && nextShot.ready)
    readonly property string assetStatus: JSON.stringify({scene:sceneId,current:activeShot ? activeShot.assetStatus : "pending",next:nextShot ? nextShot.assetStatus : "single scene"})
    readonly property bool telemetryEmbedded: assetsReady && telemetryPreviewVisible && !onionSkin
    readonly property real stageSeconds: reducedMotion ? 0 : channel("scene.seconds",0)
    readonly property var camera: Framing.frame(width,height,channel("camera.zoom",1),
        channel("camera.x",836),channel("camera.y",470.5),definition.corners)
    function channel(name,fallback) {
        const value=score.pose[name]
        return typeof value==="number" && isFinite(value) ? value : fallback
    }
    clip: true
    AnimationScore {
        id: authored; objectName: "director.score"; source: Qt.resolvedUrl("score.json")
        seconds: root.reducedMotion ? 0 : root.seconds; setting: root.selectedSetting
    }
    Rectangle { anchors.fill: parent; color: "#030609"; visible: !root.onionSkin }
    Item {
        objectName: "director.stage"
        width: 1672; height: 941
        scale: root.camera.scale; transformOrigin: Item.TopLeft
        x: root.camera.x; y: root.camera.y
        Repeater {
            id: shots
            model: root.cycling ? 2 : 1
            onItemAdded: root.loadRevision++
            onItemRemoved: root.loadRevision++
            delegate: City.WorldShot {
                required property int index
                readonly property bool current: index===root.activeSlot
                readonly property int catalogueIndex: current ? root.sceneIndex : (root.sceneIndex+1)%Catalogue.scenes.length
                definition: Catalogue.scenes[catalogueIndex]
                readings: root.telemetryReadings; display: root.displayReadings; fresh: root.telemetryFresh
                seconds: current ? root.stageSeconds : 0
                ambientSeconds: root.seconds
                reducedMotion: root.reducedMotion
                onionSkin: root.onionSkin
                activityScale: root.configuration.cityActivity==="quiet" ? 0.55 : 1
                instrumentColor: root.configuration.instrumentColor==="Amber" ? "#d9b77c"
                    : root.configuration.instrumentColor==="Mint" ? "#a5d9be"
                    : root.configuration.instrumentColor==="Ice" ? "#b0d3e5" : "transparent"
                raining: root.configuration.animatedRain !== false
                showGuides: root.showGuides && current
                telemetryVisible: root.telemetryPreviewVisible && !root.onionSkin
                // Keep exactly the current and next shot resident. The next is
                // drawn beneath the opaque current image to warm native textures.
                opacity: current ? 1 : 0.001
                z: current ? 1 : 0
                onReadyChanged: root.loadRevision++
            }
        }
    }
    Rectangle {
        anchors.fill: parent; color: "#030609"
        visible: !root.assetsReady && !root.onionSkin
    }
}
