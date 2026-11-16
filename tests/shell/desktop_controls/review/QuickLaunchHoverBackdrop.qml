// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0

// The panel behind a quick-launch strip in tst_quick_launch_hover: the real
// PanelPlate for plate themes, the round material otherwise. It also stands
// in for PanelContent's published facts (`panel.edge`, `plateMode`,
// `materialTranslucent`).
Item {
    id: panel

    property bool plate: false
    property string edge: "left"
    readonly property bool plateMode: plate
    property var panel: ({edge: edge})
    readonly property bool materialTranslucent: false

    Loader {
        anchors.fill: parent
        active: panel.plate
        source: Qt.resolvedUrl("../../../../src/shell/qml/PanelPlate.qml")
        onLoaded: item.edge = Qt.binding(() => panel.edge)
    }
    Rectangle {
        visible: !panel.plate
        anchors.fill: parent
        color: Tokens.bg.base
        Rectangle {
            readonly property bool horizontalEdge: panel.edge === "top" || panel.edge === "bottom"
            color: Tokens.outline.divider
            width: horizontalEdge ? parent.width : 1
            height: horizontalEdge ? 1 : parent.height
            x: panel.edge === "left" ? parent.width - 1 : 0
            y: panel.edge === "top" ? parent.height - 1 : 0
        }
    }
}
