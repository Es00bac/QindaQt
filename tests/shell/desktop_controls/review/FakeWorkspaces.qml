// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Workspace facade double for the review scenes: four desktops, the second
// current. Same surface WorkspaceRungs reads from the real facade.
QtObject {
    property string phaseText: "ready"
    property bool canSwitch: true
    property string accessibleName: "Workspaces"
    property string accessibleDescription: "Four desktops"
    property var rows: [
        { id: "ws-1", name: "Main", current: false, revision: 1, accessibleName: "Main" },
        { id: "ws-2", name: "Code", current: true, revision: 1, accessibleName: "Code" },
        { id: "ws-3", name: "Mail", current: false, revision: 1, accessibleName: "Mail" },
        { id: "ws-4", name: "Chat", current: false, revision: 1, accessibleName: "Chat" }
    ]
    function switchTo(id, revision) {}
}
