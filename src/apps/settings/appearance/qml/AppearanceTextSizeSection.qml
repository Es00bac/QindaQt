// SPDX-License-Identifier: LGPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

// "Text and size" (ADR-0456): one-tap text size presets writing the shared
// fonts.pointSize draft, the effective size once Accessibility's text scale
// applies, a live sample, and the interface density choice. Everything is a
// draft edit like the other sections; Apply confirms it.
ColumnLayout {
    id: root

    required property var appearanceSettings
    required property bool editorBusy
    property var navigation: null
    property var accessibilitySettings: null

    readonly property var draftValues: appearanceSettings.draft
    readonly property Item firstFocusTarget: presetRow.firstChoice
    // Text scale belongs to the Accessibility route; this page only reads it.
    readonly property real textScale: accessibilitySettings !== null
                                      && accessibilitySettings.textScale > 0
                                      ? accessibilitySettings.textScale : 1.0
    readonly property real draftPointSize: Number(draftValues["fonts.pointSize"] ?? 10)
    readonly property real effectivePointSize: draftPointSize * textScale
    readonly property var presets: [
        { token: "10", label: qsTr("Small") },
        { token: "11", label: qsTr("Standard") },
        { token: "13", label: qsTr("Large") },
        { token: "15", label: qsTr("Larger") },
        { token: "18", label: qsTr("Largest") }
    ]

    Layout.fillWidth: true
    spacing: Tokens.space["2"]

    function setDraft(key, value) {
        root.appearanceSettings.setDraftValue(key, value)
    }

    SectionHeader {
        Layout.fillWidth: true
        title: qsTr("Text and size")
        description: ""
    }

    FormRow {
        Layout.fillWidth: true
        label: qsTr("Text size")
        description: qsTr("One tap sets the interface font size; the slider under Fonts fine-tunes it")
        errorMessage: root.appearanceSettings.fieldErrors["fonts.pointSize"] ?? ""
        editor: presetRow

        SegmentedChoiceRow {
            id: presetRow
            objectName: "appearanceTextSizePresets"
            choices: root.presets
            currentValue: String(root.draftPointSize)
            editable: root.appearanceSettings.canEdit && !root.editorBusy
            descriptionPrefix: qsTr("Text size")
            onChoicePicked: token => root.setDraft("fonts.pointSize", Number(token))
        }
    }

    Label {
        objectName: "appearanceTextSizeEffective"
        Layout.fillWidth: true
        text: qsTr("Effective size: %1 pt (%2 pt x %3 text scale)")
                  .arg(root.effectivePointSize.toFixed(1))
                  .arg(root.draftPointSize.toFixed(1))
                  .arg(root.textScale.toFixed(2))
        wrapMode: Text.Wrap
        muted: true
        Accessible.name: text
    }

    Button {
        objectName: "appearanceTextSizeAccessibilityLink"
        visible: root.navigation !== null
        emphasized: false
        text: qsTr("Text scale in Accessibility")
        accessibleDescription: qsTr("Open Accessibility to change the text scale")
        onClicked: root.navigation.selectRoute("accessibility")
    }

    Label {
        objectName: "appearanceTextSizeBodySample"
        Layout.fillWidth: true
        text: qsTr("Body text: the quick brown fox jumps over the lazy dog")
        font.pointSize: root.effectivePointSize
        wrapMode: Text.Wrap
        Accessible.name: text
    }

    Label {
        objectName: "appearanceTextSizeCaptionSample"
        Layout.fillWidth: true
        text: qsTr("Caption text: 0123456789")
        // Same ratio as the QST-1 caption role to body (see Tokens.type).
        font.pointSize: root.effectivePointSize
                        * (Tokens.type.body > 0 ? Tokens.type.caption / Tokens.type.body : 0.85)
        wrapMode: Text.Wrap
        muted: true
        Accessible.name: text
    }

    FormRow {
        Layout.fillWidth: true
        label: qsTr("Interface density")
        description: qsTr("Spacing and control size in QindaQt applications")
        errorMessage: root.appearanceSettings.fieldErrors["appearance.density"] ?? ""
        editor: densityRow

        SegmentedChoiceRow {
            id: densityRow
            objectName: "appearanceDensityChoices"
            choices: [
                { token: "compact", label: qsTr("Compact") },
                { token: "standard", label: qsTr("Standard") },
                { token: "comfortable", label: qsTr("Comfortable") },
                { token: "spacious", label: qsTr("Spacious") }
            ]
            currentValue: String(root.draftValues["appearance.density"] ?? "standard")
            editable: root.appearanceSettings.canEdit && !root.editorBusy
            descriptionPrefix: qsTr("Interface density")
            onChoicePicked: token => root.setDraft("appearance.density", token)
        }
    }
}
