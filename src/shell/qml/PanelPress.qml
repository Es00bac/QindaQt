// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// Kinetica graphic-press panel surface (ADR-0466).
// On a full-width top bar, leaves the center span transparent and floats two
// sculpted press islands around startZone (upper-left Mac global menu) and
// endZone (telemetry & clock), with open wallpaper sky between them.
Item {
    id: root
    objectName: "panelPress"

    property string edge: "top"
    property bool dockMode: false
    property real startX: 0
    property real startExtent: 0
    property real centerX: 0
    property real centerExtent: 0
    property real endX: 0
    property real endExtent: 0

    readonly property bool dark: Tokens.ready
        ? ((0.2126 * Tokens.bg.base.r + 0.7152 * Tokens.bg.base.g + 0.0722 * Tokens.bg.base.b) < 0.45)
        : true
    readonly property color fillCol: Tokens.ready ? Tokens.bg.base : (dark ? "#101742" : "#F7F9FD")
    readonly property color inkCol: Tokens.ready ? Tokens.outline.divider : (dark ? "#6E82FF" : "#182A96")
    readonly property color shadowCol: dark ? "#030516" : "#15258F"
    readonly property color coralCol: dark ? "#FF527B" : "#E0214A"
    readonly property color voltCol: dark ? "#CEFF3A" : "#B8F000"
    readonly property color cyanCol: dark ? "#38F2FF" : "#1B3BF5"

    readonly property bool dualTopIslands: edge === "top" && !dockMode
        && (startExtent > 0 || endExtent > 0)
    readonly property bool verticalEdge: edge === "left" || edge === "right"

    // Upper-left detached Global Menu & Active App island.
    C.PressPlate {
        objectName: "panelPressStartIsland"
        visible: root.dualTopIslands && root.startExtent > 0
        x: Math.max(6, root.startX - 10)
        y: 3
        width: Math.min(root.width - x - 6, root.startExtent + 24)
        height: Math.max(24, root.height - 4)
        fill: root.fillCol
        inkColor: root.inkCol
        shadowColor: root.shadowCol
        accentColor: root.coralCol
        secondaryAccent: root.voltCol
        tertiaryAccent: root.cyanCol
        radius: 6
        borderWidth: 2.0
        shadowOffset: 4.0
        halftone: true
        registrationEdge: "left"
    }

    // Optional detached center island if the user places applets in centerZone.
    C.PressPlate {
        objectName: "panelPressCenterIsland"
        visible: root.dualTopIslands && root.centerExtent > 0
        x: Math.max(6, root.centerX - 10)
        y: 3
        width: Math.min(root.width - x - 6, root.centerExtent + 24)
        height: Math.max(24, root.height - 4)
        fill: root.fillCol
        inkColor: root.inkCol
        shadowColor: root.shadowCol
        accentColor: root.coralCol
        secondaryAccent: root.voltCol
        tertiaryAccent: root.cyanCol
        radius: 6
        borderWidth: 2.0
        shadowOffset: 4.0
        halftone: false
        registrationEdge: "none"
    }

    // Upper-right detached Telemetry & Clock island.
    C.PressPlate {
        objectName: "panelPressEndIsland"
        visible: root.dualTopIslands && root.endExtent > 0
        x: Math.max(6, root.endX - 10)
        y: 3
        width: Math.min(root.width - x - 4, root.endExtent + 22)
        height: Math.max(24, root.height - 4)
        fill: root.fillCol
        inkColor: root.inkCol
        shadowColor: root.shadowCol
        accentColor: root.coralCol
        secondaryAccent: root.voltCol
        tertiaryAccent: root.cyanCol
        radius: 6
        borderWidth: 2.0
        shadowOffset: 4.0
        halftone: true
        registrationEdge: "none"
    }

    // Single floating command pod for left/right vertical panels and bottom dock.
    C.PressPlate {
        objectName: "panelPressPod"
        visible: !root.dualTopIslands
        x: root.edge === "left" ? 5 : (root.edge === "right" ? 3 : 4)
        y: root.verticalEdge ? 4 : 2
        width: Math.max(24, root.width - (root.verticalEdge ? 6 : 8))
        height: Math.max(24, root.height - (root.verticalEdge ? 8 : 4))
        fill: root.fillCol
        inkColor: root.inkCol
        shadowColor: root.shadowCol
        accentColor: root.coralCol
        secondaryAccent: root.voltCol
        tertiaryAccent: root.cyanCol
        radius: 6
        borderWidth: 2.0
        shadowOffset: 4.0
        halftone: !root.verticalEdge
        registrationEdge: root.verticalEdge ? "top" : "left"
    }
}
