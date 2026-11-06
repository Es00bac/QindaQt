// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    property var props: []
    property real seconds: 0
    property int loadRevision: 0
    readonly property bool ready: {
        loadRevision
        for (let i=0;i<parts.count;++i) if (!parts.itemAt(i) || !parts.itemAt(i).ready) return false
        return true
    }
    function curve(points,u,axis) {
        const v=1-u
        return v*v*v*points[0][axis]+3*v*v*u*points[1][axis]+3*v*u*u*points[2][axis]+u*u*u*points[3][axis]
    }
    Repeater {
        id: parts; model: root.props
        onItemAdded: root.loadRevision++
        onItemRemoved: root.loadRevision++
        delegate: Item {
            id: part
            required property var modelData
            readonly property real phase: ((root.seconds+(modelData.offset || 0))%modelData.period)/modelData.period
            readonly property bool ready: image.status===Image.Ready
            onReadyChanged: root.loadRevision++
            x: root.curve(modelData.path,phase,0); y: root.curve(modelData.path,phase,1)
            readonly property real span: modelData.widths[0]+(modelData.widths[1]-modelData.widths[0])*phase
            Image {
                id: image
                x:-width/2; y:-height/2; width: part.span
                height: width*part.modelData.crop[3]/part.modelData.crop[2]
                source: Qt.resolvedUrl(part.modelData.source)
                sourceClipRect: Qt.rect(part.modelData.crop[0],part.modelData.crop[1],part.modelData.crop[2],part.modelData.crop[3])
                asynchronous: true; cache: true; mipmap: true
                rotation: Math.sin(root.seconds*0.47)*0.45
            }
        }
    }
}
