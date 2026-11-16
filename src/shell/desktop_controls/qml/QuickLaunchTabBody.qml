// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: what the quick-launch name tab looks like; where it sits is
// QuickLaunchNameTab's job. Two dressings of one shape, a bar that has grown
// an appendage beside the hovered pin:
//  - plate themes (`plateStyle`, theme cornerStyle chamfer, ADR-0455): an
//    opaque bg.raised enamel plate, cut at 45 degrees on its two outer
//    corners, the fine inset line, three stitches where it joins the bar, and
//    the application name as embossed capitals on label tape;
//  - round themes: the panel's own material, rounded outer corners, the name
//    in plain body weight.
// Never a gradient, gloss, blur or glow. Pure presentation: no input, no
// state. It is always laid out as if it grew from a LEFT panel's inner edge
// and is mirrored by `edge`.
//
// AGENT-GUARD: the plate is drawn `bleed` px past the join so the border,
// the inset line and the chamfer-free join side fall outside the tab's
// window and clip away. Without it the tab reads as a separate card with its
// own frame instead of part of the bar.
Item {
    id: root
    objectName: "quickLaunchNameTabBody"

    // The hosting panel's screen edge: "left" | "right" | "top" | "bottom".
    property string edge: "left"
    property bool plateStyle: false
    // Panel material alpha for round themes (translucent panels).
    property bool translucent: false
    property string label: ""
    // Smallest extent along the panel (the tile slot), so the tab is never
    // slimmer than the pin it belongs to.
    property real slotExtent: 0
    readonly property real elideWidth: 320
    readonly property real bleed: 8

    readonly property bool depthIsVertical: edge === "top" || edge === "bottom"
    // True when depth grows toward +x / +y from the join.
    readonly property bool depthPositive: edge === "left" || edge === "top"

    // Decided once per instance: the signage face when installed (the
    // ClockTape rule), otherwise the theme's own face.
    readonly property string signageFace:
        Qt.fontFamilies().includes("Barlow") ? "Barlow" : Tokens.type.fontFamily
    readonly property bool darkPlate: Qt.color(Tokens.bg.raised).hslLightness < 0.5
    readonly property color tapeColor: darkPlate ? Tokens.bg.base : Tokens.fg.default
    readonly property color inkColor: darkPlate ? Tokens.fg.default : Tokens.bg.raised
    // Tokens.type.body is a point size; the shell's logical unit is 96 dpi.
    // Before the theme publishes, Tokens.type.body is undefined and the
    // rounded NaN became pixelSize 0 ("QFont::setPixelSize: Pixel size <= 0").
    readonly property int bodyPixels: Math.max(1, Math.round((Tokens.type.body ?? 10) * 96 / 72))
    readonly property string shownText: plateStyle ? label.toUpperCase() : label

    TextMetrics {
        id: metrics
        text: root.shownText
        font.family: root.plateStyle ? root.signageFace : Tokens.type.fontFamily
        font.pixelSize: root.bodyPixels
        font.weight: root.plateStyle ? Font.DemiBold : Font.Normal
        font.letterSpacing: root.plateStyle ? root.bodyPixels * 0.06 : 0
        elide: Text.ElideRight
        elideWidth: root.elideWidth
    }

    readonly property real textWidth: Math.ceil(metrics.width)
    readonly property real textHeight: Math.ceil(metrics.height)
    readonly property real tapePad: 9
    // Along the depth axis: the join gap, the label, the outer margin.
    readonly property real lead: plateStyle ? 11 : 10
    readonly property real trail: plateStyle ? (depthIsVertical ? 8 : 11) : 12
    readonly property real tapeWidth: textWidth + tapePad * 2
    readonly property real tapeHeight: textHeight + 8
    // The label's own extent along the depth axis, and across it.
    readonly property real labelDepth: plateStyle ? (depthIsVertical ? tapeHeight : tapeWidth)
                                                  : (depthIsVertical ? textHeight : textWidth)
    readonly property real labelSpan: plateStyle ? (depthIsVertical ? tapeWidth : tapeHeight)
                                                 : (depthIsVertical ? textWidth : textHeight)
    readonly property real depth: lead + labelDepth + trail
    readonly property real span: Math.max(slotExtent, labelSpan + (depthIsVertical ? 20 : 12))

    width: depthIsVertical ? span : depth
    height: depthIsVertical ? depth : span

    // The two outer corners, for the chamfer plate and the round rectangle.
    readonly property int outerCorners: {
        switch (edge) {
        case "right": return C.ChamferPlate.TopLeft | C.ChamferPlate.BottomLeft
        case "top": return C.ChamferPlate.BottomLeft | C.ChamferPlate.BottomRight
        case "bottom": return C.ChamferPlate.TopLeft | C.ChamferPlate.TopRight
        default: return C.ChamferPlate.TopRight | C.ChamferPlate.BottomRight
        }
    }
    // Plate rectangle including the bleed past the join.
    readonly property real plateX: edge === "left" ? -bleed : 0
    readonly property real plateY: edge === "top" ? -bleed : 0
    readonly property real plateW: width + (depthIsVertical ? 0 : bleed)
    readonly property real plateH: height + (depthIsVertical ? bleed : 0)
    // Depth coordinate -> item coordinate along the depth axis.
    function depthPoint(distance, size) {
        const extent = depthIsVertical ? height : width
        return depthPositive ? distance : extent - distance - size
    }

    readonly property bool highContrast: Boolean(Tokens.accessibility.highContrast)

    // Round themes: the panel material, outer corners rounded, 1 px divider
    // line on the three free sides (the join side is bled out of the window).
    Rectangle {
        objectName: "quickLaunchNameTabRound"
        visible: !root.plateStyle
        x: root.plateX
        y: root.plateY
        width: root.plateW
        height: root.plateH
        color: Tokens.bg.base
        opacity: root.translucent ? 0.8 : 1
        border.width: 1
        border.color: Tokens.outline.divider
        topLeftRadius: (root.outerCorners & C.ChamferPlate.TopLeft) ? Tokens.radius.m : 0
        topRightRadius: (root.outerCorners & C.ChamferPlate.TopRight) ? Tokens.radius.m : 0
        bottomLeftRadius: (root.outerCorners & C.ChamferPlate.BottomLeft) ? Tokens.radius.m : 0
        bottomRightRadius: (root.outerCorners & C.ChamferPlate.BottomRight) ? Tokens.radius.m : 0
    }

    C.ChamferPlate {
        objectName: "quickLaunchNameTabPlate"
        visible: root.plateStyle
        x: root.plateX
        y: root.plateY
        width: root.plateW
        height: root.plateH
        color: Tokens.bg.raised
        chamfer: 8
        corners: root.outerCorners
        insetColor: root.highContrast ? Tokens.outline.strong : Qt.alpha(Tokens.fg.default, 0.14)
        insetMargin: 3
    }

    // Three stitches mark the joint, as the panel's zone seams do.
    C.StitchSeam {
        objectName: "quickLaunchNameTabSeam"
        visible: root.plateStyle
        orientation: root.depthIsVertical ? Qt.Horizontal : Qt.Vertical
        stitches: 3
        color: Qt.alpha(Tokens.fg.default, 0.35)
        x: root.depthIsVertical ? 6 : root.depthPoint(0, 7)
        y: root.depthIsVertical ? root.depthPoint(0, 7) : 6
        width: root.depthIsVertical ? Math.max(0, root.width - 12) : 7
        height: root.depthIsVertical ? 7 : Math.max(0, root.height - 12)
    }

    C.LabelTape {
        id: tape
        objectName: "quickLaunchNameTabTape"
        visible: root.plateStyle
        width: root.tapeWidth
        height: root.tapeHeight
        x: root.depthIsVertical ? Math.round((root.width - width) / 2)
                                : root.depthPoint(root.lead, width)
        y: root.depthIsVertical ? root.depthPoint(root.lead, height)
                                : Math.round((root.height - height) / 2)
        color: root.tapeColor
        edgeColor: Qt.alpha(root.inkColor, 0.18)
        notch: 3
    }

    Text {
        objectName: "quickLaunchNameTabText"
        text: metrics.elidedText
        color: root.plateStyle ? root.inkColor : Tokens.fg.default
        font: metrics.font
        wrapMode: Text.NoWrap
        x: root.plateStyle ? tape.x + root.tapePad
           : root.depthIsVertical ? Math.round((root.width - implicitWidth) / 2)
                                  : root.depthPoint(root.lead, implicitWidth)
        y: root.plateStyle ? tape.y + Math.round((tape.height - implicitHeight) / 2)
           : root.depthIsVertical ? root.depthPoint(root.lead, implicitHeight)
                                  : Math.round((root.height - implicitHeight) / 2)
        Accessible.ignored: true
    }

    Accessible.ignored: true
}
