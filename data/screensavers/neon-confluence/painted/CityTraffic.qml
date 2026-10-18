// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: traffic
    property real seconds: 0
    property bool busy: true
    property bool lateral: true
    property bool guides: false
    property int loadRevision: 0
    readonly property bool ready: {
        loadRevision
        if (train.status !== Image.Ready) return false
        for (let i=0;i<cars.count;++i) {
            const car=cars.itemAt(i)
            if (!car || !car.ready) return false
        }
        return cars.count === (busy ? 12 : 5)
    }
    readonly property url atlas: Qt.resolvedUrl("traffic-cels.png")
    width: 1672; height: 941
    clip: true
    // Coordinates follow the painted rail/road planes. No vehicles teleport
    // within the camera: each wrap occurs beyond both horizontal edges.
    Item {
        x: traffic.lateral ? 580 : 800; width: traffic.lateral ? 910 : 330; height: 941; clip: true
        Item {
            readonly property real progress: ((traffic.seconds*95+860)%2600)-800
            x: progress-parent.x
            y: traffic.lateral ? 454 : 457
            rotation: traffic.lateral ? 0.15 : 0
            Image {
                id: train
                source: traffic.atlas; sourceClipRect: Qt.rect(5,85,1204,205)
                width: traffic.lateral ? 360 : 220; height: width*205/1204; y: -height
                asynchronous: true; cache: true
            }
        }
    }
    Item {
      // AGENT-GUARD: the city camera's foreground deck curves in perspective.
      // Reusing these straight lateral lanes puts cars over the canal. Only
      // its separately registered upper rail is animated in that camera.
      visible: traffic.lateral
      x: traffic.lateral ? 905 : 890; width: 1672-x; height: 941; clip: true
      Repeater {
        id: cars
        model: traffic.busy ? 12 : 5
        onItemAdded: traffic.loadRevision++
        onItemRemoved: traffic.loadRevision++
        delegate: Item {
            required property int index
            readonly property bool ready: carPainting.status === Image.Ready
            readonly property bool returning: index % 3 === 1
            readonly property real lane: index % 2
            readonly property real progress: ((traffic.seconds*(returning ? -83 : 108)+index*239)%2200+2200)%2200-260
            x: progress-parent.x
            y: traffic.lateral ? 419+progress*0.164+lane*20 : 414+progress*0.164+lane*5
            rotation: traffic.lateral ? 9.3 : 10.1
            Image {
                id: carPainting
                source: traffic.atlas
                sourceClipRect: parent.returning ? Qt.rect(300,656,605,298)
                    : parent.index % 3 === 0 ? Qt.rect(250,320,720,334) : Qt.rect(380,955,470,328)
                width: parent.returning ? 27 : parent.index % 3 === 0 ? 35 : 29
                height: width*sourceClipRect.height/sourceClipRect.width
                y: -height; asynchronous: true; cache: true
                onStatusChanged: traffic.loadRevision++
            }
        }
      }
    }
    Repeater {
        model: traffic.guides ? 45 : 0
        delegate: Text {
            required property int index
            x: 800+(index%9)*100; y: 400+Math.floor(index/9)*100
            text: x+","+y; color: "#ffffff"; font.pixelSize: 15
            style: Text.Outline; styleColor: "#00121f"
            Rectangle { width: 4; height: 4; color: "#ff5b63" }
        }
    }
}
