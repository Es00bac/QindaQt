// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Dispatcher-only double for the compiled TaskListRoster (ADR-0455, the task
// list's `roster` presentation). It mirrors the production boundary: `access`,
// `vertical` and `reducedMotion` only.
Item {
    required property var access
    property bool vertical: false
    property var dockAccess: null
    property bool reducedMotion: false
    property bool inlayMode: false
    property bool pressMode: false

    objectName: "taskListRoster"
    implicitWidth: 96
    implicitHeight: 32
    enabled: access !== null
    Accessible.role: Accessible.Grouping
    Accessible.name: "Task list"
}
