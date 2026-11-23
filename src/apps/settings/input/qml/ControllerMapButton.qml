// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

Button {
    id: root
    required property string summary
    property bool showSummary: true
    readonly property bool linkActive: hovered || activeFocus
    emphasized: false
    leftPadding: Tokens.space["2"]
    rightPadding: Tokens.space["2"]
    topPadding: Tokens.space["1"]
    bottomPadding: Tokens.space["1"]
    accessibleDescription: summary
    T.ToolTip.visible: hovered
    T.ToolTip.delay: 450
    T.ToolTip.text: qsTr("%1 · %2").arg(text).arg(summary)

    contentItem: ColumnLayout {
        spacing: 0
        Label {
            Layout.fillWidth: true
            text: root.text
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.pointSize: root.showSummary ? Tokens.type.body : Tokens.type.caption
            font.weight: Font.DemiBold
            muted: !root.enabled
            Accessible.ignored: true
        }
        Label {
            Layout.fillWidth: true
            visible: root.showSummary
            text: root.summary
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.pointSize: Tokens.type.caption
            muted: true
            Accessible.ignored: true
        }
    }
}
