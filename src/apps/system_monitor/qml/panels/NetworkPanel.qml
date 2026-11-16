// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk
import QindaQt.SystemMonitor
import "../parts" as Parts

// Network: received and sent on one shared scale so the two directions are
// directly comparable -- which is the whole question when something is
// saturating a link. Graph style, window and scale are the reader's choice.
Parts.MonitorPanel {
    id: panel

    property var snapshot: Monitor.snapshot
    readonly property var interfaces: snapshot.network !== undefined ? snapshot.network : []
    property string selected: ""

    readonly property var current: {
        for (let i = 0; i < panel.interfaces.length; ++i) {
            if (panel.interfaces[i].name === panel.selected) {
                return panel.interfaces[i]
            }
        }
        // AGENT-NOTE: never default to the first interface -- that is `lo`
        // on every Linux machine, and a monitor that opens on the loopback
        // counter answers a question nobody asked. Pick the one that has
        // actually carried the most traffic.
        let best = ({})
        let bestBytes = -1
        for (let j = 0; j < panel.interfaces.length; ++j) {
            const candidate = panel.interfaces[j]
            if (candidate.name === "lo") {
                continue
            }
            const carried = (Facade.known(candidate.rxBytes) ? candidate.rxBytes : 0)
                          + (Facade.known(candidate.txBytes) ? candidate.txBytes : 0)
            if (carried > bestBytes) {
                bestBytes = carried
                best = candidate
            }
        }
        if (best.name !== undefined) {
            return best
        }
        return panel.interfaces.length > 0 ? panel.interfaces[0] : ({})
    }

    panelId: "network"
    title: qsTr("Network")
    iconName: "network"
    summary: "▼ " + Facade.rate(panel.current.rxRate)
             + "   ▲ " + Facade.rate(panel.current.txRate)

    settings: Parts.ChartSettings {
        scope: "network.trace"
        kind: "rate"
        title: qsTr("Network graph")
        styles: ["mirrored", "line", "area", "stacked", "bars", "step"]
    }

    controls: Tk.ComboBox {
        objectName: "interfaceSelector"
        small: true
        implicitWidth: (Tk.Theme.size.panelMinWidth * Tk.Theme.font.body / 12) * 0.55
        model: {
            const names = []
            for (let i = 0; i < panel.interfaces.length; ++i) {
                names.push(panel.interfaces[i].name)
            }
            return names
        }
        currentIndex: Math.max(0, model.indexOf(panel.current.name))
        tooltip: qsTr("Interface to watch")
        onActivated: function(index) { panel.selected = model[index] }
    }

    Tk.Flex {
        anchors.fill: parent
        direction: Tk.Flex.Column
        gap: Tk.Theme.space.sm

        // AGENT-NOTE: the default style is `mirrored` -- received above the
        // centre line, sent below, on ONE shared scale, because a 1 KiB/s
        // upload must not look as large as a 100 MiB/s download. Every other
        // style plots both channels too; `stacked` is valid (rx + tx is the
        // link's total traffic).
        Parts.Chart {
            objectName: "networkTrace"
            scope: "network.trace"
            kind: "rate"
            Tk.Flex.grow: 1
            Tk.Flex.basis: 0
            Tk.Flex.minHeight: (Tk.Theme.size.graphMinHeight * Tk.Theme.font.body / 12) * 1.5
            autoFloor: 65536
            channels: ["net." + panel.current.name + ".rx", "net." + panel.current.name + ".tx"]
            labels: [qsTr("Received"), qsTr("Sent")]
            colors: [Tk.Theme.ramp.network.forValue(60, 0, 100), Tk.Theme.color.warning]
        }

        Tk.Flex {
            gap: Tk.Theme.space.lg
            wrap: Tk.Flex.Wrap

            Parts.Readout {
                label: qsTr("Download")
                value: Facade.rate(panel.current.rxRate)
                emphasis: true
            }
            Parts.Readout {
                label: qsTr("Upload")
                value: Facade.rate(panel.current.txRate)
                emphasis: true
            }
            Parts.Readout {
                label: qsTr("Received")
                value: Facade.bytes(panel.current.rxBytes)
            }
            Parts.Readout {
                label: qsTr("Sent")
                value: Facade.bytes(panel.current.txBytes)
            }
        }
    }
}
