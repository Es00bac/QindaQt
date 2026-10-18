// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
import "../animation/Motion.js" as Motion
Item {
    id: actor
    objectName: "cast.painted-vendor"
    property real seconds: 0
    property point bowl: Qt.point(760,610)
    property real release: 0
    property real nod: 0
    property real eyes: 1
    property bool guides: false
    readonly property bool ready: resting.ready && body.ready && upper.ready && lower.ready
    readonly property url atlas: Qt.resolvedUrl("vendor-cels.png")
    readonly property real breath: Math.sin(Math.floor(seconds*24)/24*1.18+0.7)*0.7
    readonly property point shoulder: Qt.point(292,526+breath)
    readonly property point grip: Qt.point(bowl.x-75-release*110,bowl.y+65+release*35)
    readonly property var arm: Motion.solve(shoulder,grip,210,245,1)
    readonly property real contactError: arm.error
    PaintedPart { id: resting; atlas: actor.atlas; crop: Qt.rect(800,969,275,475); firstPin: Qt.point(86,38); secondPin: Qt.point(183,417); firstTarget: Qt.point(430,530+actor.breath); secondTarget: Qt.point(530,780); guides: actor.guides }

    PaintedBust { id: body; x: 125; y: 207+actor.breath; width: 456.12; height: 608.16
        source: Qt.resolvedUrl("vendor-bust.png"); headAngle: actor.nod
        halfSource: Qt.resolvedUrl("vendor-half.png"); closedSource: Qt.resolvedUrl("vendor-closed.png")
        eyeDrawing: actor.eyes > 0.75 ? 0 : actor.eyes > 0.15 ? 1 : 2
        faceRect: Qt.vector4d(0.65,0.195,0.23,0.10)
        neck: Qt.vector4d(0.64,0.45,0.43,0.54)
    }

    PaintedPart { id: upper; atlas: Qt.resolvedUrl("vendor-upper.png"); crop: Qt.rect(120,80,720,1360); firstPin: Qt.point(430,130); secondPin: Qt.point(370,1180); firstTarget: actor.shoulder; secondTarget: Qt.point(actor.arm.joint.x,actor.arm.joint.y); guides: actor.guides }
    PaintedPart { id: lower; atlas: actor.atlas; crop: Qt.rect(0,735,430,205); firstPin: Qt.point(42,49); secondPin: Qt.point(370,150); firstTarget: Qt.point(actor.arm.joint.x,actor.arm.joint.y); secondTarget: actor.grip; guides: actor.guides }
}
