// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor
import "../parts" as Parts

// Every hwmon/thermal sensor the sampler exposes, grouped by chip/device.
// Per sensor: show/hide, number / gauge / trend graph, thresholds (default:
// the driver's own max/crit) that colour it. Unit preference and the trend
// graph's style are in the panel's settings popover.
Parts.MonitorPanel {
    id: panel

    readonly property var sensors: Facade.hardware.sensors !== undefined ? Facade.hardware.sensors : []
    // AGENT-GUARD: `groups` is rebuilt ONLY when the set of sensors changes,
    // never per hardware tick. A Repeater whose model array is replaced
    // destroys every delegate, which would close an open options popover and
    // reset a half-edited threshold every two seconds. Live values reach the
    // cards through `byId` instead, which updates bindings in place.
    property var groups: []
    property string structureKey: ""
    readonly property var byId: {
        const out = {}
        for (let i = 0; i < panel.sensors.length; ++i) {
            out[panel.sensors[i].id] = panel.sensors[i]
        }
        return out
    }
    function refreshStructure() {
        const key = panel.sensors.map(s => s.id + "|" + s.name + "|" + s.chip).join(",")
        if (key !== panel.structureKey) {
            panel.structureKey = key
            panel.groups = Sensors.groups(panel.sensors)
        }
    }
    onSensorsChanged: panel.refreshStructure()
    Component.onCompleted: panel.refreshStructure()
    readonly property real cardMin: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 1.1
    // Columns follow the width; a 720p dock gets one or two, a 4K one up to six.
    readonly property int columnCount:
        Math.max(1, Math.min(6, Math.floor(panel.width / panel.cardMin)))

    // Counted from Prefs so the summary and "N hidden" follow the toggles.
    readonly property int hiddenCount: {
        Prefs.revision
        let n = 0
        for (let i = 0; i < panel.sensors.length; ++i) {
            if (Prefs.value("sensor:" + panel.sensors[i].id, "visible") === false) {
                ++n
            }
        }
        return n
    }

    panelId: "sensors"
    title: qsTr("Sensors")
    iconName: "thermometer"
    summary: qsTr("%1 sensors").arg(panel.sensors.length - panel.hiddenCount)

    function showAll() {
        for (let i = 0; i < panel.sensors.length; ++i) {
            Prefs.clearValue("sensor:" + panel.sensors[i].id, "visible")
        }
    }

    settings: [
        Tk.Flex {
            direction: Tk.Flex.Column
            gap: Tk.Theme.space.xs
            Tk.Caption { text: qsTr("Temperature unit") }
            Tk.Segmented {
                id: unitChoice
                objectName: "unitChoice"
                small: true
                stretch: true
                model: ["°C", "°F"]
                onActivated: function(index) { Prefs.setValue("global", "unit", index === 1 ? "F" : "C") }
            }
            Binding {
                target: unitChoice
                property: "currentIndex"
                value: { Prefs.revision; return Prefs.value("global", "unit") === "F" ? 1 : 0 }
            }
        },
        Parts.ChartSettings {
            scope: "sensors.trace"
            kind: "value"
            title: qsTr("Trend graphs")
            styles: ["line", "area", "bars", "step"]
        },
        Tk.Button {
            visible: panel.hiddenCount > 0
            text: qsTr("Show %1 hidden sensors").arg(panel.hiddenCount)
            small: true
            onClicked: panel.showAll()
        }
    ]

    Tk.Scroll {
        anchors.fill: parent

        Tk.Flex {
            width: parent.width
            direction: Tk.Flex.Column
            gap: Tk.Theme.space.sm

            Tk.EmptyState {
                visible: panel.sensors.length === 0
                iconName: "thermometer"
                title: Facade.hardwareAvailable ? qsTr("No sensors") : qsTr("Reading sensors…")
                text: Facade.hardwareAvailable
                      ? qsTr("This machine exposes no hwmon or thermal sensors.") : ""
            }

            Repeater {
                model: panel.groups
                delegate: Tk.Flex {
                    id: group
                    required property var modelData
                    // Same rule as `groups`: replaced only when membership
                    // changes, so changing a sensor's display keeps its card.
                    property var shown: []
                    property string shownKey: ""
                    function recompute() {
                        const list = group.modelData.sensors.filter(
                            s => Prefs.value("sensor:" + s.id, "visible") !== false)
                        const key = list.map(s => s.id).join("|")
                        if (key !== group.shownKey) {
                            group.shownKey = key
                            group.shown = list
                        }
                    }
                    Component.onCompleted: group.recompute()
                    Connections {
                        target: Prefs
                        function onChanged() { group.recompute() }
                    }
                    width: parent.width
                    direction: Tk.Flex.Column
                    gap: Tk.Theme.space.xs
                    visible: group.shown.length > 0

                    Tk.SectionHeader {
                        title: group.modelData.title
                        count: group.shown.length + ""
                    }
                    Tk.Grid {
                        width: parent.width
                        columns: {
                            const spec = []
                            for (let i = 0; i < panel.columnCount; ++i) {
                                spec.push("1fr")
                            }
                            return spec.join(" ")
                        }
                        columnGap: Tk.Theme.space.sm
                        rowGap: Tk.Theme.space.sm
                        Repeater {
                            model: group.shown
                            delegate: Parts.SensorCard {
                                required property var modelData
                                sensor: panel.byId[modelData.id] !== undefined
                                        ? panel.byId[modelData.id] : modelData
                            }
                        }
                    }
                }
            }

            Tk.Button {
                visible: panel.hiddenCount > 0
                text: qsTr("%1 hidden — show all").arg(panel.hiddenCount)
                small: true
                onClicked: panel.showAll()
            }
        }
    }
}
