// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0
ColumnLayout {
    id: root
    property var options: null
    visible: options !== null && options.rows.length > 0
    spacing: Tokens.space["2"]
    SectionHeader { Layout.fillWidth: true; title: qsTr("Scene settings") }
    Repeater {
        model: root.options ? root.options.rows : []
        delegate: RowLayout {
            id: row
            required property var modelData
            Layout.fillWidth: true
            enabled: root.options.available && !root.options.busy
            Label { Layout.fillWidth: true; text: row.modelData.label; wrapMode: Text.Wrap }
            Loader {
                sourceComponent: row.modelData.type === "boolean" ? booleanEditor
                    : row.modelData.type === "choice" ? choiceEditor : numberEditor
                Component {
                    id: booleanEditor
                    Switch {
                        checked: row.modelData.value
                        accessibleDescription: row.modelData.label
                        onToggled: root.options.setValue(row.modelData.key, checked)
                    }
                }
                Component {
                    id: choiceEditor
                    ComboBox {
                        model: row.modelData.choices
                        currentIndex: model.indexOf(row.modelData.value)
                        accessibleDescription: row.modelData.label
                        onActivated: root.options.setValue(row.modelData.key, currentText)
                    }
                }
                Component {
                    id: numberEditor
                    T.SpinBox {
                        from: row.modelData.minimum * (row.modelData.type === "number" ? 100 : 1)
                        to: row.modelData.maximum * (row.modelData.type === "number" ? 100 : 1)
                        value: row.modelData.value * (row.modelData.type === "number" ? 100 : 1)
                        editable: true
                        Accessible.name: row.modelData.label
                        textFromValue: function(value) { return Number(value / (row.modelData.type === "number" ? 100 : 1)).toString() }
                        valueFromText: function(text) { return Math.round(Number(text) * (row.modelData.type === "number" ? 100 : 1)) }
                        onValueModified: root.options.setValue(row.modelData.key, value / (row.modelData.type === "number" ? 100 : 1))
                    }
                }
            }
        }
    }
    Button {
        text: qsTr("Restore scene defaults")
        available: root.options !== null && root.options.available && !root.options.busy
        onClicked: root.options.restoreDefaults()
    }
    Label {
        Layout.fillWidth: true; wrapMode: Text.Wrap
        text: root.options ? root.options.errorText : ""
        visible: text.length > 0; Accessible.role: Accessible.AlertMessage
    }
    Label {
        Layout.fillWidth: true; wrapMode: Text.Wrap; muted: true
        text: qsTr("System and display telemetry stay enabled. Reduced motion follows Accessibility settings.")
    }
}
