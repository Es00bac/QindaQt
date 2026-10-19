// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
import QindaQt.Animation 1.0
import "../painted" as Painted
import "cast" as Cast
Item {
    id: root
    property var definition: ({})
    property var readings: ({})
    property var display: ({})
    property bool fresh: false
    property real sampleAgeMilliseconds: -1
    property real seconds: 0
    property real ambientSeconds: seconds
    property bool reducedMotion: false
    property bool raining: true
    property bool showGuides: false
    property bool telemetryVisible: true
    property bool onionSkin: false
    // Local authoring inspection only; normal hosts always show the composite.
    property string artworkLayers: "all"
    property real activityScale: 1
    property var actingPose: ({})
    property color instrumentColor: "transparent"
    property string instrumentOverride: ""
    readonly property var corners: (definition.corners || []).map(function(p) { return Qt.point(p[0],p[1]) })
    readonly property real screenAspect: {
        if (corners.length!==4) return 16/9
        const w=Math.hypot(corners[1].x-corners[0].x,corners[1].y-corners[0].y)
        const h=Math.hypot(corners[3].x-corners[0].x,corners[3].y-corners[0].y)
        return w/Math.max(1,h)
    }
    readonly property size consoleSize: screenAspect>3 ? Qt.size(640,112) : screenAspect<1.35 ? Qt.size(384,384) : Qt.size(384,256)
    readonly property bool outdoors: ["rain","roof","harbor","shrine","platform","canal"].indexOf(definition.effect)>=0
    property int castRevision: 0
    property int peopleRevision: 0
    readonly property int peopleLayerCount: people.count
    readonly property int peopleSourceCount: peopleTextures.count
    readonly property bool peopleReady: {
        peopleRevision
        for (let i=0;i<people.count;++i) if (!people.itemAt(i) || !people.itemAt(i).ready) return false
        return true
    }
    readonly property bool castReady: {
        castRevision
        for (let i=0;i<cast.count;++i) if (!cast.itemAt(i) || !cast.itemAt(i).ready) return false
        return true
    }
    readonly property bool ready: plate.ready && consolePlane.valid && instrument.ready && actor.ready && walker.ready && castReady && peopleReady && parts.ready && hinges.ready && traffic.ready && (!steam.visible || steam.ready) && (!foreground.visible || foreground.ready)
    readonly property string assetStatus: JSON.stringify({image:definition.image,plate:plate.ready,plane:consolePlane.valid,instrument:instrument.ready,actor:actor.ready,walker:walker.ready,cast:castReady,people:peopleReady,peopleCount:people.count,parts:parts.ready,hinges:hinges.ready,traffic:traffic.ready,foreground:!foreground.visible || foreground.ready,steam:!steam.visible || steam.ready})
    width: (definition.canvas || [1672,941])[0]; height: (definition.canvas || [1672,941])[1]
    objectName: "scene."+(definition.id || "pending")
    function region(key) {
        const r=definition[key] || [0,0,0,0]
        return Qt.rect(r[0],r[1],r[2],r[3])
    }
    function showSubject(subject) {
        return artworkLayers==="all" || (artworkLayers==="people")===(subject==="person")
    }
    function peopleTexture(source) {
        peopleRevision
        for (let i=0;i<peopleTextures.count;++i) {
            const item=peopleTextures.itemAt(i)
            if (item && item.modelData===source) return item
        }
        return null
    }
    Image {
        id: plate; anchors.fill: parent
        readonly property bool ready: status===Image.Ready
        readonly property bool failed: status===Image.Error
        source: root.definition.image ? Qt.resolvedUrl(root.definition.clean || root.definition.image) : ""
        asynchronous: true; cache: false
        visible: !root.onionSkin && root.artworkLayers!=="people"
    }
    RotatingProps { id: parts; props: root.definition.rotatingProps || []; seconds: root.reducedMotion ? 0 : root.ambientSeconds*root.activityScale; visible: !root.onionSkin && root.artworkLayers!=="people" }
    HingedProps { id: hinges; props: root.definition.hingedProps || []; seconds: root.reducedMotion ? 0 : root.ambientSeconds; visible: !root.onionSkin && root.artworkLayers!=="people" }
    TravellingProps { id: traffic; props: root.definition.travellingProps || []; seconds: root.reducedMotion ? 0 : root.ambientSeconds*root.activityScale; visible: !root.onionSkin && root.artworkLayers!=="people" }
    DrawingPerformance {
        id: actor; performance: root.definition.action || null
        seconds: root.seconds; reducedMotion: root.reducedMotion; pose: root.actingPose
        z: performance && performance.depth!==undefined ? performance.depth : 0
        visible: !root.onionSkin && root.showSubject(performance ? performance.subject || "person" : "person")
    }
    Cast.ProjectedWalk {
        id: walker; placement: root.definition.walker || null
        seconds: root.seconds; reducedMotion: root.reducedMotion
        z: 20; visible: !!placement && !root.onionSkin && root.artworkLayers!=="environment"
    }
    Repeater {
        id: peopleTextures
        // One decoded original per scene/source, shared by all silhouette fills.
        // Per-person cache:false Images would multiply full-canvas GPU textures.
        model: [...new Set((root.definition.people || []).map(p=>p.source))]
        onItemAdded: root.peopleRevision++
        onItemRemoved: root.peopleRevision++
        delegate: Image {
            required property string modelData
            visible: false; source: Qt.resolvedUrl(modelData)
            asynchronous: true; cache: false
            onStatusChanged: root.peopleRevision++
        }
    }
    Repeater {
        id: people; model: root.definition.people || []
        onItemAdded: root.peopleRevision++
        onItemRemoved: root.peopleRevision++
        delegate: MaskedPlate {
            required property var modelData
            objectName: "person."+modelData.name
            source: Qt.resolvedUrl(modelData.source); path: modelData.path
            useSharedTexture: true; sharedTexture: root.peopleTexture(modelData.source)
            z: modelData.depth
            visible: !root.onionSkin && root.artworkLayers!=="environment"
            onReadyChanged: root.peopleRevision++
        }
    }
    Repeater {
        id: cast; model: root.definition.performances || []
        onItemAdded: root.castRevision++
        onItemRemoved: root.castRevision++
        delegate: DrawingPerformance {
            required property var modelData
            performance: modelData; seconds: root.seconds; reducedMotion: root.reducedMotion
            pose: root.actingPose
            z: modelData.layer==="front" ? 20 : 0
            visible: !root.onionSkin && root.showSubject(modelData.subject || "person")
            onReadyChanged: root.castRevision++
        }
    }
    MaskedPlate {
        id: foreground; anchors.fill: parent; z: 10
        source: visible ? Qt.resolvedUrl(root.definition.foregroundImage) : ""
        useSharedTexture: (root.definition.people || []).some(p=>p.source===root.definition.foregroundImage)
        sharedTexture: useSharedTexture ? root.peopleTexture(root.definition.foregroundImage) : null
        path: root.definition.foregroundMask || "M 0 0 H "+root.width+" V "+root.height+" H 0 Z"
        visible: !!root.definition.foregroundImage && !root.onionSkin && root.showSubject(root.definition.foregroundSubject || "prop")
    }
    Item {
        z: 25
        readonly property rect area: root.definition.rain ? root.region("rain") : Qt.rect(0,0,1672,941)
        x:area.x;y:area.y;width:area.width;height:area.height;clip:true
        visible: root.raining && root.outdoors && !root.reducedMotion && !root.onionSkin && root.artworkLayers!=="people"
        Painted.RainLayer { x:-parent.x;y:-parent.y;seconds:root.ambientSeconds;foreground:false }
    }
    PaintedLevel {
        id: steam
        z: 25
        visible: !root.onionSkin && root.artworkLayers!=="people" && (root.definition.effect==="steam" || root.definition.effect==="shrine")
        source: visible ? Qt.resolvedUrl("../painted/steam-cels.png") : ""
        cellSize: Qt.size(384,512); columns: 4; drawingCount: 8
        drawing: root.reducedMotion ? 0 : (root.ambientSeconds*5)%8; dissolve: true
        width: 384; height: 512; scale: 0.44; transformOrigin: Item.TopLeft
        x: root.definition.effect==="steam" ? 456 : 565
        y: root.definition.effect==="steam" ? 280 : 350
        opacity: 0.15
    }
    ProjectedSurface {
        id: consolePlane
        z: 15
        anchors.fill: parent
        objectName: "instrument.plane"
        corners: root.corners; surfaceSize: root.consoleSize
        visible: root.telemetryVisible && root.artworkLayers!=="people"
        WorldConsole {
            id: instrument; objectName: "instrument.readings"
            width: root.consoleSize.width; height: root.consoleSize.height
            readings: root.readings; display: root.display; fresh: root.fresh
            sampleAgeMilliseconds: root.sampleAgeMilliseconds
            phosphor: root.instrumentColor.a>0 ? root.instrumentColor : root.definition.phosphor || "#adc3a5"
            station: "NC/"+(root.definition.id || "00").slice(0,2)
            instrumentStyle: root.instrumentOverride || root.definition.instrument || "crt"
        }
    }
    Shape {
        z: 30
        visible: root.showGuides; anchors.fill: parent
        ShapePath {
            strokeColor: "#ffad66"; strokeWidth: 2; fillColor: "transparent"
            PathPolyline { path: root.corners.length===4 ? root.corners.concat([root.corners[0]]) : [] }
        }
    }
}
