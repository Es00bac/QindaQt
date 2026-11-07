// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor
import "../parts" as Parts

// Graphics devices, from whatever the installed driver exposes. Every other
// hwmon reading (temperatures, fans, power, voltage) lives in the Sensors
// panel, which can list, hide, threshold and graph each of them.
Parts.MonitorPanel {
    id: panel

    readonly property var gpus: Facade.hardware.gpus !== undefined ? Facade.hardware.gpus : []

    panelId: "hardware"
    title: qsTr("Graphics")
    iconName: "thermometer"
    summary: panel.gpus.length > 0 ? Facade.percent(panel.gpus[0].busy, 0) : ""

    settings: [
        Parts.ChartSettings {
            scope: "gpu.trace"
            kind: "percent"
            title: qsTr("Graphics graph")
            styles: ["line", "area", "stacked", "bars", "step"]
        },
        Parts.DisplayChoice { scope: "gpu.busy"; title: qsTr("Busy shown as") },
        Parts.DisplayChoice { scope: "gpu.memory"; title: qsTr("Memory shown as") },
        Parts.DisplayChoice { scope: "gpu.temperature"; title: qsTr("Temperature shown as") },
        Parts.DisplayChoice { scope: "gpu.power"; title: qsTr("Power shown as") }
    ]

    Tk.Scroll {
        anchors.fill: parent

        Tk.Flex {
            width: parent.width
            direction: Tk.Flex.Column
            gap: Tk.Theme.space.sm

            Tk.EmptyState {
                visible: panel.gpus.length === 0
                iconName: "thermometer"
                title: Facade.hardwareAvailable ? qsTr("No graphics device")
                                                : qsTr("Reading hardware…")
                text: Facade.hardwareAvailable
                      ? qsTr("This machine exposes no supported GPU counters. Other sensors are in the Sensors panel.")
                      : ""
            }

            Repeater {
                model: panel.gpus
                delegate: Parts.GpuCard {
                    required property var modelData
                    width: parent.width
                    gpu: modelData
                }
            }
        }
    }
}
