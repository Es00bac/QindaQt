// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false
    readonly property var settings: ["market", "bridge", "rooftop", "terminal", "last-train"]
    readonly property real duration: configuration.sceneSeconds || 45
    readonly property int fixedSetting: settings.indexOf(configuration.setting)
    readonly property int segment: fixedSetting >= 0 || reducedMotion ? Math.max(0, fixedSetting) : Math.floor(seconds / duration)
    readonly property int currentSetting: segment % settings.length
    readonly property real phase: reducedMotion ? 0 : seconds % duration
    readonly property real transition: fixedSetting >= 0 || reducedMotion ? 0 : Math.max(0, Math.min(1, (phase - duration + 3) / 3))
    clip: true
    Rectangle { anchors.fill: parent; color: "#08111c" }
    // Two stable image roles alternate instead of reallocating all five large
    // textures. A role loads its NEXT painting while invisible; transition is
    // held until decoding finishes. No per-frame image decoding or CPU canvas.
    Repeater {
        model: 2
        delegate: Item {
            id: layer
            required property int index
            readonly property bool current: root.segment % 2 === index
            readonly property int settingIndex: current ? root.currentSetting : (root.currentSetting + 1) % root.settings.length
            anchors.fill: parent
            z: current ? 0 : 1
            opacity: current ? 1 : picture.status === Image.Ready ? root.transition : 0
            Image {
                id: picture
                source: Qt.resolvedUrl("assets/" + root.settings[layer.settingIndex] + ".png")
                asynchronous: true; cache: false
                fillMode: Image.PreserveAspectCrop
                width: parent.width * 1.055; height: parent.height * 1.055
                x: -parent.width * 0.027 + (root.reducedMotion ? 0 : Math.sin(root.seconds * 0.018) * parent.width * 0.012)
                y: -parent.height * 0.027 + (root.reducedMotion ? 0 : Math.cos(root.seconds * 0.012) * parent.height * 0.009)
            }
        }
    }
    // Restrained light spill and airborne moisture give the paintings depth.
    // Original characters remain drawn intact; no elastic photo deformation.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#00122234" }
            GradientStop { position: 0.68; color: "#00122234" }
            GradientStop { position: 1; color: "#70101a26" }
        }
    }
    Rectangle {
        x: root.width * 0.51; y: -root.height * 0.1
        width: root.width * 0.45; height: root.height * 1.2; rotation: -18
        color: root.currentSetting === 3 ? "#f0d5b5" : "#48bfc1"
        opacity: root.reducedMotion ? 0.015 : 0.018 + Math.sin(root.seconds * 0.7) * 0.007
    }
    Repeater {
        model: root.configuration.rain !== false && root.currentSetting < 3 && !root.reducedMotion ? 56 : 0
        delegate: Rectangle {
            required property int index
            readonly property real depth: 0.25 + (index % 7) / 9
            x: ((index * 0.6180339 + root.seconds * 0.009 * depth) % 1) * root.width
            y: ((index * 0.381966 + root.seconds * 0.23 * depth) % 1) * (root.height + 55) - 55
            width: depth > 0.8 ? 1.1 : 0.7; height: 8 + depth * 27
            rotation: 15; color: "#c5e3e6"; opacity: 0.07 + depth * 0.1
        }
    }
    Column {
        anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 32
        spacing: 8
        Text {
            anchors.right: parent.right
            text: ["01 / UNDER THE VIADUCT", "02 / CROSSING LEVELS", "03 / SOMETHING WORTH REPAIRING", "04 / BETWEEN DEPARTURES", "05 / THE CITY GOES HOME"][root.currentSetting]
            color: "#eff4eb"; font.family: "monospace"; font.pixelSize: 11; font.letterSpacing: 2
            style: Text.Outline; styleColor: "#111e2a"
        }
        Rectangle { anchors.right: parent.right; width: 160; height: 2; color: "#456a78"
            Rectangle { width: parent.width * (root.phase / root.duration); height: 2; color: "#b4d5c7" }
        }
    }
}
