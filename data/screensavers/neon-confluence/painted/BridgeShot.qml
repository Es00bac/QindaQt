// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: shot
    property real seconds: 0
    property bool city: false
    property bool rainy: true
    property bool busy: true
    property bool guides: false
    property bool backgroundVisible: true
    property int loadRevision: 0
    readonly property var assetState: ({lateral:lateralPlate.status,city:cityPlate.status,traffic:traffic.ready,commuter:commuter.ready,ren:ren.ready,occluders:occluders.count})
    readonly property bool ready: {
        loadRevision
        if (lateralPlate.status !== Image.Ready || cityPlate.status !== Image.Ready || !traffic.ready
                || !commuter.ready || !ren.ready) return false
        for (let i=0;i<occluders.count;++i) {
            const painting=occluders.itemAt(i)
            if (!painting || painting.status !== Image.Ready) return false
        }
        return true
    }
    width: 1672; height: 941
    Image { id: lateralPlate; anchors.fill: parent; source: Qt.resolvedUrl("bridge-lateral.png"); asynchronous: true; visible: shot.backgroundVisible && !shot.city }
    Image { id: cityPlate; anchors.fill: parent; source: Qt.resolvedUrl("bridge-clean.png"); asynchronous: true; visible: shot.backgroundVisible && shot.city }
    CityTraffic { id: traffic; seconds: shot.seconds; busy: shot.busy; lateral: !shot.city; guides: shot.guides; visible: shot.backgroundVisible }
    // Restore the exact painted near rail over traffic seen through its glass.
    // These are source-image occluders, not a flattened replacement scene.
    Repeater {
        id: occluders
        model: !shot.city && shot.backgroundVisible ? [[0,550,1672,34],[0,726,1672,42],
            [25,582,26,144],[310,582,22,144],[669,582,25,144],[1006,582,26,144],[1339,582,26,144],[1647,582,25,144]] : []
        onItemAdded: shot.loadRevision++
        onItemRemoved: shot.loadRevision++
        delegate: Image {
            required property var modelData
            x: modelData[0]; y: modelData[1]; width: modelData[2]; height: modelData[3]
            source: Qt.resolvedUrl("bridge-lateral.png")
            sourceClipRect: Qt.rect(x,y,width,height); asynchronous: true
            onStatusChanged: shot.loadRevision++
        }
    }
    RainLayer { seconds: shot.seconds; strength: shot.rainy ? 1 : 0; visible: shot.backgroundVisible && shot.rainy }
    PaintedWalker {
        id: commuter
        identity: "commuter"; seconds: shot.seconds*(shot.busy ? 1 : 0.82)+2.4
        origin: -170; floor: 826; bodyScale: 0.78; period: 1
        guides: shot.guides; visible: !shot.city
    }
    PaintedWalker {
        id: ren
        identity: "ren"; seconds: shot.seconds*(shot.busy ? 1 : 0.82)
        origin: -150; floor: 897; bodyScale: 1.05; period: 1
        guides: shot.guides; visible: !shot.city
    }
    RainLayer { seconds: shot.seconds+0.7; foreground: true; strength: shot.rainy ? 1 : 0; visible: shot.backgroundVisible && shot.rainy }
}
