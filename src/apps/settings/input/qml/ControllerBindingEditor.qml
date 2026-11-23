// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

InputEditorDialog {
    id: root
    required property var binding
    required property var controllerModel
    required property string controllerId
    required property string pageId
    property var macroModel:null
    property bool macroEditing:false
    property var macroDraft:({})
    property string macroId:binding.macro ?? ""
    property string action: binding.action === "shortcut" ? "combination" : binding.action
    property bool awaitingSave:false
    property string failure: ""
    readonly property bool stale: controllerId !== controllerModel.selectedId || pageId !== (controllerModel.currentPage.id ?? "") || !controllerModel.available
    readonly property var controller: controllerModel.selected
    readonly property bool hasGyro: Boolean(controller.hasGyro ?? (controller.template
        && ["dualsense", "playstation", "nintendo"].includes(controller.family)))
    readonly property var value: action === "combination" ? combination.value
        : action === "macro" ? ({action:"macro", macro:macroId})
        : action === "text" ? ({action: action, text: textBlock.text})
        : (action === "switch-page" || action === "hold-page") ? ({action: action, page: target.currentValue ?? ""}) : ({action: action})
    readonly property string validation: action === "macro" && (!macroModel || !macroModel.available || !macroModel.macros.some(macro => macro.id === macroId)) ? qsTr("Choose a saved macro or create one.") : controllerModel.bindingError(value)
    parent: T.Overlay.overlay
    anchors.centerIn: parent
    width: Math.max(0, Math.min(740, (parent?.width ?? 772) - 32))
    height: Math.max(0, Math.min(implicitHeight, (parent?.height ?? 792) - 32))
    modal: true
    focus: true
    objectName: "controllerBindingEditor"
    title: qsTr("Configure %1").arg(binding.label)
    closePolicy: T.Popup.CloseOnEscape
    onOpened: actionChoice.focusCategory()
    Connections {
        target:root.controllerModel
        function onEditCompleted(ok) {
            if (!root.awaitingSave) return
            root.awaitingSave = false
            if (ok) root.close(); else root.failure = root.controllerModel.errorText || qsTr("The binding was not saved. Your draft is still here.")
        }
    }
    contentItem: T.ScrollView {
        clip: true
        implicitHeight: body.implicitHeight
        contentWidth: availableWidth
        contentHeight: body.implicitHeight
        ColumnLayout {
            id: body
            width: parent.width
            spacing: Tokens.space["3"]
            Label {
                Layout.fillWidth: true
                text: qsTr("Current binding · %1").arg(root.binding.summary ?? qsTr("Unassigned"))
                muted: true
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
            }
            ControllerActionPicker {
                id: actionChoice
                objectName: "controllerBindingType"
                Layout.fillWidth: true
                actions: root.controllerModel.actions
                action: root.action
                hasGyro: root.hasGyro
                onActionChosen: action => root.action = action
            }
            InputCombinationEditor {
                id: combination
                Layout.fillWidth: true
                visible: root.action === "combination"
                bindingModel: root.controllerModel
                initialBinding: root.controllerModel.combination(root.binding)
            }
            T.ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: 180
                visible: root.action === "text"
                clip: true
                contentWidth: availableWidth
                T.TextArea {
                    id: textBlock
                    objectName: "controllerTextBlock"
                    text: root.binding.text ?? ""
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    placeholderText: qsTr("Enter the text to insert, including line breaks…")
                    color: Tokens.fg.default
                    selectionColor: Tokens.accent.default
                    selectedTextColor: Tokens.accent.fg
                    font.family: Tokens.type.fontFamily
                    font.pointSize: Tokens.type.body
                    padding: Tokens.space["3"]
                    Accessible.name: qsTr("Text block")
                    background: Rectangle {
                        color: Tokens.bg.raised
                        radius: Tokens.radius.s
                        border.color: textBlock.activeFocus ? Tokens.focus.ring : Tokens.outline.strong
                        border.width: 1
                    }
                }
            }
            ComboBox {
                id: target
                objectName: "controllerTargetProfile"
                Layout.fillWidth: true
                visible: root.action === "switch-page" || root.action === "hold-page"
                model: root.controllerModel.pages
                textRole: "name"; valueRole: "id"
                currentIndex: Math.max(0, root.controllerModel.pages.findIndex(page => page.id === root.binding.page))
                Accessible.name: qsTr("Target button profile")
            }
            ComboBox {
                objectName: "controllerMacroChoice"
                visible:root.action === "macro"
                Layout.fillWidth:true
                model:root.macroModel ? root.macroModel.macros : []
                textRole:"name"; valueRole:"id"
                currentIndex:root.macroModel ? root.macroModel.macros.findIndex(macro => macro.id === root.macroId) : -1
                Accessible.name:qsTr("Macro to run")
                onActivated:index => root.macroId = root.macroModel.macros[index].id
            }
            Button { emphasized: false;
                objectName: "controllerMacroCreate"
                visible:root.action === "macro"
                text:qsTr("Create a macro…")
                enabled:root.macroModel !== null && root.macroModel.available && !root.macroModel.busy
                onClicked:{ root.macroDraft = root.macroModel.create(); root.macroEditing = true }
            }
            Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: {
                    switch (root.action) {
                    case "text": return qsTr("Inserts once per press, preserving Unicode and line breaks. Up to 4,096 UTF-8 bytes.")
                    case "dictate":
                    case "voice-command": return qsTr("Hold while speaking, then release to finish.")
                    case "hold-gyro": return qsTr("Move the pointer with the gyro while this control is held.")
                    case "toggle-gyro": return qsTr("Each press turns gyro mouse control on or off.")
                    case "hold-page": return qsTr("Use the target profile while this control is held.")
                    case "next-page":
                    case "previous-page":
                    case "switch-page": return qsTr("Change the active button profile when pressed.")
                    case "macro": return qsTr("Run a saved sequence when pressed.")
                    default: return ""
                    }
                }
                wrapMode: Text.Wrap
                muted: true
            }
            Label {
                objectName: "controllerBindingValidation"
                Layout.fillWidth: true
                text: root.stale ? qsTr("The selected controller or profile changed. Close and reopen this editor.") : root.failure.length > 0 ? root.failure : root.validation
                visible: text.length > 0
                wrapMode: Text.Wrap
                Accessible.role: Accessible.AlertMessage
            }

        }
    }
    Loader {
        active:root.macroEditing
        sourceComponent:InputMacroEditor {
            macroModel:root.macroModel; initialMacro:root.macroDraft; expected:""
            Component.onCompleted:open()
            onSaved:id => root.macroId = id
            onClosed:root.macroEditing = false
        }
    }
    footer: InputEditorFooter {
        Layout.fillWidth: true
        Item { Layout.fillWidth: true }
        Button { emphasized: false; text: qsTr("Cancel"); onClicked: root.close() }
        Button {
            objectName: "controllerBindingSave"
            text: qsTr("Save binding")
            emphasized: true
            enabled: !root.stale && !root.controllerModel.busy && root.validation.length === 0
            onClicked: {
                root.awaitingSave = true
                if (!root.controllerModel.saveBinding(root.binding.id, root.value, root.controllerId, root.pageId, root.binding)) {
                    root.awaitingSave = false
                    root.failure = qsTr("This binding could not be saved. Check the controller and profile, then try again.")
                }
            }
        }
    }
}
