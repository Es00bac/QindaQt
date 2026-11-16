// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

ColumnLayout {
    id: root
    required property var inputSettings
    readonly property var controllers: inputSettings.controllers
    readonly property var selected: controllers.selected
    readonly property var config: selected.config ?? ({})
    readonly property bool editable: controllers.available && !controllers.busy
    readonly property bool playstation: selected.family === "playstation" || selected.family === "dualsense"
    readonly property bool hasTouchpad: Boolean(selected.hasTouchpad ?? (selected.template && playstation))
    readonly property bool hasGyro: Boolean(selected.hasGyro ?? (selected.template && (playstation || selected.family === "nintendo")))
    readonly property bool hasLeftStick: selected.hasLeftStick ?? true
    readonly property bool hasRightStick: selected.hasRightStick ?? true
    readonly property bool hasStick: hasLeftStick || hasRightStick
    readonly property Item firstFocusTarget: controllers.available ? controllerChoice : retryButton
    signal captureActivityChanged(bool active)
    signal audioSettingsRequested()
    Component.onCompleted: { controllers.refresh(); if (inputSettings.macros) inputSettings.macros.refresh() }
    spacing: Tokens.space["2"]

    SectionHeader { Layout.fillWidth: true; title: qsTr("Controllers") }
    DegradedNotice {
        Layout.fillWidth: true
        visible: !root.controllers.available
        reason: root.controllers.errorText
    }
    Button {
        id: retryButton
        objectName: "controllerRefresh"
        visible: !root.controllers.available
        text: qsTr("Refresh controllers")
        onClicked: root.controllers.refresh()
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available
        label: qsTr("Controller or defaults")
        description: qsTr("Family defaults can be set before a controller is connected")
        editor: ComboBox {
            id: controllerChoice
            objectName: "controllerChoice"
            width: root.width >= 580 ? 320 : Math.max(0, Math.min(270, root.width - (root.width >= 480 ? 240 : 0)))
            model: root.controllers.controllers
            textRole: "displayName"
            valueRole: "id"
            currentIndex: Math.max(0, root.controllers.controllers.findIndex(entry => entry.id === root.controllers.selectedId))
            enabled: !root.controllers.busy
            Accessible.name: qsTr("Controller or family defaults")
            onActivated: index => {
                root.controllers.select(root.controllers.controllers[index].id)
                currentIndex = Qt.binding(() => Math.max(0, root.controllers.controllers.findIndex(entry => entry.id === root.controllers.selectedId)))
            }
        }
    }
    Label {
        objectName: "controllerStatus"
        Layout.fillWidth: true
        text: root.controllers.errorText.length > 0 ? root.controllers.errorText : root.controllers.statusText
        wrapMode: Text.Wrap
        Accessible.role: Accessible.AlertMessage
        Accessible.name: text
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available
        label: qsTr("Desktop control")
        description: qsTr("Enable this controller’s desktop bindings")
        editor: Switch {
            objectName: "controllerEnabled"
            checked: root.config.enabled ?? true
            enabled: root.editable
            onToggled: {
                root.controllers.setOption("enabled", checked)
                checked = Qt.binding(() => root.config.enabled ?? true)
            }
        }
    }
    ControllerVisualMapper {
        id: mapper
        Layout.fillWidth: true
        visible: root.controllers.available && root.controllers.selectedId.length > 0
        controllerModel: root.controllers
        macroModel: root.inputSettings.macros ?? null
        onCaptureActivityChanged: active => root.captureActivityChanged(active)
    }
    ControllerPagesSection {
        Layout.fillWidth: true
        visible: mapper.visible
        controllerModel: root.controllers
        buttons: mapper.controls.map(control => control.binding)
        onCaptureActivityChanged: active => root.captureActivityChanged(active)
    }
    SectionHeader {
        Layout.fillWidth: true
        visible: root.controllers.available && (root.hasStick || root.hasTouchpad || root.hasGyro)
        title: qsTr("Mouse control")
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available && root.hasStick
        label: qsTr("Pointer stick")
        description: root.hasLeftStick && root.hasRightStick ? qsTr("The other stick scrolls") : ""
        editor: ComboBox {
            objectName: "controllerPointerStick"
            width: 220
            model: [
                { value: "left", label: root.hasRightStick ? qsTr("Left stick") : qsTr("Joystick"), shown: root.hasLeftStick },
                { value: "right", label: root.hasLeftStick ? qsTr("Right stick") : qsTr("Joystick"), shown: root.hasRightStick },
                { value: "off", label: qsTr("Off"), shown: true }
            ].filter(choice => choice.shown)
            textRole: "label"; valueRole: "value"
            currentIndex: model.findIndex(choice => choice.value === root.config.pointerStick)
            enabled: root.editable
            onActivated: index => {
                root.controllers.setOption("pointerStick", model[index].value)
                currentIndex = Qt.binding(() => model.findIndex(choice => choice.value === root.config.pointerStick))
            }
        }
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available && (root.hasStick || root.hasTouchpad)
        label: qsTr("Pointer speed")
        editor: Slider {
            objectName: "controllerPointerSpeed"
            from: 100; to: 3000; stepSize: 100
            value: root.config.pointerSpeed ?? 1000
            enabled: root.editable
            accessibleName: qsTr("Controller pointer speed")
            onMoved: if (!pressed) {
                root.controllers.setOption("pointerSpeed", value)
                value = Qt.binding(() => root.config.pointerSpeed ?? 1000)
            }
            onPressedChanged: if (!pressed) {
                if (Math.abs(value - (root.config.pointerSpeed ?? 1000)) > 1) root.controllers.setOption("pointerSpeed", value)
                value = Qt.binding(() => root.config.pointerSpeed ?? 1000)
            }
        }
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available && root.hasStick
        label: qsTr("Stick dead zone")
        description: qsTr("Increase this if the pointer drifts when the stick is centered")
        editor: Slider {
            objectName: "controllerDeadzone"
            from: 0.05; to: 0.6; stepSize: 0.01
            value: root.config.deadzone ?? 0.18
            enabled: root.editable
            accessibleName: qsTr("Controller stick dead zone")
            onMoved: if (!pressed) {
                root.controllers.setOption("deadzone", value)
                value = Qt.binding(() => root.config.deadzone ?? 0.18)
            }
            onPressedChanged: if (!pressed) {
                if (Math.abs(value - (root.config.deadzone ?? 0.18)) > 0.005) root.controllers.setOption("deadzone", value)
                value = Qt.binding(() => root.config.deadzone ?? 0.18)
            }
        }
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available && root.hasTouchpad
        label: qsTr("Touchpad mouse")
        description: qsTr("Slide a finger on the controller touchpad to move the pointer")
        editor: Switch {
            objectName: "controllerTouchpad"
            checked: root.config.touchpad ?? true
            enabled: root.editable
            onToggled: {
                root.controllers.setOption("touchpad", checked)
                checked = Qt.binding(() => root.config.touchpad ?? true)
            }
        }
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available && root.hasGyro
        label: qsTr("Always-on gyro")
        description: qsTr("Touch/contact bindings can also enable gyro temporarily")
        editor: Switch {
            objectName: "controllerGyro"
            checked: root.config.gyro ?? false
            enabled: root.editable
            onToggled: {
                root.controllers.setOption("gyro", checked)
                checked = Qt.binding(() => root.config.gyro ?? false)
            }
        }
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available && root.hasGyro
        label: qsTr("Gyro sensitivity")
        editor: Slider {
            objectName: "controllerGyroSpeed"
            from: 50; to: 2000; stepSize: 50
            value: root.config.gyroSpeed ?? 650
            enabled: root.editable
            accessibleName: qsTr("Controller gyro sensitivity")
            onMoved: if (!pressed) {
                root.controllers.setOption("gyroSpeed", value)
                value = Qt.binding(() => root.config.gyroSpeed ?? 650)
            }
            onPressedChanged: if (!pressed) {
                if (Math.abs(value - (root.config.gyroSpeed ?? 650)) > 1) root.controllers.setOption("gyroSpeed", value)
                value = Qt.binding(() => root.config.gyroSpeed ?? 650)
            }
        }
    }
    FormRow {
        Layout.fillWidth: true
        visible: root.controllers.available && root.playstation
        label: qsTr("Controller microphone")
        description: qsTr("Connect a DualSense by USB and select its input in Audio settings. Dictation uses the selected default microphone.")
        editor: Button { text: qsTr("Audio settings"); onClicked: root.audioSettingsRequested() }
    }

    Button {
        objectName: "controllerReset"
        visible: root.controllers.available
        text: qsTr("Restore controller defaults")
        enabled: root.editable
        onClicked: root.controllers.reset()
    }
}
