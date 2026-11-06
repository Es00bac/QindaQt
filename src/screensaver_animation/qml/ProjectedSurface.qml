// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
Item {
    id: root
    // A passive authored plane. Points are TL, TR, BR, BL in the owning shot's
    // pixels; children use an ordinary rectangular logical drawing surface.
    // AGENT-GUARD: apply the same camera ancestor as the background. Moving a
    // screen to window coordinates recreates the rejected corner-widget HUD.
    property var corners: [Qt.point(0,0),Qt.point(640,0),Qt.point(640,360),Qt.point(0,360)]
    property size surfaceSize: Qt.size(640,360)
    default property alias content: plane.data
    readonly property bool valid: corners && corners.length === 4 && surfaceSize.width > 0 && surfaceSize.height > 0
        && isFinite(mapping.determinant) && Math.abs(mapping.determinant) > 0.000001
    readonly property var mapping: {
        const c = corners
        if (!c || c.length !== 4) return {matrix:Qt.matrix4x4(),determinant:0}
        for (let i=0;i<4;++i) if (!isFinite(c[i].x) || !isFinite(c[i].y)) return {matrix:Qt.matrix4x4(),determinant:0}
        const dx1=c[1].x-c[2].x,dx2=c[3].x-c[2].x,dx3=c[0].x-c[1].x+c[2].x-c[3].x
        const dy1=c[1].y-c[2].y,dy2=c[3].y-c[2].y,dy3=c[0].y-c[1].y+c[2].y-c[3].y
        const det=dx1*dy2-dx2*dy1
        if (Math.abs(det)<0.000001) return {matrix:Qt.matrix4x4(),determinant:0}
        const g=(dx3*dy2-dx2*dy3)/det,h=(dx1*dy3-dx3*dy1)/det
        const w=Math.max(1,surfaceSize.width),hh=Math.max(1,surfaceSize.height)
        return {determinant:det,matrix:Qt.matrix4x4(
            (c[1].x-c[0].x+g*c[1].x)/w,(c[3].x-c[0].x+h*c[3].x)/hh,0,c[0].x,
            (c[1].y-c[0].y+g*c[1].y)/w,(c[3].y-c[0].y+h*c[3].y)/hh,0,c[0].y,
            0,0,1,0,g/w,h/hh,0,1)}
    }
    Item {
        id: plane
        objectName: "projected.plane"
        width: root.surfaceSize.width; height: root.surfaceSize.height
        visible: root.valid
        transform: Matrix4x4 { matrix: root.mapping.matrix }
    }
}
