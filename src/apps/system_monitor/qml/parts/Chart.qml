// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor

// AGENT-CONTRACT: the one time-series graph of the monitor. Every trace in
// every panel is a Chart; none keeps sample arrays. Data comes from History
// (C++ ring buffers), the style/window/grid/scale/legend/smoothing choices
// from Prefs under `scope` (ADR-0449), and drawing from ChartItem. A Chart
// with an empty `scope` is compact (sparkline use): fixed area style, no
// grid, no legend, no scale label, never user-configurable.
//
// `kind` picks the scale label: "percent", "rate" (bytes/s) or "value"
// (formatter supplied by the caller).
Item {
    id: chart

    property string scope: ""
    property var channels: []
    property var labels: []
    property var colors: []
    property var gradient: []
    // A Tk.Theme ramp: when set, series 0 is coloured by magnitude (its
    // colours sampled bottom to top) instead of by `colors[0]`.
    property var ramp: null
    readonly property var rampStops: {
        const out = []
        if (chart.ramp === null) {
            return chart.gradient
        }
        for (let i = 0; i <= 6; ++i) {
            out.push(chart.ramp.forValue(i * 100 / 6, 0, 100))
        }
        return out
    }
    property string kind: "percent"
    property var formatter: null
    property real fixedMax: 100
    property real autoFloor: 0
    property int compactWindow: 60
    readonly property bool compact: chart.scope.length === 0
    readonly property alias plot: item

    // `Prefs.revision` is read so the binding re-evaluates on any change.
    readonly property var effective: {
        if (chart.compact) {
            return ({ style: "area", window: chart.compactWindow, grid: false,
                      scale: chart.kind === "percent" ? "fixed" : "auto",
                      legend: false, smooth: false })
        }
        Prefs.revision
        return Prefs.options(chart.scope)
    }

    function format(value) {
        if (chart.formatter !== null) {
            return chart.formatter(value)
        }
        return chart.kind === "rate" ? Facade.rate(value)
             : chart.kind === "percent" ? Facade.percent(value, 0)
             : Facade.number(value, 1)
    }

    implicitWidth: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12)
    implicitHeight: (Tk.Theme.size.graphMinHeight * Tk.Theme.font.body / 12)
    clip: true
    Accessible.role: Accessible.Graphic
    Accessible.name: chart.labels.length > 0 ? chart.labels.join(", ") : chart.scope

    ChartItem {
        id: item
        objectName: "chartItem"
        anchors.fill: parent
        store: History
        channels: chart.channels
        colors: chart.colors
        gradient: chart.rampStops
        style: chart.effective.style
        windowSeconds: chart.effective.window
        grid: chart.effective.grid
        scale: chart.effective.scale
        smooth: chart.effective.smooth
        fixedMax: chart.fixedMax
        autoFloor: chart.autoFloor
        gridColor: Tk.Theme.color.divider
        baselineColor: Tk.Theme.color.border
    }

    Tk.Caption {
        objectName: "chartScale"
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 2
        visible: !chart.compact && item.hasData
        text: chart.format(item.scaleMax)
              + (chart.effective.scale === "log" ? qsTr(" (log)") : "")
        color: Tk.Theme.color.textDisabled
    }

    Tk.Caption {
        anchors.centerIn: parent
        visible: !chart.compact && !item.hasData
        text: qsTr("No data yet")
        color: Tk.Theme.color.textDisabled
    }

    // Legend: wraps inside 70% of the width, so it can never push the plot
    // off a narrow panel.
    Flow {
        objectName: "chartLegend"
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 2
        width: Math.min(implicitWidth, chart.width * 0.7)
        spacing: Tk.Theme.space.sm
        layoutDirection: Qt.RightToLeft
        visible: !chart.compact && chart.effective.legend === true
        Repeater {
            model: chart.labels.length
            delegate: Row {
                id: entry
                required property int index
                spacing: 3
                Rectangle {
                    width: Math.round(8 * Tk.Theme.font.body / 12)
                    height: Math.round(8 * Tk.Theme.font.body / 12)
                    radius: Math.round(4 * Tk.Theme.font.body / 12)
                    anchors.verticalCenter: parent.verticalCenter
                    color: chart.colors.length > 0
                           ? chart.colors[entry.index % chart.colors.length]
                           : Tk.Theme.color.accent
                }
                Tk.Caption {
                    text: {
                        History.revision
                        return chart.labels[entry.index] + " "
                               + chart.format(History.last(chart.channels[entry.index]))
                    }
                    color: Tk.Theme.color.textMuted
                }
            }
        }
    }
}
