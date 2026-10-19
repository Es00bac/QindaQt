import QtQuick

Item {
    id: part
    required property url source
    required property var pin
    required property var tip
    required property var from
    required property var to
    property rect crop: Qt.rect(0,0,0,0)
    property size drawingSize: Qt.size(314,314)
    property real across: -1
    readonly property bool ready: image.status===Image.Ready
    readonly property var coefficients: {
        const sx=tip[0]-pin[0],sy=tip[1]-pin[1],sl=Math.max(.001,Math.hypot(sx,sy));
        const dx=to[0]-from[0],dy=to[1]-from[1],dl=Math.max(.001,Math.hypot(dx,dy));
        const ux=sx/sl,uy=sy/sl,vx=dx/dl,vy=dy/dl;
        const longitudinal=dl/sl,perpendicular=across>0 ? across : longitudinal;
        const a=longitudinal*vx*ux+perpendicular*vy*uy;
        const b=longitudinal*vx*uy-perpendicular*vy*ux;
        const c=longitudinal*vy*ux-perpendicular*vx*uy;
        const d=longitudinal*vy*uy+perpendicular*vx*ux;
        return [a,b,c,d,from[0]-a*pin[0]-b*pin[1],from[1]-c*pin[0]-d*pin[1]];
    }
    z: -(from[2]+to[2])*.5
    Image {
        id: image
        source: part.source
        sourceClipRect: part.crop
        width: part.drawingSize.width; height: part.drawingSize.height
        asynchronous: true
        cache: true; smooth: true
        // AGENT-GUARD: the source SVG is editable, but playback uses its compiled
        // cache or original atlas crop. Never redraw complex contours per pose.
        transform: Matrix4x4 {
            matrix: Qt.matrix4x4(part.coefficients[0],part.coefficients[1],0,part.coefficients[4],
                                part.coefficients[2],part.coefficients[3],0,part.coefficients[5],
                                0,0,1,0,0,0,0,1)
        }
    }
}
