// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: Urushi Lacquer Inlay zone dividers (ADR-0465): tapering gold
// filigree hairlines with a centered diamond knot between panel zones.
Item {
    id: root
    objectName: "panelInlaySeams"

    property bool horizontal: true
    property bool startSeam: false
    property bool endSeam: false
    property real startPosition: 0
    property real endPosition: 0
    readonly property real seamExtent: 7
    readonly property real crossInset: 7
    readonly property color seamColor: Tokens.ready
        ? Qt.alpha(Tokens.accent.default, 0.52) : "#E8B85A"

    C.InlayDivider {
        objectName: "panelInlaySeamStart"
        visible: root.startSeam
        orientation: root.horizontal ? Qt.Vertical : Qt.Horizontal
        color: root.seamColor
        knot: true
        x: root.horizontal ? root.startPosition : root.crossInset
        y: root.horizontal ? root.crossInset : root.startPosition
        width: root.horizontal ? root.seamExtent : Math.max(0, root.width - root.crossInset * 2)
        height: root.horizontal ? Math.max(0, root.height - root.crossInset * 2) : root.seamExtent
    }
    C.InlayDivider {
        objectName: "panelInlaySeamEnd"
        visible: root.endSeam
        orientation: root.horizontal ? Qt.Vertical : Qt.Horizontal
        color: root.seamColor
        knot: true
        x: root.horizontal ? root.endPosition : root.crossInset
        y: root.horizontal ? root.crossInset : root.endPosition
        width: root.horizontal ? root.seamExtent : Math.max(0, root.width - root.crossInset * 2)
        height: root.horizontal ? Math.max(0, root.height - root.crossInset * 2) : root.seamExtent
    }
}
