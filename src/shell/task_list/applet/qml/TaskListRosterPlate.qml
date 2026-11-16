// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QindaQt.Controls 1.0 as C
import QindaQt.Shell.Icons 1.0 as ShellIcons
import QindaQt.Tokens 1.0

// One roster plate (ADR-0455): a window is one icon on an enamel plate, a
// container is one taller plate holding an icon per member window, so any
// member is one click away. It is the roster counterpart of
// TaskListEntryButton and shares its intent contract: the entry carries no
// revision, every gesture reads `access.generationRevision` when it happens.
//
// AGENT-NOTE: a container always shows its livery stripe (45% alpha at rest,
// full when active); that is how a container is told from a window without
// reading colour. State is never colour alone: active adds the lifted fill,
// the inset line and the full stripe; rolled-up adds a bar; urgent adds the
// "!" mark through TaskListUrgentPulse.
//
// AGENT-CONTRACT: TaskListEntryMenu is reused unchanged, so this item must
// keep the members it reads from its `tile`: entry, access, dockAccess,
// dockMode, stripMove, index, targetWindowId and dispatchActivate().
T.ToolButton {
    id: plate

    required property var entry
    required property var access
    // Member window rows, in the container's order (see TaskListRoster).
    property var members: []
    property bool vertical: true
    property bool reducedMotion: false
    // The bar thickness the plate fits (horizontal bars only).
    property real thickness: 40
    // Menu contract with TaskListEntryMenu: no dock, no strip reorder here.
    readonly property var dockAccess: null
    readonly property bool dockMode: false
    readonly property var stripMove: null
    readonly property string targetWindowId: ""
    // Demand-attention pulse level, 1.0 = rest (TaskListUrgentPulse).
    property real urgentAttentionLevel: 1.0
    // Member icons hovered right now; the plate's own tooltip yields to theirs.
    property int hoveredMembers: 0

    // ADR-0458: every metric below is authored at the default 10 pt and
    // grows with the confirmed text size, exactly like the panel that holds
    // the plate (growth = max(1, (Tokens.type.body ?? 10) / 10)).
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    // The plate's cross-axis size in a vertical bar (40 px at 10 pt).
    readonly property int barWidth: Math.round(40 * growth)

    readonly property bool isContainer: entry.kind === "container"
    readonly property int memberCount: members.length
    // AGENT-GUARD: vertical member layout inside the 40 px plate. Icons stay
    // in x 6..34: 3 px clear of the 3 px stripe (0..3) and of the inset line
    // (at 37), so nothing touches either. 1-4 members: one column of 22 px,
    // 4 px apart; 5-8: one column of 18 px, 3 px apart; 9+: two columns of
    // 12 px, 4 px gaps (two 14 px icons plus a gap cannot keep that clearance
    // in 28 px); past 16 the last of the 16 cells is the "+N" numeral. A
    // horizontal bar is one row of up-to-20 px icons, capped at 12 cells.
    readonly property int maxCells: vertical ? 16 : 12
    readonly property bool overflowing: memberCount > maxCells
    readonly property int cellCount: Math.min(memberCount, maxCells)
    readonly property int shownMembers: overflowing ? maxCells - 1 : memberCount
    readonly property bool twoColumns: vertical && memberCount > 8
    readonly property int cellSize: !vertical
        ? Math.min(Math.round(20 * growth), Math.max(12, thickness - 8))
        : Math.round((memberCount <= 4 ? 22 : memberCount <= 8 ? 18 : 12) * growth)
    readonly property int pad: Math.round(7 * growth)
    readonly property int gap: Math.round((vertical && memberCount > 4 && memberCount <= 8 ? 3 : 4) * growth)
    readonly property int rows: Math.ceil(cellCount / 2)

    readonly property bool entryActive: entry.active === true
    readonly property bool lifted: entryActive || visualFocus
    readonly property bool rolledUp: entry.iconified === true
    readonly property bool urgent: entry.urgent === true
    readonly property bool validColor: /^#([0-9A-Fa-f]{6}|[0-9A-Fa-f]{8})$/.test(
                                           String(entry.colorHex ?? ""))
    readonly property color baseStripe: isContainer && validColor
        ? Qt.color(String(entry.colorHex)) : Tokens.accent.default
    readonly property color stripeColor: urgent ? Tokens.status.warning.background
        : isContainer ? (entryActive || visualFocus ? baseStripe : Qt.alpha(baseStripe, 0.45))
        : baseStripe
    readonly property bool stripeShown: isContainer || lifted || urgent
    readonly property real iconOpacity: (entry.minimized === true || rolledUp) ? 0.5 : 1.0

    objectName: "taskListRosterPlate"
    focusPolicy: Qt.TabFocus
    hoverEnabled: true
    padding: 0
    enabled: access !== null && access.phaseText === "ready" && !entry.pending

    implicitWidth: vertical ? barWidth
        : !isContainer ? thickness
        : 2 * pad + cellCount * cellSize + Math.max(0, cellCount - 1) * gap
    implicitHeight: !vertical ? thickness
        : !isContainer ? barWidth
        : twoColumns ? 2 * pad + rows * cellSize + Math.max(0, rows - 1) * gap
        : 2 * pad + Math.max(1, cellCount) * cellSize + Math.max(0, cellCount - 1) * gap

    function dispatchActivate() {
        if (access.phaseText === "ready")
            access.activateTask(entry.taskId, access.generationRevision)
    }
    function activate() {
        if (enabled)
            dispatchActivate()
    }
    onClicked: activate()
    Accessible.onPressAction: activate()
    Keys.onReturnPressed: activate()
    Keys.onEnterPressed: activate()
    Keys.onMenuPressed: openContextMenu()

    Accessible.role: Accessible.Button
    Accessible.name: entry.accessibleName
    Accessible.description: entry.pending
        ? qsTr("Operation pending for this window")
        : qsTr("Press to activate. Press the Menu key for window actions.")

    function memberCell(cell) {
        // Cell geometry in plate coordinates.
        if (!vertical)
            return Qt.point(pad + cell * (cellSize + gap), (height - cellSize) / 2)
        if (!twoColumns)
            return Qt.point(Math.round(6 * growth) + (Math.round(28 * growth) - cellSize) / 2,
                            pad + cell * (cellSize + gap))
        return Qt.point(Math.round(6 * growth) + (cell % 2) * (cellSize + gap),
                        pad + Math.floor(cell / 2) * (cellSize + gap))
    }
    // The keyboard-reachable member cells, in order.
    function memberItem(cell) {
        return cell >= 0 && cell < shownMembers ? memberRepeater.itemAt(cell) : null
    }

    TaskListRosterTip {
        target: plate
        vertical: plate.vertical
        wanted: plate.hovered && !plate.down && plate.hoveredMembers === 0
        text: plate.isContainer
            ? qsTr("%1 · %n window(s)", "", plate.entry.windowCount)
                  .arg(plate.entry.title.length > 0 ? plate.entry.title
                                                    : plate.entry.applicationName)
            : (plate.entry.title.length > 0 ? plate.entry.title
                                            : plate.entry.applicationName)
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onClicked: plate.openContextMenu()
    }
    C.TouchContextArea {
        objectName: "taskListRosterTouchContext"
        anchors.fill: parent
        onContextRequested: plate.openContextMenu()
    }

    background: Item {
        C.ChamferPlate {
            objectName: "taskListRosterFill"
            anchors.fill: parent
            corners: C.ChamferPlate.Issued
            chamfer: 6
            color: plate.lifted ? Tokens.bg.highest : Tokens.bg.base
            insetColor: plate.lifted ? Qt.alpha(Tokens.fg.default, 0.14) : "transparent"
            insetMargin: 3
            stripeColor: plate.stripeShown ? plate.stripeColor : "transparent"
            stripeWidth: 3
            stripeEdge: C.ChamferPlate.LeftEdge
            borderColor: plate.visualFocus ? Tokens.focus.ring : "transparent"
            borderWidth: plate.visualFocus ? 2 : 0
        }
        C.ChamferPlate {
            objectName: "taskListRosterHover"
            anchors.fill: parent
            corners: C.ChamferPlate.Issued
            chamfer: 6
            color: plate.down ? Tokens.state.pressed : Tokens.state.hover
            visible: plate.hovered || plate.down
        }
        // A rolled-up window keeps only its title: a bar across the top of
        // the plate.
        Rectangle {
            objectName: "taskListRosterRolledBar"
            visible: plate.rolledUp
            // Inside the plate: 3 px below the top edge, just right of the
            // top-left cut, ending 4 px short of the right edge.
            x: 8
            y: 3
            width: Math.max(0, parent.width - 8 - 4)
            height: 2
            color: Tokens.fg.muted
        }
    }

    contentItem: Item {
        ShellIcons.Icon {
            objectName: "taskListRosterIcon"
            visible: !plate.isContainer
            anchors.centerIn: parent
            // The stripe takes the left 3 px; centre in the rest.
            anchors.horizontalCenterOffset: plate.vertical ? 1 : 0
            name: String(plate.entry.iconName ?? "")
            size: Math.min(Math.round(24 * plate.growth), Math.max(16, plate.thickness - 8))
            fallbackText: plate.entry.applicationName
            opacity: plate.iconOpacity * plate.urgentAttentionLevel
            Accessible.ignored: true
        }

        Repeater {
            id: memberRepeater
            model: plate.isContainer ? plate.shownMembers : 0

            delegate: TaskListRosterMember {
                required property int index
                host: plate
                memberRow: plate.members[index] ?? ({})
                cell: index
                x: plate.memberCell(index).x
                y: plate.memberCell(index).y
                width: plate.cellSize
                height: plate.cellSize
            }
        }

        Text {
            objectName: "taskListRosterOverflow"
            visible: plate.overflowing
            x: plate.memberCell(plate.maxCells - 1).x
            y: plate.memberCell(plate.maxCells - 1).y
            width: plate.cellSize
            height: plate.cellSize
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: "+" + (plate.memberCount - plate.shownMembers)
            color: Tokens.fg.muted
            font.family: Tokens.type.fontFamily
            font.pointSize: (Tokens.type.caption ?? 8.5) * 0.9
            font.weight: Font.DemiBold
            Accessible.ignored: true
        }

        TaskListUrgentPulse {
            target: plate
            active: plate.urgent && !plate.reducedMotion
            showBadge: plate.urgent
        }
    }

    // The menu is created on demand and destroyed once closed (ADR-0396).
    function openContextMenu() {
        contextMenuLoader.active = true
        const menu = contextMenuLoader.item as T.Menu
        if (menu !== null)
            menu.popup()
    }
    Loader {
        id: contextMenuLoader
        active: false
        sourceComponent: TaskListEntryMenu {
            tile: plate
            onClosed: contextMenuRelease.start()
        }
    }
    Timer {
        id: contextMenuRelease
        interval: 0
        onTriggered: contextMenuLoader.active = false
    }
}
