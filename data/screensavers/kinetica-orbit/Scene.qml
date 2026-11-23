// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Kinetica Printworks — custom animated graphic-press screensaver (ADR-0466).
Item {
    id: root

    property var telemetry: ({})
    property var configuration: ({})
    property bool preview: false

    readonly property bool animate: (configuration?.motion ?? true) !== false
    readonly property string clockStyle: String(configuration?.clockStyle ?? "poster")
    readonly property string hudDensity: String(configuration?.hudDensity ?? "compact")
    property date now: new Date()
    property real phase: 0.0

    readonly property string displayFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        for (const name of ["Unbounded", "Exo 2", "URW Gothic", "Barlow Condensed"]) {
            if (families.indexOf(name) >= 0) return name
        }
        return "sans-serif"
    }
    readonly property string monoFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        for (const name of ["JetBrains Mono", "Space Mono", "Hack"]) {
            if (families.indexOf(name) >= 0) return name
        }
        return "monospace"
    }

    Rectangle {
        anchors.fill: parent
        color: "#090E29"
    }

    Image {
        anchors.fill: parent
        source: Qt.resolvedUrl("assets/backdrop-grid.png")
        fillMode: Image.PreserveAspectCrop
        smooth: true
    }

    // Counter-orbiting Risograph halftone discs.
    Item {
        id: orbitalStage
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height) * 0.92
        height: width

        Image {
            width: parent.width * 0.62
            height: width
            source: Qt.resolvedUrl("assets/disc-coral.png")
            x: parent.width * 0.5 - width * 0.5 + Math.cos(root.phase * 0.7) * parent.width * 0.14
            y: parent.height * 0.5 - height * 0.5 + Math.sin(root.phase * 0.7) * parent.height * 0.10
            rotation: root.phase * 18.0
            opacity: 0.92
            smooth: true
        }

        Image {
            width: parent.width * 0.50
            height: width
            source: Qt.resolvedUrl("assets/disc-cyan.png")
            x: parent.width * 0.5 - width * 0.5 + Math.cos(root.phase * -0.55 + 2.1) * parent.width * 0.18
            y: parent.height * 0.5 - height * 0.5 + Math.sin(root.phase * -0.55 + 2.1) * parent.height * 0.14
            rotation: -root.phase * 14.0
            opacity: 0.86
            smooth: true
        }

        Image {
            width: parent.width * 0.40
            height: width
            source: Qt.resolvedUrl("assets/disc-volt.png")
            x: parent.width * 0.5 - width * 0.5 + Math.cos(root.phase * 0.95 + 4.2) * parent.width * 0.21
            y: parent.height * 0.5 - height * 0.5 + Math.sin(root.phase * 0.95 + 4.2) * parent.height * 0.16
            rotation: root.phase * 24.0
            opacity: 0.88
            smooth: true
        }

        // Crisp geometric Bauhaus orbital ring & sweeping registration crosshair.
        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.78
            height: width
            radius: width / 2
            color: "transparent"
            border.width: 3
            border.color: "#F7F8FC"
            opacity: 0.75
        }

        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.94
            height: 2
            color: "#CEFF3A"
            opacity: 0.55
            rotation: root.phase * 10.0
        }
    }

    // Offset-shadowed Kinetica graphic poster clock plaque.
    Item {
        visible: root.clockStyle !== "off"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: Math.round(parent.width * 0.04)
        anchors.bottomMargin: Math.round(parent.height * 0.045)
        width: Math.round(Math.min(460, parent.width * 0.36))
        height: Math.round(Math.min(200, parent.height * 0.24))

        // Hard offset shadow
        Rectangle {
            x: 8; y: 8
            width: parent.width - 8; height: parent.height - 8
            radius: 6
            color: "#030516"
        }

        Rectangle {
            width: parent.width - 8; height: parent.height - 8
            radius: 6
            color: "#101742"
            border.width: 2.5
            border.color: "#6E82FF"
            clip: true

            Column {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 8
                Rectangle { width: 8; height: parent.height / 3; color: "#FF527B" }
                Rectangle { width: 8; height: parent.height / 3; color: "#CEFF3A" }
                Rectangle { width: 8; height: parent.height / 3; color: "#38F2FF" }
            }

            Column {
                anchors.fill: parent
                anchors.leftMargin: 24
                anchors.rightMargin: 18
                anchors.topMargin: 14
                spacing: 6

                Text {
                    text: "KINETICA // PRINTWORKS"
                    color: "#38F2FF"
                    font.family: root.monoFace
                    font.pixelSize: Math.max(10, Math.round(parent.height * 0.08))
                    font.bold: true
                    font.letterSpacing: 2.0
                }

                Item {
                    width: parent.width
                    height: Math.round(parent.height * 0.46)

                    Text {
                        x: 4; y: 4
                        text: Qt.formatTime(root.now, "HH:mm")
                        color: "#030516"
                        font.family: root.displayFace
                        font.pixelSize: Math.max(32, Math.round(parent.height * 0.88))
                        font.weight: Font.Black
                    }
                    Text {
                        text: Qt.formatTime(root.now, "HH:mm")
                        color: "#F7F8FC"
                        font.family: root.displayFace
                        font.pixelSize: Math.max(32, Math.round(parent.height * 0.88))
                        font.weight: Font.Black
                    }
                }

                // Live seconds sweep bar
                Rectangle {
                    width: parent.width
                    height: 6
                    radius: 2
                    color: "#18215C"
                    border.width: 1
                    border.color: "#6E82FF"

                    Rectangle {
                        height: parent.height
                        radius: 2
                        width: parent.width * ((root.now.getSeconds() + 1) / 60.0)
                        color: "#CEFF3A"
                    }
                }

                Text {
                    text: Qt.locale().toString(root.now, "dddd · d MMMM yyyy").toUpperCase()
                          + (root.hudDensity === "full" && root.telemetry?.batteryPercent !== undefined
                             ? ("   //   BAT " + root.telemetry.batteryPercent + "%") : "")
                    color: "#BCC6FF"
                    font.family: root.monoFace
                    font.pixelSize: Math.max(10, Math.round(parent.height * 0.085))
                    font.bold: true
                    font.letterSpacing: 1.0
                }
            }
        }
    }

    Timer {
        interval: 33
        repeat: true
        running: root.animate
        onTriggered: root.phase += 0.012
    }

    Timer {
        interval: 1000
        repeat: true
        running: true
        triggeredOnStart: true
        onTriggered: root.now = new Date()
    }
}
