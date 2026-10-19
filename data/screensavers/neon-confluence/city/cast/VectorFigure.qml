// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import "RigData.js" as Rig

// AGENT-CONTRACT: the reference tool and scene supply projected, positive-depth
// joints. SVG-derived geometry stays retained; playback changes transforms only.
Item {
    id: cast
    required property var points
    property real seconds: 0
    property int action: 2
    property int revision: 0
    readonly property real unit: Math.hypot(p("head")[0]-p("neck")[0],p("head")[1]-p("neck")[1])/17
    readonly property bool ready: {
        revision
        for(let i=0;i<parts.count;++i) if(!parts.itemAt(i) || !parts.itemAt(i).ready) return false;
        return parts.count===Rig.parts.length;
    }
    function mid(a,b) { const u=p(a),v=p(b);return [(u[0]+v[0])*.5,(u[1]+v[1])*.5,(u[2]+v[2])*.5]; }
    function p(name) {
        // QML's model role conversion exposes nested lists as sequence proxies.
        // Array.isArray rejects those and would send a fingertip to the origin.
        if(typeof name!=="string" && name && name.length===3) {
            const base=p(name[0]);return [base[0]+name[1]*unit,base[1]+name[2]*unit,base[2]];
        }
        if(name==="hip") return mid("leftHip","rightHip");
        if(name==="shoulder") return mid("leftShoulder","rightShoulder");
        if(name==="knees") return mid("leftKnee","rightKnee");
        return points[name] || [0,0,1000];
    }
    Repeater {
        id: parts; model: Rig.parts
        onItemAdded: cast.revision++
        onItemRemoved: cast.revision++
        delegate: VectorPart {
            required property var modelData
            source: Rig.material==="painted" ? Qt.resolvedUrl("nao/source.png")
                : Qt.resolvedUrl(modelData.source.replace(".svg",".cache.png"))
            crop: Rig.material==="painted" ? Qt.rect(modelData.crop[0],modelData.crop[1],modelData.crop[2],modelData.crop[3]) : Qt.rect(0,0,0,0)
            drawingSize: Qt.size(modelData.crop[2],modelData.crop[3])
            pin: modelData.pin; tip: modelData.tip
            from: cast.p(modelData.from); to: cast.p(modelData.to)
            across: modelData.width==="shoulderSpan"
                ? Math.hypot(cast.p("leftShoulder")[0]-cast.p("rightShoulder")[0],cast.p("leftShoulder")[1]-cast.p("rightShoulder")[1])/168
                : cast.unit*modelData.across
            z: -(from[2]+to[2])*.5+(modelData.zBias || 0)
            onReadyChanged: cast.revision++
        }
    }
}
