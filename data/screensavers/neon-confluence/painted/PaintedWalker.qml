// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Animation 1.0
import "../animation/CelData.js" as Cels
Item {
    id: actor
    property string identity: "ren"
    property real seconds: 0
    property real origin: -120
    property real floor: 880
    property real bodyScale: 0.65
    property real period: 1.5
    property bool guides: false
    readonly property bool ren: identity === "ren"
    readonly property var advance: ren ? Cels.renAdvance : Cels.commuterAdvance
    readonly property var support: ren ? Cels.renSupport : Cels.commuterSupport
    readonly property var pose: Cels.walk(seconds,period,advance,ren ? 300 : 240)
    readonly property real plantedFoot: x+support[pose.drawing]*bodyScale
    readonly property int drawing: pose.drawing
    readonly property bool ready: level.ready
    objectName: "walker."+identity
    x: origin+pose.x*bodyScale; y: floor
    Rectangle {
        x: -65*actor.bodyScale; y: -3
        width: 145*actor.bodyScale; height: 7*actor.bodyScale
        radius: height/2; color: "#18090d13"
    }
    PaintedLevel {
        id: level
        scale: actor.bodyScale; transformOrigin: Item.TopLeft
        drawing: actor.pose.drawing
        cels: actor.ren ? Cels.ren(Qt.resolvedUrl("ren-walk.png"))
            : Cels.commuter(Qt.resolvedUrl("commuters-keys.png"),Qt.resolvedUrl("commuters-breakdowns.png"))
    }
    Rectangle { visible: actor.guides; x: (actor.plantedFoot-actor.x)-4; y: -4; width: 8; height: 8; color: "#79f3c2" }
}
