// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
Item {
    id: level
    // Passive drawing level. The score/exposure sheet supplies drawing and pins;
    // refresh rate never advances a cel. All crops are resident before a cut.
    property url source
    property size cellSize: Qt.size(384,512)
    property int columns: 4
    property int drawingCount: 8
    property real drawing: 0
    property var pins: []
    property var cels: []
    property bool dissolve: false
    property int loadRevision: 0
    readonly property int boundedCount: Math.max(1,Math.min(64,drawingCount))
    readonly property int boundedColumns: Math.max(1,Math.min(64,columns))
    readonly property real position: ((drawing % boundedCount)+boundedCount) % boundedCount
    readonly property int exposed: Math.floor(position)
    readonly property real fraction: dissolve ? position-exposed : 0
    readonly property bool ready: {
        loadRevision
        for (let i=0;i<drawings.count;++i) {
            const image = drawings.itemAt(i)
            if (!image || image.status !== Image.Ready) return false
        }
        return drawings.count === boundedCount
    }
    readonly property bool failed: {
        loadRevision
        for (let i=0;i<drawings.count;++i) {
            const image = drawings.itemAt(i)
            if (image && image.status === Image.Error) return true
        }
        return false
    }
    Repeater {
        id: drawings
        model: level.boundedCount
        onItemAdded: level.loadRevision++
        onItemRemoved: level.loadRevision++
        delegate: Image {
            required property int index
            readonly property var cel: level.cels[index] || ({})
            readonly property var pin: cel.pin || level.pins[index] || [0,0]
            readonly property var crop: cel.crop || [(index % level.boundedColumns)*level.cellSize.width,
                Math.floor(index/level.boundedColumns)*level.cellSize.height,level.cellSize.width,level.cellSize.height]
            x: -pin[0]; y: -pin[1]
            width: crop[2]; height: crop[3]
            source: cel.source || level.source
            sourceClipRect: Qt.rect(crop[0],crop[1],width,height)
            asynchronous: true; cache: true; smooth: true
            visible: opacity > 0
            opacity: index === level.exposed ? 1-level.fraction
                : level.dissolve && index === (level.exposed+1) % level.boundedCount ? level.fraction : 0
            onStatusChanged: level.loadRevision++
        }
    }
}
