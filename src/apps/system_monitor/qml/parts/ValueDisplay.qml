// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor

// AGENT-CONTRACT: one single reading shown in whichever of four ways the
// reader chose -- numeric readout, horizontal bar, radial gauge, or
// sparkline with the value. The choice is `Prefs` under `scope` (a value
// scope), or `mode` when the caller owns it (the Sensors panel keeps its
// own per-sensor choice). Magnitude colouring is identical in every mode:
// `accent` when the caller has a threshold level, else the `ramp`.
//
// An unknown reading (`known` false) shows a dash and an empty bar/arc --
// never a zero.
Item {
    id: display

    property string scope: ""
    property string mode: ""
    property string label: ""
    property real value: NaN
    property string text: ""
    property real from: 0
    property real to: 100
    property var ramp: null
    property bool hasAccent: false
    property color accent: Tk.Theme.color.accent
    // History channel for the sparkline mode.
    property string channel: ""
    property string sparkKind: "percent"
    property real labelWidth: -1

    readonly property bool known: Facade.known(display.value)
    readonly property string chosen: {
        if (display.mode.length > 0) {
            return display.mode
        }
        Prefs.revision
        const configured = Prefs.options(display.scope).display
        return configured === undefined ? "readout" : configured
    }
    // A "trend" choice (sensors) is drawn by the caller; here it degrades
    // to a sparkline so the component is never blank.
    readonly property string effectiveMode: display.chosen === "trend" ? "spark" : display.chosen
    readonly property real fraction:
        display.known && display.to > display.from
        ? Math.max(0, Math.min(1, (display.value - display.from) / (display.to - display.from))) : 0
    readonly property color valueColor: display.hasAccent ? display.accent
        : (display.ramp !== null && display.known
           ? display.ramp.forValue(display.value, display.from, display.to)
           : Tk.Theme.color.text)
    readonly property string shownText: display.known || display.text.length > 0
                                        ? display.text : Facade.unavailable()

    implicitWidth: loader.item !== null ? loader.item.implicitWidth : 0
    implicitHeight: loader.item !== null ? loader.item.implicitHeight : 0

    Loader {
        id: loader
        objectName: "valueDisplayBody"
        anchors.fill: parent
        sourceComponent: display.effectiveMode === "bar" ? barMode
                       : display.effectiveMode === "gauge" ? gaugeMode
                       : display.effectiveMode === "spark" ? sparkMode : readoutMode
    }

    Component {
        id: readoutMode
        Tk.Flex {
            direction: Tk.Flex.Column
            gap: 0
            implicitHeight: Tk.Theme.size.row * 1.6
            implicitWidth: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 0.4
            Tk.Caption {
                text: display.label
                visible: display.label.length > 0
                elide: Text.ElideRight
            }
            Tk.Mono {
                objectName: "readoutValue"
                text: display.shownText
                font.pixelSize: Tk.Theme.font.medium
                font.weight: Font.DemiBold
                color: display.valueColor
            }
        }
    }
    Component {
        id: barMode
        Tk.Flex {
            align: Tk.Flex.Center
            gap: Tk.Theme.space.sm
            implicitHeight: Tk.Theme.size.controlSm
            implicitWidth: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 0.8
            Tk.Mono {
                text: display.label
                visible: display.label.length > 0
                color: Tk.Theme.color.textMuted
                elide: Text.ElideRight
                Tk.Flex.shrink: 1
                Tk.Flex.minWidth: 0
                Tk.Flex.maxWidth: display.labelWidth > 0 ? display.labelWidth : (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 0.5
            }
            Tk.Meter {
                Tk.Flex.grow: 1
                Tk.Flex.minWidth: Tk.Theme.size.meter * 4
                implicitHeight: Tk.Theme.size.meter
                value: display.known ? display.value : display.from
                from: display.from
                to: display.to
                ramp: display.ramp
                radius: Tk.Theme.radius.xs
            }
            Tk.Mono {
                text: display.shownText
                color: display.valueColor
                horizontalAlignment: Text.AlignRight
                Tk.Flex.shrink: 0
            }
        }
    }
    Component {
        id: gaugeMode
        Item {
            implicitWidth: Tk.Theme.size.row * 3.2
            implicitHeight: Tk.Theme.size.row * 3.2 + (display.label.length > 0 ? Tk.Theme.size.row * 0.8 : 0)
            RingGauge {
                id: ring
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(parent.width, parent.height - (display.label.length > 0 ? Tk.Theme.size.row * 0.8 : 0))
                height: width
                fraction: display.fraction
                color: display.valueColor
                Tk.Mono {
                    anchors.centerIn: parent
                    width: parent.width
                    text: display.shownText
                    color: display.valueColor
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    font.pixelSize: Tk.Theme.font.small
                }
            }
            Tk.Caption {
                anchors.top: ring.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width
                visible: display.label.length > 0
                text: display.label
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
            }
        }
    }
    Component {
        id: sparkMode
        Tk.Flex {
            align: Tk.Flex.Center
            gap: Tk.Theme.space.sm
            implicitHeight: Tk.Theme.size.row * 1.5
            implicitWidth: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 0.8
            Tk.Mono {
                text: display.label
                visible: display.label.length > 0
                color: Tk.Theme.color.textMuted
                elide: Text.ElideRight
                Tk.Flex.shrink: 1
                Tk.Flex.minWidth: 0
            }
            Chart {
                Tk.Flex.grow: 1
                Tk.Flex.minWidth: Tk.Theme.size.meter * 4
                implicitHeight: Tk.Theme.size.row * 1.3
                channels: display.channel.length > 0 ? [display.channel] : []
                colors: [display.valueColor]
                kind: display.sparkKind
                fixedMax: display.to
                autoFloor: display.to
            }
            Tk.Mono {
                text: display.shownText
                color: display.valueColor
                horizontalAlignment: Text.AlignRight
                Tk.Flex.shrink: 0
            }
        }
    }
}
