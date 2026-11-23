// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: Urushi Lacquer Inlay panel material (ADR-0465). PanelContent
// loads this only when `inlayMode` is on (theme `cornerStyle: "inlay"`).
// Unlike plateMode, inlay surfaces support true translucency and compositor
// backdrop blur while painting satin lacquer depth and a burnished metallic
// hairline along the edge facing the desktop.
// AGENT-GUARD: purely visual and input-transparent; PanelContent's sibling
// MouseArea owns the right-click panel menu.
Item {
    id: root
    objectName: "panelInlay"

    property string edge: "top"
    property bool dockMode: false
    property bool translucent: true

    readonly property bool highContrast: Tokens.ready
        && Boolean(Tokens.accessibility.highContrast)
    readonly property bool darkSurface: Tokens.ready
        && Qt.color(Tokens.bg.raised).hslLightness < 0.5
    readonly property real surfaceAlpha:
        (highContrast || !translucent) ? 1.0 : (dockMode ? 0.88 : 0.86)
    readonly property color fillColor: Tokens.ready
        ? Qt.alpha(Tokens.bg.raised, surfaceAlpha) : "#231D25"
    readonly property color sheenColor: !Tokens.ready ? "transparent"
        : darkSurface ? Qt.rgba(1.0, 0.96, 0.88, 0.08)
                      : Qt.rgba(1.0, 1.0, 1.0, 0.36)
    readonly property color metallicEdge: !Tokens.ready ? "transparent"
        : highContrast ? Tokens.outline.strong
        : Qt.alpha(Tokens.accent.default, darkSurface ? 0.42 : 0.36)

    C.InlayPlate {
        objectName: "panelInlayBody"
        anchors.fill: parent
        color: root.fillColor
        radius: root.dockMode ? (Tokens.ready ? Tokens.radius.l : 12) : 0
        sheenColor: root.sheenColor
        borderColor: root.dockMode ? root.metallicEdge : "transparent"
        borderWidth: root.dockMode ? 1 : 0
        insetColor: root.dockMode
            ? Qt.alpha(Tokens.fg.default, root.darkSurface ? 0.09 : 0.14)
            : "transparent"
        insetMargin: 2
        inlayColor: root.dockMode ? Qt.alpha(Tokens.accent.default, 0.65) : "transparent"
        inlayWidth: 1.5
        inlayEdge: C.InlayPlate.TopEdge
    }

    // Fine metallic inlay line along the inner edge facing the desktop.
    Rectangle {
        objectName: "panelInlayInnerEdge"
        visible: !root.dockMode
        color: root.metallicEdge
        readonly property bool horizontalEdge: root.edge === "top" || root.edge === "bottom"
        width: horizontalEdge ? parent.width : 1
        height: horizontalEdge ? 1 : parent.height
        x: root.edge === "left" ? parent.width - 1 : 0
        y: root.edge === "top" ? parent.height - 1 : 0
    }
}
