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
    property var catalogueOverride: null
    property real performancePreviewSeconds: -1
    property bool showGuides: false
    property bool onionSkin: false
    property string artworkLayers: "all"
    // AGENT-CONTRACT: SaverSurface/Studio own snapshots, sampling and clocks.
    property var telemetryReadings: ({})
    property var displayReadings: ({})
    property bool telemetryFresh: false
    property real telemetryAgeMilliseconds: -1
    property bool telemetryPreviewVisible: true
    property int loadRevision: 0
    property bool initialized: false
    property string lastRequest: ""
    property real pendingSince: 0
    property real shownStageSeconds: 0
    property var shownCamera: ({scale:1,x:0,y:0})
    property var shownActingPose: null
    readonly property var previewPose: {
        score.shotIndex // Track the query's cut/document dependency explicitly.
        return performancePreviewSeconds>=0 ? score.poseAtTrackValue("scene.seconds",performancePreviewSeconds) : ({})
    }
    readonly property string performancePreviewError: performancePreviewSeconds>=0 && Object.keys(previewPose).length===0
        ? "Frame is outside this cut's continuous acting clock. Use cut time to inspect the directed motion." : ""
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
    readonly property string sceneId: score.shot.scene || Catalogue.scenes[0].id
    readonly property string requestedKey: keyFor(score.shot) || Catalogue.scenes[0].id+"/"
    readonly property string upcomingKey: reducedMotion ? "" : keyFor(score.upcomingShot)
    readonly property var definition: resolve(requestedKey)
    readonly property var actingChannelNames: {
        const cast=(definition.action ? [definition.action] : []).concat(definition.performances || []),names=[]
        for (let i=0;i<cast.length;++i) {
            const channels=cast[i].channels || ({})
            for (const field in channels) if (names.indexOf(channels[field])<0) names.push(channels[field])
            const parts=cast[i].cutout ? cast[i].cutout.parts || [] : []
            for (let j=0;j<parts.length;++j) {
                const details=[parts[j]].concat(parts[j].patches || [])
                for (let k=0;k<details.length;++k) {
                    const name=details[k].channel
                    if (name && names.indexOf(name)<0) names.push(name)
                }
            }
        }
        return names
    }
    readonly property var displayedDefinition: resolve(residency.shownKey || requestedKey)
    readonly property int activeSlot: residency.shownSlot
    readonly property var activeShot: { loadRevision; return activeSlot<0 ? null : shots.itemAt(activeSlot) }
    readonly property var nextShot: { loadRevision; return activeSlot<0 ? null : shots.itemAt(1-activeSlot) }
    // Export waits for the requested picture. Presentation can retain its last
    // complete picture for up to2s; prefetch never evicts that retained asset.
    readonly property bool assetsReady: residency.currentReady && residency.shownKey===requestedKey && !!activeShot && activeShot.ready
    readonly property bool retainedReady: !!activeShot && activeShot.ready && (assetsReady || (!reducedMotion && seconds-pendingSince<2))
    readonly property bool prefetchReady: !upcomingKey || (!!nextShot && nextShot.ready && nextShot.assetKey===upcomingKey)
    readonly property bool telemetryEmbedded: retainedReady && telemetryPreviewVisible && !onionSkin
    readonly property real stageSeconds: reducedMotion ? 0 : performancePreviewSeconds>=0 ? performancePreviewSeconds : shownStageSeconds
    readonly property string assetStatus: JSON.stringify({requested:requestedKey,shown:residency.shownKey,slots:residency.keys,current:activeShot ? activeShot.assetStatus : "pending",next:nextShot ? nextShot.assetStatus : "none"})
    function keyFor(shot) { return shot && shot.scene ? shot.scene+"/"+(shot.layout || "") : "" }
    function resolve(key) { return (catalogueOverride || Catalogue.assets)[key] || ({}) }
    function channel(name,fallback) {
        const value=score.pose[name]
        return typeof value==="number" && isFinite(value) ? value : fallback
    }
    function synchronize() {
        if (!initialized) return
        if (lastRequest!==requestedKey) { lastRequest=requestedKey; pendingSince=seconds }
        residency.request(requestedKey,upcomingKey)
        present()
    }
    function present() {
        if (!initialized || !residency.currentReady) return
        const d=definition,canvas=d.canvas || [1672,941]
        shownStageSeconds=reducedMotion ? 0 : channel("scene.seconds",0)
        shownCamera=Framing.frame(width,height,channel("camera.zoom",1),channel("camera.x",canvas[0]/2),
            channel("camera.y",canvas[1]/2),d.corners || [],canvas[0],canvas[1])
        if (actingChannelNames.length>0) {
            const values=score.pose,result={}
            for (let i=0;i<actingChannelNames.length;++i) {
                const name=actingChannelNames[i],value=values[name]
                if (typeof value==="number" && isFinite(value)) result[name]=value
            }
            shownActingPose=result
        } else if (shownActingPose!==null) shownActingPose=null
    }
    // Notify callbacks and dependent QML bindings share one signal. Coalesce
    // after their evaluation: a one-shot offline seek must not read the old cut
    // and wait for a second clock tick that will never come.
    onScoreChanged: Qt.callLater(synchronize)
    onRequestedKeyChanged: Qt.callLater(synchronize)
    onUpcomingKeyChanged: Qt.callLater(synchronize)
    onCatalogueOverrideChanged: Qt.callLater(synchronize)
    onReducedMotionChanged: Qt.callLater(synchronize)
    onWidthChanged: present()
    onHeightChanged: present()
    Component.onCompleted: { initialized=true; synchronize() }
    Connections { target: root.score; function onFrameChanged() { Qt.callLater(root.synchronize) } }
    Connections { target: residency; function onChanged() { root.present() } }
    SceneResidency { id: residency }
    AnimationScore {
        id: authored; objectName: "director.score"; source: Qt.resolvedUrl("score.json")
        seconds: root.reducedMotion ? 0 : root.seconds; setting: root.selectedSetting
    }
    clip: true
    Rectangle { anchors.fill: parent; color: "#030609"; visible: !root.onionSkin }
    Item {
        objectName: "director.stage"
        width: (root.displayedDefinition.canvas || [1672,941])[0]
        height: (root.displayedDefinition.canvas || [1672,941])[1]
        scale: root.shownCamera.scale; transformOrigin: Item.TopLeft
        x: root.shownCamera.x; y: root.shownCamera.y
        Repeater {
            id: shots; model: 2
            onItemAdded: root.loadRevision++
            onItemRemoved: root.loadRevision++
            delegate: City.WorldShot {
                required property int index
                property real warmUntil: -1
                readonly property string assetKey: residency.keys[index]
                readonly property bool current: index===root.activeSlot
                definition: root.resolve(assetKey)
                readings: root.telemetryReadings; display: root.displayReadings; fresh: root.telemetryFresh
                sampleAgeMilliseconds: root.telemetryAgeMilliseconds
                seconds: current ? root.stageSeconds : 0
                actingPose: !current ? ({}) : root.performancePreviewSeconds>=0 ? root.previewPose : root.shownActingPose || ({})
                ambientSeconds: current ? root.seconds : 0
                reducedMotion: root.reducedMotion; onionSkin: root.onionSkin
                artworkLayers: root.artworkLayers
                activityScale: root.configuration.cityActivity==="quiet" ? 0.55 : 1
                instrumentColor: root.configuration.instrumentColor==="Amber" ? "#d9b77c"
                    : root.configuration.instrumentColor==="Mint" ? "#a5d9be"
                    : root.configuration.instrumentColor==="Ice" ? "#b0d3e5" : "transparent"
                instrumentOverride: ({"Service CRT":"crt","Trace":"trace","Meters":"meters","Dispatch":"dispatch","Status board":"matrix","Memory banks":"banks"})[root.configuration.instrumentDesign] || ""
                raining: root.configuration.animatedRain !== false
                showGuides: root.showGuides && current
                telemetryVisible: root.telemetryPreviewVisible && !root.onionSkin
                // Warm decoded textures briefly, then cull the inactive scene.
                // No second animation clock or perpetual hidden shader pass.
                opacity: current ? 1 : ready && root.seconds<warmUntil ? 0.001 : 0
                z: current ? 1 : 0
                function reportAvailability() { residency.available(index,assetKey,ready) }
                onDefinitionChanged: Qt.callLater(reportAvailability)
                onReadyChanged: {
                    warmUntil=ready ? root.seconds+0.08 : -1
                    root.loadRevision++
                    Qt.callLater(reportAvailability)
                }
            }
        }
    }
    Rectangle { objectName: "artwork.unready"; anchors.fill: parent; color: "#030609"; visible: !root.retainedReady && !root.onionSkin }
}
