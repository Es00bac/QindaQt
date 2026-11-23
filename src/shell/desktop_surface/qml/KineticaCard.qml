// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// Kinetica desktop poster timepiece (ADR-0466): non-interactive Swiss-Risograph
// poster card with bold 2px ink outline, solid 6px diagonal offset block shadow,
// halftone corner screen, offset drop-text time numerals, and a 31-dot monthly
// calendar progress matrix.
Item {
    id: root
    objectName: "kineticaCard"

    property var settings: ({})
    property var outputRects: ({})
    property string screenName: ""
    property bool primary: true
    property real surfaceWidth: 0
    property real surfaceHeight: 0
    property rect avoidRect: Qt.rect(0, 0, 0, 0)
    property date currentTime: new Date()
    property bool clockRunning: true

    readonly property bool onThisSurface: primary
    readonly property string corner: {
        const c = String(settings?.corner ?? "bottom-left")
        return ["top-left", "top-right", "bottom-left", "bottom-right"].includes(c)
            ? c : "bottom-left"
    }
    readonly property var screenRect: outputRects[screenName]
        ?? ({x: 0, y: 0, width: surfaceWidth, height: surfaceHeight})
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property real margin: Math.round(28 * growth)
    readonly property real cardWidth: Math.round(274 * growth)
    readonly property real cardHeight: Math.round(234 * growth)

    readonly property bool dark: Tokens.ready
        ? ((0.2126 * Tokens.bg.base.r + 0.7152 * Tokens.bg.base.g + 0.0722 * Tokens.bg.base.b) < 0.45)
        : true
    readonly property color fillCol: Tokens.ready ? Tokens.bg.base : (dark ? "#101742" : "#F7F9FD")
    readonly property color inkCol: Tokens.ready ? Tokens.outline.divider : (dark ? "#6E82FF" : "#182A96")
    readonly property color shadowCol: dark ? "#030516" : "#15258F"
    readonly property color coralCol: dark ? "#FF527B" : "#E0214A"
    readonly property color voltCol: dark ? "#CEFF3A" : "#B8F000"
    readonly property color cyanCol: dark ? "#38F2FF" : "#1B3BF5"

    readonly property string displayFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        for (const name of ["Unbounded", "Exo 2", "URW Gothic", "Barlow Condensed"]) {
            if (families.indexOf(name) >= 0) return name
        }
        return Tokens.type.fontFamily
    }
    readonly property string monoFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        for (const name of ["JetBrains Mono", "Space Mono", "Hack"]) {
            if (families.indexOf(name) >= 0) return name
        }
        return Tokens.type.monoFamily ?? "monospace"
    }

    function dayOfYear(date) {
        const start = new Date(date.getFullYear(), 0, 0)
        const offset = (start.getTimezoneOffset() - date.getTimezoneOffset()) * 60000
        return Math.floor((date.getTime() - start.getTime() + offset) / 86400000)
    }

    function daysInMonth(date) {
        return new Date(date.getFullYear(), date.getMonth() + 1, 0).getDate()
    }

    readonly property int todayNum: currentTime.getDate()
    readonly property int monthDays: daysInMonth(currentTime)

    readonly property real baseX: corner.endsWith("right")
        ? Math.max(margin, screenRect.width - cardWidth - margin)
        : margin
    readonly property real baseY: corner.startsWith("bottom")
        ? Math.max(margin, screenRect.height - cardHeight - margin)
        : margin

    visible: onThisSurface && screenRect.width > 0 && screenRect.height > 0
    x: baseX
    y: {
        const a = avoidRect
        if (a.width <= 0 || a.height <= 0) return baseY
        const overlapsX = baseX < a.x + a.width && baseX + cardWidth > a.x
        const overlapsY = baseY < a.y + a.height && baseY + cardHeight > a.y
        if (!overlapsX || !overlapsY) return baseY
        return corner.startsWith("bottom")
            ? Math.max(margin, a.y - cardHeight - 16)
            : Math.min(screenRect.height - cardHeight - margin, a.y + a.height + 16)
    }
    width: cardWidth
    height: cardHeight

    Timer {
        objectName: "kineticaCardMinuteTimer"
        interval: 15000
        repeat: true
        running: root.clockRunning && root.visible
        triggeredOnStart: true
        onTriggered: root.currentTime = new Date()
    }

    C.PressPlate {
        id: plate
        objectName: "kineticaCardPlate"
        anchors.fill: parent
        fill: root.fillCol
        inkColor: root.inkCol
        shadowColor: root.shadowCol
        accentColor: root.coralCol
        secondaryAccent: root.voltCol
        tertiaryAccent: root.cyanCol
        radius: 6
        borderWidth: 2.0
        shadowOffset: 6.0
        halftone: true
        registrationEdge: "top"
    }

    Column {
        anchors.fill: parent
        anchors.topMargin: Math.round(14 * root.growth)
        anchors.leftMargin: Math.round(16 * root.growth)
        anchors.rightMargin: Math.round(20 * root.growth)
        anchors.bottomMargin: Math.round(16 * root.growth)
        spacing: Math.round(7 * root.growth)

        Row {
            width: parent.width

            Text {
                objectName: "kineticaCardStamp"
                text: "KINETICA // 01"
                color: root.dark ? root.cyanCol : root.inkCol
                font.family: root.monoFace
                font.pointSize: (Tokens.type.caption ?? 8.5) * 0.82
                font.weight: Font.Bold
                font.letterSpacing: 1.4
            }

            Item { width: Math.max(8, parent.width - 178 * root.growth); height: 1 }

            Rectangle {
                width: dayBadge.implicitWidth + 10
                height: dayBadge.implicitHeight + 4
                radius: 2
                color: root.coralCol
                border.width: 1
                border.color: root.dark ? "#F7F8FC" : "#0D154A"

                Text {
                    id: dayBadge
                    objectName: "kineticaCardDay"
                    anchors.centerIn: parent
                    text: "D" + root.dayOfYear(root.currentTime)
                    color: root.dark ? "#090E29" : "#FFFFFF"
                    font.family: root.monoFace
                    font.pointSize: (Tokens.type.caption ?? 8.5) * 0.78
                    font.weight: Font.Black
                    font.features: { "tnum": 1 }
                }
            }
        }

        // Bold graphic time numerals with hard-edge diagonal offset drop shadow.
        Item {
            width: parent.width
            height: timeMain.implicitHeight + 4

            Text {
                x: 3
                y: 3
                text: Qt.formatTime(root.currentTime, "HH:mm")
                color: root.shadowCol
                font.family: root.displayFace
                font.pointSize: (Tokens.type.body ?? 10) * 3.1
                font.weight: Font.Black
                font.features: { "tnum": 1 }
            }

            Text {
                id: timeMain
                objectName: "kineticaCardTime"
                text: Qt.formatTime(root.currentTime, "HH:mm")
                color: Tokens.ready ? Tokens.fg.default : "#F7F8FC"
                font.family: root.displayFace
                font.pointSize: (Tokens.type.body ?? 10) * 3.1
                font.weight: Font.Black
                font.features: { "tnum": 1 }
            }
        }

        Text {
            objectName: "kineticaCardDate"
            text: Qt.locale().toString(root.currentTime, "ddd d MMM yyyy").toUpperCase()
            color: Tokens.ready ? Tokens.fg.muted : "#BCC6FF"
            font.family: root.monoFace
            font.pointSize: (Tokens.type.caption ?? 8.5) * 0.92
            font.weight: Font.Bold
            font.letterSpacing: 1.0
        }

        C.PressDivider {
            objectName: "kineticaCardDivider"
            width: parent.width
            height: 8
            inkColor: root.inkCol
            accentColor: root.voltCol
            vertical: false
        }

        // 31-dot monthly progress matrix (11 columns x 3 rows).
        Grid {
            objectName: "kineticaCardMatrix"
            columns: 11
            spacing: Math.round(6 * root.growth)

            Repeater {
                model: root.monthDays
                delegate: Rectangle {
                    required property int index
                    readonly property int dayIndex: index + 1
                    readonly property bool isToday: dayIndex === root.todayNum
                    readonly property bool isPast: dayIndex < root.todayNum

                    width: Math.round(14 * root.growth)
                    height: Math.round(14 * root.growth)
                    radius: isToday ? 2 : width / 2
                    color: isToday ? root.voltCol
                         : isPast ? root.coralCol
                         : "transparent"
                    border.width: isToday ? 1.8 : 1.3
                    border.color: isToday ? (root.dark ? "#F7F8FC" : "#0D154A")
                                : isPast ? root.coralCol
                                : Qt.alpha(root.inkCol, 0.72)
                }
            }
        }
    }
}
