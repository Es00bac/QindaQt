// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// AGENT-CONTRACT (ADR-0396): the one shared name-tab window of a quick-launch
// strip, created by QuickLaunchApplet when a pin is first pointed at and
// destroyed shortly after the pointer leaves, so an idle panel owns no extra
// window and a strip never owns one per pin.
//
// AGENT-GUARD: the window is non-focusing, non-grabbing (Qt.ToolTip, no
// Qt.Popup) and transparent for input, so it never steals the hover that
// keeps it open (the pointer travels from the pin onto the tab) and never
// blocks clicks on windows beneath it. It is a child of the panel window and
// moves nothing in it: the panel's exclusive zone and input mask are
// untouched.
//
// AGENT-NOTE: the window spans the whole strip along the panel and is as thick
// as the widest tab; the tab itself is a QuickLaunchTabBody that slides inside
// it. Sliding the body, not the window, keeps pin-to-pin movement off the
// compositor's popup repositioning. Everything outside the body is
// transparent. Placement is panel-relative (`transientParent` plus x/y), the
// same contract the shell's other panel popups use.
Window {
    id: root
    objectName: "quickLaunchNameTab"

    // The strip (QuickLaunchApplet) the tab belongs to.
    required property Item strip
    // The hovered tile; the tab is centred on it.
    property Item pin: null
    property bool shown: false
    property string edge: "left"
    property bool plateStyle: false
    property bool translucent: false
    property string label: ""
    property real slotExtent: 0
    property bool reducedMotion: false
    // Pin-to-pin slide, in ms; zero under reduced motion.
    readonly property int slideDuration: reducedMotion ? 0 : 80

    // The panel's divider line is 1 px; the tab covers it where it joins.
    readonly property real overlap: 1
    readonly property bool vertical: edge === "left" || edge === "right"
    readonly property real margin: vertical ? 8 : body.elideWidth / 2 + 16
    // Re-read on every show: mapToItem notifies nothing when a panel lays out.
    property int placementRevision: 0
    readonly property var host: strip.Window.window
    readonly property point stripOrigin: placementRevision >= 0 && strip !== null
        ? strip.mapToItem(null, 0, 0) : Qt.point(0, 0)
    readonly property point pinCentre: placementRevision >= 0 && pin !== null
        ? pin.mapToItem(null, pin.width / 2, pin.height / 2) : Qt.point(0, 0)
    // The thickest the tab can be: the longest elided name plus its dressing.
    readonly property real thickness: vertical ? body.elideWidth + 56 : body.depth

    transientParent: host
    flags: Qt.ToolTip | Qt.FramelessWindowHint | Qt.WindowTransparentForInput
           | Qt.WindowDoesNotAcceptFocus | Qt.NoDropShadowWindowHint
    color: "transparent"
    visible: shown && host !== null && pin !== null && label.length > 0

    width: Math.ceil(vertical ? thickness : strip.width + margin * 2)
    height: Math.ceil(vertical ? strip.height + margin * 2 : thickness)
    readonly property real hostX: host !== null ? host.x : 0
    readonly property real hostY: host !== null ? host.y : 0
    readonly property real hostWidth: host !== null ? host.width : 0
    readonly property real hostHeight: host !== null ? host.height : 0
    x: Math.round(hostX + (vertical ? (edge === "left" ? hostWidth - overlap : -width + overlap)
                                    : stripOrigin.x - margin))
    y: Math.round(hostY + (vertical ? stripOrigin.y - margin
                                    : (edge === "top" ? hostHeight - overlap : -height + overlap)))

    onVisibleChanged: {
        if (visible) {
            placementRevision++
            slideReady = false
            settle.restart()
        }
    }
    onShownChanged: if (shown) placementRevision++
    onPinChanged: placementRevision++

    // The first placement after a show is not a slide.
    property bool slideReady: false
    Timer {
        id: settle
        interval: 0
        onTriggered: root.slideReady = true
    }

    QuickLaunchTabBody {
        id: body
        edge: root.edge
        plateStyle: root.plateStyle
        translucent: root.translucent
        label: root.label
        slotExtent: root.slotExtent

        // Along the panel the body centres on the pin; across it, it hugs
        // the join side of the window.
        readonly property real along: root.vertical ? root.pinCentre.y - root.stripOrigin.y
                                                      + root.margin
                                                    : root.pinCentre.x - root.stripOrigin.x
                                                      + root.margin
        x: root.vertical ? (root.edge === "left" ? 0 : root.width - width)
                         : Math.round(along - width / 2)
        y: root.vertical ? Math.round(along - height / 2)
                         : (root.edge === "top" ? 0 : root.height - height)

        Behavior on x {
            enabled: !root.vertical && root.slideReady
            NumberAnimation { duration: root.slideDuration; easing.type: Easing.OutCubic }
        }
        Behavior on y {
            enabled: root.vertical && root.slideReady
            NumberAnimation { duration: root.slideDuration; easing.type: Easing.OutCubic }
        }
    }
}
