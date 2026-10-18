// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    required property var values
    property color ink: "#b8c294"
    property string title: "LOCAL SYSTEM"
    property int pointSize: 14
    height: pointSize+8
    Text { text: parent.title; color: parent.ink; font.family: "monospace"; font.bold: true; font.pixelSize: parent.pointSize }
    Text { anchors.right: parent.right; text: parent.values.status; color: parent.ink; font.family: "monospace"; font.pixelSize: parent.pointSize-1; opacity: 0.8 }
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: parent.ink; opacity: 0.35 }
}
