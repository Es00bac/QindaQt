// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick

Rectangle {
    property color borderColor: "transparent"
    property real borderWidth: 0
    property color sheenColor: "transparent"
    property color insetColor: "transparent"
    property real insetMargin: 2
    property color inlayColor: "transparent"
    property real inlayWidth: 2
    property int inlayEdge: 3
    enum Edge { LeftEdge, TopEdge, RightEdge, BottomEdge }
    border.color: borderColor
    border.width: borderWidth
}
