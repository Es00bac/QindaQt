// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
import QindaQt.Animation 1.0
import "../painted" as Painted
Item {
    id: root
    property var definition: ({})
    property var readings: ({})
    property var display: ({})
    property bool fresh: false
    property real seconds: 0
    property real ambientSeconds: seconds
    property bool reducedMotion: false
    property bool raining: true
    property bool showGuides: false
    property bool telemetryVisible: true
    property bool onionSkin: false
    property real activityScale: 1
    property color instrumentColor: "transparent"
    readonly property var corners: (definition.corners || []).map(function(p) { return Qt.point(p[0],p[1]) })
    readonly property real screenAspect: {
        if (corners.length!==4) return 16/9
        const w=Math.hypot(corners[1].x-corners[0].x,corners[1].y-corners[0].y)
        const h=Math.hypot(corners[3].x-corners[0].x,corners[3].y-corners[0].y)
        return w/Math.max(1,h)
    }
    readonly property size consoleSize: screenAspect>3 ? Qt.size(1280,220) : screenAspect<1.35 ? Qt.size(480,480) : Qt.size(640,360)
    readonly property bool outdoors: ["rain","roof","harbor","shrine","platform","canal"].indexOf(definition.effect)>=0
    readonly property bool ready: plate.ready && consolePlane.valid && actor.ready && parts.ready && hinges.ready && traffic.ready && (!steam.visible || steam.ready) && (!foreground.visible || foreground.ready)
    readonly property string assetStatus: JSON.stringify({image:definition.image,plate:plate.ready,plane:consolePlane.valid,actor:actor.ready,parts:parts.ready,hinges:hinges.ready,traffic:traffic.ready,foreground:!foreground.visible || foreground.ready,steam:!steam.visible || steam.ready})
    width: 1672; height: 941
    objectName: "scene."+(definition.id || "pending")
    function region(key) {
        const r=definition[key] || [0,0,0,0]
        return Qt.rect(r[0],r[1],r[2],r[3])
    }
    LivingPlate {
        id: plate; anchors.fill: parent
        source: root.definition.image ? Qt.resolvedUrl(root.definition.clean || root.definition.image) : ""
        seconds: root.reducedMotion ? 0 : root.ambientSeconds*root.activityScale
        waterRegion: root.region("water")
        breathingRegion: root.definition.action || root.definition.foregroundBreathing ? Qt.rect(0,0,0,0) : root.region("body")
        scanRegion: root.region("scan")
        driftingRegion: root.region("drifting")
        drift: root.definition.drift ? Qt.point(root.definition.drift[0],root.definition.drift[1]) : Qt.point(0,0)
        visible: !root.onionSkin
    }
    RotatingProps { id: parts; props: root.definition.rotatingProps || []; seconds: root.reducedMotion ? 0 : root.ambientSeconds*root.activityScale; visible: !root.onionSkin }
    HingedProps { id: hinges; props: root.definition.hingedProps || []; seconds: root.reducedMotion ? 0 : root.ambientSeconds; visible: !root.onionSkin }
    TravellingProps { id: traffic; props: root.definition.travellingProps || []; seconds: root.reducedMotion ? 0 : root.ambientSeconds*root.activityScale; visible: !root.onionSkin }
    DrawingPerformance { id: actor; performance: root.definition.action || null; seconds: root.seconds; reducedMotion: root.reducedMotion }
    LivingPlate {
        id: foreground; anchors.fill: parent
        source: visible ? Qt.resolvedUrl(root.definition.foregroundImage) : ""
        seconds: root.reducedMotion ? 0 : root.ambientSeconds
        breathingRegion: root.definition.foregroundBreathing ? root.region("body") : Qt.rect(0,0,0,0)
        visible: !!root.definition.foregroundImage && !root.onionSkin
    }
    Item {
        readonly property rect area: root.definition.rain ? root.region("rain") : Qt.rect(0,0,1672,941)
        x:area.x;y:area.y;width:area.width;height:area.height;clip:true
        visible: root.raining && root.outdoors && !root.reducedMotion && !root.onionSkin
        Painted.RainLayer { x:-parent.x;y:-parent.y;seconds:root.ambientSeconds;foreground:false }
    }
    PaintedLevel {
        id: steam
        visible: !root.onionSkin && (root.definition.effect==="steam" || root.definition.effect==="shrine")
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
        anchors.fill: parent
        objectName: "instrument.plane"
        corners: root.corners; surfaceSize: root.consoleSize
        visible: root.telemetryVisible
        WorldConsole {
            objectName: "instrument.readings"
            width: root.consoleSize.width; height: root.consoleSize.height
            readings: root.readings; display: root.display; fresh: root.fresh
            phosphor: root.instrumentColor.a>0 ? root.instrumentColor : root.definition.phosphor || "#adc3a5"
            station: "NC/"+(root.definition.id || "00").slice(0,2)
        }
    }
    Shape {
        visible: root.showGuides; anchors.fill: parent
        ShapePath {
            strokeColor: "#ffad66"; strokeWidth: 2; fillColor: "transparent"
            PathPolyline { path: root.corners.length===4 ? root.corners.concat([root.corners[0]]) : [] }
        }
    }
}
