// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
import "../animation/Motion.js" as Motion
Item {
    id: actor
    objectName: "cast.painted-nao"
    property real seconds: 0
    property real reach: 1
    property point bowl: Qt.point(760,610)
    property real nod: 0
    property real eyes: 1
    property real expression: 0
    property bool guides: false
    readonly property bool ready: farUpper.ready && farLower.ready && body.ready && nearUpper.ready && nearLower.ready
    readonly property url atlas: Qt.resolvedUrl("nao-cels.png")
    readonly property real breath: Math.sin(Math.floor(seconds*24)/24*1.3)*0.8
    readonly property point nearShoulder: Qt.point(1187,548+breath)
    readonly property point farShoulder: Qt.point(1000,545+breath)
    readonly property point nearGrip: Qt.point(Motion.mix(1154,bowl.x+70,reach),Motion.mix(827,bowl.y+77,reach))
    readonly property point farGrip: Qt.point(Motion.mix(1029,bowl.x+20,reach),Motion.mix(802,bowl.y+84,reach))
    readonly property var near: Motion.solve(nearShoulder,nearGrip,207,228,-1)
    readonly property var far: Motion.solve(farShoulder,farGrip,200,210,-1)
    readonly property real contactError: Math.max(near.error,far.error)
    PaintedPart { id: farUpper; atlas: actor.atlas; crop: Qt.rect(832,340,228,360); firstPin: Qt.point(126,27); secondPin: Qt.point(113,329); firstTarget: actor.farShoulder; secondTarget: Qt.point(actor.far.joint.x,actor.far.joint.y); guides: actor.guides }
    PaintedPart { id: farLower; atlas: actor.atlas; crop: Qt.rect(735,1233,323,110); firstPin: Qt.point(280,46); secondPin: Qt.point(75,70); firstTarget: Qt.point(actor.far.joint.x,actor.far.joint.y); secondTarget: actor.farGrip; guides: actor.guides }
    PaintedBust { id: body; x: 760; y: 155+actor.breath; width: 651.6; height: 868.8
        source: Qt.resolvedUrl("nao-bust-closed-coat.png"); headAngle: actor.nod
        halfSource: Qt.resolvedUrl("nao-half.png"); closedSource: Qt.resolvedUrl("nao-closed.png")
        expressionSource: Qt.resolvedUrl("nao-grateful.png")
        faceRect: Qt.vector4d(0.23,0.18,0.21,0.14)
        eyeDrawing: actor.eyes > 0.75 ? (actor.expression > 0.5 ? 3 : 0) : actor.eyes > 0.15 ? 1 : 2
        neck: Qt.vector4d(0.49,0.38,0.34,0.46)
    }
    PaintedPart { id: nearUpper; atlas: actor.atlas; crop: Qt.rect(487,339,220,360); firstPin: Qt.point(143,79); secondPin: Qt.point(81,331); firstTarget: actor.nearShoulder; secondTarget: Qt.point(actor.near.joint.x,actor.near.joint.y); guides: actor.guides }
    PaintedPart { id: nearLower; atlas: actor.atlas; crop: Qt.rect(350,1225,320,130); firstPin: Qt.point(278,75); secondPin: Qt.point(65,57); firstTarget: Qt.point(actor.near.joint.x,actor.near.joint.y); secondTarget: actor.nearGrip; guides: actor.guides }
}
