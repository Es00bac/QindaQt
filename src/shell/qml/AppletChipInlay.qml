// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: hovered or active applet chip backing in inlay mode (ADR-0465).
// Loaded on demand by file URL from AppletChip so non-inlay themes pay zero.
C.InlayPlate {
    id: root
    objectName: "appletChipInlayBody"

    property bool chosen: false
    property bool vertical: false

    readonly property bool darkSurface: Tokens.ready
        && Qt.color(Tokens.bg.raised).hslLightness < 0.5

    color: chosen ? Tokens.bg.highest : Tokens.state.hover
    radius: Tokens.ready ? Math.min(8, Tokens.radius.m) : 8
    sheenColor: chosen
        ? (darkSurface ? Qt.rgba(1.0, 0.96, 0.88, 0.10) : Qt.rgba(1.0, 1.0, 1.0, 0.42))
        : "transparent"
    borderColor: chosen
        ? Qt.alpha(Tokens.accent.default, 0.45)
        : Qt.alpha(Tokens.outline.divider, 0.55)
    borderWidth: 1
    inlayColor: chosen ? Tokens.accent.default : "transparent"
    inlayWidth: 2
    inlayEdge: vertical ? C.InlayPlate.LeftEdge : C.InlayPlate.BottomEdge
}
