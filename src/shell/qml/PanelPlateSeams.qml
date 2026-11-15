// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// AGENT-NOTE: the zone seams of a plate panel (ADR-0455): a hairline with
// three stitches, perpendicular to the panel's main axis, drawn where the start
// zone ends and where the end zone begins. PanelContent decides which seams
// exist and reserves their width in its zone budget; this item only places
// them and takes no input.
Item {
    id: root
    objectName: "panelPlateSeams"

    property bool horizontal: true
    property bool startSeam: false
    property bool endSeam: false
    // Main-axis start (panel coordinates) of the 7 px band each seam owns.
    property real startPosition: 0
    property real endPosition: 0
    readonly property real seamExtent: 7
    readonly property real crossInset: 6
    readonly property color seamColor: Qt.alpha(Tokens.fg.default, 0.35)

    C.StitchSeam {
        objectName: "panelSeamStart"
        visible: root.startSeam
        orientation: root.horizontal ? Qt.Vertical : Qt.Horizontal
        stitches: 3
        color: root.seamColor
        x: root.horizontal ? root.startPosition : root.crossInset
        y: root.horizontal ? root.crossInset : root.startPosition
        width: root.horizontal ? root.seamExtent : Math.max(0, root.width - root.crossInset * 2)
        height: root.horizontal ? Math.max(0, root.height - root.crossInset * 2) : root.seamExtent
    }
    C.StitchSeam {
        objectName: "panelSeamEnd"
        visible: root.endSeam
        orientation: root.horizontal ? Qt.Vertical : Qt.Horizontal
        stitches: 3
        color: root.seamColor
        x: root.horizontal ? root.endPosition : root.crossInset
        y: root.horizontal ? root.crossInset : root.endPosition
        width: root.horizontal ? root.seamExtent : Math.max(0, root.width - root.crossInset * 2)
        height: root.horizontal ? Math.max(0, root.height - root.crossInset * 2) : root.seamExtent
    }
}
