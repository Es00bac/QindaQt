// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0 as C
import QindaQt.Shell.Icons 1.0 as ShellIcons
import QindaQt.Tokens 1.0

// Spacious, touch- and gamepad-friendly popover listing every member window of
// a container from the roster (ADR-0465): activate, detach, or close any member
// with full 4-way keyboard / D-pad traversal.
C.PanelPopup {
    id: popup
    objectName: "taskListRosterMembersPopup"

    required property var host
    readonly property var access: host ? host.access : null
    readonly property var members: host ? host.members : []
    readonly property string taskId: host ? String(host.entry.taskId ?? "") : ""
    readonly property string headingText: host
        ? (String(host.entry.title ?? "").length > 0
           ? String(host.entry.title) : String(host.entry.applicationName ?? qsTr("Container")))
        : qsTr("Container")

    function focusRow(index) {
        if (index < 0 || index >= memberList.count)
            return
        const item = memberList.itemAt(index)
        if (item !== null)
            item.focusPrimary()
    }

    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
                 | T.Popup.CloseOnPressOutsideParent
    padding: Tokens.ready ? Tokens.space["3"] : 12
    width: Math.round(340 * Math.max(1.0, (Tokens.type.body ?? 10) / 10.0))

    onOpened: Qt.callLater(() => popup.focusRow(0))

    background: Rectangle {
        radius: Tokens.ready ? Tokens.radius.l : 12
        color: Tokens.ready ? Tokens.bg.raised : "#231D25"
        border.width: 1
        border.color: Tokens.ready ? Tokens.outline.divider : "#5A4D5E"
    }

    contentItem: ColumnLayout {
        spacing: Tokens.ready ? Tokens.space["2"] : 8

        C.Label {
            objectName: "taskListMembersPopupHeading"
            Layout.fillWidth: true
            text: qsTr("%1 · %n window(s)", "", popup.members.length).arg(popup.headingText)
            font.weight: Font.DemiBold
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
        }

        Flickable {
            Layout.fillWidth: true
            readonly property real listCap: 360
            Layout.preferredHeight: rowsCol.implicitHeight > listCap ? listCap : rowsCol.implicitHeight
            implicitHeight: Layout.preferredHeight
            contentWidth: width
            contentHeight: rowsCol.implicitHeight
            clip: true
            interactive: contentHeight > height

            ColumnLayout {
                id: rowsCol
                width: parent.width
                spacing: Tokens.ready ? Tokens.space["1"] : 4

                Repeater {
                    id: memberList
                    model: popup.members

                    delegate: RowLayout {
                        id: rowItem
                        required property var modelData
                        required property int index

                        readonly property string winId: String(modelData.windowId ?? "")
                        readonly property string label: String(modelData.title ?? "").length > 0
                            ? String(modelData.title) : String(modelData.applicationName ?? qsTr("Window"))
                        readonly property bool isActive: modelData.active === true

                        function focusPrimary() {
                            activateBtn.forceActiveFocus(Qt.TabFocusReason)
                        }

                        Layout.fillWidth: true
                        spacing: Tokens.ready ? Tokens.space["1"] : 4

                        T.ToolButton {
                            id: activateBtn
                            objectName: "taskListMembersPopupActivate"
                            Layout.fillWidth: true
                            implicitHeight: Math.round(38 * Math.max(1.0, (Tokens.type.body ?? 10) / 10.0))
                            focusPolicy: Qt.TabFocus
                            hoverEnabled: true
                            enabled: popup.access !== null && popup.access.canActivate
                                     && rowItem.winId.length > 0
                            Accessible.role: Accessible.Button
                            Accessible.name: rowItem.label + (rowItem.isActive ? qsTr(", active") : "")

                            function go() {
                                if (enabled && popup.access.activateTaskWindow(
                                        popup.taskId, rowItem.winId, popup.access.generationRevision)) {
                                    popup.close()
                                }
                            }
                            onClicked: go()
                            Keys.onReturnPressed: go()
                            Keys.onEnterPressed: go()
                            Keys.onUpPressed: popup.focusRow(rowItem.index - 1)
                            Keys.onDownPressed: popup.focusRow(rowItem.index + 1)
                            Keys.onRightPressed: detachBtn.forceActiveFocus(Qt.TabFocusReason)

                            contentItem: RowLayout {
                                spacing: Tokens.ready ? Tokens.space["2"] : 8
                                ShellIcons.Icon {
                                    name: String(rowItem.modelData.iconName ?? "")
                                    size: 20
                                    fallbackText: String(rowItem.modelData.applicationName ?? "")
                                    Accessible.ignored: true
                                }
                                C.Label {
                                    Layout.fillWidth: true
                                    text: rowItem.label
                                    elide: Text.ElideRight
                                    maximumLineCount: 1
                                    font.weight: rowItem.isActive ? Font.DemiBold : Font.Normal
                                    Accessible.ignored: true
                                }
                            }
                            background: Rectangle {
                                radius: Tokens.ready ? Tokens.radius.m : 6
                                color: activateBtn.down ? Tokens.state.pressed
                                     : activateBtn.hovered ? Tokens.state.hover
                                     : rowItem.isActive ? Qt.alpha(Tokens.accent.default, 0.16)
                                     : "transparent"
                                border.width: rowItem.isActive ? 1 : 0
                                border.color: Qt.alpha(Tokens.accent.default, 0.55)
                                C.FocusRing { anchors.fill: parent; control: activateBtn }
                            }
                        }

                        C.Button {
                            id: detachBtn
                            objectName: "taskListMembersPopupDetach"
                            text: qsTr("Detach")
                            emphasized: false
                            implicitHeight: 34
                            enabled: popup.access !== null && popup.access.canManage
                                     && rowItem.winId.length > 0
                            Keys.onLeftPressed: activateBtn.forceActiveFocus(Qt.TabFocusReason)
                            Keys.onRightPressed: closeBtn.forceActiveFocus(Qt.TabFocusReason)
                            Keys.onUpPressed: popup.focusRow(rowItem.index - 1)
                            Keys.onDownPressed: popup.focusRow(rowItem.index + 1)
                            onClicked: {
                                popup.access.detachContainerWindow(
                                    popup.taskId, rowItem.winId, popup.access.generationRevision)
                                popup.close()
                            }
                        }

                        C.Button {
                            id: closeBtn
                            objectName: "taskListMembersPopupClose"
                            text: "×"
                            emphasized: false
                            implicitWidth: 34
                            implicitHeight: 34
                            Accessible.name: qsTr("Close %1").arg(rowItem.label)
                            enabled: popup.access !== null && popup.access.canManage
                                     && rowItem.winId.length > 0
                            Keys.onLeftPressed: detachBtn.forceActiveFocus(Qt.TabFocusReason)
                            Keys.onUpPressed: popup.focusRow(rowItem.index - 1)
                            Keys.onDownPressed: popup.focusRow(rowItem.index + 1)
                            onClicked: popup.access.closeTaskWindow(
                                popup.taskId, rowItem.winId, popup.access.generationRevision)
                        }
                    }
                }
            }
        }
    }
}
