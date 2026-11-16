// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor

// One hwmon sensor: its name, its reading as number / gauge / trend graph
// (the reader's per-sensor choice), a hide button, and a popover for the
// display choice and the warning/critical thresholds. A threshold level
// (from the sampler's hwmon max/crit, or the reader's own) overrides the
// magnitude colour so a hot sensor is red whatever the ramp says.
Rectangle {
    id: card

    property var sensor: ({})
    readonly property var info: { Prefs.revision; return Sensors.describe(card.sensor) }
    readonly property string scope: "sensor:" + card.sensor.id
    readonly property string channel: "sensor:" + card.sensor.id
    readonly property string kind: card.sensor.kind
    readonly property bool temperature: card.kind === "temperature"
    readonly property real peak: {
        History.revision
        const p = History.peak(card.channel, 900)
        return Facade.known(p) ? p : 0
    }
    // Gauge span in the sensor's NATIVE unit; thresholds and ramps are
    // native too, only the printed text is converted.
    readonly property real spanTo: card.temperature
        ? (Facade.known(card.info.crit) ? card.info.crit : 100)
        : Math.max(card.kind === "fan" ? 2000 : card.kind === "voltage" ? 5 : 10,
                   card.peak * 1.25)
    readonly property string unitPref: { Prefs.revision; return Prefs.value("global", "unit") }

    implicitWidth: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12)
    implicitHeight: body.implicitHeight + Tk.Theme.space.sm * 2
    radius: Tk.Theme.radius.sm
    color: Tk.Theme.color.surface
    border.width: 1
    border.color: card.info.level === 2 ? Tk.Theme.color.danger
                : card.info.level === 1 ? Tk.Theme.color.warning : Tk.Theme.color.divider

    Tk.Flex {
        id: body
        anchors.fill: parent
        anchors.margins: Tk.Theme.space.sm
        direction: Tk.Flex.Column
        gap: Tk.Theme.space.xs

        Tk.Flex {
            align: Tk.Flex.Center
            gap: Tk.Theme.space.xs
            Tk.Caption {
                Tk.Flex.grow: 1
                Tk.Flex.minWidth: 0
                text: card.sensor.name
                elide: Text.ElideRight
                color: Tk.Theme.color.textMuted
            }
            Tk.IconButton {
                objectName: "sensorOptions"
                iconName: "sliders-horizontal"
                small: true
                tooltip: qsTr("Sensor options")
                onClicked: options.opened ? options.close() : options.open()
            }
            Tk.IconButton {
                objectName: "sensorHide"
                iconName: "eye-off"
                small: true
                tooltip: qsTr("Hide this sensor")
                onClicked: Prefs.setValue(card.scope, "visible", false)
            }
        }

        // Number or gauge: ValueDisplay with the caller-owned mode.
        ValueDisplay {
            visible: card.info.display !== "trend"
            Tk.Flex.alignSelf: Tk.Flex.Center
            mode: card.info.display === "gauge" ? "gauge" : "readout"
            value: Facade.known(card.sensor.value) ? card.sensor.value : NaN
            text: card.info.text
            from: card.temperature ? 20 : 0
            to: card.spanTo
            ramp: card.temperature ? Tk.Theme.ramp.thermal : Tk.Theme.ramp.load
            hasAccent: card.info.level > 0
            accent: card.info.level === 2 ? Tk.Theme.color.danger : Tk.Theme.color.warning
        }

        Chart {
            objectName: "sensorTrend"
            visible: card.info.display === "trend"
            scope: "sensors.trace"
            kind: "value"
            implicitHeight: (Tk.Theme.size.graphMinHeight * Tk.Theme.font.body / 12) * 1.4
            channels: [card.channel]
            labels: [card.info.shownUnit]
            colors: [card.info.level === 2 ? Tk.Theme.color.danger
                   : card.info.level === 1 ? Tk.Theme.color.warning
                   : (card.temperature ? Tk.Theme.ramp.thermal.forValue(
                                             Facade.known(card.sensor.value) ? card.sensor.value : 0, 20, card.spanTo)
                                       : Tk.Theme.color.accent)]
            formatter: function(v) {
                return Facade.known(v)
                    ? Facade.number(Sensors.displayValue(v, card.sensor.unit, card.unitPref),
                                    card.kind === "fan" ? 0 : 1) + " " + card.info.shownUnit
                    : Facade.unavailable()
            }
        }

        Tk.Caption {
            visible: Facade.known(card.info.warn) || Facade.known(card.info.crit)
            Tk.Flex.shrink: 1
            Tk.Flex.minWidth: 0
            elide: Text.ElideRight
            color: Tk.Theme.color.textDisabled
            text: {
                const parts = []
                if (Facade.known(card.info.warn)) {
                    parts.push(qsTr("warn %1").arg(Facade.number(
                        Sensors.displayValue(card.info.warn, card.sensor.unit, card.unitPref), 0)))
                }
                if (Facade.known(card.info.crit)) {
                    parts.push(qsTr("crit %1").arg(Facade.number(
                        Sensors.displayValue(card.info.crit, card.sensor.unit, card.unitPref), 0)))
                }
                return parts.join(" · ") + " " + card.info.shownUnit
            }
        }
    }

    Tk.Popover {
        id: options
        objectName: "sensorOptionsPopover"
        anchorItem: card
        placement: "bottom"
        Tk.Flex {
            width: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 1.25
            direction: Tk.Flex.Column
            gap: Tk.Theme.space.sm
            Tk.SectionHeader { title: card.sensor.name }
            DisplayChoice { scope: card.scope; title: qsTr("Show as") }
            Tk.Caption { text: qsTr("Warning above (%1)").arg(card.info.shownUnit) }
            Tk.NumberField {
                objectName: "warnField"
                small: true
                decimals: 0
                // Thresholds are edited in the display unit and stored native.
                value: Facade.known(card.info.warn)
                       ? Sensors.displayValue(card.info.warn, card.sensor.unit, card.unitPref) : 0
                onValueModified: function(v) {
                    Prefs.setValue(card.scope, "warn", card.sensor.unit === "C" && card.unitPref === "F"
                                   ? (v - 32) * 5 / 9 : v)
                }
            }
            Tk.Caption { text: qsTr("Critical above (%1)").arg(card.info.shownUnit) }
            Tk.NumberField {
                objectName: "critField"
                small: true
                decimals: 0
                value: Facade.known(card.info.crit)
                       ? Sensors.displayValue(card.info.crit, card.sensor.unit, card.unitPref) : 0
                onValueModified: function(v) {
                    Prefs.setValue(card.scope, "crit", card.sensor.unit === "C" && card.unitPref === "F"
                                   ? (v - 32) * 5 / 9 : v)
                }
            }
            Tk.Button {
                text: qsTr("Use the device's own limits")
                small: true
                onClicked: {
                    Prefs.clearValue(card.scope, "warn")
                    Prefs.clearValue(card.scope, "crit")
                }
            }
        }
    }
}
