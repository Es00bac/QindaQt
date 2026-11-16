// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Controls 1.0

// One of each control that takes its implicit height from Tokens.size
// (ADR-0456), so the density test can read them at several densities.
Column {
    width: 400
    spacing: 4

    Button { objectName: "densityButton"; text: "Open" }
    ComboBox { objectName: "densityComboBox"; model: ["One"] }
    TextField { objectName: "densityTextField"; text: "x" }
    TabButton { objectName: "densityTabButton"; text: "Tab" }
    Switch { width: 200; objectName: "densitySwitch"; text: "On" }
    CheckBox { width: 200; objectName: "densityCheckBox"; text: "Yes" }
    Slider { objectName: "densitySlider" }
    TokenSwatch { objectName: "densitySwatch"; label: "Accent" }
}
