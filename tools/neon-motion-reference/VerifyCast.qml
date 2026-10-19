import QtQuick
import "../../data/screensavers/neon-confluence/city/cast" as Cast
import "../../data/screensavers/neon-confluence/city/cast/RigData.js" as Rig
import "../../data/screensavers/neon-confluence/city/cast/MotionData.js" as Motion

Item {
    id: root
    property var points: {
        const result={};
        for(let i=0;i<Motion.data.names.length;++i) {
            const p=Motion.data.frames[0][i];result[Motion.data.names[i]]=[300+p[0],300-p[1],600-p[2]];
        }
        return result;
    }
    Cast.VectorFigure { id: figure; points: root.points }
    Repeater {
        id: roles; model: Rig.parts
        delegate: Item { required property var modelData }
    }
    Component.onCompleted: Qt.callLater(function() {
        let checked=0;
        for(let i=0;i<roles.count;++i) {
            const role=roles.itemAt(i).modelData,target=figure.p(role.to);
            if(typeof role.to!=="string") {
                const base=figure.p(role.to[0]);
                if(Math.abs(target[0]-base[0]-role.to[1]*figure.unit)>.0001 || Math.abs(target[1]-base[1]-role.to[2]*figure.unit)>.0001) {
                    console.error("QML sequence role lost a registered endpoint");Qt.exit(1);return;
                }
            }
            if(!target.every(Number.isFinite) || target[0]<100 || target[1]<0) {
                console.error("Endpoint detached from its character");Qt.exit(1);return;
            }
            ++checked;
        }
        console.log("VECTOR_ENDPOINT_CHECKS_PASSED "+checked);Qt.quit();
    })
}
