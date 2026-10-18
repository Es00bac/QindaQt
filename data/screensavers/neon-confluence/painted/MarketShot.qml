// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import "../animation/Motion.js" as Motion
Item {
    id: shot
    property real seconds: 0
    property var pose: ({})
    property bool guides: false
    property bool backgroundVisible: true
    readonly property real transfer: Motion.value(pose,"bowl.transfer",0)
    readonly property point bowl: Qt.point(760+transfer*70,610+transfer*25)
    width: 1672; height: 941
    Image { anchors.fill: parent; source: Qt.resolvedUrl("market-clean.png"); asynchronous: true; visible: shot.backgroundVisible }
    PaintedVendor { bowl: shot.bowl; seconds: shot.seconds; release: Motion.value(shot.pose,"vendor.release",0); nod: Motion.value(shot.pose,"vendor.nod",0); eyes: Motion.value(shot.pose,"vendor.eyes",1); guides: shot.guides }
    PaintedNao { expression: Motion.value(shot.pose,"nao.expression",0); bowl: shot.bowl; seconds: shot.seconds; reach: Motion.value(shot.pose,"nao.reach",1); nod: Motion.value(shot.pose,"nao.nod",0); eyes: Motion.value(shot.pose,"nao.eyes",1); guides: shot.guides }
    Image { x: shot.bowl.x-105; y: shot.bowl.y-20; width: 210; height: 105; source: Qt.resolvedUrl("nao-cels.png"); sourceClipRect: Qt.rect(790,810,290,145); asynchronous: true }
}
