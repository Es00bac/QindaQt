// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QindaQt.Tokens 1.0

// Hover explanation for a control that sits on a panel. Declare it inside the
// control, bind `wanted` to the control's hover, and keep the sentence in
// `text`; the control still exposes the same truth through Accessible.
//
// AGENT-NOTE: a panel is a layer-shell surface 26-46 px tall that cannot paint
// outside its own band. The attached ToolTip is an item popup, so on a panel it
// was clamped into the band and drawn over the very control it explained,
// where it took the clicks meant for that control (the status tray defect of
// 2026-11-16). This tip is its own window and opens outside the band: below a
// top panel, above a bottom panel, beside a side panel, centred on the control
// along the panel axis.
//
// AGENT-CONTRACT: the edge rule and the 1x1 positioner cell follow
// QindaQt.Controls.PanelPopup and docs/wiki/shell/panel-popup-placement.md.
// QtWayland ignores a Popup.Window's x/y once it has a parent item and anchors
// it at that item's top-right corner with bottom-right gravity; an anchor may
// not leave the host surface; and KWin's placement area excludes the panel
// strut, so an origin clamped into the band is slid out of it. Keep the two in
// step.
//
// AGENT-GUARD: the window is a ToolTip, never a plain Popup. QtWayland gives a
// Qt::ToolTip window an ungrabbed xdg_popup; a Qt::Popup would grab the seat
// when hover opened it, take pointer and keyboard focus from the panel, and
// swallow the click that follows.
//
// AGENT-CONTRACT (ADR-0396): a Popup.Window keeps a window and GL context for
// as long as the Popup object exists, so the tip is created when first wanted
// and destroyed after it has closed; an idle panel owns no tip window.
Item {
    id: root

    // The control the tip explains. Placement is measured against it.
    required property Item target
    // Usually the control's `hovered`; the tip opens after `delay`.
    property bool wanted: false
    property string text: ""
    property int delay: 600
    // Explicit override ("top", "bottom", "left", "right"); empty detects the
    // hosting panel's edge the way PanelPopup does.
    property string panelEdge: ""
    // Set by applets on a vertical panel so hosts without a panel model
    // (previews, tests) open the tip sideways rather than across the bar.
    property bool vertical: false

    // The open tip, or null while the control is idle.
    readonly property T.ToolTip tip: loader.item as T.ToolTip
    // Bumped on every open: mapToItem notifies nothing when a panel lays out.
    property int placementRevision: 0

    readonly property real gap: Tokens.space["1"] ?? 4
    readonly property string resolvedPanelEdge: placementRevision >= 0 ? detectPanelEdge() : ""
    // Window-local top-left of the tip, and of the cell it is parented to.
    readonly property point origin: placementRevision >= 0
        ? originFor(target.mapToItem(null, 0, 0), target.width, target.height,
                    tip !== null ? tip.implicitWidth : 0,
                    tip !== null ? tip.implicitHeight : 0, resolvedPanelEdge, gap)
        : Qt.point(0, 0)
    readonly property point cellPosition: positionerCellFor(origin, target.Window.width,
                                                            target.Window.height)

    readonly property Item positionerCell: Item {
        objectName: "panelToolTipPositionerCell"
        parent: root.target
        visible: false
        width: 1
        height: 1
        x: root.target.mapFromItem(null, root.cellPosition.x, root.cellPosition.y).x
        y: root.target.mapFromItem(null, root.cellPosition.x, root.cellPosition.y).y
    }

    // Pure placement: the tip's window-local top-left for a control at
    // `anchorPosition` (window-local) on the given panel edge.
    function originFor(anchorPosition, anchorWidth, anchorHeight, tipWidth, tipHeight,
                       edge, spacing) {
        if (edge === "left")
            return Qt.point(anchorPosition.x + anchorWidth + spacing,
                            anchorPosition.y + (anchorHeight - tipHeight) / 2)
        if (edge === "right")
            return Qt.point(anchorPosition.x - tipWidth - spacing,
                            anchorPosition.y + (anchorHeight - tipHeight) / 2)
        return Qt.point(anchorPosition.x + (anchorWidth - tipWidth) / 2,
                        edge === "bottom" ? anchorPosition.y - tipHeight - spacing
                                          : anchorPosition.y + anchorHeight + spacing)
    }

    // Window-local top-left of the 1x1 cell whose top-right corner is
    // `origin`, clamped into the host surface (see the contract above).
    function positionerCellFor(origin, surfaceWidth, surfaceHeight) {
        const inside = (value, limit) => limit > 0 ? Math.max(0, Math.min(value, limit - 1)) : value
        return Qt.point(inside(Math.floor(origin.x) - 1, surfaceWidth),
                        inside(Math.floor(origin.y), surfaceHeight))
    }

    function detectPanelEdge() {
        if (panelEdge.length > 0)
            return panelEdge
        // RuntimePanel exposes its resolved panel map; the edge is exact there.
        const hostWindow = target.Window.window
        const hostPanel = hostWindow !== null ? hostWindow.panel : undefined
        const edge = hostPanel ? String(hostPanel.edge ?? "") : ""
        if (edge === "top" || edge === "bottom" || edge === "left" || edge === "right")
            return edge
        const center = target.mapToItem(null, target.width / 2, target.height / 2)
        if (vertical)
            return target.Screen.width > 0 && center.x > target.Screen.width / 2 ? "right" : "left"
        return target.Screen.height > 0 && center.y > target.Screen.height / 2 ? "bottom" : "top"
    }

    // Held from the first want until the tip has closed and is no longer
    // wanted. State rather than a binding on the loaded item, which would loop.
    property bool loaded: false
    onWantedChanged: {
        if (wanted)
            loaded = true
        else if (!(loader.item as T.ToolTip)?.visible)
            release.restart()
    }
    Timer {
        id: release
        interval: 0
        onTriggered: if (!root.wanted) root.loaded = false
    }
    Loader {
        id: loader
        active: root.loaded
        sourceComponent: ToolTip {
            objectName: "panelToolTip"
            parent: root.positionerCell
            popupType: T.Popup.Window
            text: root.text
            delay: root.delay
            x: root.origin.x - root.cellPosition.x
            y: root.origin.y - root.cellPosition.y
            // Bound once complete, not as an initial value: a popup created
            // visible opens at once and skips `delay`.
            Component.onCompleted: visible = Qt.binding(() => root.wanted && root.text.length > 0)
            onAboutToShow: ++root.placementRevision
            // The exit transition finished, so the window can go.
            onClosed: release.restart()
        }
    }
}
