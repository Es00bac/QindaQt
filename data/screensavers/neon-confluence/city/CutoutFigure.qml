// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
Item {
    id: root
    property var rig: ({})
    property var pose: ({})
    property bool reducedMotion: false
    property int frame: 0
    property int revision: 0
    readonly property var parts: rig.parts || []
    readonly property bool ready: {
        revision
        if (texture.status!==Image.Ready) return false
        for (let i=0;i<joints.count;++i) if (!joints.itemAt(i) || !joints.itemAt(i).ready) return false
        return true
    }
    function channel(name,fallback) {
        const v=pose[name]
        return !reducedMotion && typeof v==="number" && isFinite(v) ? v : fallback
    }
    function selected(sheet) {
        let drawing=0
        if (!reducedMotion) for (let i=0;i<sheet.length;++i) { if (sheet[i][0]>frame) break; drawing=sheet[i][1] }
        return drawing
    }
    function childrenPath(parentIndex) {
        return parts.filter(p=>(p.parent===undefined ? -1 : p.parent)===parentIndex).map(p=>p.hole || p.path).join(" ")
    }
    // AGENT-CONTRACT: paths and pivots use the unchanged source PNG's raw
    // pixels. Every part shares one texture; only its anatomical joint moves.
    // Facial patches are children of that joint, never of the camera/world.
    // A smaller parent hole leaves a painted underlap at a neck/cuff. Without
    // it, rotation exposes a crack between the otherwise attached parts.
    Image {
        id: texture; visible: false
        source: rig.source ? Qt.resolvedUrl(rig.source) : ""
        asynchronous: true; cache: false
        onStatusChanged: root.revision++
    }
    Shape {
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"; fillItem: texture
            fillRule: ShapePath.OddEvenFill
            PathSvg { path: "M 0 0 H "+texture.implicitWidth+" V "+texture.implicitHeight+" H 0 Z "+root.childrenPath(-1) }
        }
    }
    Repeater {
        id: joints; model: root.parts
        onItemAdded: root.revision++
        onItemRemoved: root.revision++
        delegate: Item {
            id: joint
            required property var modelData
            required property int index
            property int patchRevision: 0
            readonly property bool ready: {
                patchRevision
                for (let i=0;i<patches.count;++i) if (!patches.itemAt(i) || !patches.itemAt(i).ready) return false
                return true
            }
            objectName: "joint."+modelData.name
            parent: {
                root.revision
                return modelData.parent>=0 ? joints.itemAt(modelData.parent) || root : root
            }
            transform: Rotation {
                origin.x: joint.modelData.pivot[0]; origin.y: joint.modelData.pivot[1]
                angle: Math.max(-10,Math.min(10,root.channel(joint.modelData.channel,0)))
            }
            Shape {
                preferredRendererType: Shape.CurveRenderer
                ShapePath {
                    strokeColor: "transparent"; fillItem: texture
                    fillRule: ShapePath.OddEvenFill
                    PathSvg { path: joint.modelData.path+" "+root.childrenPath(joint.index) }
                }
            }
            Repeater {
                id: patches; model: joint.modelData.patches || []
                onItemAdded: joint.patchRevision++
                onItemRemoved: joint.patchRevision++
                delegate: Item {
                    id: patch
                    required property var modelData
                    property int imageRevision: 0
                    readonly property bool ready: {
                        imageRevision
                        for (let i=0;i<images.count;++i) if (!images.itemAt(i) || images.itemAt(i).status!==Image.Ready) return false
                        return true
                    }
                    readonly property int drawing: root.selected(modelData.exposures || [[0,0]])
                    objectName: "patch."+modelData.name
                    transform: Scale {
                        origin.x: patch.modelData.pivot[0]; origin.y: patch.modelData.pivot[1]
                        yScale: Math.max(0.85,Math.min(1.15,root.channel(patch.modelData.channel,1)))
                    }
                    Repeater {
                        id: images; model: patch.modelData.cels
                        delegate: Image {
                            required property var modelData
                            required property int index
                            readonly property var c: modelData.crop
                            source: Qt.resolvedUrl(modelData.source)
                            sourceClipRect: Qt.rect(c[0],c[1],c[2],c[3])
                            x: modelData.at[0]; y: modelData.at[1]
                            width: c[2]; height: c[3]
                            visible: index===patch.drawing
                            asynchronous: true; cache: false; smooth: true
                            onStatusChanged: { patch.imageRevision++; root.revision++ }
                        }
                    }
                }
            }
        }
    }
}
