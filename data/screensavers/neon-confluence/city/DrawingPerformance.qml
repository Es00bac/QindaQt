// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
Item {
    id: root
    property var performance: null
    property real seconds: 0
    property bool reducedMotion: false
    readonly property bool ready: !performance || drawings.ready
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
        x: root.performance ? root.performance.x-width/2 : 0
        y: root.performance ? root.performance.y-height/2 : 0
        width: root.performance && root.performance.shadow ? root.performance.shadow[0] : 0
        height: root.performance && root.performance.shadow ? root.performance.shadow[1] : 0
        radius: height/2; color: "#030609"; opacity: 0.4
    }
    PaintedLevel {
        id: drawings
        visible: !!root.performance
        source: root.performance ? Qt.resolvedUrl(root.performance.source) : ""
        drawingCount: root.performance ? root.performance.cels.length : 1
        cels: root.registeredCels
        drawing: root.drawing
        animatedRegion: root.performance && root.performance.animatedRegion
            ? Qt.rect(root.performance.animatedRegion[0],root.performance.animatedRegion[1],root.performance.animatedRegion[2],root.performance.animatedRegion[3]) : Qt.rect(0,0,0,0)
        x: root.performance ? root.performance.x : 0
        y: root.performance ? root.performance.y : 0
        scale: root.performance ? root.performance.scale : 1
        transformOrigin: Item.TopLeft
        // Solid actor cels hold; never dissolve bodies or use frame interpolation.
        // Registration is authored per drawing. Render cadence cannot retime it.
    }
}
