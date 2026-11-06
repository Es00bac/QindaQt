// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import "MotionData.js" as Motion

Item {
    id: root
    property var placement: null
    property real seconds: 0
    property bool reducedMotion: false
    readonly property int frame: reducedMotion ? 0 : Math.max(0,Math.floor(seconds*24))
    readonly property var projected: {
        if(!placement) return {};
        const sample=Motion.data.frames[frame%192],cycles=Math.floor(frame/192),camera=placement.camera;
        const yaw=Math.atan2(camera[0],camera[2]),s=Math.sin(yaw),c=Math.cos(yaw),result={};
        for(let i=0;i<Motion.data.names.length;++i) {
            const v=sample[i],x=v[0]-camera[0],y=v[1]-camera[1],z=v[2]+cycles*516-camera[2];
            const depth=-x*s-z*c;
            if(depth<=40) return {};
            result[Motion.data.names[i]]=[placement.center[0]+placement.focal*(x*c-z*s)/depth,
                placement.center[1]-placement.focal*y/depth,depth];
            if(Motion.data.names[i]==="leftFoot" || Motion.data.names[i]==="rightFoot") {
                result[Motion.data.names[i]+"Ground"]=[placement.center[0]+placement.focal*(x*c-z*s)/depth,
                    placement.center[1]+placement.focal*camera[1]/depth,depth];
            }
        }
        return result;
    }
    readonly property bool ready: !placement || (figure.status===Loader.Ready && !!figure.item && figure.item.ready)
    // AGENT-GUARD: root travel advances across cycles so planted feet stay fixed.
    // Wrapping only the pose would teleport the character back along the street.
    Repeater {
        model: ["leftFootGround","rightFootGround"]
        delegate: Item {
            required property string modelData
            readonly property var point: root.projected[modelData] || [0,0,1000]
            readonly property real unit: root.placement ? root.placement.focal/point[2] : 0
            visible: !!root.projected[modelData]
            x: point[0]; y: point[1]; z: -10000
            Rectangle { x:-width/2; y:-height/2; width:parent.unit*27; height:parent.unit*8; radius:height/2; color:"#050a0f"; opacity:.10 }
            Rectangle { x:-width/2; y:-height/2; width:parent.unit*22; height:parent.unit*5; radius:height/2; color:"#050a0f"; opacity:.18 }
        }
    }
    Loader {
        id: figure; active: !!root.placement; asynchronous: true
        sourceComponent: Component {
            VectorFigure {
                visible: Object.keys(root.projected).length>0
                points: root.projected
            }
        }
    }
}
