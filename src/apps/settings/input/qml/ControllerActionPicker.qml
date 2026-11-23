// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

ColumnLayout {
    id: root
    required property string action
    required property var actions
    required property bool hasGyro
    signal actionChosen(string action)
    readonly property var categories: [
        { label: qsTr("Keys & chords"), ids: ["combination", "accept", "back", "up", "down", "left", "right"] },
        { label: qsTr("Mouse"), ids: ["left-click", "right-click", "middle-click", "left-click-meta-shift",
            "right-click-meta-shift", "pointer-up", "pointer-down", "pointer-left", "pointer-right"] },
        { label: qsTr("Text"), ids: ["text"] },
        { label: qsTr("Macro"), ids: ["macro"] },
        { label: qsTr("Desktop"), ids: ["launcher", "overview", "next-window", "previous-window",
            "maximize", "close-window", "desktop-left", "desktop-right", "show-desktop", "screenshot", "dictate", "voice-command"] },
        { label: qsTr("Gyro"), ids: ["toggle-gyro", "hold-gyro"], visible: root.hasGyro },
        { label: qsTr("Profiles"), ids: ["next-page", "previous-page", "switch-page", "hold-page"] },
        { label: qsTr("Unassigned"), ids: ["none"] }
    ].filter(category => category.visible !== false || category.ids.includes(root.action))
    readonly property int categoryIndex: categories.findIndex(category => category.ids.includes(root.action))
    readonly property var choices: (categories[categoryIndex]?.ids ?? []).map(
        id => root.actions.find(action => action.value === id)).filter(Boolean)

    function focusCategory() {
        categoryButtons.itemAt(Math.max(0, categoryIndex))?.forceActiveFocus()
    }

    Flow {
        Layout.fillWidth: true
        spacing: Tokens.space["1"]
        Repeater {
            id: categoryButtons
            model: root.categories
            delegate: Button {
                required property int index
                required property var modelData
                objectName: "controllerActionCategory_" + modelData.ids[0]
                text: modelData.label
                implicitWidth: Math.max(72, implicitContentWidth + leftPadding + rightPadding)
                leftPadding: Tokens.space["3"]
                rightPadding: Tokens.space["3"]
                emphasized: index === root.categoryIndex
                Accessible.selected: emphasized
                onClicked: if (!emphasized) root.actionChosen(modelData.ids[0])
            }
        }
    }

    Flow {
        Layout.fillWidth: true
        visible: root.choices.length > 1
        spacing: Tokens.space["1"]
        Repeater {
            model: root.choices
            delegate: Button {
                required property var modelData
                objectName: "controllerAction_" + modelData.value
                text: modelData.label
                emphasized: modelData.value === root.action
                Accessible.selected: emphasized
                onClicked: root.actionChosen(modelData.value)
            }
        }
    }
}
