// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0

// Kinetica graphic-press applet highlight chip (ADR-0466).
Item {
    id: root

    property bool active: false
    property bool hovered: false
    property string edge: "top"

    readonly property bool dark: Tokens.ready
        ? ((0.2126 * Tokens.bg.base.r + 0.7152 * Tokens.bg.base.g + 0.0722 * Tokens.bg.base.b) < 0.45)
        : true
    readonly property color beacon: dark ? "#CEFF3A" : "#C9163E"
    readonly property color inkCol: Tokens.ready ? Tokens.outline.divider : (dark ? "#6E82FF" : "#182A96")

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        visible: root.active || root.hovered
        radius: 4
        color: root.active
            ? Qt.alpha(root.beacon, root.dark ? 0.18 : 0.14)
            : Qt.alpha(root.inkCol, root.dark ? 0.22 : 0.12)
        border.width: root.active ? 1.8 : 1.2
        border.color: root.active ? root.beacon : root.inkCol
    }
}
