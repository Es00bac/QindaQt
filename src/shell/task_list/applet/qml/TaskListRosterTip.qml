// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// On-demand tooltip for a roster plate or member icon.
//
// AGENT-CONTRACT (ADR-0396): a Popup.Window keeps its own window and GL
// context for as long as the Popup object exists, so the tooltip is created
// when first wanted and destroyed after it closes; an idle roster owns no
// popup window. It opens beside the item (to the right of a vertical rail,
// below a horizontal bar), never over it.
Item {
    id: root

    required property Item target
    property bool vertical: true
    property bool wanted: false
    property string text: ""

    // Held from the first want until the tooltip has closed and is no longer
    // wanted. State rather than a binding on the loaded item, which would loop.
    property bool loaded: false
    onWantedChanged: {
        if (wanted)
            loaded = true
        else if (!(loader.item as T.ToolTip)?.visible)
            release.restart()
    }
    Timer {
        id: release
        interval: 0
        onTriggered: if (!root.wanted) root.loaded = false
    }
    Loader {
        id: loader
        active: root.loaded
        sourceComponent: C.ToolTip {
            objectName: "taskListRosterTooltip"
            parent: root.target
            text: root.text
            delay: Tokens.motion.short
            popupType: T.Popup.Window
            x: root.vertical ? root.target.width + 6
                             : Math.round((root.target.width - width) / 2)
            y: root.vertical ? Math.round((root.target.height - height) / 2)
                             : root.target.height + 6
            Component.onCompleted: visible = Qt.binding(() => root.wanted)
            onClosed: release.restart()
        }
    }
}
