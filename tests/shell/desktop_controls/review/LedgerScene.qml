// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0
import "../../../../src/shell/qml" as Shell

// A 1280 x 28 top panel assembled from the real plate components: the panel
// plate, the zone seams, rest/hover/chosen chip plates and the tape clock.
// `plate: false` assembles the pre-plate look of the same panel instead.
Item {
    id: root
    width: 1280
    height: 28
    property bool plate: true
    readonly property alias chosenChip: chosen
    readonly property alias restChip: rest
    readonly property color panelFill: plate ? Tokens.bg.raised : Tokens.bg.base
    readonly property color chosenFill: Tokens.bg.highest
    readonly property color accent: Tokens.accent.default

    Rectangle {
        visible: !root.plate
        anchors.fill: parent
        color: Tokens.bg.base
    }
    Loader {
        active: root.plate
        anchors.fill: parent
        sourceComponent: Shell.PanelPlate { edge: "top" }
    }

    Row {
        id: startRow
        x: 10
        y: 2
        spacing: 4
        ReviewChip { id: rest; plate: root.plate }
        ReviewChip { label: "QindaStudio"; plate: root.plate }
        ReviewChip { label: "File"; plate: root.plate }
        ReviewChip { label: "Edit"; plate: root.plate; hovered: true }
        ReviewChip { label: "View"; plate: root.plate }
        ReviewChip { label: "Window"; plate: root.plate }
        ReviewChip { id: chosen; label: "Help"; plate: root.plate; chosen: true }
    }
    Row {
        id: centerRow
        x: Math.round((root.width - width) / 2)
        y: 2
        spacing: 4
        ReviewChip { label: "Terminal"; plate: root.plate }
        ReviewChip { label: "Mail"; plate: root.plate }
        ReviewChip { label: "Notes"; plate: root.plate }
    }
    Row {
        id: endRow
        x: root.width - width - 10
        y: 2
        spacing: 4
        ReviewChip { plate: root.plate }
        ReviewChip { plate: root.plate }
        ReviewChip { plate: root.plate }
        ReviewChip { plate: root.plate }
        Item {
            width: tape.implicitWidth
            height: 24
            Shell.ClockTape { id: tape; anchors.centerIn: parent; dateText: "SUN 15 NOV"; timeText: "11:40" }
        }
    }
    Loader {
        active: root.plate
        anchors.fill: parent
        sourceComponent: Shell.PanelPlateSeams {
            horizontal: true
            startSeam: true
            endSeam: true
            startPosition: startRow.x + startRow.width
            endPosition: endRow.x - 7
        }
    }
}
