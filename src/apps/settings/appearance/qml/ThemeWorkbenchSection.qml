// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

ColumnLayout {
    id: root
    required property var workbench
    required property bool busy
    property bool paletteOpen: true
    property bool materialsOpen: false
    property bool motionOpen: false
    property bool jsonOpen: false
    Layout.fillWidth: true
    spacing: Tokens.space["2"]
    SectionHeader {
        Layout.fillWidth: true
        title: qsTr("Your theme")
        description: qsTr("Save a personal copy, preview it here, then Apply to use it. Saving an already active personal copy updates it live.")
    }
    TextField {
        objectName: "personalThemeName"
        Layout.fillWidth: true
        text: root.workbench.name
        enabled: !root.busy
        accessibleDescription: qsTr("Personal theme name")
        onEditingFinished: root.workbench.setName(text)
    }
    Button {
        Layout.fillWidth: true
        text: root.paletteOpen ? qsTr("Hide palette") : qsTr("Edit palette")
        onClicked: root.paletteOpen = !root.paletteOpen
    }
    Repeater {
        model: root.paletteOpen ? root.workbench.colorRoles : []
        delegate: RowLayout {
            id: colorRow
            required property string modelData
            required property int index
            readonly property var row: root.workbench.colors[index] ?? ({})
            Layout.fillWidth: true
            Rectangle {
                width: 28; height: 28; radius: 4
                color: colorRow.row.value || "transparent"
                border.width: 1; border.color: Tokens.outline.divider
            }
            Label { Layout.fillWidth: true; text: colorRow.modelData }
            TextField {
                objectName: "personalThemeColor_" + colorRow.modelData
                Layout.preferredWidth: 145
                text: colorRow.row.value || ""
                enabled: !root.busy
                accessibleDescription: qsTr("Color for %1, in hexadecimal").arg(colorRow.modelData)
                onEditingFinished: root.workbench.setColor(colorRow.modelData, text)
            }
        }
    }
    Button {
        Layout.fillWidth: true
        text: root.materialsOpen ? qsTr("Hide surfaces") : qsTr("Edit surfaces and corners")
        onClicked: root.materialsOpen = !root.materialsOpen
    }
    Repeater {
        model: root.materialsOpen ? ["panel", "popup", "menu", "containerChrome", "decoration", "desktopIcons"] : []
        delegate: FormSurface {
            id: surfaceCard
            required property string modelData
            required property int index
            readonly property var row: root.workbench.surfaces[index] ?? ({})
            Layout.fillWidth: true
            padding: Tokens.space["3"]
            contentItem: ColumnLayout {
                Label {
                    Layout.fillWidth: true
                    text: ({ panel: qsTr("Panels and dock"), popup: qsTr("Popups"), menu: qsTr("Menus"),
                        containerChrome: qsTr("Container frames"), decoration: qsTr("Window frames"),
                        desktopIcons: qsTr("Desktop icon labels") })[surfaceCard.modelData]
                    font.weight: Font.DemiBold
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("Opacity"); Layout.fillWidth: true }
                    T.SpinBox {
                        from: 0; to: 100; stepSize: 5; editable: true
                        value: Math.round((surfaceCard.row.opacity ?? 1) * 100)
                        enabled: !root.busy
                        onValueModified: root.workbench.setSurface(surfaceCard.modelData, "opacity", value / 100)
                    }
                    Label { text: "%" }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("Corner radius"); Layout.fillWidth: true }
                    T.SpinBox {
                        from: 0; to: 32; editable: true
                        value: surfaceCard.row.radius ?? 0
                        enabled: !root.busy
                        onValueModified: root.workbench.setRadius(surfaceCard.modelData, value)
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Switch {
                        Layout.fillWidth: true
                        text: qsTr("Background blur")
                        checked: surfaceCard.row.blur === true
                        enabled: !root.busy
                        onClicked: root.workbench.setSurface(surfaceCard.modelData, "blur", !surfaceCard.row.blur)
                    }
                    Switch {
                        text: qsTr("Highlight")
                        checked: surfaceCard.row.highlight === true
                        enabled: !root.busy
                        onClicked: root.workbench.setSurface(surfaceCard.modelData, "highlight", !surfaceCard.row.highlight)
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("Border strength"); Layout.fillWidth: true }
                    T.SpinBox {
                        from: 0; to: 100; stepSize: 5; editable: true
                        value: Math.round((surfaceCard.row.border ?? 1) * 100)
                        enabled: !root.busy
                        onValueModified: root.workbench.setSurface(surfaceCard.modelData, "border", value / 100)
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Label { text: qsTr("Shadow strength"); Layout.fillWidth: true }
                    T.SpinBox {
                        from: 0; to: 200; stepSize: 5; editable: true
                        value: Math.round((surfaceCard.row.shadow ?? 1) * 100)
                        enabled: !root.busy
                        onValueModified: root.workbench.setSurface(surfaceCard.modelData, "shadow", value / 100)
                    }
                }
            }
        }
    }
    Label {
        Layout.fillWidth: true
        visible: root.materialsOpen
        text: qsTr("Opaque surfaces with blur off cost less to draw. Accessibility contrast and reduced-transparency settings still apply. Independent decoration documents can override frame materials.")
        wrapMode: Text.Wrap; muted: true
    }
    Button {
        Layout.fillWidth: true
        text: root.motionOpen ? qsTr("Hide motion") : qsTr("Edit motion timings")
        onClicked: root.motionOpen = !root.motionOpen
    }
    Repeater {
        model: root.motionOpen ? ["popup", "menu", "rollup", "hover"] : []
        delegate: RowLayout {
            id: motionRow
            required property string modelData
            required property int index
            readonly property var row: root.workbench.motions[index] ?? ({})
            Layout.fillWidth: true
            Label { Layout.fillWidth: true; text: motionRow.modelData }
            T.SpinBox {
                from: 0; to: 1000; stepSize: 10; editable: true
                value: motionRow.row.duration ?? 0
                enabled: !root.busy
                onValueModified: root.workbench.setMotion(motionRow.modelData, value, motionRow.row.easing)
            }
            Label { text: qsTr("ms") }
            ComboBox {
                Layout.preferredWidth: 160
                readonly property var easings: ["standard", "emphasized", "decelerate", "linear"]
                model: easings
                currentIndex: easings.indexOf(motionRow.row.easing)
                enabled: !root.busy
                onActivated: index => root.workbench.setMotion(motionRow.modelData, motionRow.row.duration, easings[index])
            }
        }
    }
    Button {
        Layout.fillWidth: true
        text: root.jsonOpen ? qsTr("Hide theme data") : qsTr("Edit complete theme data…")
        onClicked: root.jsonOpen = !root.jsonOpen
    }
    Loader {
        Layout.fillWidth: true
        active: root.jsonOpen
        sourceComponent: ColumnLayout {
            Layout.fillWidth: true
            T.ScrollView {
                Layout.fillWidth: true; Layout.preferredHeight: 260
                T.TextArea { id: rawData; text: root.workbench.json; wrapMode: TextEdit.NoWrap; selectByMouse: true }
            }
            Button {
                text: qsTr("Validate theme data")
                available: !root.busy
                onClicked: root.workbench.setJson(rawData.text)
            }
        }
    }
    Label {
        objectName: "personalThemeError"
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.workbench.errorText
        wrapMode: Text.Wrap
        Accessible.role: Accessible.AlertMessage
    }
    Button {
        objectName: "personalThemeSave"
        Layout.fillWidth: true
        text: qsTr("Save and preview personal theme")
        available: root.workbench.active && !root.busy
        emphasized: true
        onClicked: root.workbench.save()
    }
    Label {
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.workbench.savedPath ? qsTr("Saved: %1").arg(root.workbench.savedPath) : ""
        wrapMode: Text.Wrap; muted: true
    }
}
