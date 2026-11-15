// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Property-compatible double of the compiled QindaQt.Controls ChamferPlate
// (src/controls/src/plate_items.h). It paints nothing: the shell QML tests
// assert which plates exist and what they are told, never their pixels (the
// review dumps render the real item).
Item {
    enum Corner { NoCorner = 0, TopLeft = 1, TopRight = 2, BottomLeft = 4, BottomRight = 8,
                  Issued = 9, AllCorners = 15 }
    enum Edge { LeftEdge, TopEdge, RightEdge, BottomEdge }
    property color color: "transparent"
    property color borderColor: "transparent"
    property real borderWidth: 0
    property real chamfer: 6
    property int corners: ChamferPlate.Issued
    property color insetColor: "transparent"
    property real insetMargin: 3
    property color stripeColor: "transparent"
    property real stripeWidth: 3
    property int stripeEdge: ChamferPlate.LeftEdge
}
