// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: enamel-plate panel material (ADR-0455). PanelContent creates
// this only while its `plateMode` is on (theme `cornerStyle: "chamfer"`), so
// every other theme keeps the token-driven Rectangle exactly as before. The
// plate is opaque by design: an enamel plate is never glass, so PanelContent
// also drops `materialTranslucent` and with it the blur request.
// AGENT-GUARD: this item only paints. It must stay input-transparent; the
// right-click panel menu lives in the sibling MouseArea of the material.
Item {
    id: root
    objectName: "panelPlate"

    // The panel's screen edge ("top" | "bottom" | "left" | "right").
    property string edge: "top"
    // A dock shelf hugs its content: issued corners cut, its own outline.
    property bool dockMode: false

    readonly property bool highContrast: Tokens.ready
        && Boolean(Tokens.accessibility.highContrast)
    // The fine inset line: bone at 14% alpha, full-strength in high contrast.
    readonly property color insetColor: highContrast
        ? Tokens.outline.strong : Qt.alpha(Tokens.fg.default, 0.14)

    C.ChamferPlate {
        objectName: "panelPlateBody"
        anchors.fill: parent
        color: Tokens.bg.raised
        chamfer: root.dockMode ? 10 : 0
        corners: C.ChamferPlate.Issued
        borderColor: root.dockMode ? Tokens.outline.divider : "transparent"
        borderWidth: root.dockMode ? 1 : 0
        insetColor: root.insetColor
        insetMargin: 3
    }

    // One hairline on the INNER edge (the edge facing the desktop).
    Rectangle {
        objectName: "panelPlateInnerEdge"
        visible: !root.dockMode
        color: Tokens.outline.divider
        readonly property bool horizontalEdge: root.edge === "top" || root.edge === "bottom"
        width: horizontalEdge ? parent.width : 1
        height: horizontalEdge ? 1 : parent.height
        x: root.edge === "left" ? parent.width - 1 : 0
        y: root.edge === "top" ? parent.height - 1 : 0
    }
}
