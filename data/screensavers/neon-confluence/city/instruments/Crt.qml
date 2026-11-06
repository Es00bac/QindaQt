// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    required property var values
    property color ink: "#b8c294"
    property string station: "LOCAL"
    readonly property bool board: width/height>3
    Rectangle { anchors.fill: parent; color: "#061008"; opacity: 0.52 }
    Item { anchors.fill: parent; anchors.margins: root.board ? 14 : 10
        Status { id: status; width: parent.width; values: root.values; ink: root.ink; title: "SERVICE / "+root.station; pointSize: root.board ? 24 : 13 }
        Primary { id: primary; y: status.height+5; width: parent.width; height: root.board ? 92 : 59; values: root.values; ink: root.ink; board: root.board }
        History { y: primary.y+primary.height+3; width: parent.width; height: Math.max(14,root.height-footer.height-primary.height-status.height-35); values: root.values; ink: root.ink; visible: !root.board }
        Footer { id: footer; anchors.bottom: parent.bottom; width: parent.width; values: root.values; ink: root.ink; board: root.board }
    }
    Repeater { model: Math.floor(root.height/5)
        Rectangle { required property int index; y: index*5; width: root.width; height: 1; color: "#020604"; opacity: 0.07 }
    }
}
