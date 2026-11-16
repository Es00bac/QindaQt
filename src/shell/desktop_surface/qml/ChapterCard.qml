// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// The chapter card (ADR-0455): the game opens each chapter with a strip of
// label tape carrying the day count, then the title. On the desktop it is a
// quiet date-and-time card on the wallpaper: DAY 319 / SUNDAY / 15 November
// and the time. It is the `chapter-card` desktop-zone applet.
//
// AGENT-CONTRACT: the card takes no input at all. It declares no pointer
// handler, so clicks, drags, the desktop context menu and marquee selection
// pass through to DesktopSurface's own handlers beneath it, and it never takes
// focus. DesktopSurface declares it BELOW the icon view and above the input
// layer, and creates it only when a ready `chapter-card` instance is present.
// AGENT-GUARD: text never sits on the wallpaper without the plate behind it;
// the plate is 94% opaque (fully opaque with reduced transparency or high
// contrast) so the wallpaper never decides the contrast.
// AGENT-NOTE: it sits in the surface's panel WORK AREA (ADR-0261), the same
// inset rectangle the icons use, 24 px in from the chosen corner. On the
// primary output only, like the shortcut note card. `avoidRect` is the
// surface-local rectangle of the shortcut note card; the chapter card yields
// (hides) rather than overlap it. Nothing publishes that rectangle yet (see
// DesktopSurface.noteBounds), so today the default is "no note known".
Item {
    id: root

    // The applet instance's settings (corner, showDayCount, format).
    property var settings: ({})
    // {name, x, y, width, height, workArea} per output, global frame.
    property var outputRects: []
    property string screenName: ""
    property bool primary: true
    property real surfaceWidth: parent ? parent.width : 0
    property real surfaceHeight: parent ? parent.height : 0
    property rect avoidRect: Qt.rect(0, 0, 0, 0)
    // Tests inject a fixed instant; production reads the clock.
    property var fixedNow: null
    property var current: new Date()
    readonly property var instant: fixedNow !== null ? fixedNow : current

    readonly property string corner: {
        const requested = String(settings?.corner ?? "bottom-left")
        return ["bottom-left", "bottom-right", "top-left", "top-right"]
            .indexOf(requested) >= 0 ? requested : "bottom-left"
    }
    readonly property bool showDayCount: settings?.showDayCount !== false
    readonly property string timeFormat: {
        switch (String(settings?.format ?? "locale")) {
        case "12-hour": return "h:mm AP"
        case "24-hour": return "HH:mm"
        default: return Qt.locale().timeFormat(Locale.ShortFormat)
        }
    }

    // Decided once: Barlow when it is installed, else the theme's face.
    readonly property string signageFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        return families.indexOf("Barlow") >= 0 ? "Barlow" : Tokens.type.fontFamily
    }

    function dayOfYear(date) {
        const start = new Date(date.getFullYear(), 0, 0)
        const offset = (start.getTimezoneOffset() - date.getTimezoneOffset()) * 60000
        return Math.floor((date.getTime() - start.getTime() + offset) / 86400000)
    }
    readonly property int dayNumber: dayOfYear(instant)
    readonly property string weekdayName: Qt.locale().dayName(instant.getDay(), Locale.LongFormat)
    readonly property string dateText: instant.getDate() + " "
        + Qt.locale().monthName(instant.getMonth(), Locale.LongFormat)
    readonly property string timeText: Qt.formatTime(instant, timeFormat)

    readonly property bool opaque: Tokens.accessibility.reducedTransparency
        || Tokens.accessibility.highContrast
    readonly property bool darkTape: Qt.color(Tokens.bg.raised).hslLightness < 0.5

    // The surface-local work area of this output.
    readonly property var ownRect: {
        for (const candidate of outputRects) {
            if (String(candidate.name) === screenName)
                return candidate
        }
        return { x: 0, y: 0, width: surfaceWidth, height: surfaceHeight }
    }
    readonly property var workArea: {
        const area = ownRect.workArea
        if (area === undefined || area === null
                || !(Number(area.width) > 0) || !(Number(area.height) > 0))
            return { x: ownRect.x, y: ownRect.y, width: ownRect.width, height: ownRect.height }
        return area
    }
    readonly property real areaX: Number(workArea.x) - Number(ownRect.x)
    readonly property real areaY: Number(workArea.y) - Number(ownRect.y)
    readonly property real inset: 24
    // ADR-0458: authored metrics are for the default 10 pt; the card's
    // non-text geometry grows with the confirmed text size (the text itself
    // follows the Tokens.type.body multiples below).
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)

    width: Math.max(Math.round(260 * growth), content.implicitWidth + 36)
    height: content.implicitHeight + 36
    x: corner.endsWith("left") ? areaX + inset
                               : areaX + Number(workArea.width) - inset - width
    y: corner.startsWith("top") ? areaY + inset
                                : areaY + Number(workArea.height) - inset - height

    readonly property bool overlapsAvoid: avoidRect.width > 0 && avoidRect.height > 0
        && x < avoidRect.x + avoidRect.width && x + width > avoidRect.x
        && y < avoidRect.y + avoidRect.height && y + height > avoidRect.y
    visible: primary && !overlapsAvoid

    objectName: "chapterCard"
    Accessible.role: Accessible.StaticText
    Accessible.name: weekdayName + " " + dateText + ", " + timeText
        + (showDayCount ? qsTr(", day %1").arg(dayNumber) : "")

    // One timer, aligned to the minute boundary: no per-second wakeups.
    Timer {
        id: minuteTimer
        objectName: "chapterCardMinuteTimer"
        running: root.fixedNow === null && root.visible
        repeat: false
        interval: 60000 - (Date.now() % 60000) + 20
        onTriggered: {
            root.current = new Date()
            interval = 60000 - (Date.now() % 60000) + 20
            restart()
        }
    }

    C.ChamferPlate {
        objectName: "chapterCardPlate"
        anchors.fill: parent
        corners: C.ChamferPlate.Issued
        chamfer: 10
        color: Qt.alpha(Tokens.bg.raised, root.opaque ? 1.0 : 0.94)
        insetColor: Qt.alpha(Tokens.fg.default, 0.14)
        insetMargin: 4
    }

    // AGENT-GUARD: laid out by hand, not with a Column: the card's width
    // follows the content's implicit width and the date row fills the card,
    // which a positioner would turn into a binding loop.
    Item {
        id: content
        x: 18
        y: 18
        readonly property real tapeHeight: Math.round(20 * root.growth)
        readonly property real tapeBlock: root.showDayCount ? tapeHeight + 6 : 0
        implicitWidth: Math.max(root.showDayCount ? tape.width : 0, weekday.implicitWidth,
                                dateLabel.implicitWidth + 24 + timeLabel.implicitWidth)
        implicitHeight: tapeBlock + weekday.implicitHeight + 6 + seam.height + 6
                        + timeLabel.implicitHeight
        width: root.width - 36

        Item {
            id: tapeRow
            visible: root.showDayCount
            width: tape.width
            height: content.tapeHeight

            C.LabelTape {
                id: tape
                objectName: "chapterCardTape"
                width: dayText.implicitWidth + Math.round(20 * root.growth)
                height: content.tapeHeight
                notch: 3
                color: root.darkTape ? Tokens.bg.base : Tokens.fg.default
                edgeColor: Qt.alpha(root.darkTape ? Tokens.fg.default : Tokens.bg.raised, 0.18)
            }
            Text {
                id: dayText
                objectName: "chapterCardDay"
                anchors.centerIn: tape
                text: qsTr("DAY %1").arg(root.dayNumber)
                color: root.darkTape ? Tokens.fg.default : Tokens.bg.raised
                font.family: root.signageFace
                font.pointSize: (Tokens.type.caption ?? 8.5)
                font.weight: Font.DemiBold
                font.letterSpacing: (Tokens.type.caption ?? 8.5) * 4 / 3 * 0.06
                Accessible.ignored: true
            }
        }

        Text {
            id: weekday
            y: content.tapeBlock
            objectName: "chapterCardWeekday"
            text: root.weekdayName.toUpperCase()
            color: Tokens.fg.default
            font.family: root.signageFace
            font.pointSize: (Tokens.type.body ?? 10) * 3.3
            font.weight: Font.ExtraBold
            font.letterSpacing: (Tokens.type.body ?? 10) * 3.3 * 4 / 3 * 0.02
            Accessible.ignored: true
        }

        C.StitchSeam {
            id: seam
            y: content.tapeBlock + weekday.implicitHeight + 6
            objectName: "chapterCardSeam"
            width: content.width
            height: 6
            orientation: Qt.Horizontal
            color: Qt.alpha(Tokens.fg.default, 0.35)
        }

        Item {
            id: dateRow
            y: seam.y + seam.height + 6
            width: content.width
            height: timeLabel.implicitHeight

            Text {
                id: dateLabel
                objectName: "chapterCardDate"
                anchors.left: parent.left
                y: timeLabel.y + timeLabel.baselineOffset - baselineOffset
                text: root.dateText
                color: Tokens.fg.default
                font.family: Tokens.type.fontFamily
                font.pointSize: (Tokens.type.body ?? 10) * 1.35
                font.weight: Font.Medium
                Accessible.ignored: true
            }
            Text {
                id: timeLabel
                objectName: "chapterCardTime"
                anchors.right: parent.right
                text: root.timeText
                color: Tokens.fg.default
                font.family: root.signageFace
                font.pointSize: (Tokens.type.body ?? 10) * 2.1
                font.weight: Font.Bold
                font.features: { "tnum": 1 }
                Accessible.ignored: true
            }
        }
    }
}
