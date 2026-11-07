// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor

// The body of a panel's settings popover for ONE chart scope: style, history
// window, scale, grid, legend, smoothing. Writes straight to Prefs (which
// validates and persists); reads the effective options back, so the controls
// always show what the graph is actually doing.
Tk.Flex {
    id: settings

    property string scope: ""
    // "percent": scale offers Auto / Fixed 0-100%; "rate": Auto / Log;
    // anything else: Auto only.
    property string kind: "percent"
    // Styles this graph can honestly draw. `stacked` needs additive series;
    // `mirrored` needs exactly two.
    property var styles: ["line", "area", "bars", "step"]
    property string title: ""

    readonly property var opts: { Prefs.revision; return Prefs.options(settings.scope) }
    readonly property var styleNames: ({
        line: qsTr("Line"), area: qsTr("Filled area"), stacked: qsTr("Stacked area"),
        bars: qsTr("Bars"), step: qsTr("Step"), mirrored: qsTr("Mirrored") })
    readonly property var windows: [30, 60, 300, 900]
    readonly property var scaleValues: settings.kind === "percent" ? ["auto", "fixed"]
                                     : settings.kind === "rate" ? ["auto", "log"] : ["auto"]

    direction: Tk.Flex.Column
    gap: Tk.Theme.space.sm

    Tk.SectionHeader { title: settings.title.length > 0 ? settings.title : qsTr("Graph") }

    Tk.Caption { text: qsTr("Style") }
    Tk.ComboBox {
        id: styleBox
        objectName: "styleChoice"
        small: true
        model: settings.styles.map(s => settings.styleNames[s])
        onActivated: function(index) { Prefs.setValue(settings.scope, "style", settings.styles[index]) }
    }

    Tk.Caption { text: qsTr("History") }
    Tk.Segmented {
        id: windowBox
        objectName: "windowChoice"
        small: true
        stretch: true
        model: [qsTr("30 s"), qsTr("1 min"), qsTr("5 min"), qsTr("15 min")]
        onActivated: function(index) { Prefs.setValue(settings.scope, "window", settings.windows[index]) }
    }

    Tk.Caption { text: qsTr("Scale"); visible: settings.scaleValues.length > 1 }
    Tk.Segmented {
        id: scaleBox
        objectName: "scaleChoice"
        small: true
        stretch: true
        visible: settings.scaleValues.length > 1
        model: settings.kind === "percent" ? [qsTr("Auto"), qsTr("Fixed 0–100%")]
                                           : [qsTr("Auto"), qsTr("Logarithmic")]
        onActivated: function(index) { Prefs.setValue(settings.scope, "scale", settings.scaleValues[index]) }
    }

    Tk.Switch {
        objectName: "gridSwitch"
        text: qsTr("Grid lines")
        small: true
        checked: settings.opts.grid
        onToggled: Prefs.setValue(settings.scope, "grid", checked)
    }
    Tk.Switch {
        objectName: "legendSwitch"
        text: qsTr("Legend")
        small: true
        checked: settings.opts.legend
        onToggled: Prefs.setValue(settings.scope, "legend", checked)
    }
    Tk.Switch {
        objectName: "smoothSwitch"
        text: qsTr("Smoothing")
        small: true
        checked: settings.opts.smooth
        onToggled: Prefs.setValue(settings.scope, "smooth", checked)
    }
    // AGENT-GUARD: a click assigns `currentIndex` imperatively and would
    // sever a plain binding, so "Reset this graph" would leave the controls
    // showing stale choices. Binding re-asserts the value on every change.
    Binding {
        target: styleBox
        property: "currentIndex"
        value: Math.max(0, settings.styles.indexOf(settings.opts.style))
    }
    Binding {
        target: windowBox
        property: "currentIndex"
        value: Math.max(0, settings.windows.indexOf(settings.opts.window))
    }
    Binding {
        target: scaleBox
        property: "currentIndex"
        value: Math.max(0, settings.scaleValues.indexOf(settings.opts.scale))
    }
    Tk.Button {
        text: qsTr("Reset this graph")
        small: true
        onClicked: Prefs.resetScope(settings.scope)
    }
}
