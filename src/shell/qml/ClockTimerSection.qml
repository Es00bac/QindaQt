// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// Built-in Focus Timer & Stopwatch inside the interactive Clock popup (ADR-0465).
// Pure in-memory timing with preset durations (5m, 15m, 25m) and elapsed mode.
ColumnLayout {
    id: root
    objectName: "clockTimerSection"

    property bool stopwatchMode: false
    property int durationSeconds: 1500
    property int remainingSeconds: 1500
    property int elapsedTenths: 0
    property bool running: false
    property bool finished: false

    spacing: Tokens.ready ? Tokens.space["2"] : 8

    function selectMinutes(minutes) {
        stopwatchMode = false
        running = false
        finished = false
        durationSeconds = minutes * 60
        remainingSeconds = durationSeconds
    }

    function toggleRun() {
        if (!stopwatchMode && remainingSeconds <= 0) {
            remainingSeconds = durationSeconds
            finished = false
        }
        finished = false
        running = !running
    }

    function reset() {
        running = false
        finished = false
        if (stopwatchMode) {
            elapsedTenths = 0
        } else {
            remainingSeconds = durationSeconds
        }
    }

    function formattedClock() {
        if (stopwatchMode) {
            const totalSeconds = Math.floor(elapsedTenths / 10)
            const tenths = elapsedTenths % 10
            const mins = Math.floor(totalSeconds / 60)
            const secs = totalSeconds % 60
            return (mins < 10 ? "0" : "") + mins + ":" + (secs < 10 ? "0" : "") + secs + "." + tenths
        }
        const mins = Math.floor(remainingSeconds / 60)
        const secs = remainingSeconds % 60
        return (mins < 10 ? "0" : "") + mins + ":" + (secs < 10 ? "0" : "") + secs
    }

    Timer {
        id: ticker
        interval: root.stopwatchMode ? 100 : 1000
        repeat: true
        running: root.running
        onTriggered: {
            if (root.stopwatchMode) {
                root.elapsedTenths += 1
            } else if (root.remainingSeconds > 1) {
                root.remainingSeconds -= 1
            } else {
                root.remainingSeconds = 0
                root.running = false
                root.finished = true
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Tokens.ready ? Tokens.space["2"] : 8

        C.Label {
            Layout.fillWidth: true
            text: root.stopwatchMode ? qsTr("Stopwatch") : qsTr("Focus timer")
            font.weight: Font.DemiBold
        }

        C.Button {
            objectName: "clockTimerModeButton"
            text: root.stopwatchMode ? qsTr("Timer") : qsTr("Stopwatch")
            emphasized: false
            implicitHeight: 30
            onClicked: {
                root.running = false
                root.finished = false
                root.stopwatchMode = !root.stopwatchMode
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: Tokens.ready ? Tokens.space["2"] : 8

        Text {
            objectName: "clockTimerReadout"
            Layout.fillWidth: true
            text: root.formattedClock()
            color: root.finished ? Tokens.accent.default : Tokens.fg.default
            font.family: Tokens.type.fontFamily
            font.pointSize: (Tokens.type.title ?? 13) * 1.15
            font.weight: Font.Bold
            font.features: { "tnum": 1 }
            Accessible.role: Accessible.StaticText
            Accessible.name: root.finished ? qsTr("Timer complete") : text
        }

        C.Button {
            objectName: "clockTimerToggleButton"
            text: root.running ? qsTr("Pause") : qsTr("Start")
            emphasized: !root.running
            implicitHeight: 32
            onClicked: root.toggleRun()
        }

        C.Button {
            objectName: "clockTimerResetButton"
            text: qsTr("Reset")
            emphasized: false
            implicitHeight: 32
            onClicked: root.reset()
        }
    }

    Rectangle {
        visible: !root.stopwatchMode
        Layout.fillWidth: true
        implicitHeight: 4
        radius: 2
        color: Qt.alpha(Tokens.fg.muted, 0.22)

        Rectangle {
            height: parent.height
            radius: 2
            width: root.durationSeconds > 0
                ? parent.width * Math.max(0, Math.min(1,
                    1 - root.remainingSeconds / root.durationSeconds))
                : 0
            color: Tokens.accent.default
        }
    }

    RowLayout {
        visible: !root.stopwatchMode
        Layout.fillWidth: true
        spacing: Tokens.ready ? Tokens.space["1"] : 4

        Repeater {
            model: [5, 15, 25]
            delegate: C.Button {
                required property int modelData
                objectName: "clockTimerPreset_" + modelData
                Layout.fillWidth: true
                Layout.preferredWidth: 0
                text: qsTr("%1m").arg(modelData)
                emphasized: root.durationSeconds === modelData * 60 && !root.running
                implicitHeight: 30
                onClicked: root.selectMinutes(modelData)
            }
        }
    }

    C.Label {
        objectName: "clockTimerCompleteLabel"
        visible: root.finished
        Layout.fillWidth: true
        text: qsTr("Focus session complete.")
        color: Tokens.accent.default
        Accessible.role: Accessible.AlertMessage
    }
}
