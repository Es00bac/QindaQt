// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0
import QindaQt.Tokens 1.0

// The cut-corner vocabulary (ADR-0455) under test: fixed geometry on whole
// pixels so the test can name exact pixels at any scale factor.
Rectangle {
    id: root
    objectName: "platesProbeRoot"
    width: 480
    height: 200
    color: Tokens.bg.base

    ChamferPlate {
        objectName: "restingPlate"
        x: 20; y: 20; width: 120; height: 60
        color: Tokens.bg.raised
        chamfer: 12
    }
    ChamferPlate {
        objectName: "activePlate"
        x: 160; y: 20; width: 120; height: 60
        color: Tokens.bg.highest
        chamfer: 12
        stripeColor: Tokens.accent.default
        stripeWidth: 4
        insetColor: Qt.rgba(Tokens.fg.default.r, Tokens.fg.default.g, Tokens.fg.default.b, 0.14)
    }
    ChamferPlate {
        objectName: "tabPlate"
        x: 300; y: 20; width: 160; height: 60
        color: Tokens.bg.highest
        chamfer: 12
        corners: ChamferPlate.TopLeft
        borderColor: Tokens.outline.strong
        borderWidth: 1
    }
    StitchSeam {
        objectName: "horizontalSeam"
        x: 20; y: 100; width: 200; height: 9
        color: Tokens.fg.default
    }
    StitchSeam {
        objectName: "verticalSeam"
        x: 240; y: 96; width: 9; height: 80
        orientation: Qt.Vertical
        color: Tokens.fg.default
    }
    LabelTape {
        objectName: "tape"
        x: 20; y: 130; width: 160; height: 24
        color: Tokens.fg.default
        edgeColor: Qt.rgba(Tokens.bg.base.r, Tokens.bg.base.g, Tokens.bg.base.b, 0.18)
        notch: 4
        Text {
            anchors.centerIn: parent
            text: "DAY 319"
            color: Tokens.bg.base
            font.family: Tokens.type.fontFamily
            font.pixelSize: 12
            font.weight: Font.DemiBold
            font.letterSpacing: 0.8
        }
    }
}
