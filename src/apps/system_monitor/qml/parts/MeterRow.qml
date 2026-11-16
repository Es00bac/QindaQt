// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaTK as Tk

// One labelled bar: name, meter, figure. The row btop draws for a core, a
// filesystem or a sensor, with the figure taking the meter's own colour so
// the two never disagree.
Tk.Flex {
    id: row

    property string label: ""
    property string value: ""
    property real amount: 0
    property real from: 0
    property real to: 100
    property var ramp: null
    property int segments: 0
    // Authored at the toolkit's 12 px body; they grow with the text.
    property real labelWidth: Math.round(56 * Tk.Theme.font.body / 12)
    property real valueWidth: Math.round(64 * Tk.Theme.font.body / 12)
    property alias trailing: trailingHost.data

    align: Tk.Flex.Center
    gap: Tk.Theme.space.sm
    // Dense by default: a core list is read as a block, and the row
    // height is what decides whether the whole processor fits.
    implicitHeight: Tk.Theme.size.controlSm

    Tk.Mono {
        text: row.label
        width: row.labelWidth
        elide: Text.ElideRight
        color: Tk.Theme.color.textMuted
        // The label gives way before the meter or the figure do: a clipped
        // number is a wrong number, an elided name is only a short one.
        Tk.Flex.basis: row.labelWidth
        Tk.Flex.shrink: 1
        Tk.Flex.minWidth: 0
    }
    Tk.Meter {
        id: bar
        Tk.Flex.grow: 1
        Tk.Flex.minWidth: 24
        implicitHeight: Tk.Theme.size.meter
        value: row.amount
        from: row.from
        to: row.to
        ramp: row.ramp
        segments: row.segments
        radius: Tk.Theme.radius.xs
    }
    Tk.Mono {
        text: row.value
        width: row.valueWidth
        horizontalAlignment: Text.AlignRight
        color: row.ramp !== null ? bar.valueColor : Tk.Theme.color.text
        Tk.Flex.basis: row.valueWidth
        Tk.Flex.shrink: 0
    }
    Tk.Flex {
        id: trailingHost
        align: Tk.Flex.Center
        gap: Tk.Theme.space.xs
        visible: children.length > 0
        Tk.Flex.shrink: 0
    }
}
