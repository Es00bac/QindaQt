// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor
import "../parts" as Parts

// Processor: the whole-machine trace, every logical CPU (bars or heatmap),
// and the figures that put them in context. Graph style/window/scale and the
// total's display are the reader's choices (settings button).
Parts.MonitorPanel {
    id: panel

    property var snapshot: Monitor.snapshot
    readonly property var cores: snapshot.cores !== undefined ? snapshot.cores : []
    readonly property real usage: Facade.known(snapshot.cpu) ? snapshot.cpu : 0

    // Per-core temperatures are sensor readings, not procfs counters, so they
    // arrive on the hardware cadence and are matched to cores by label.
    readonly property var temperatures: {
        const out = {}
        const sensors = Facade.hardware.sensors
        if (sensors === undefined) {
            return out
        }
        for (let i = 0; i < sensors.length; ++i) {
            const sensor = sensors[i]
            if (sensor.kind !== "temperature") {
                continue
            }
            // "Core 12", "Tccd1", "temp3" -- take the trailing integer.
            const match = /(\d+)\s*$/.exec(sensor.name)
            if (match !== null) {
                out[parseInt(match[1], 10)] = sensor.value
            }
        }
        return out
    }

    panelId: "cpu"
    title: qsTr("Processor")
    iconName: "cpu"
    summary: Facade.percent(panel.snapshot.cpu, 0)
    summaryColor: Tk.Theme.ramp.load.forValue(panel.usage, 0, 100)

    settings: [
        Parts.ChartSettings {
            scope: "cpu.trace"
            kind: "percent"
            title: qsTr("Processor graph")
            styles: ["line", "area", "bars", "step"]
        },
        Parts.DisplayChoice { scope: "cpu.total"; title: qsTr("Total load shown as") },
        Tk.Flex {
            direction: Tk.Flex.Column
            gap: Tk.Theme.space.xs
            Tk.Caption { text: qsTr("Per-core view") }
            Tk.Segmented {
                id: coreView
                small: true
                stretch: true
                model: [qsTr("Bars"), qsTr("Heatmap")]
                onActivated: function(index) {
                    Prefs.setValue("cpu.cores", "coreView", index === 1 ? "heatmap" : "bars")
                }
            }
            Binding {
                target: coreView
                property: "currentIndex"
                value: { Prefs.revision; return Prefs.value("cpu.cores", "coreView") === "heatmap" ? 1 : 0 }
            }
        }
    ]

    Tk.Flex {
        anchors.fill: parent
        direction: Tk.Flex.Column
        gap: Tk.Theme.space.sm

        // The trace takes a share of the panel height (not a fixed band), so
        // a tall 4K panel gets a tall graph while a 720p one keeps a floor.
        Tk.Flex {
            Tk.Flex.grow: 1
            Tk.Flex.basis: 0
            Tk.Flex.minHeight: (Tk.Theme.size.graphMinHeight * Tk.Theme.font.body / 12) * 1.5
            gap: Tk.Theme.space.md
            align: Tk.Flex.Stretch

            Parts.ValueDisplay {
                objectName: "cpuTotal"
                scope: "cpu.total"
                label: qsTr("Total")
                value: panel.usage
                text: Facade.percent(panel.snapshot.cpu, 0)
                ramp: Tk.Theme.ramp.load
                channel: "cpu"
                Tk.Flex.shrink: 0
                Tk.Flex.alignSelf: Tk.Flex.Center
            }
            Parts.Chart {
                objectName: "cpuTrace"
                scope: "cpu.trace"
                Tk.Flex.grow: 1
                Tk.Flex.minWidth: 0
                channels: ["cpu"]
                labels: [qsTr("CPU")]
                colors: [Tk.Theme.ramp.load.forValue(70, 0, 100)]
                ramp: Tk.Theme.ramp.load
            }
        }

        Parts.CoreGrid {
            Tk.Flex.grow: 2
            Tk.Flex.basis: 0
            Tk.Flex.minHeight: Tk.Theme.size.row * 3
            cores: panel.cores
            temperatures: panel.temperatures
        }

        Tk.Divider {}

        Parts.CpuSummary {
            Tk.Flex.shrink: 0
            snapshot: panel.snapshot
            coreCount: panel.cores.length
        }
    }
}
