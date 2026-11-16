// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor

// One graphics device. Every reading comes from a driver that may not expose
// it, so anything missing shows a dash: "this GPU reports no power draw" and
// "this GPU is drawing no power" are different statements about the machine.
// Each reading is a ValueDisplay, so the reader picks number, bar, gauge or
// sparkline per reading; the trace above them is a Chart (`gpu.trace`).
Tk.Flex {
    id: card

    property var gpu: ({})
    readonly property string channelPrefix: "gpu." + (card.gpu.id !== undefined ? card.gpu.id : "")
    readonly property real vramPercent:
        Facade.known(card.gpu.memoryTotal) && card.gpu.memoryTotal > 0
        ? 100 * card.gpu.memoryUsed / card.gpu.memoryTotal : 0
    readonly property real powerCeiling: {
        History.revision
        const peak = History.peak(card.channelPrefix + ".power", 900)
        return Math.max(50, Facade.known(peak) ? peak * 1.25 : 0)
    }

    direction: Tk.Flex.Column
    gap: Tk.Theme.space.xs

    Tk.SectionHeader {
        title: card.gpu.name !== undefined ? card.gpu.name : qsTr("Graphics")
        count: card.gpu.driver !== undefined ? card.gpu.driver : ""
    }

    Chart {
        objectName: "gpuTrace"
        scope: "gpu.trace"
        Tk.Flex.shrink: 0
        implicitHeight: (Tk.Theme.size.graphMinHeight * Tk.Theme.font.body / 12) * 1.5
        channels: [card.channelPrefix + ".busy", card.channelPrefix + ".vram"]
        labels: [qsTr("Busy"), qsTr("Memory")]
        colors: [Tk.Theme.ramp.load.forValue(70, 0, 100), Tk.Theme.ramp.memory.forValue(60, 0, 100)]
    }

    Tk.Flex {
        gap: Tk.Theme.space.lg
        wrap: Tk.Flex.Wrap

        ValueDisplay {
            objectName: "gpuBusy"
            scope: "gpu.busy"
            label: qsTr("Busy")
            value: Facade.known(card.gpu.busy) ? card.gpu.busy : NaN
            text: Facade.percent(card.gpu.busy, 0)
            ramp: Tk.Theme.ramp.load
            channel: card.channelPrefix + ".busy"
            Tk.Flex.grow: 1
        }
        ValueDisplay {
            objectName: "gpuMemory"
            visible: Facade.known(card.gpu.memoryTotal)
            scope: "gpu.memory"
            label: qsTr("Memory")
            value: card.vramPercent
            text: Facade.bytes(card.gpu.memoryUsed)
            ramp: Tk.Theme.ramp.memory
            channel: card.channelPrefix + ".vram"
            Tk.Flex.grow: 1
        }
        ValueDisplay {
            objectName: "gpuTemperature"
            scope: "gpu.temperature"
            label: qsTr("Temperature")
            value: Facade.known(card.gpu.temperature) ? card.gpu.temperature : NaN
            text: Facade.known(card.gpu.temperature)
                  ? Facade.number(card.gpu.temperature, 0) + "°C" : ""
            from: 30
            to: 95
            ramp: Tk.Theme.ramp.thermal
            channel: card.channelPrefix + ".temp"
            sparkKind: "value"
            Tk.Flex.grow: 1
        }
        ValueDisplay {
            objectName: "gpuPower"
            scope: "gpu.power"
            label: qsTr("Power")
            value: Facade.known(card.gpu.power) ? card.gpu.power : NaN
            text: Facade.known(card.gpu.power) ? Facade.number(card.gpu.power, 1) + " W" : ""
            to: card.powerCeiling
            ramp: Tk.Theme.ramp.load
            channel: card.channelPrefix + ".power"
            sparkKind: "value"
            Tk.Flex.grow: 1
        }
        Readout {
            visible: Facade.known(card.gpu.memoryTotal)
            label: qsTr("Memory total")
            value: Facade.bytes(card.gpu.memoryTotal)
        }
    }
}
