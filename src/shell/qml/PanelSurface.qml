// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Shell
import QindaQt.Tokens 1.0

Item {
    id: root

    // AGENT-NOTE: This wrapper intentionally approximates geometry only for the
    // standalone concept preview. Runtime windows consume shell_layout output
    // in C++; PanelContent is the shared presentation boundary.
    required property var panel
    required property var theme
    required property real desktopWidth
    required property real desktopHeight
    readonly property bool horizontal: panel.edge === "top" || panel.edge === "bottom"
    // ADR-0458: the production shell solves panels at authored thickness times
    // the text growth factor (PanelTextGrowth); the preview mirrors it from
    // the same Tokens.type.body so --point-size / --text-scale show the result.
    readonly property real textGrowth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property real viewScale: Math.min(desktopWidth / 1920, 1.25)
    function depthOf(spec) {
        return Math.max(22, Math.round(spec.thickness * textGrowth) * viewScale) * spec.rows
    }
    readonly property real scaledThickness: Math.max(22, Math.round(panel.thickness * textGrowth) * viewScale)
    // AGENT-CONTRACT (ADR-0458): lane geometry mirrors PanelLayoutSolver, which
    // gives top and bottom panels the full width and lets side panels share
    // what remains. Every neighbour's depth is its EFFECTIVE (grown) depth, so
    // a bar never lies under a side panel at any text size. DesktopPreview
    // supplies the panels that precede this one in profile order.
    property var precedingPanels: []
    readonly property real stackOffset: {
        let sum = 0
        for (const other of precedingPanels)
            if (other.edge === panel.edge) sum += depthOf(other)
        return sum
    }
    readonly property real topDepth: edgeDepth("top")
    readonly property real bottomDepth: edgeDepth("bottom")
    function edgeDepth(edge) {
        let sum = 0
        for (const other of allPanels)
            if (other.edge === edge) sum += depthOf(other)
        return sum
    }
    property var allPanels: []
    readonly property real laneStart: horizontal ? 0 : topDepth
    readonly property real laneExtent: horizontal ? desktopWidth : Math.max(0, desktopHeight - topDepth - bottomDepth)

    width: horizontal ? laneExtent * panel.length : scaledThickness * panel.rows
    height: horizontal ? scaledThickness * panel.rows : laneExtent * panel.length
    x: panel.edge === "left" ? stackOffset
       : panel.edge === "right" ? desktopWidth - width - stackOffset
       : panel.alignment === "start" ? 0
       : panel.alignment === "end" ? desktopWidth - width
       : (desktopWidth - width) / 2
    y: panel.edge === "top" ? stackOffset
       : panel.edge === "bottom" ? desktopHeight - height - stackOffset
       : laneStart + (panel.alignment === "start" ? 0
          : panel.alignment === "end" ? laneExtent - height
          : (laneExtent - height) / 2)
    opacity: panel.layer === "below" ? 0.82 : 0.96
    z: panel.layer === "below" ? 0 : panel.layer === "overlay" ? 15 : 10

    PanelContent {
        anchors.fill: parent
        panel: root.panel
        theme: root.theme
    }
}
