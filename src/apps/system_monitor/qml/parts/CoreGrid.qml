// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor

// Every logical CPU, as a grid of load bars or as a cores-by-time heatmap
// (Prefs `cpu.cores`). The column count is computed from the available
// width and the theme's metrics -- one column per ~170 logical pixels, at
// most eight -- so a 720p window gets two or three columns and a 4K one gets
// eight instead of the same two columns stretched across 3000 pixels.
Item {
    id: grid
    objectName: "coreGrid"

    property var cores: []
    property var temperatures: ({})

    readonly property string view: { Prefs.revision; return Prefs.options("cpu.cores").coreView }
    readonly property real cellMin: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 0.85
    readonly property int columnCount:
        Math.max(1, Math.min(8, Math.min(Math.max(1, grid.cores.length),
                                         Math.floor(grid.width / grid.cellMin))))
    readonly property real glyph: Tk.Theme.font.small * 0.62

    implicitHeight: Tk.Theme.size.row * 3

    Tk.Scroll {
        anchors.fill: parent
        visible: grid.view === "bars"
        // Bars never scroll sideways; only the vertical overflow of a
        // machine with many threads in a short panel may scroll.
        Tk.Grid {
            width: parent.width
            columns: {
                let spec = []
                for (let i = 0; i < grid.columnCount; ++i) {
                    spec.push("1fr")
                }
                return spec.join(" ")
            }
            columnGap: Tk.Theme.space.lg
            rowGap: 0

            Repeater {
                model: grid.view === "bars" ? grid.cores : []
                delegate: MeterRow {
                    id: core
                    required property var modelData
                    readonly property var temperature: grid.temperatures[core.modelData.id]

                    label: "C" + core.modelData.id
                    labelWidth: grid.glyph * 3.2
                    valueWidth: grid.glyph * 4.2
                    amount: Facade.known(core.modelData.usage) ? core.modelData.usage : 0
                    value: Facade.percent(core.modelData.usage, 0)
                    ramp: Tk.Theme.ramp.load
                    segments: 20

                    trailing: Tk.Mono {
                        visible: Facade.known(core.temperature)
                        text: Facade.number(core.temperature, 0) + "°"
                        width: grid.glyph * 3.4
                        horizontalAlignment: Text.AlignRight
                        color: Tk.Theme.ramp.thermal.forValue(
                                   core.temperature === undefined ? 0 : core.temperature, 30, 95)
                    }
                }
            }
        }
    }

    // Heatmap: row = core, column = time bucket. Redrawn on each history
    // update from the C++ ring buffers; cost scales with cores x columns,
    // not with the pixel count of a 4K window.
    Item {
        anchors.fill: parent
        visible: grid.view === "heatmap"

        HeatmapItem {
            id: heat
            objectName: "coreHeatmap"
            anchors.left: legend.right
            anchors.leftMargin: Tk.Theme.space.xs
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            store: History
            channels: grid.cores.map(c => "core." + c.id)
            windowSeconds: { Prefs.revision; return Prefs.options("cpu.trace").window }
            minValue: 0
            maxValue: 100
            emptyColor: Tk.Theme.color.divider
            gradient: {
                const out = []
                for (let i = 0; i <= 6; ++i) {
                    out.push(Tk.Theme.ramp.load.forValue(i * 100 / 6, 0, 100))
                }
                return out
            }
        }
        Column {
            id: legend
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: grid.glyph * 7
            Tk.Caption {
                width: parent.width
                text: qsTr("C0")
                visible: grid.cores.length > 0
            }
            Item { width: 1; height: Math.max(0, legend.height - 2 * Tk.Theme.size.row * 0.6) }
            Tk.Caption {
                width: parent.width
                text: "C" + (grid.cores.length - 1)
                visible: grid.cores.length > 1
            }
        }
    }
}
