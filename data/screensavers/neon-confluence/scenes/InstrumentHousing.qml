// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: housing
    property string setting: "market"
    property int variation: 0
    property real fontScale: 1
    readonly property alias screenMount: screen
    readonly property bool ready: painting.status === Image.Ready
    readonly property real artScale: 0.28
    width: screen.width + (340+200)*artScale
    height: screen.height + (225+350)*artScale
    // Nine-slice the painted metal frame, preserving its corners, controls and
    // cable thickness as the mandatory live content changes height. Only the
    // empty glass/straight edges stretch; no per-frame texture manipulation.
    BorderImage {
        id: painting
        source: Qt.resolvedUrl("../painted/terminal.png")
        width: housing.width / housing.artScale; height: housing.height / housing.artScale
        scale: housing.artScale; transformOrigin: Item.TopLeft
        border.left: 340; border.right: 200; border.top: 225; border.bottom: 350
        horizontalTileMode: BorderImage.Stretch; verticalTileMode: BorderImage.Stretch
        smooth: true
    }
    Item {
        id: screen
        x: 340*housing.artScale+6; y: 225*housing.artScale+6
        width: 510; height: childrenRect.height
        property bool embedded: true
        property bool painted: true
        property real fontScale: housing.fontScale
    }
}
