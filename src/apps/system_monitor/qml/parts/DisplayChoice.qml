// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor

// One row of a settings popover: how a single reading is displayed. Offers
// exactly the choices Prefs allows for the scope (readout, bar, gauge,
// sparkline; sensors add a trend graph instead of a sparkline).
Tk.Flex {
    id: choice

    property string scope: ""
    property string title: qsTr("Show as")

    readonly property var names: ({
        readout: qsTr("Number"), bar: qsTr("Bar"), gauge: qsTr("Gauge"),
        spark: qsTr("Sparkline"), trend: qsTr("Trend graph") })
    readonly property var values: { Prefs.revision; return Prefs.choices(choice.scope, "display") }
    readonly property string current: { Prefs.revision; return Prefs.options(choice.scope).display }

    direction: Tk.Flex.Column
    gap: Tk.Theme.space.xs

    Tk.Caption { text: choice.title }
    Tk.ComboBox {
        id: box
        objectName: "displayChoice"
        small: true
        model: choice.values.map(v => choice.names[v])
        onActivated: function(index) { Prefs.setValue(choice.scope, "display", choice.values[index]) }
    }
    Binding {
        target: box
        property: "currentIndex"
        value: Math.max(0, choice.values.indexOf(choice.current))
    }
}
