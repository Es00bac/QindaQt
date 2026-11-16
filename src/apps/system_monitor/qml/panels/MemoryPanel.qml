// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor
import "../parts" as Parts

// Memory: what is committed, what is still available, what the kernel is
// holding as cache, and swap. Used and available are shown as separate bars
// rather than one, because on Linux they are not complements -- cache counts
// as used but is available on demand, and reading one bar as the other is
// the most common way people misdiagnose a machine.
Parts.MonitorPanel {
    id: panel

    property var snapshot: Monitor.snapshot
    readonly property var memory: snapshot.memory !== undefined ? snapshot.memory : ({})
    readonly property real total: Facade.known(memory.total) ? memory.total : 0
    readonly property real usedPercent:
        total > 0 ? 100 * (Facade.known(memory.used) ? memory.used : 0) / total : 0
    readonly property real swapTotal: Facade.known(memory.swapTotal) ? memory.swapTotal : 0
    readonly property real swapPercent:
        swapTotal > 0 ? 100 * (Facade.known(memory.swapUsed) ? memory.swapUsed : 0) / swapTotal : 0
    readonly property string traceStyle: { Prefs.revision; return Prefs.options("memory.trace").style }
    readonly property real glyph: Tk.Theme.font.small * 0.62

    panelId: "memory"
    title: qsTr("Memory")
    iconName: "memory-stick"
    summary: Facade.bytes(panel.memory.used) + " / " + Facade.bytes(panel.memory.total)
    summaryColor: Tk.Theme.ramp.memory.forValue(panel.usedPercent, 0, 100)

    settings: [
        Parts.ChartSettings {
            scope: "memory.trace"
            kind: "percent"
            title: qsTr("Memory graph")
            styles: ["line", "area", "stacked", "bars", "step"]
        },
        Parts.DisplayChoice { scope: "memory.used"; title: qsTr("Used memory shown as") }
    ]

    // AGENT-GUARD: the body scrolls vertically instead of compressing. At
    // 1280x720 this panel gets ~130 px; a shrinking Flex stacked the meter
    // rows on top of each other. Scrolling keeps every row whole, and the
    // graph takes a share of the height so a tall 4K panel gets a tall graph.
    Tk.Scroll {
      anchors.fill: parent

      Tk.Flex {
        width: parent.width
        direction: Tk.Flex.Column
        gap: Tk.Theme.space.sm

        Tk.Flex {
            Tk.Flex.shrink: 0
            implicitHeight: Math.max((Tk.Theme.size.graphMinHeight * Tk.Theme.font.body / 12) * 1.5, panel.height * 0.35)
            gap: Tk.Theme.space.md

            Parts.ValueDisplay {
                objectName: "memoryUsed"
                scope: "memory.used"
                label: qsTr("Used")
                value: panel.usedPercent
                text: Facade.percent(panel.usedPercent, 0)
                ramp: Tk.Theme.ramp.memory
                channel: "mem.used"
                Tk.Flex.shrink: 0
                Tk.Flex.alignSelf: Tk.Flex.Center
            }
            // Stacked needs additive series, so it plots applications and
            // cache (which sum to used); every other style plots used with
            // cache drawn over it as the subset it is.
            Parts.Chart {
                objectName: "memoryTrace"
                scope: "memory.trace"
                Tk.Flex.grow: 1
                Tk.Flex.minWidth: 0
                channels: panel.traceStyle === "stacked" ? ["mem.app", "mem.cached"]
                                                         : ["mem.used", "mem.cached"]
                labels: panel.traceStyle === "stacked" ? [qsTr("Applications"), qsTr("Cache")]
                                                       : [qsTr("Used"), qsTr("Cache")]
                colors: [Tk.Theme.ramp.memory.forValue(60, 0, 100), Tk.Theme.color.textMuted]
                ramp: panel.traceStyle === "stacked" ? null : Tk.Theme.ramp.memory
            }
        }

        Tk.Flex {
            direction: Tk.Flex.Column
            gap: 0

            Parts.MeterRow {
                label: qsTr("Used")
                labelWidth: panel.glyph * 9
                valueWidth: panel.glyph * 9
                amount: panel.usedPercent
                value: Facade.bytes(panel.memory.used)
                ramp: Tk.Theme.ramp.memory
            }
            Parts.MeterRow {
                label: qsTr("Cached")
                labelWidth: panel.glyph * 9
                valueWidth: panel.glyph * 9
                amount: panel.total > 0 && Facade.known(panel.memory.cached)
                        ? 100 * panel.memory.cached / panel.total : 0
                value: Facade.bytes(panel.memory.cached)
                ramp: Tk.Theme.ramp.neutral
            }
            Parts.MeterRow {
                label: qsTr("Available")
                labelWidth: panel.glyph * 9
                valueWidth: panel.glyph * 9
                amount: panel.total > 0 && Facade.known(panel.memory.available)
                        ? 100 * panel.memory.available / panel.total : 0
                value: Facade.bytes(panel.memory.available)
                ramp: Tk.Theme.ramp.neutral
            }
            Parts.MeterRow {
                visible: panel.swapTotal > 0
                label: qsTr("Swap")
                labelWidth: panel.glyph * 9
                valueWidth: panel.glyph * 9
                amount: panel.swapPercent
                value: Facade.bytes(panel.memory.swapUsed)
                ramp: Tk.Theme.ramp.memory
            }
        }

        Tk.Flex {
            gap: Tk.Theme.space.lg
            wrap: Tk.Flex.Wrap

            Parts.Readout {
                label: qsTr("Total")
                value: Facade.bytes(panel.memory.total)
                emphasis: true
            }
            Parts.Readout {
                label: qsTr("Swap total")
                value: panel.swapTotal > 0 ? Facade.bytes(panel.memory.swapTotal)
                                           : qsTr("none")
            }
        }
      }
    }
}
