// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0
import "../../../../src/shell/qml" as Shell
import "../../../../src/shell/desktop_controls/qml" as DesktopControls

// A 48 x 720 left panel from the real plate components, with the real
// WorkspaceRungs ladder at its foot over a fake workspace facade.
Item {
    id: root
    width: 48
    height: 720
    property bool plate: true

    Rectangle {
        visible: !root.plate
        anchors.fill: parent
        color: Tokens.bg.base
    }
    Loader {
        active: root.plate
        anchors.fill: parent
        sourceComponent: Shell.PanelPlate { edge: "left" }
    }

    Column {
        id: startColumn
        x: 2
        y: 10
        spacing: 4
        ReviewChip { width: 44; height: 32; plate: root.plate }
        ReviewChip { width: 44; height: 32; plate: root.plate }
        ReviewChip { width: 44; height: 32; plate: root.plate; hovered: true }
        ReviewChip { width: 44; height: 32; plate: root.plate }
    }
    Column {
        id: centerColumn
        x: 2
        y: startColumn.y + startColumn.height + 7 + 12
        spacing: 4
        ReviewChip { width: 44; height: 32; plate: root.plate }
        ReviewChip { width: 44; height: 32; plate: root.plate; chosen: true }
        ReviewChip { width: 44; height: 32; plate: root.plate }
        ReviewChip { width: 44; height: 32; plate: root.plate }
        ReviewChip { width: 44; height: 32; plate: root.plate }
    }
    DesktopControls.WorkspaceRungs {
        id: rungs
        x: 2
        width: 44
        height: implicitHeight
        y: root.height - height - 10
        vertical: true
        access: FakeWorkspaces {}
    }
    Loader {
        active: root.plate
        anchors.fill: parent
        sourceComponent: Shell.PanelPlateSeams {
            horizontal: false
            startSeam: true
            endSeam: true
            startPosition: startColumn.y + startColumn.height
            endPosition: rungs.y - 7 - 2
        }
    }
}
