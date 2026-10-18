// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    property var props: []
    property real seconds: 0
    property int loadRevision: 0
    readonly property bool ready: {
        loadRevision
        for (let i=0;i<parts.count;++i) if (!parts.itemAt(i) || parts.itemAt(i).status!==Image.Ready) return false
        return true
    }
    Repeater {
        id: parts; model: root.props
        onItemAdded: root.loadRevision++
        onItemRemoved: root.loadRevision++
        delegate: Image {
            required property var modelData
            source: Qt.resolvedUrl(modelData.source)
            sourceClipRect: Qt.rect(modelData.crop[0],modelData.crop[1],modelData.crop[2],modelData.crop[3])
            x: modelData.x+modelData.crop[0]*modelData.scale
            y: modelData.y+modelData.crop[1]*modelData.scale
            width: modelData.crop[2]*modelData.scale; height: modelData.crop[3]*modelData.scale
            asynchronous: true; cache: true; mipmap: true
            onStatusChanged: root.loadRevision++
            // A small rigid rotation is suitable for a mechanical hinge. Larger
            // acting/perspective changes require drawn poses, not a stretched limb.
            transform: Rotation {
                origin.x: (modelData.pivot[0]-modelData.crop[0])*modelData.scale
                origin.y: (modelData.pivot[1]-modelData.crop[1])*modelData.scale
                angle: Math.max(-4,Math.min(4,modelData.amplitude))*Math.sin(root.seconds*2*Math.PI/modelData.period)
            }
        }
    }
}
