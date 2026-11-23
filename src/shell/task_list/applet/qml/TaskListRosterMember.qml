// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QindaQt.Controls 1.0 as C
import QindaQt.Shell.Icons 1.0 as ShellIcons
import QindaQt.Tokens 1.0

// One member-window icon inside a container plate. Clicking it activates that
// window (and so its container page); a click anywhere else on the plate
// activates the container. It is its own focus stop and tooltip target.
//
// AGENT-GUARD: `host` is the plate that owns this delegate and is null while
// the Repeater creates or tears the delegate down; every `host` read here must
// tolerate null or the shell logs TypeErrors (seen 8x per read in the r56 log).
//
// AGENT-CONTRACT: the intent is `activateTaskWindow(taskId, windowId,
// generationRevision)`; the revision is read from `access` at the gesture.
T.ToolButton {
    id: member

    required property var host
    // The member window's projected row (title, icon, active, minimized).
    required property var memberRow
    required property int cell

    readonly property var row: memberRow
    readonly property string windowId: String(row.windowId ?? "")
    readonly property string titleText: String(row.title ?? "").length > 0
        ? String(row.title) : String(row.applicationName ?? "")
    readonly property bool memberActive: row.active === true

    objectName: "taskListRosterMember"
    focusPolicy: Qt.TabFocus
    hoverEnabled: true
    padding: 0
    enabled: (host?.enabled ?? false) && windowId.length > 0

    function activate() {
        if (enabled && host)
            host.access.activateTaskWindow(host.entry.taskId, windowId,
                                           host.access.generationRevision)
    }
    onHoveredChanged: if (host) host.hoveredMembers += hovered ? 1 : -1
    Component.onDestruction: if (hovered && host) host.hoveredMembers -= 1
    onClicked: activate()
    Accessible.onPressAction: activate()
    Keys.onReturnPressed: activate()
    Keys.onEnterPressed: activate()
    Keys.onUpPressed: event => step((host?.vertical ?? false) ? -1 : 0, event)
    Keys.onDownPressed: event => step((host?.vertical ?? false) ? 1 : 0, event)
    Keys.onMenuPressed: openMemberMenu()
    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier)) {
            openMemberMenu()
            event.accepted = true
        }
    }
    Keys.onLeftPressed: (event) => {
        if (host?.vertical ?? false) {
            host.forceActiveFocus(Qt.BacktabFocusReason)
            event.accepted = true
        } else {
            step(-1, event)
        }
    }
    Keys.onRightPressed: event => step((host?.vertical ?? false) ? 0 : 1, event)
    function step(delta, event) {
        if (delta === 0) {
            event.accepted = false
            return
        }
        const target = host ? host.memberItem(cell + delta) : null
        if (target) {
            target.forceActiveFocus(Qt.TabFocusReason)
        } else if (delta < 0 && host) {
            host.forceActiveFocus(Qt.BacktabFocusReason)
        } else if (delta > 0 && host && host.rosterHost && host.plateIndex >= 0) {
            host.rosterHost.focusPlate(host.plateIndex + 1)
        }
        event.accepted = true
    }
    function openMemberMenu() {
        memberMenuLoader.active = true
        const menu = memberMenuLoader.item as T.Menu
        if (menu !== null)
            menu.popup()
    }

    Accessible.role: Accessible.Button
    Accessible.name: titleText
    Accessible.description: memberActive ? qsTr("Active window") : ""

    TaskListRosterTip {
        target: member
        vertical: member.host?.vertical ?? false
        wanted: member.hovered && !member.down
        text: member.titleText
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onClicked: member.openMemberMenu()
    }
    C.TouchContextArea {
        objectName: "taskListRosterMemberTouchContext"
        anchors.fill: parent
        onContextRequested: member.openMemberMenu()
    }
    Loader {
        id: memberMenuLoader
        active: false
        sourceComponent: TaskListRosterMemberMenu {
            memberItem: member
            onClosed: memberMenuRelease.start()
        }
    }
    Timer {
        id: memberMenuRelease
        interval: 0
        onTriggered: memberMenuLoader.active = false
    }

    background: Item {
        // The active member sits on a small cut plate. In an active container
        // the plate fill is already the raised role, so the backing steps to
        // the base role there: the shape, not the shade, carries the cue.
        C.ChamferPlate {
            objectName: "taskListRosterMemberActive"
            anchors.fill: parent
            anchors.margins: -2
            visible: member.memberActive && !(member.host?.inlayMode ?? false)
            corners: C.ChamferPlate.Issued
            chamfer: 3
            color: (member.host?.lifted ?? false) ? Tokens.bg.base : Tokens.bg.highest
        }
        Rectangle {
            objectName: "taskListRosterMemberInlayActive"
            anchors.fill: parent
            anchors.margins: -2
            radius: 6
            visible: member.memberActive && (member.host?.inlayMode ?? false)
            color: Qt.alpha(Tokens.accent.default, 0.26)
            border.width: 1.5
            border.color: Tokens.accent.default

            Rectangle {
                anchors.left: parent.left
                anchors.leftMargin: -1
                anchors.verticalCenter: parent.verticalCenter
                width: 3
                height: Math.max(8, parent.height * 0.56)
                radius: 1.5
                color: Tokens.accent.default
            }
        }
        C.ChamferPlate {
            anchors.fill: parent
            anchors.margins: -1
            visible: member.hovered && !member.memberActive && !(member.host?.inlayMode ?? false)
            corners: C.ChamferPlate.Issued
            chamfer: 3
            color: Tokens.state.hover
        }
        Rectangle {
            objectName: "taskListRosterMemberInlayHover"
            anchors.fill: parent
            anchors.margins: -1
            radius: 6
            visible: member.hovered && !member.memberActive && (member.host?.inlayMode ?? false)
            color: Tokens.state.hover
        }
        Rectangle {
            objectName: "taskListRosterMemberFocus"
            anchors.fill: parent
            anchors.margins: -2
            visible: member.visualFocus
            color: "transparent"
            border.width: 2
            border.color: Tokens.focus.ring
        }
    }

    contentItem: ShellIcons.Icon {
        objectName: "taskListRosterMemberIcon"
        name: String(member.row.iconName ?? "")
        size: member.width
        fallbackText: String(member.row.applicationName ?? "")
        opacity: (member.row.minimized === true || (member.host?.rolledUp ?? false) ? 0.5 : 1.0)
                 * (member.host?.urgentAttentionLevel ?? 1.0)
        Accessible.ignored: true
    }
}
