// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: the lifted keycap a hovered quick-launch pin sits on in a
// plate theme (ADR-0455, `keycaps` vocabulary): a lifted face, a heavier
// skirt along its bottom edge, the fine inset line and the livery stripe, so
// "in use" reads through a stripe, a lifted fill and a line, never colour
// alone. DockItemTile creates it only while the pin is grown. It only
// paints; it owns no input and never changes the tile's layout size.
Item {
    id: root
    objectName: "quickLaunchKeycap"

    // 0..1 bloom of the owning pin; the keycap fades in with it.
    property real bloom: 1.0
    // Outer square (face plus skirt) in the tile's pixels.
    property real side: 32
    readonly property real skirt: 2

    width: side
    height: side
    opacity: Math.min(1, bloom * 1.5)

    C.ChamferPlate {
        objectName: "quickLaunchKeycapSkirt"
        x: 0
        y: root.skirt
        width: root.width
        height: root.height - root.skirt
        color: Boolean(Tokens.accessibility.highContrast) ? Tokens.outline.strong
                                                           : Qt.alpha(Tokens.outline.strong, 0.9)
        chamfer: 5
        corners: C.ChamferPlate.Issued
    }

    C.ChamferPlate {
        objectName: "quickLaunchKeycapFace"
        width: root.width
        height: root.height - root.skirt
        color: Tokens.bg.highest
        chamfer: 5
        corners: C.ChamferPlate.Issued
        insetColor: Boolean(Tokens.accessibility.highContrast) ? Tokens.outline.strong
                                                                : Qt.alpha(Tokens.fg.default, 0.14)
        insetMargin: 3
        stripeColor: Tokens.accent.default
        stripeWidth: 3
        stripeEdge: C.ChamferPlate.LeftEdge
    }
}
