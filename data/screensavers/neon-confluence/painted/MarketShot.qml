// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
import "../animation/Motion.js" as Motion
Item {
    id: shot
    property real seconds: 0
    property var pose: ({})
    property bool guides: false
    property bool backgroundVisible: true
    property bool actorsVisible: true
    property bool rainy: true
    readonly property bool ready: plate.status === Image.Ready && vendor.ready && nao.ready && bowlPainting.status === Image.Ready && steam.ready
    readonly property var assetState: ({plate:plate.status,vendor:vendor.ready,nao:nao.ready,bowl:bowlPainting.status,steam:steam.ready})
    readonly property real transfer: Motion.value(pose,"bowl.transfer",0)
    readonly property point bowl: Qt.point(760+transfer*70,610+transfer*25)
    width: 1672; height: 941
    Image { id: plate; anchors.fill: parent; source: Qt.resolvedUrl("market-clean.png"); asynchronous: true; visible: shot.backgroundVisible }
    RainLayer { seconds: shot.seconds; strength: shot.rainy ? 0.8 : 0; visible: shot.backgroundVisible && shot.rainy }
    PaintedVendor { id: vendor; visible: shot.actorsVisible; bowl: shot.bowl; seconds: shot.seconds; release: Motion.value(shot.pose,"vendor.release",0); nod: Motion.value(shot.pose,"vendor.nod",0); eyes: Motion.value(shot.pose,"vendor.eyes",1); guides: shot.guides }
    PaintedNao { id: nao; visible: shot.actorsVisible; expression: Motion.value(shot.pose,"nao.expression",0); bowl: shot.bowl; seconds: shot.seconds; reach: Motion.value(shot.pose,"nao.reach",1); nod: Motion.value(shot.pose,"nao.nod",0); eyes: Motion.value(shot.pose,"nao.eyes",1); guides: shot.guides }
    Image { id: bowlPainting; visible: shot.actorsVisible; x: shot.bowl.x-105; y: shot.bowl.y-20; width: 210; height: 105; source: Qt.resolvedUrl("nao-cels.png"); sourceClipRect: Qt.rect(790,810,290,145); asynchronous: true }
    PaintedLevel {
        id: steam
        visible: shot.actorsVisible
        source: Qt.resolvedUrl("steam-cels.png")
        x: shot.bowl.x; y: shot.bowl.y-4
        scale: 0.28; transformOrigin: Item.TopLeft
        pins: [[192,498],[192,498],[192,498],[192,498],[192,498],[192,498],[192,498],[192,498]]
        // Dissolve is for translucent vapor only. Solid character drawings
        // remain held; interpolating faces would create doubled anatomy.
        drawing: shot.seconds*5; dissolve: true; opacity: 0.45
    }
}
