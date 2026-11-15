// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes

// The Lantern: three night paintings held still (ADR-0455). The scene is
// passive: everything it shows is a pure function of the host clock, so a
// suppressed frame simply holds the picture.
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false

    readonly property bool moving: !reducedMotion && configuration.motion !== false
    readonly property real time: moving ? seconds : 0
    readonly property var pictures: ["the-lantern", "the-climb", "the-marigold"]
    readonly property var captions: ["THE LANTERN", "THE CLIMB", "THE MARIGOLD"]
    readonly property int fixedIndex: pictures.indexOf(String(configuration.picture ?? "cycle"))
    readonly property real period: 60 * Math.max(1, Math.min(30, Number(configuration.minutes ?? 3)))
    readonly property real fadeSeconds: 4
    // AGENT-GUARD: the cycle reads the real clock even when drift is off, so
    // a still screen still changes its picture; only the cross-fade becomes
    // a cut under reduced motion.
    readonly property int slot: fixedIndex >= 0 ? 0 : Math.floor(seconds / period)
    readonly property int currentIndex: fixedIndex >= 0 ? fixedIndex : slot % pictures.length
    readonly property int nextIndex: fixedIndex >= 0 ? fixedIndex : (slot + 1) % pictures.length
    readonly property real blend: {
        if (fixedIndex >= 0)
            return 0
        const remaining = period - (seconds - slot * period)
        if (remaining >= fadeSeconds)
            return 0
        if (reducedMotion)
            return 0
        const t = 1 - remaining / fadeSeconds
        return t * t * (3 - 2 * t)
    }
    readonly property string signage: Qt.fontFamilies().indexOf("Barlow") >= 0 ? "Barlow" : "sans-serif"
    readonly property int dayOfYear: {
        void Math.floor(seconds / 60)
        const now = new Date()
        const start = new Date(now.getFullYear(), 0, 0)
        // Local midnights are not 24 hours apart across a clock change.
        const shift = (start.getTimezoneOffset() - now.getTimezoneOffset()) * 60000
        return Math.floor((now.getTime() - start.getTime() + shift) / 86400000)
    }

    Rectangle { anchors.fill: parent; color: "#0A1218" }

    Repeater {
        model: root.pictures.length
        delegate: Image {
            id: still
            required property int index
            readonly property real share: index === root.currentIndex ? 1 - root.blend
                : index === root.nextIndex ? root.blend : 0
            anchors.centerIn: parent
            // A slow drift toward the picture's lit side; never enough to show an edge.
            width: root.width * 1.05
            height: root.height * 1.05
            anchors.horizontalCenterOffset: Math.sin(root.time * 0.021 + index) * root.width * 0.012
            anchors.verticalCenterOffset: Math.cos(root.time * 0.017 + index) * root.height * 0.010
            source: "assets/" + root.pictures[index] + ".png"
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            smooth: true
            mipmap: true
            opacity: share
            visible: share > 0
        }
    }

    // Rain falls only down the shaft. Each streak is a pure function of time.
    Item {
        id: rain
        anchors.fill: parent
        readonly property real share: 0 === root.currentIndex ? 1 - root.blend
            : 0 === root.nextIndex ? root.blend : 0
        visible: root.moving && share > 0
        opacity: share
        Repeater {
            model: 64
            delegate: Rectangle {
                required property int index
                readonly property real seed: (Math.sin(index * 127.1) * 43758.5453) % 1
                readonly property real lane: Math.abs((Math.sin(index * 311.7) * 9173.13) % 1)
                readonly property real pace: 0.55 + Math.abs(seed) * 0.5
                readonly property real fall: (lane + root.time * pace) % 1.25
                x: (0.30 + Math.abs((Math.sin(index * 73.3) * 5541.7) % 1) * 0.72) * root.width
                y: (fall - 0.15) * root.height
                width: index % 5 === 0 ? 2 : 1
                height: root.height * (0.035 + Math.abs(seed) * 0.05)
                rotation: 5
                antialiasing: true
                color: "#F3EBDD"
                opacity: 0.06 + Math.abs(seed) * 0.12
            }
        }
    }

    // Label tape, top left: the day of the year, then the picture's name.
    Column {
        x: Math.max(28, root.width * 0.035)
        y: Math.max(28, root.height * 0.06)
        spacing: 10
        Item {
            id: tape
            readonly property real textSize: Math.max(13, root.height * 0.017)
            width: tapeText.implicitWidth + 28
            height: Math.max(24, root.height * 0.032)
            Shape {
                anchors.fill: parent
                // AGENT-GUARD: name the tape by id. Inside a ShapePath `parent`
                // is not the Shape, and the outline silently takes the size of
                // whatever it resolves to (it once covered the whole screen).
                ShapePath {
                    fillColor: "#F3EBDD"
                    strokeColor: "transparent"
                    startX: 0; startY: 0
                    PathLine { x: tape.width; y: 0 }
                    PathLine { x: tape.width - 4; y: tape.height / 2 }
                    PathLine { x: tape.width; y: tape.height }
                    PathLine { x: 0; y: tape.height }
                    PathLine { x: 4; y: tape.height / 2 }
                    PathLine { x: 0; y: 0 }
                }
            }
            Text {
                id: tapeText
                anchors.centerIn: parent
                text: "DAY " + root.dayOfYear
                color: "#0A1218"
                font.family: root.signage
                font.weight: Font.DemiBold
                font.pixelSize: tape.textSize
                font.letterSpacing: tape.textSize * 0.06
            }
        }
        Text {
            readonly property real textSize: Math.max(26, root.height * 0.046)
            text: root.captions[root.blend > 0.5 ? root.nextIndex : root.currentIndex]
            color: "#F3EBDD"
            opacity: 0.82
            font.family: root.signage
            font.weight: Font.ExtraBold
            font.pixelSize: textSize
            font.letterSpacing: textSize * 0.02
        }
        // A seam: a hairline with three stitches at its start.
        Item {
            width: Math.max(180, root.width * 0.14)
            height: 9
            Rectangle { y: 4; width: parent.width; height: 1; color: "#F3EBDD"; opacity: 0.3 }
            Repeater {
                model: 3
                delegate: Rectangle {
                    required property int index
                    x: 4 * (index + 1); width: 1; height: 9; color: "#F3EBDD"; opacity: 0.55
                }
            }
        }
    }
}
