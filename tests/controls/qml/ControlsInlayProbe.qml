// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

Rectangle {
    id: root
    width: 480
    height: 200
    color: Tokens.bg.base

    C.InlayPlate {
        id: restingPlate
        objectName: "restingInlayPlate"
        x: 20
        y: 20
        width: 130
        height: 60
        radius: 10
        color: Tokens.bg.raised
        borderColor: Tokens.outline.divider
        inlayColor: "transparent"
    }

    C.InlayPlate {
        id: activePlate
        objectName: "activeInlayPlate"
        x: 170
        y: 20
        width: 130
        height: 60
        radius: 10
        color: Tokens.bg.highest
        borderColor: Tokens.outline.strong
        inlayColor: Tokens.accent.default
        inlayWidth: 3.5
        inlayEdge: C.InlayPlate.LeftEdge
    }

    C.InlayPlate {
        id: bottomRailPlate
        objectName: "bottomRailInlayPlate"
        x: 320
        y: 20
        width: 140
        height: 60
        radius: 10
        color: Tokens.bg.highest
        borderColor: Tokens.outline.strong
        inlayColor: Tokens.accent.default
        inlayWidth: 3.5
        inlayEdge: C.InlayPlate.BottomEdge
    }

    C.InlayDivider {
        id: hDivider
        objectName: "horizontalInlayDivider"
        x: 20
        y: 120
        width: 200
        height: 6
        color: Tokens.accent.default
        knot: true
    }

    C.InlayDivider {
        id: vDivider
        objectName: "verticalInlayDivider"
        x: 260
        y: 100
        width: 6
        height: 80
        color: Tokens.accent.default
        orientation: Qt.Vertical
        knot: true
    }
}
