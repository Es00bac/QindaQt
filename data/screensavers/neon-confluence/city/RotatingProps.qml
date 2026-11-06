// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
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
    Repeater {
        id: parts; model: root.props
        onItemAdded: root.loadRevision++
        onItemRemoved: root.loadRevision++
        delegate: ProjectedSurface {
            id: part
            required property var modelData
            readonly property bool ready: image.status===Image.Ready && valid
            onReadyChanged: root.loadRevision++
            corners: modelData.corners.map(function(p) { return Qt.point(p[0],p[1]) })
            surfaceSize: Qt.size(512,512)
            // Rotate the painted circular part in its own plane, then project
            // that plane into the machinery. The housing/background never turn.
            Image {
                id: image
                width: 512; height: 512
                source: Qt.resolvedUrl(part.modelData.source)
                sourceClipRect: Qt.rect(part.modelData.crop[0],part.modelData.crop[1],part.modelData.crop[2],part.modelData.crop[3])
                asynchronous: true; cache: true; mipmap: true
                transform: Rotation { origin.x: 256; origin.y: 256; angle: (root.seconds*part.modelData.rate)%360 }
            }
        }
    }
}
