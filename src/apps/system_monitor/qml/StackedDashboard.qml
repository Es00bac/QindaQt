// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import "panels" as Panels

// The dashboard for windows too small, in text units, for the docked
// arrangement: every panel in one scrolling column, each as tall as it needs
// to be readable.
//
// AGENT-NOTE: see Dashboard.qml `stacked`. Large desktop text shrinks the
// window in units of text (1280 px is 53 body-widths at 18 pt, 107 at 9 pt);
// a five-zone dock below roughly 90x48 units clips every panel. Scrolling
// keeps all readings whole, which is the rule for this application: a panel
// may scroll, it may not clip. Panel heights are body multiples, so they
// follow the reader's font and need no per-size tuning.
// AGENT-GUARD: panels here are `framed` (they draw their own header) because
// no Tk.DockPanel supplies one. The dock's drag/hide/persist behaviour does
// not exist in this mode; Layout > Reset has nothing to reset.
Item {
    id: stacked

    signal detachRequested(string panelId)
    signal actionFailed(string message)

    // Heights in body units. Process and processor get the most because the
    // table and the core grid are the readings that need rows.
    readonly property real unit: Tk.Theme.font.body

    Tk.Scroll {
        objectName: "stackedScroll"
        anchors.fill: parent

        Tk.Flex {
            width: parent.width
            direction: Tk.Flex.Column
            gap: Tk.Theme.space.sm

            Panels.ProcessPanel {
                Tk.Flex.shrink: 0
                implicitHeight: stacked.unit * 22
                onDetachRequested: function(id) { stacked.detachRequested(id) }
                onActionFailed: function(message) { stacked.actionFailed(message) }
            }
            Panels.CpuPanel {
                Tk.Flex.shrink: 0
                implicitHeight: stacked.unit * 30
                onDetachRequested: function(id) { stacked.detachRequested(id) }
            }
            Panels.MemoryPanel {
                Tk.Flex.shrink: 0
                implicitHeight: stacked.unit * 24
                onDetachRequested: function(id) { stacked.detachRequested(id) }
            }
            Panels.DisksPanel {
                Tk.Flex.shrink: 0
                implicitHeight: stacked.unit * 24
                onDetachRequested: function(id) { stacked.detachRequested(id) }
            }
            Panels.NetworkPanel {
                Tk.Flex.shrink: 0
                implicitHeight: stacked.unit * 18
                onDetachRequested: function(id) { stacked.detachRequested(id) }
            }
            Panels.HardwarePanel {
                Tk.Flex.shrink: 0
                implicitHeight: stacked.unit * 24
                onDetachRequested: function(id) { stacked.detachRequested(id) }
            }
            Panels.SensorsPanel {
                Tk.Flex.shrink: 0
                implicitHeight: stacked.unit * 24
                onDetachRequested: function(id) { stacked.detachRequested(id) }
            }
        }
    }
}
