// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QindaQt.Tokens 1.0

// AGENT-NOTE: the hover state of a panel-mode quick-launch strip
// (docs/wiki/shell/desktop-controls.md, "Quick launch hover"): which pin the
// pointer is on, whether its icon blooms, and the one shared name-tab window.
// QuickLaunchApplet owns the strip and feeds this object the strip's facts;
// DockItemTile reports hover and press back. Dock mode keeps this object
// disabled and its own zoom and tooltip.
//
// AGENT-GUARD: nothing here changes tile layout, hit targets, the panel's
// exclusive zone or its input mask. The bloom is a tile transform and the tab
// is a separate input-transparent window.
Item {
    id: root
    objectName: "quickLaunchHover"

    // The strip (QuickLaunchApplet). Used for geometry and the host window.
    required property Item strip
    property bool vertical: false
    property real iconExtent: 20
    property real slotExtent: 32
    property real crossExtent: 0
    property bool reducedMotion: false
    // Pointer-independent reasons to hide: a drag, an open menu or popup.
    // False in dock mode and with nothing to point at.
    property bool active: false
    property bool suppressed: false
    // Returns the tile at a visual index (the strip's Repeater).
    property var tileAt: (index) => null

    // Panel facts the strip is not handed (which edge, plate theme,
    // translucency) are read from the hosting PanelContent when there is one;
    // tests and other hosts set `panelEdge` / `plateMode` themselves.
    property string panelEdge: ""
    property bool plateMode: false
    property var panelHost: null
    function findPanelHost() {
        for (let host = root.strip.parent; host !== null && host !== undefined;
             host = host.parent) {
            if (host.plateMode !== undefined && host.panel !== undefined)
                return host
        }
        return null
    }
    Component.onCompleted: panelHost = findPanelHost()
    Connections {
        target: root.strip
        function onParentChanged() { root.panelHost = root.findPanelHost() }
    }

    readonly property string edge: panelEdge !== "" ? panelEdge
        : String(panelHost?.panel?.edge ?? (vertical ? "left" : "top"))
    readonly property bool plateStyle: plateMode || Boolean(panelHost?.plateMode)
    readonly property bool motionOff: reducedMotion || (Tokens.ready
        && Boolean(Tokens.accessibility.reducedMotion))
    readonly property int growDuration: motionOff ? 0 : 120
    // Peak icon scale: about 1.6x, held inside the panel's cross extent less
    // 4 px so the bloom never reaches the panel edge.
    readonly property real keycapMax: Math.max(0, crossExtent - 4)
    readonly property real growTarget: iconExtent > 0
        ? Math.max(1.0, Math.min(1.6, keycapMax / iconExtent)) : 1.0

    // The outer square of the bloomed pin (icon plus its keycap or wash); the
    // tab is never slimmer than it, so tab and keycap line up.
    readonly property real bloomSide: Math.min(keycapMax, Math.round(iconExtent * growTarget) + 8)

    // The pointer pin and the pin whose button is down; -1 when none.
    property int hoverIndex: -1
    property int pressedIndex: -1
    // The pin the tab is centred on. It outlives the pointer by a short
    // grace so sliding between neighbours never hides the window.
    property int tabIndex: -1
    property bool tabLinger: false
    // True while the window may exist: shown, or lingering for re-entry.
    property bool tabLoaded: false
    readonly property bool hoverSuppressed: pressedIndex >= 0 || suppressed
    readonly property bool tabShown: active && tabLinger && tabIndex >= 0 && !hoverSuppressed
    readonly property Item tabPin: tabIndex >= 0 ? root.tileAt(tabIndex) : null

    // The bloom follows the pointer pin only; `down` and drags are checked by
    // the tile that asks.
    function bloomsAt(position) {
        return active && hoverIndex === position && !hoverSuppressed
    }
    function pinHover(position, hovered) {
        if (!active)
            return
        if (hovered) {
            hoverIndex = position
            tabIndex = position
            tabLinger = true
            tabLoaded = true
            grace.stop()
            release.stop()
        } else if (hoverIndex === position) {
            hoverIndex = -1
            grace.restart()
        }
    }
    function pinPress(position, down) {
        if (down)
            pressedIndex = position
        else if (pressedIndex === position)
            pressedIndex = -1
    }
    onActiveChanged: if (!active) {
        hoverIndex = -1
        tabLinger = false
        tabLoaded = false
    }

    Timer {
        id: grace
        interval: 40
        onTriggered: {
            root.tabLinger = false
            release.restart()
        }
    }
    // ADR-0396: an idle strip owns no tab window.
    Timer {
        id: release
        interval: 500
        onTriggered: if (!root.tabLinger) root.tabLoaded = false
    }

    Loader {
        id: tabLoader
        objectName: "quickLaunchNameTabLoader"
        active: root.tabLoaded && root.active
        sourceComponent: QuickLaunchNameTab {
            strip: root.strip
            pin: root.tabPin
            shown: root.tabShown
            edge: root.edge
            plateStyle: root.plateStyle
            translucent: Boolean(root.panelHost?.materialTranslucent)
            label: (root.tabPin as DockItemTile)?.label ?? ""
            slotExtent: Math.max(root.slotExtent, root.bloomSide)
            reducedMotion: root.motionOff
        }
    }
}
