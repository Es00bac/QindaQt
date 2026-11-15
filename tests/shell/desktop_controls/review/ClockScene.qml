// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0
import "../../../../src/shell/qml" as Shell

// The tape clock alone on the panel plate colour, in the active theme.
Rectangle {
    width: 160
    height: 28
    color: Tokens.bg.raised
    Shell.ClockTape {
        anchors.centerIn: parent
        dateText: "SUN 15 NOV"
        timeText: "11:40"
    }
}
