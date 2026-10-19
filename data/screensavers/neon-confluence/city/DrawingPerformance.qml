// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
Item {
    id: root
    property var performance: null
    property real seconds: 0
    property bool reducedMotion: false
    property var pose: ({})
    function motion(field,fallback) {
        if (reducedMotion || !performance || !performance.channels || !performance.channels[field]) return fallback
        const value=pose[performance.channels[field]]
        return typeof value==="number" && isFinite(value) ? value : fallback
    }
    readonly property bool ready: !performance || (performance.cutout ? !!figure.item && figure.item.ready : drawings.ready)
    readonly property int frame: Math.max(0,Math.floor(seconds*24+0.000001))
    readonly property var registeredCels: performance ? performance.cels.map(function(cel) {
        const result=Object.assign({},cel)
        if (cel.source) result.source=Qt.resolvedUrl(cel.source)
        return result
    }) : []
    readonly property int drawing: {
        if (!performance || reducedMotion) return 0
        const sheet=performance.exposures || [],time=root.frame
        let exposed=0
        for (let i=0;i<sheet.length;++i) { if (sheet[i][0]>time) break; exposed=sheet[i][1] }
        return exposed
    }
    objectName: "acting."+(performance ? performance.name : "none")
    Rectangle {
        visible: !!root.performance && !!root.performance.shadow
        x: root.performance ? root.performance.x+root.motion("x",0)-width/2 : 0
        y: root.performance ? root.performance.y+root.motion("y",0)-height/2 : 0
        width: root.performance && root.performance.shadow ? root.performance.shadow[0] : 0
        height: root.performance && root.performance.shadow ? root.performance.shadow[1] : 0
        radius: height/2; color: "#030609"; opacity: 0.4
    }
    PaintedLevel {
        id: drawings
        objectName: "acting.drawings"
        visible: !!root.performance && !root.performance.cutout
        source: root.performance && !root.performance.cutout ? Qt.resolvedUrl(root.performance.source) : ""
        drawingCount: root.performance && !root.performance.cutout ? root.performance.cels.length : 1
        cels: root.performance && root.performance.cutout ? [] : root.registeredCels
        drawing: root.drawing
        joint: root.performance && root.performance.deformation
            ? Qt.vector4d(root.performance.deformation.pivot[0],root.performance.deformation.pivot[1],
                Math.max(-10,Math.min(10,root.motion("bend",0))),root.reducedMotion ? 0 : 1) : Qt.vector4d(0,0,0,0)
        jointTransition: root.performance && root.performance.deformation
            ? Qt.vector4d(root.performance.deformation.transition[0],root.performance.deformation.transition[1],
                root.performance.deformation.transition[2],root.performance.deformation.transition[3]) : Qt.vector4d(0,1,0,1)
        jointReplacement: root.performance && root.performance.deformation && root.performance.deformation.replacement
            ? Qt.vector2d(root.performance.deformation.replacement[0],root.performance.deformation.replacement[1]) : Qt.vector2d(-10000,-9999)
        animatedRegion: root.performance && root.performance.animatedRegion
            ? Qt.rect(root.performance.animatedRegion[0],root.performance.animatedRegion[1],root.performance.animatedRegion[2],root.performance.animatedRegion[3]) : Qt.rect(0,0,0,0)
        x: root.performance ? root.performance.x+root.motion("x",0) : 0
        y: root.performance ? root.performance.y+root.motion("y",0) : 0
        scale: root.performance ? Math.max(0.05,Math.min(4,root.performance.scale*root.motion("scale",1))) : 1
        rotation: root.performance ? Math.max(-180,Math.min(180,(root.performance.rotation || 0)+root.motion("rotation",0))) : 0
        transformOrigin: Item.TopLeft
        // AGENT-GUARD: motion belongs to this registered anchor, outside the
        // cel's crop/pin/scale. Moving pixels inside the crop makes contact slip.
        // Solid actor cels hold; never dissolve bodies or use frame interpolation.
        // Registration is authored per drawing. Render cadence cannot retime it.
    }
    Loader {
        id: figure
        active: !!root.performance && !!root.performance.cutout
        sourceComponent: Component {
            CutoutFigure {
                rig: root.performance.cutout
                pose: root.pose; reducedMotion: root.reducedMotion; frame: root.frame
                x: root.performance.x+root.motion("x",0)
                y: root.performance.y+root.motion("y",0)
                scale: Math.max(0.05,Math.min(4,root.performance.scale*root.motion("scale",1)))
                rotation: Math.max(-180,Math.min(180,(root.performance.rotation || 0)+root.motion("rotation",0)))
                transformOrigin: Item.TopLeft
            }
        }
    }
}
