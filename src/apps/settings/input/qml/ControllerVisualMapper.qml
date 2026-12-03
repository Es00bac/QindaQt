// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0
import "ControllerLayouts.js" as Layouts

ColumnLayout {
    id: root
    required property var controllerModel
    property var macroModel: null
    signal captureActivityChanged(bool active)
    readonly property bool editable: controllerModel.available && !controllerModel.busy
    readonly property string profileId: controllerModel.selectedId
    readonly property var page: controllerModel.currentPage
    readonly property var autoLayout: Layouts.automatic(controllerModel.selected)
    readonly property var layout: Layouts.byId(controllerModel.controllerPicture) ?? autoLayout
    readonly property var pictureChoices: [{id: "", name: qsTr("Automatic · %1").arg(autoLayout.name)}].concat(Layouts.pictures())
    readonly property var controls: Layouts.project(layout, controllerModel.selected, controllerModel.buttons, macroModel?.macros ?? [])
    readonly property var filtered: controls.filter(control =>
        (control.binding.label + " " + control.binding.summary).toLowerCase().includes(bindingSearch.text.trim().toLowerCase()))
    readonly property var annotated: filtered.filter(control => control.hasAnchor)
    readonly property var other: filtered.filter(control => !control.hasAnchor)
    property string pictureError: ""
    property var draft: null

    spacing: Tokens.space["2"]
    onProfileIdChanged: pictureError = ""

    function edit(binding) {
        if (!editable || draft !== null) return
        draft = { binding: binding, controller: profileId, page: page.id }
    }

    function pictureIndex() {
        return Math.max(0, pictureChoices.findIndex(choice => choice.id === controllerModel.controllerPicture))
    }

    SectionHeader { Layout.fillWidth: true; title: qsTr("Button map") }

    GridLayout {
        Layout.fillWidth: true
        columns: root.width >= 490 ? 2 : 1
        columnSpacing: Tokens.space["4"]
        rowSpacing: Tokens.space["2"]

        ColumnLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Edit profile"); font.weight: Font.DemiBold }
            ComboBox {
                objectName: "controllerActiveProfile"
                Layout.fillWidth: true
                model: root.controllerModel.pages
                textRole: "name"
                valueRole: "id"
                currentIndex: Math.max(0, root.controllerModel.pages.findIndex(page => page.id === root.page.id))
                enabled: root.editable
                Accessible.name: qsTr("Button profile to edit")
                onActivated: index => {
                    root.controllerModel.selectPage(root.controllerModel.pages[index].id)
                    currentIndex = Qt.binding(() => Math.max(0, root.controllerModel.pages.findIndex(page => page.id === root.page.id)))
                }
            }
        }
        ColumnLayout {
            Layout.fillWidth: true
            Label { text: qsTr("Controller picture"); font.weight: Font.DemiBold }
            ComboBox {
                objectName: "controllerPictureChoice"
                Layout.fillWidth: true
                model: root.pictureChoices
                textRole: "name"
                valueRole: "id"
                currentIndex: root.pictureIndex()
                enabled: root.editable
                Accessible.name: qsTr("Controller picture")
                onActivated: index => {
                    const ok = root.controllerModel.setControllerPicture(root.pictureChoices[index].id)
                    root.pictureError = ok ? "" : qsTr("The controller picture preference could not be saved.")
                    currentIndex = Qt.binding(() => root.pictureIndex())
                }
            }
        }
    }

    Label {
        Layout.fillWidth: true
        text: root.pictureError
        visible: text.length > 0
        wrapMode: Text.Wrap
        Accessible.role: Accessible.AlertMessage
    }

    ControllerDiagram {
        objectName: "controllerDiagram"
        Layout.fillWidth: true
        visible: Boolean(root.layout.image)
        source: root.layout.image ? Qt.resolvedUrl("controller-art/" + root.layout.image + ".png") : ""
        controls: root.annotated
        editable: root.editable
        onControlChosen: control => root.edit(control)
    }

    TextField {
        id: bindingSearch
        objectName: "controllerBindingSearch"
        Layout.fillWidth: true
        visible: root.controls.length > 0
        placeholderText: qsTr("Find a control or action…")
        accessibleName: qsTr("Find a controller control or action")
    }

    Label {
        Layout.fillWidth: true
        visible: root.filtered.length === 0 || (Boolean(root.layout.image) && root.other.length > 0)
        text: root.filtered.length === 0
              ? root.controls.length === 0 ? qsTr("This controller has no reported button controls.") : qsTr("No matching controls.")
              : qsTr("Additional controls")
        wrapMode: Text.Wrap
        muted: true
    }

    GridLayout {
        Layout.fillWidth: true
        visible: root.other.length > 0
        columns: root.width >= 680 ? 3 : root.width >= 400 ? 2 : 1
        Repeater {
            model: root.other
            delegate: ControllerMapButton {
                required property var modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                objectName: "controllerMapControl_" + modelData.binding.id
                text: modelData.binding.label
                summary: modelData.binding.summary
                available: root.editable
                onClicked: root.edit(modelData.binding)
            }
        }
    }

    Loader {
        active: root.draft !== null
        sourceComponent: ControllerBindingEditor {
            binding: root.draft?.binding ?? ({})
            controllerModel: root.controllerModel
            macroModel: root.macroModel
            controllerId: root.draft?.controller ?? ""
            pageId: root.draft?.page ?? ""
            Component.onCompleted: {
                open()
                root.captureActivityChanged(true)
            }
            onClosed: {
                root.captureActivityChanged(false)
                root.draft = null
            }
        }
    }
}
