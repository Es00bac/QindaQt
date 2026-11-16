// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QindaQt.Tokens 1.0

Rectangle {
    id: root

    required property var presentation
    required property var theme
    required property double notificationId
    required property string applicationName
    required property string summary
    required property string body
    required property int urgency
    required property var actions
    required property bool active
    property bool popup: false
    readonly property var colors: theme.colors ?? ({})
    readonly property int actionCount: typeof actions.count === "number"
                                       ? actions.count : actions.length
    readonly property int primaryActionCount: width >= 390 * growth
                                              ? Math.min(actionCount, 2)
                                              : width >= 300 * growth
                                                ? Math.min(actionCount, 1) : 0

    function actionAt(index) {
        return typeof actions.get === "function" ? actions.get(index)
                                                  : actions[index];
    }

    // ADR-0458: card metrics are authored at the default 10 pt and grow with
    // the confirmed text size; the popup surface is planned with the same
    // factor (NotificationSurfaceLayoutPlanner), so a card never clips.
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    function px(authored) { return Math.round(authored * growth) }

    implicitHeight: px(136)
    radius: Math.min(theme.cornerRadius ?? 10, 14)
    color: colors.surfaceRaised ?? "#2c312e"
    border.width: urgency === 2 ? 2 : 1
    border.color: urgency === 2 ? colors.danger ?? "#f07c76"
                                  : colors.border ?? "#3c433f"
    Accessible.role: Accessible.AlertMessage
    Accessible.name: summary.length > 0 ? summary : applicationName
    Accessible.description: body

    Rectangle {
        id: identity
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 12
        width: root.px(32)
        height: root.px(32)
        radius: 10
        color: root.urgency === 2 ? root.colors.danger ?? "#f07c76"
                                  : root.colors.accent ?? "#8fc8b7"

        Text {
            anchors.centerIn: parent
            text: root.applicationName.length > 0
                  ? root.applicationName.slice(0, 1).toUpperCase() : "Q"
            color: root.colors.accentText ?? "#10201b"
            font.bold: true
        }
    }

    Text {
        id: appName
        anchors.left: identity.right
        anchors.leftMargin: 10
        anchors.right: closeButton.left
        anchors.rightMargin: 8
        anchors.top: parent.top
        anchors.topMargin: 10
        text: root.applicationName.length > 0 ? root.applicationName : qsTr("Notification")
        color: root.colors.textMuted ?? "#a9afa9"
        font.pointSize: (Tokens.type.caption ?? 8.5)
        elide: Text.ElideRight
        textFormat: Text.PlainText
    }

    NotificationToolButton {
        id: closeButton
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 5
        width: root.px(34)
        height: root.px(34)
        visible: root.popup
        text: "×"
        theme: root.theme
        focusPolicy: Qt.TabFocus
        Accessible.name: qsTr("Hide notification popup")
        onClicked: root.presentation.closePopup(root.notificationId)
    }

    Text {
        id: summaryText
        objectName: "notificationSummary"
        anchors.left: appName.left
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.top: appName.bottom
        anchors.topMargin: 3
        text: root.summary
        color: root.colors.text ?? "#f2f1eb"
        font.pointSize: (Tokens.type.body ?? 10)
        font.bold: true
        elide: Text.ElideRight
        textFormat: Text.PlainText
    }

    Text {
        objectName: "notificationBody"
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.top: identity.bottom
        anchors.topMargin: 8
        height: actionRow.visible ? root.px(36) : root.px(58)
        text: root.body
        color: root.colors.text ?? "#f2f1eb"
        font.pointSize: (Tokens.type.body ?? 10) * 0.9
        wrapMode: Text.Wrap
        elide: Text.ElideRight
        maximumLineCount: actionRow.visible ? 2 : 3
        textFormat: Text.PlainText
    }

    Row {
        id: actionRow
        objectName: "notificationActionRow"
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 6
        spacing: 6
        visible: root.active

        Repeater {
            model: root.primaryActionCount

            NotificationButton {
                id: primaryActionButton
                objectName: "notificationPrimaryAction"
                required property int index
                readonly property var notificationAction:
                    root.actionAt(index)
                readonly property bool hasNotificationAction:
                    notificationAction !== null
                    && notificationAction !== undefined
                height: root.px(30)
                width: root.px(96)
                enabled: hasNotificationAction
                         && !Boolean(root.presentation.operationBusy)
                text: hasNotificationAction
                      ? String(notificationAction.label ?? "") : ""
                theme: root.theme
                focusPolicy: Qt.TabFocus
                Accessible.role: Accessible.Button
                Accessible.name: text
                onClicked: {
                    if (hasNotificationAction)
                        root.presentation.invokeAction(
                            root.notificationId,
                            String(notificationAction.key))
                }
            }
        }

        NotificationButton {
            id: moreButton
            objectName: "notificationMoreActions"
            height: root.px(30)
            width: root.px(64)
            visible: root.actionCount > root.primaryActionCount
            enabled: !Boolean(root.presentation.operationBusy)
            text: qsTr("More")
            theme: root.theme
            focusPolicy: Qt.TabFocus
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("More notification actions")
            onClicked: overflowMenu.open()

            Menu {
                id: overflowMenu
                y: -height

                Repeater {
                    model: Math.max(0, root.actionCount - root.primaryActionCount)

                    MenuItem {
                        id: overflowActionItem
                        required property int index
                        readonly property var notificationAction:
                            root.actionAt(index + root.primaryActionCount)
                        readonly property bool hasNotificationAction:
                            notificationAction !== null
                            && notificationAction !== undefined
                        width: root.px(240)
                        enabled: hasNotificationAction
                                 && !Boolean(root.presentation.operationBusy)
                        text: hasNotificationAction
                              ? String(notificationAction.label ?? "") : ""
                        Accessible.name: text
                        contentItem: Text {
                            text: overflowActionItem.text
                            color: overflowActionItem.palette.buttonText
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                        }
                        onTriggered: {
                            if (hasNotificationAction)
                                root.presentation.invokeAction(
                                    root.notificationId,
                                    String(notificationAction.key))
                        }
                    }
                }
            }
        }

        NotificationButton {
            objectName: "notificationDismiss"
            height: root.px(30)
            width: root.px(84)
            visible: root.active
            enabled: !Boolean(root.presentation.operationBusy)
            text: qsTr("Dismiss")
            theme: root.theme
            focusPolicy: Qt.TabFocus
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Dismiss notification")
            onClicked: root.presentation.dismiss(root.notificationId)
        }
    }
}
