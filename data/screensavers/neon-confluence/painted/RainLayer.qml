// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: rain
    property real seconds: 0
    property real strength: 1
    property bool foreground: false
    width: 1672; height: 941
    clip: true
    // Two fixed depth planes, deterministic at scrub/replay and bounded at54
    // strokes each. No emitter, particles allocation, blur or private timer.
    Repeater {
        model: rain.foreground ? 38 : 54
        delegate: Rectangle {
            required property int index
            readonly property real seed: ((index*73+19)%101)/101
            readonly property real time: Math.floor(rain.seconds*24)/24
            readonly property real distance: (time*(rain.foreground ? 820 : 420)+seed*1130)%1130
            x: ((index*181+time*32)%1810)-60
            y: distance-100
            width: rain.foreground ? 1.1 : 0.65
            height: rain.foreground ? 21+seed*15 : 9+seed*11
            rotation: 8
            color: rain.foreground ? "#72a4b8" : "#6c93a8"
            opacity: rain.strength*(rain.foreground ? 0.16 : 0.11)*(0.5+seed/2)
        }
    }
}
