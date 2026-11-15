// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: the raised plate of a hovered or chosen applet chip in plate
// mode (ADR-0455). AppletChip loads it by file URL only while it needs it.
// Chosen (selected, popup open) wins over hover: bg.highest, the livery stripe
// on the LEFT edge (also on vertical panels) and the fine inset line.
C.ChamferPlate {
    id: root
    objectName: "appletChipPlateBody"

    property bool chosen: false

    color: chosen ? Tokens.bg.highest : Tokens.state.hover
    chamfer: 5
    corners: C.ChamferPlate.Issued
    stripeColor: chosen ? Tokens.accent.default : "transparent"
    stripeWidth: 3
    stripeEdge: C.ChamferPlate.LeftEdge
    insetColor: !chosen ? "transparent"
        : Boolean(Tokens.accessibility.highContrast) ? Tokens.outline.strong
        : Qt.alpha(Tokens.fg.default, 0.14)
    insetMargin: 3
}
