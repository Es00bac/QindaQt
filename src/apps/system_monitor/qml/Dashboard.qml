// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import "panels" as Panels

// The dense arrangement: everything at once, which is the whole reason to
// prefer this over a tabbed monitor, on Tk.DockHost so the reader can move
// it. Processes take the centre because that is where a reading turns into
// a decision; the processor spans the top because its trace is what people
// scan first.
//
// Drag a panel header to re-dock or tear it off, drag a seam to resize,
// and the arrangement persists under `storageKey` -- so the layout someone
// settles on is the one they get back tomorrow.
Item {
    id: dashboard

    // AGENT-NOTE: initial panel sizes are fractions of the window, clamped,
    // not pixel counts. At 1280x720 fixed 300/190 px panels left the process
    // table about 150 px tall; at 3840x2160 they left it enormous beside
    // slivers. A reader's own seam drags still win and are persisted.
    function share(total, fraction, low, high) {
        return Math.round(Math.max(low, Math.min(high, total * fraction)))
    }
    // AGENT-NOTE: every floor and ceiling below was authored for the 12 px
    // reference body and is scaled by `em`, so a panel keeps the same size in
    // text units whatever the desktop font is. The window itself is judged in
    // text units too (`stacked`).
    readonly property real em: Tk.Theme.font.body / 12
    readonly property real sideExtent: share(dashboard.width, 0.2, 240 * em, 860 * em)
    readonly property real topExtent: share(dashboard.height, 0.33, 220 * em, 900 * em)
    readonly property real bottomExtent: share(dashboard.height, 0.23, 150 * em, 600 * em)

    // AGENT-GUARD: the docked arrangement needs about 90 x 48 body units
    // (1280x720 at 10 pt is 98 x 55 and keeps the dock; 1280x800 at 13 pt is
    // 75 x 47 and does not). Below that the five-zone dock clips every
    // panel, so the dashboard becomes one scrolling column instead. Raising
    // these numbers hides the dock from windows the layout tests pin.
    readonly property bool stacked: dashboard.width / Tk.Theme.font.body < 90
                                    || dashboard.height / Tk.Theme.font.body < 48

    // AGENT-GUARD: the dock reads a panel's `extent` ONCE, at creation, and
    // the window is rarely at its final size then (it opens at its default
    // and the window manager resizes it). So defaults are re-fitted when the
    // size settles -- but only for a panel whose extent is still the value
    // this file last gave it. A seam the reader dragged, or a restored
    // layout, differs and is never touched.
    property var applied: ({})
    readonly property var targets: ({
        cpu: dashboard.topExtent, memory: dashboard.sideExtent, disks: dashboard.sideExtent,
        network: dashboard.bottomExtent, hardware: dashboard.sideExtent,
        sensors: dashboard.sideExtent })
    function currentExtent(id) {
        const state = dock.model.panel(id)
        return state.extent === undefined ? -1 : state.extent
    }
    function fitDefaults() {
        if (dock === null) {
            return
        }
        const next = Object.assign({}, dashboard.applied)
        for (const id of Object.keys(dashboard.targets)) {
            const cur = dashboard.currentExtent(id)
            if (cur < 0) {
                continue
            }
            const wasUntouched = next[id] === undefined ? dashboard.created[id] === cur
                                                         : next[id] === cur
            if (wasUntouched && cur !== dashboard.targets[id]) {
                dock.model.resizeDocked(id, dashboard.targets[id])
            }
            if (wasUntouched) {
                next[id] = dashboard.targets[id]
            }
        }
        dashboard.applied = next
    }
    // Extents the panels were created with, captured when the host appears.
    property var created: ({})
    onDockChanged: {
        if (dock !== null) {
            dashboard.created = Object.assign({}, dashboard.targets)
        }
    }
    Timer {
        id: fitTimer
        interval: 120
        onTriggered: dashboard.fitDefaults()
    }
    onWidthChanged: fitTimer.restart()
    onHeightChanged: fitTimer.restart()

    signal detachRequested(string panelId)
    signal actionFailed(string message)

    function resetLayout() { if (dock !== null) dock.resetLayout() }
    function showEveryPanel() {
        if (dock === null) {
            return
        }
        for (const id of dock.hiddenPanels) {
            dock.showPanel(id)
        }
    }
    readonly property var hiddenPanels: dock !== null ? dock.hiddenPanels : []

    // AGENT-GUARD: the dock reads each panel's `extent` once, at creation.
    // Creating it before this item has a size would freeze every panel at
    // the clamp floor (a 4K window with 240 px side panels), so the host is
    // only instantiated once the window has a real size.
    readonly property var dock: hostLoader.item
    Loader {
        id: hostLoader
        anchors.fill: parent
        active: dashboard.width > 0 && dashboard.height > 0 && !dashboard.stacked
        sourceComponent: dockComponent
    }
    Loader {
        id: stackedLoader
        anchors.fill: parent
        active: dashboard.width > 0 && dashboard.height > 0 && dashboard.stacked
        sourceComponent: StackedDashboard {
            onDetachRequested: function(id) { dashboard.detachRequested(id) }
            onActionFailed: function(message) { dashboard.actionFailed(message) }
        }
    }
    Component {
        id: dockComponent
            Tk.DockHost {
                id: dock
                objectName: "monitorDock"
                anchors.fill: parent
                workspace: "monitor"

                model: Tk.DockModel { storageKey: "qindaqt/system-monitor/layout" }

                // AGENT-NOTE: the canvas is the process table, not an empty surface.
                // A dock host's canvas is the one region that cannot be torn off or
                // hidden, and the process list is the panel this application would be
                // pointless without.
                canvas: Panels.ProcessPanel {
                    framed: false
                    onDetachRequested: function(id) { dashboard.detachRequested(id) }
                    onActionFailed: function(message) { dashboard.actionFailed(message) }
                }

                Tk.DockPanel {
                    panelId: "cpu"
                    title: qsTr("Processor")
                    iconName: "cpu"
                    zone: "top"
                    extent: dashboard.topExtent
                    minHeight: Math.round(140 * dashboard.em)
                    chrome: "compact"
                    padding: 0
                    Panels.CpuPanel {
                        framed: false
                        onDetachRequested: function(id) { dashboard.detachRequested(id) }
                    }
                }
                Tk.DockPanel {
                    panelId: "memory"
                    title: qsTr("Memory")
                    iconName: "memory-stick"
                    zone: "left"
                    order: 0
                    extent: dashboard.sideExtent
                    minWidth: Math.round(220 * dashboard.em)
                    chrome: "compact"
                    padding: 0
                    Panels.MemoryPanel {
                        framed: false
                        onDetachRequested: function(id) { dashboard.detachRequested(id) }
                    }
                }
                Tk.DockPanel {
                    panelId: "disks"
                    title: qsTr("Storage")
                    iconName: "hard-drive"
                    zone: "left"
                    order: 1
                    extent: dashboard.sideExtent
                    minWidth: Math.round(220 * dashboard.em)
                    chrome: "compact"
                    padding: 0
                    Panels.DisksPanel {
                        framed: false
                        onDetachRequested: function(id) { dashboard.detachRequested(id) }
                    }
                }
                Tk.DockPanel {
                    panelId: "network"
                    title: qsTr("Network")
                    iconName: "network"
                    zone: "bottom"
                    order: 0
                    extent: dashboard.bottomExtent
                    minHeight: Math.round(120 * dashboard.em)
                    chrome: "compact"
                    padding: 0
                    Panels.NetworkPanel {
                        framed: false
                        onDetachRequested: function(id) { dashboard.detachRequested(id) }
                    }
                }
                Tk.DockPanel {
                    panelId: "hardware"
                    title: qsTr("Graphics")
                    iconName: "thermometer"
                    zone: "right"
                    order: 0
                    extent: dashboard.sideExtent
                    minWidth: Math.round(220 * dashboard.em)
                    chrome: "compact"
                    padding: 0
                    Panels.HardwarePanel {
                        framed: false
                        onDetachRequested: function(id) { dashboard.detachRequested(id) }
                    }
                }
                Tk.DockPanel {
                    panelId: "sensors"
                    title: qsTr("Sensors")
                    iconName: "thermometer"
                    zone: "right"
                    order: 1
                    extent: dashboard.sideExtent
                    minWidth: Math.round(220 * dashboard.em)
                    chrome: "compact"
                    padding: 0
                    Panels.SensorsPanel {
                        framed: false
                        onDetachRequested: function(id) { dashboard.detachRequested(id) }
                    }
                }
            }
    }
}
