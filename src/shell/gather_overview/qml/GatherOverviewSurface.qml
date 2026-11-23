// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// The gather overview's drawing surface. It draws exactly what
// `projectGatherOverview()` handed it and decides nothing: every frame comes
// from the projection, and the projection's frames come from the planner.
//
// AGENT-CONTRACT: `projection` is the value object the model produces, with
// `lane` as one of the strings "icon", "card" or "window". A string rather
// than an enum ordinal on purpose - the surface must not break if the C++
// enum is reordered, and a stub in a test should read as what it means.
//
// The surface owns no scroll state. A wheel event becomes `scrollRequested`
// and the owner adds it to the offset and re-projects, because the planner is
// the only thing allowed to clamp a scroll position. Same reasoning for
// activation: the surface reports which item was clicked and never acts.
//
// AGENT-CONTRACT: all visuals derive from semantic QST-1 roles
// (QindaQt.Tokens). No colours, sizes, fonts or durations are written here.
// The scrim wears the popup material because that is what this is - a
// transient overlay - so a theme's transparency choice reaches it without a
// number being invented for the scrim alone.
Item {
    id: root

    // The projection to draw.
    required property var projection
    property var previewUrls: ({})
    // The desktop-logical point this item's (0,0) is at. Projection frames are
    // desktop-logical, so a frame is drawn at `frame - origin`; a surface that
    // exactly covers the work area of an output at (0,0) can leave this alone.
    property point origin: Qt.point(0, 0)

    readonly property bool ready: Tokens.ready && projection !== null
                                 && projection !== undefined
    readonly property bool available: ready && Boolean(projection.available)
    // A Degraded source still draws - it is the last thing the user actually
    // saw - but nothing in it can be acted on.
    readonly property bool interactive: available
                                        && Boolean(projection.interactive)
    readonly property bool showsEmptyState: available
                                             && Boolean(projection.empty)
    readonly property bool reducedMotion: Tokens.ready
                                           && Tokens.accessibility.reducedMotion

    // Guarded reads, so a binding never dereferences an absent projection.
    // Bindings evaluate whether or not the item using them is visible.
    readonly property rect fieldRect: available ? projection.field
                                                : Qt.rect(0, 0, 0, 0)
    readonly property int hiddenWindows: available ? projection.windowsHidden : 0
    readonly property int sourceOverflow: available
                                          ? projection.sourceOverflowCount : 0
    readonly property int gridColumns: available ? projection.gridColumns : 0
    readonly property real gridRowExtent: available && projection.gridRows > 0
                                          ? projection.gridContentHeight
                                            / projection.gridRows
                                          : 0

    // The item the user chose. Carries taskId, windowId and the
    // generationRevision it was projected from, so the owner can echo the
    // generation and let stale-revision arbitration refuse a dead action.
    signal activated(var item)
    // Wheel delta in pixels, positive scrolling further down the grid.
    signal scrollRequested(real delta)
    // Escape, or a click that missed every tile.
    signal dismissRequested()

    // Keyboard & gamepad D-pad focus across projected items (ADR-0465).
    property int focusedIndex: -1
    readonly property string focusedItemId: focusedIndex >= 0 && focusedIndex < projectedItems.length ? String(projectedItems[focusedIndex].taskId ?? "") : ""
    readonly property var projectedItems: available ? (projection.items ?? []) : []

    onProjectedItemsChanged: {
        if (projectedItems.length === 0)
            focusedIndex = -1
        else if (focusedIndex >= projectedItems.length)
            focusedIndex = projectedItems.length - 1
    }

    function ensureFocusSeed() {
        if (projectedItems.length === 0)
            return false
        if (focusedIndex < 0 || focusedIndex >= projectedItems.length) {
            for (let i = 0; i < projectedItems.length; ++i) {
                if (projectedItems[i].active) {
                    focusedIndex = i
                    return true
                }
            }
            focusedIndex = 0
            return true
        }
        return true
    }

    function stepSpatial(dx, dy) {
        if (!interactive || projectedItems.length === 0)
            return
        if (focusedIndex < 0 || focusedIndex >= projectedItems.length) {
            ensureFocusSeed()
            return
        }
        const cur = projectedItems[focusedIndex].frame
        const cx = cur.x + cur.width / 2
        const cy = cur.y + cur.height / 2
        let best = -1
        let bestScore = Infinity
        for (let i = 0; i < projectedItems.length; ++i) {
            if (i === focusedIndex)
                continue
            const f = projectedItems[i].frame
            const tx = f.x + f.width / 2
            const ty = f.y + f.height / 2
            const vx = tx - cx
            const vy = ty - cy
            const primary = dx !== 0 ? vx * dx : vy * dy
            if (primary <= 4)
                continue
            const ortho = Math.abs(dx !== 0 ? vy : vx)
            const score = primary + ortho * 2.4
            if (score < bestScore) {
                bestScore = score
                best = i
            }
        }
        if (best >= 0) {
            focusedIndex = best
        } else if (dy > 0 && hiddenWindows > 0 && gridRowExtent > 0) {
            scrollRequested(gridRowExtent)
        } else if (dy < 0 && gridRowExtent > 0) {
            scrollRequested(-gridRowExtent)
        }
    }

    function activateFocused() {
        if (!interactive || focusedIndex < 0 || focusedIndex >= projectedItems.length)
            return
        activated(projectedItems[focusedIndex])
    }

    objectName: "gatherOverviewSurface"
    focus: true

    Keys.onEscapePressed: function (event) {
        root.dismissRequested()
        event.accepted = true
    }
    Keys.onLeftPressed: function (event) {
        root.stepSpatial(-1, 0)
        event.accepted = true
    }
    Keys.onRightPressed: function (event) {
        root.stepSpatial(1, 0)
        event.accepted = true
    }
    Keys.onUpPressed: function (event) {
        root.stepSpatial(0, -1)
        event.accepted = true
    }
    Keys.onDownPressed: function (event) {
        root.stepSpatial(0, 1)
        event.accepted = true
    }
    Keys.onTabPressed: function (event) {
        if (root.projectedItems.length > 0) {
            root.focusedIndex = (root.focusedIndex + 1) % root.projectedItems.length
        }
        event.accepted = true
    }
    Keys.onBacktabPressed: function (event) {
        if (root.projectedItems.length > 0) {
            root.focusedIndex = root.focusedIndex <= 0
                ? root.projectedItems.length - 1 : root.focusedIndex - 1
        }
        event.accepted = true
    }
    Keys.onReturnPressed: function (event) {
        root.activateFocused()
        event.accepted = true
    }
    Keys.onEnterPressed: function (event) {
        root.activateFocused()
        event.accepted = true
    }
    Keys.onSpacePressed: function (event) {
        root.activateFocused()
        event.accepted = true
    }

    // The scrim. Clicking it is how the overview is dismissed by pointer, so
    // it covers the whole surface and sits under every tile.
    Rectangle {
        objectName: "gatherScrim"
        anchors.fill: parent
        visible: root.available
        color: Tokens.ready ? Tokens.bg.base : "transparent"
        opacity: !Tokens.ready ? 0
                 : Tokens.accessibility.reducedTransparency
                   || Tokens.accessibility.highContrast
                   ? 1
                   : Tokens.material.popup.opacity

        TapHandler {
            objectName: "gatherScrimDismiss"
            onTapped: root.dismissRequested()
        }

        WheelHandler {
            objectName: "gatherScrollHandler"
            // The grid is the only thing that scrolls, so the wheel is inert
            // when the field left no room for a single column.
            enabled: root.gridColumns > 0
            onWheel: function (event) {
                if (event.pixelDelta.y !== 0) {
                    root.scrollRequested(-event.pixelDelta.y)
                    return
                }
                if (event.angleDelta.y === 0)
                    return
                const rows = -event.angleDelta.y / 120
                root.scrollRequested(rows * root.gridRowExtent)
            }
        }

        // Touch drag-to-scroll for the Gather window grid (ADR-0465).
        DragHandler {
            id: touchScroll
            objectName: "gatherTouchScrollHandler"
            target: null
            acceptedDevices: PointerDevice.TouchScreen
            enabled: root.gridColumns > 0
            property real lastY: 0
            onActiveChanged: if (active) lastY = centroid.position.y
            onCentroidChanged: {
                if (!active)
                    return
                const dy = lastY - centroid.position.y
                lastY = centroid.position.y
                if (Math.abs(dy) >= 1)
                    root.scrollRequested(dy)
            }
        }
    }

    // Every visible item, drawn at the frame the planner chose. The projection
    // already dropped invisible placements, so there is nothing to filter.
    Repeater {
        objectName: "gatherTiles"
        model: root.available ? root.projection.items : []

        delegate: Item {
            id: tileHost
            required property var modelData
            required property int index

            objectName: "gatherTile_" + modelData.taskId
            x: modelData.frame.x - root.origin.x
            y: modelData.frame.y - root.origin.y
            width: modelData.frame.width
            height: modelData.frame.height

            Component {
                id: iconChipComponent
                GatherIconChip {
                    item: tileHost.modelData
                    interactive: root.interactive
                    reducedMotion: root.reducedMotion
                    keyboardFocused: tileHost.index === root.focusedIndex
                    onActivated: root.activated(tileHost.modelData)
                }
            }

            Component {
                id: containerCardComponent
                GatherContainerCard {
                    item: tileHost.modelData
                    interactive: root.interactive
                    reducedMotion: root.reducedMotion
                    keyboardFocused: tileHost.index === root.focusedIndex
                    onActivated: root.activated(tileHost.modelData)
                }
            }

            Component {
                id: windowTileComponent
                GatherWindowTile {
                    item: tileHost.modelData
                    previewUrl: String(root.previewUrls[tileHost.modelData.windowId
                                                        || tileHost.modelData.taskId] || "")
                    interactive: root.interactive
                    reducedMotion: root.reducedMotion
                    keyboardFocused: tileHost.index === root.focusedIndex
                    onActivated: root.activated(tileHost.modelData)
                }
            }

            Loader {
                objectName: "gatherTileLoader"
                anchors.fill: parent
                sourceComponent: tileHost.modelData.lane === "icon"
                                 ? iconChipComponent
                                 : tileHost.modelData.lane === "card"
                                   ? containerCardComponent
                                   : windowTileComponent
            }
        }
    }

    // Nothing in the session. The field is still real, so say so inside it
    // rather than leaving a bare scrim.
    Text {
        objectName: "gatherEmptyState"
        visible: root.showsEmptyState
        x: root.fieldRect.x - root.origin.x
        y: root.fieldRect.y - root.origin.y
        width: root.fieldRect.width
        height: root.fieldRect.height
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: qsTr("No open windows")
        color: Tokens.ready ? Tokens.fg.muted : "transparent"
        font.family: Tokens.ready ? Tokens.type.fontFamily : ""
        font.pointSize: Tokens.ready ? Tokens.type.body : 1
    }

    // Truth the user would otherwise have to guess at: tiles below the fold,
    // and entries the task list's own presentation cap never handed over.
    Text {
        objectName: "gatherHiddenHint"
        visible: root.available && !root.showsEmptyState
                 && (root.hiddenWindows > 0 || root.sourceOverflow > 0)
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Tokens.ready ? Tokens.space["2"] : 0
        horizontalAlignment: Text.AlignRight
        text: root.sourceOverflow > 0
              ? qsTr("%1 more below · %2 not reported by the task list")
                .arg(root.hiddenWindows).arg(root.sourceOverflow)
              : qsTr("%1 more below").arg(root.hiddenWindows)
        color: Tokens.ready ? Tokens.fg.muted : "transparent"
        font.family: Tokens.ready ? Tokens.type.fontFamily : ""
        font.pointSize: Tokens.ready ? Tokens.type.caption : 1
    }

    // The source is fenced: the picture is the retained generation and no tile
    // will act. Saying so is the difference between "stale" and "broken".
    C.DegradedNotice {
        objectName: "gatherDegradedNotice"
        visible: root.available && !root.interactive
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: Tokens.ready ? Tokens.space["2"] : 0
        reason: qsTr("Window list unavailable — showing the last known windows")
    }
}
