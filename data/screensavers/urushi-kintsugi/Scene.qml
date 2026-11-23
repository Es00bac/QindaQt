// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes

// Kintsugi Nocturne (ADR-0465): passive Urushi lacquer & washi screensaver and
// lock-screen scene. Every visual state is a pure function of `seconds`, so a
// quiet frame cadence holds smoothly without timers or internal drift.
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false

    readonly property bool moving: !reducedMotion && configuration.motion !== false
    readonly property real time: moving ? seconds : 0
    readonly property var pictures: [
        "urushi-kintsugi-night",
        "urushi-vermilion-moon",
        "urushi-celadon-mist",
        "urushi-washi-gold"
    ]
    readonly property var captions: [
        "KINTSUGI NIGHT",
        "VERMILION MOON",
        "CELADON MIST",
        "WASHI GOLD"
    ]
    readonly property var lightFlags: [false, false, false, true]
    readonly property int fixedIndex: pictures.indexOf(String(configuration.picture ?? "cycle"))
    readonly property string clockStyle: String(configuration.clockStyle ?? "editorial")
    readonly property real period: 60 * Math.max(1, Math.min(30, Number(configuration.minutes ?? 3)))
    readonly property real fadeSeconds: 4.5

    readonly property int slot: fixedIndex >= 0 ? 0 : Math.floor(seconds / period)
    readonly property int currentIndex: fixedIndex >= 0 ? fixedIndex : slot % pictures.length
    readonly property int nextIndex: fixedIndex >= 0 ? fixedIndex : (slot + 1) % pictures.length
    readonly property real blend: {
        if (fixedIndex >= 0)
            return 0
        const remaining = period - (seconds - slot * period)
        if (remaining >= fadeSeconds || reducedMotion)
            return 0
        const t = 1 - remaining / fadeSeconds
        return t * t * (3 - 2 * t)
    }
    readonly property int shownIndex: blend > 0.5 ? nextIndex : currentIndex
    readonly property bool lightPlate: Boolean(lightFlags[shownIndex])
    readonly property color inkColor: lightPlate ? "#1B161B" : "#F5EFE6"
    readonly property color mutedInk: lightPlate ? "#4E454E" : "#BDB2C2"
    readonly property color goldColor: lightPlate ? "#8C5808" : "#E8B85A"
    readonly property color vermilionColor: lightPlate ? "#B02E20" : "#F06A5B"

    readonly property string displayFace: {
        const families = Qt.fontFamilies()
        return families.indexOf("Zen Old Mincho") >= 0 ? "Zen Old Mincho" : "serif"
    }
    readonly property string bodyFace: {
        const families = Qt.fontFamilies()
        return families.indexOf("Zen Kaku Gothic New") >= 0 ? "Zen Kaku Gothic New" : "sans-serif"
    }

    readonly property var wallNow: {
        void Math.floor(seconds / 15)
        return new Date()
    }
    readonly property int dayOfYear: {
        const now = wallNow
        const start = new Date(now.getFullYear(), 0, 0)
        const shift = (start.getTimezoneOffset() - now.getTimezoneOffset()) * 60000
        return Math.floor((now.getTime() - start.getTime() + shift) / 86400000)
    }

    Rectangle { anchors.fill: parent; color: "#0D0B0E" }

    // Breathing parallax crossfade across Urushi plates.
    Repeater {
        model: root.pictures.length
        delegate: Image {
            required property int index
            readonly property real share: index === root.currentIndex ? 1 - root.blend
                : index === root.nextIndex ? root.blend : 0
            anchors.centerIn: parent
            width: root.width * 1.06
            height: root.height * 1.06
            anchors.horizontalCenterOffset: Math.sin(root.time * 0.022 + index * 1.3) * root.width * 0.014
            anchors.verticalCenterOffset: Math.cos(root.time * 0.017 + index * 0.9) * root.height * 0.011
            source: "assets/" + root.pictures[index] + ".png"
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            smooth: true
            mipmap: true
            opacity: share
            visible: share > 0
        }
    }

    // Counter-rotating burnished-gold astrolabe inlay rings.
    Item {
        id: astrolabe
        readonly property real ringSpan: Math.min(root.width, root.height) * 0.44
        width: ringSpan
        height: ringSpan
        x: root.width * 0.72 - width / 2
        y: root.height * 0.48 - height / 2
        opacity: root.lightPlate ? 0.42 : 0.56

        Shape {
            id: outerArc
            anchors.fill: parent
            rotation: root.time * 1.4
            ShapePath {
                fillColor: "transparent"
                strokeColor: root.goldColor
                strokeWidth: 1.5
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: outerArc.width / 2
                    centerY: outerArc.height / 2
                    radiusX: outerArc.width * 0.48
                    radiusY: outerArc.height * 0.48
                    startAngle: -38
                    sweepAngle: 225
                }
            }
        }

        Shape {
            id: innerArc
            anchors.fill: parent
            rotation: -root.time * 2.1
            ShapePath {
                fillColor: "transparent"
                strokeColor: root.goldColor
                strokeWidth: 1.0
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: innerArc.width / 2
                    centerY: innerArc.height / 2
                    radiusX: innerArc.width * 0.34
                    radiusY: innerArc.height * 0.34
                    startAngle: 40
                    sweepAngle: 195
                }
            }
            Rectangle {
                readonly property real rad: innerArc.width * 0.34
                readonly property real ang: 40 * Math.PI / 180
                x: innerArc.width / 2 + Math.cos(ang) * rad - 3.5
                y: innerArc.height / 2 + Math.sin(ang) * rad - 3.5
                width: 7
                height: 7
                radius: 3.5
                color: root.vermilionColor
            }
        }
    }

    // Rising golden leaf embers & quiet atmospheric motes.
    Item {
        id: embers
        anchors.fill: parent
        visible: root.moving
        Repeater {
            model: 56
            delegate: Rectangle {
                required property int index
                readonly property real s1: Math.abs((Math.sin(index * 127.1 + 3.1) * 43758.5453) % 1)
                readonly property real s2: Math.abs((Math.sin(index * 311.7 + 7.7) * 19173.13) % 1)
                readonly property real s3: Math.abs((Math.sin(index * 73.3 + 1.9) * 5541.7) % 1)
                readonly property real speed: 0.012 + s1 * 0.022
                readonly property real rise: (s2 + root.time * speed) % 1.15
                readonly property real sway: Math.sin(root.time * (0.4 + s3 * 0.6) + index) * 18
                x: (0.28 + s3 * 0.70) * root.width + sway
                y: (1.08 - rise) * root.height
                width: 2 + s1 * 3.5
                height: width
                radius: width / 2
                color: index % 6 === 0 ? root.vermilionColor : root.goldColor
                opacity: Math.sin(Math.min(1, Math.max(0, rise / 1.15)) * Math.PI)
                         * (0.14 + 0.38 * (0.5 + 0.5 * Math.sin(root.time * 1.4 + index * 2.1)))
            }
        }
    }

    // Editorial Mincho timepiece and plate caption in the quiet left margin.
    Column {
        visible: root.clockStyle !== "off"
        x: Math.max(36, root.width * 0.045)
        y: Math.max(36, root.height * 0.08)
        spacing: 10

        Rectangle {
            visible: root.clockStyle === "editorial"
            width: badgeText.implicitWidth + 22
            height: badgeText.implicitHeight + 10
            radius: height / 2
            color: Qt.alpha(root.goldColor, root.lightPlate ? 0.14 : 0.18)
            border.width: 1
            border.color: Qt.alpha(root.goldColor, 0.55)

            Text {
                id: badgeText
                anchors.centerIn: parent
                text: "DAY " + root.dayOfYear + "  ·  " + root.captions[root.shownIndex]
                color: root.goldColor
                font.family: root.bodyFace
                font.weight: Font.DemiBold
                font.pixelSize: Math.max(11, root.height * 0.013)
                font.letterSpacing: 1.4
            }
        }

        Text {
            text: Qt.formatTime(root.wallNow, Qt.locale().timeFormat(Locale.ShortFormat))
            color: root.inkColor
            opacity: 0.92
            font.family: root.displayFace
            font.weight: Font.Medium
            font.pixelSize: Math.max(44, root.height * (root.clockStyle === "editorial" ? 0.085 : 0.062))
            font.features: { "tnum": 1 }
        }

        // Tapered gold filigree hairline with diamond knot.
        Item {
            visible: root.clockStyle === "editorial"
            width: Math.max(200, root.width * 0.18)
            height: 9
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 1
                color: root.goldColor
                opacity: 0.45
            }
            Rectangle {
                anchors.centerIn: parent
                width: 6
                height: 6
                rotation: 45
                color: root.goldColor
                opacity: 0.85
            }
        }

        Text {
            text: Qt.locale().toString(root.wallNow, "dddd, d MMMM yyyy")
            color: root.mutedInk
            opacity: 0.88
            font.family: root.bodyFace
            font.weight: Font.Medium
            font.pixelSize: Math.max(15, root.height * 0.020)
            font.letterSpacing: 0.6
        }
    }
}
