// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0
// Direct-file installed consumers need the module's C++ type registration too.
import QindaQt.Shell.TaskList 1.0 as TaskListTypes

// The roster presentation of the task list (`presentation: "roster"`,
// ADR-0455): a column (or, on a horizontal panel, a row) of enamel plates, one
// per task entry in the controller's order. A container is one plate that
// shows each of its windows, so a tab or a split is one click away.
//
// AGENT-NOTE: this is a sibling of TaskListApplet, not a mode of it. The
// panel dispatcher (BuiltinAppletContent) picks it for `roster` on a panel
// strip; the standard, luna, centered and rail shapes and the dock never
// reach it. It owns no state: rows and intents come from the controller facade
// `access`, exactly as for the standard strip.
// AGENT-GUARD: members are joined from `access.windowRows` by windowId. That
// list is bounded by the controller's presentation limit, so a member past it
// has no row: its cell still renders (a placeholder icon) and still
// activates by id.
Item {
    id: root

    required property var access
    property var dockAccess: null
    property bool vertical: true
    property bool reducedMotion: false
    property bool inlayMode: false
    property bool pressMode: false

    readonly property string phase: access !== null ? access.phaseText : "unavailable"
    readonly property var entryRows: access === null ? [] : access.entryRows
    readonly property bool stripVisible: access !== null && entryRows.length > 0

    // windowId -> projected member row. Rebuilt per publication, read lazily.
    readonly property var windowIndex: {
        const index = ({})
        if (access === null)
            return index
        const rows = access.windowRows
        for (let i = 0; i < rows.length; ++i)
            index[String(rows[i].windowId ?? "")] = rows[i]
        return index
    }
    function membersOf(row) {
        const ids = row.memberWindowIds ?? []
        const index = root.windowIndex
        const out = []
        for (let i = 0; i < ids.length; ++i) {
            const id = String(ids[i])
            out.push(index[id] ?? ({windowId: id, title: "", applicationName: "",
                                    iconName: "", active: false, minimized: false}))
        }
        return out
    }

    objectName: "taskListRoster"
    // ADR-0458: authored at 10 pt, grown with the text like the panel.
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property int resolvedBarWidth: vertical
        ? Math.max(Math.round(40 * growth), Math.min(Math.round(50 * growth), width > 0 ? width - 4 : Math.round(44 * growth)))
        : Math.max(24, height - 8)
    implicitWidth: vertical ? Math.round(44 * growth) : strip.implicitWidth
    implicitHeight: vertical ? strip.implicitHeight : Math.round(32 * growth)
    clip: true

    function moveEntry(fromIndex, delta) {
        const toIndex = fromIndex + delta
        if (access === null || toIndex < 0 || toIndex >= entryRows.length)
            return
        const movedId = String(entryRows[fromIndex]?.taskId ?? "")
        const targetId = String(entryRows[toIndex]?.taskId ?? "")
        if (movedId.length > 0 && targetId.length > 0 && typeof access.reorderTask === "function")
            access.reorderTask(movedId, targetId, delta > 0)
    }

    function focusPlate(plateIndex) {
        if (plateIndex < 0 || plateIndex >= plates.count)
            return false
        const item = plates.itemAt(plateIndex)
        if (item !== null) {
            item.forceActiveFocus(Qt.TabFocusReason)
            reveal(item)
            return true
        }
        return false
    }

    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Task list")
    Accessible.description: stripVisible ? qsTr("%1 windows").arg(access.totalEntryCount)
                                         : qsTr("No windows are visible in this scope")

    // The column scrolls (wheel or touch flick) when it is taller than the
    // zone; there is no scrollbar.
    Flickable {
        id: flick
        anchors.fill: parent
        clip: true
        contentWidth: root.vertical ? width : strip.implicitWidth
        contentHeight: root.vertical ? strip.implicitHeight : height
        flickableDirection: root.vertical ? Flickable.VerticalFlick : Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: root.vertical ? contentHeight > height : contentWidth > width

        GridLayout {
            id: strip
            width: root.vertical ? flick.width : implicitWidth
            height: root.vertical ? implicitHeight : flick.height
            flow: root.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
            rows: root.vertical ? -1 : 1
            columns: root.vertical ? 1 : -1
            rowSpacing: 4
            columnSpacing: 4

            Repeater {
                id: plates
                model: TaskListTypes.KeyedRowModel {
                    identityRoles: ["taskId", "windowId"]
                    // Advances for every row on every publication; read from
                    // `access` at the gesture instead (ADR-0390).
                    volatileRoles: ["generationRevision"]
                    sourceRows: root.stripVisible ? root.entryRows : []
                }

                delegate: TaskListRosterPlate {
                    id: plateItem
                    required property var rowData
                    required property int index

                    entry: rowData
                    access: root.access
                    dockAccess: root.dockAccess
                    stripMove: root.moveEntry
                    inlayMode: root.inlayMode || root.pressMode
                    rosterHost: root
                    plateIndex: index
                    members: rowData.kind === "container" ? root.membersOf(rowData) : []
                    vertical: root.vertical
                    thickness: root.resolvedBarWidth
                    reducedMotion: root.reducedMotion
                    Layout.alignment: root.vertical ? Qt.AlignHCenter : Qt.AlignVCenter

                    onActiveFocusChanged: if (activeFocus) root.reveal(plateItem)

                    KeyNavigation.left: root.vertical ? null : plates.itemAt(index - 1)
                    KeyNavigation.right: root.vertical ? null : plates.itemAt(index + 1)
                    KeyNavigation.up: root.vertical ? plates.itemAt(index - 1) : null
                    KeyNavigation.down: root.vertical ? plates.itemAt(index + 1) : null
                }
            }
        }

        WheelHandler {
            enabled: flick.interactive
            onWheel: (event) => {
                const delta = event.pixelDelta.y !== 0 ? -event.pixelDelta.y
                    : (-event.angleDelta.y / 120.0) * 44
                if (root.vertical) {
                    flick.contentY = Math.max(0, Math.min(flick.contentHeight - flick.height,
                                                          flick.contentY + delta))
                } else {
                    const dx = event.pixelDelta.x !== 0 ? -event.pixelDelta.x : delta
                    flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width,
                                                          flick.contentX + dx))
                }
            }
        }
    }

    // Visual overflow chevrons so hidden windows are never silently clipped.
    T.ToolButton {
        objectName: "taskListRosterScrollPrev"
        visible: root.vertical && flick.contentHeight > flick.height && flick.contentY > 2
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width
        height: 18
        padding: 0
        focusPolicy: Qt.NoFocus
        Accessible.name: qsTr("Scroll tasks up")
        onClicked: flick.contentY = Math.max(0, flick.contentY - 64)
        contentItem: Text {
            text: "▲"
            color: Tokens.accent.default
            font.pixelSize: 10
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle { color: Qt.alpha(Tokens.bg.raised, 0.92) }
    }
    T.ToolButton {
        objectName: "taskListRosterScrollNext"
        visible: root.vertical && flick.contentHeight > flick.height
                 && flick.contentY < flick.contentHeight - flick.height - 2
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width
        height: 18
        padding: 0
        focusPolicy: Qt.NoFocus
        Accessible.name: qsTr("Scroll tasks down")
        onClicked: flick.contentY = Math.min(flick.contentHeight - flick.height, flick.contentY + 64)
        contentItem: Text {
            text: "▼"
            color: Tokens.accent.default
            font.pixelSize: 10
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle { color: Qt.alpha(Tokens.bg.raised, 0.92) }
    }

    // Keeps a keyboard-focused plate inside the viewport.
    function reveal(item) {
        if (root.vertical) {
            if (item.y < flick.contentY)
                flick.contentY = item.y
            else if (item.y + item.height > flick.contentY + flick.height)
                flick.contentY = item.y + item.height - flick.height
        } else {
            if (item.x < flick.contentX)
                flick.contentX = item.x
            else if (item.x + item.width > flick.contentX + flick.width)
                flick.contentX = item.x + item.width - flick.width
        }
    }

    // Refusals and failures surface as a dismissable notice, as in the
    // standard strip; the roster never swallows them.
    T.Popup {
        id: feedbackPopup
        objectName: "taskListRosterFeedbackPopup"
        visible: root.access !== null && root.access.feedbackPresent
        modal: false
        focus: visible
        closePolicy: T.Popup.CloseOnEscape
        padding: Tokens.space["2"]
        parent: root
        x: root.vertical ? root.width + 6 : 0
        y: root.vertical ? 0 : root.height + 6

        background: Rectangle {
            color: Tokens.bg.raised
            border.color: Tokens.outline.strong
        }
        contentItem: RowLayout {
            spacing: Tokens.space["2"]
            C.Label {
                objectName: "taskListRosterFeedbackText"
                Layout.maximumWidth: 280
                text: root.access !== null ? root.access.feedback : ""
                Accessible.role: Accessible.AlertMessage
            }
            C.Button {
                objectName: "taskListRosterFeedbackDismiss"
                text: qsTr("Dismiss")
                emphasized: false
                accessibleDescription: qsTr("Dismiss task list notice")
                onClicked: {
                    if (root.access !== null)
                        root.access.clearFeedback()
                }
            }
        }
    }
}
