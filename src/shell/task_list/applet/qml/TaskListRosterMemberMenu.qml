// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// Context menu for an individual member window inside a container roster plate
// (ADR-0465). Created on demand and destroyed on close (ADR-0396).
T.Menu {
    id: menu

    required property var memberItem

    readonly property var host: memberItem ? memberItem.host : null
    readonly property var access: host ? host.access : null
    readonly property string taskId: host ? String(host.entry.taskId ?? "") : ""
    readonly property string windowId: memberItem ? String(memberItem.windowId ?? "") : ""
    readonly property bool actionable: access !== null && windowId.length > 0
        && host !== null && !host.entry.pending

    objectName: "taskListRosterMemberMenu"
    parent: memberItem
    popupType: T.Popup.Window

    T.MenuItem {
        objectName: "taskListMemberContextActivate"
        text: qsTr("Switch to window")
        enabled: menu.actionable && menu.access.canActivate
        onTriggered: menu.access.activateTaskWindow(
            menu.taskId, menu.windowId, menu.access.generationRevision)
    }
    T.MenuItem {
        objectName: "taskListMemberContextDetach"
        text: qsTr("Detach from container")
        enabled: menu.actionable && menu.access.canManage
        onTriggered: menu.access.detachContainerWindow(
            menu.taskId, menu.windowId, menu.access.generationRevision)
    }
    T.MenuSeparator {}
    T.MenuItem {
        objectName: "taskListMemberContextClose"
        text: qsTr("Close window")
        enabled: menu.actionable && menu.access.canManage
        onTriggered: menu.access.closeTaskWindow(
            menu.taskId, menu.windowId, menu.access.generationRevision)
    }
}
