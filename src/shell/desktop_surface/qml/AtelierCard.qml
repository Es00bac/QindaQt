// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// Urushi Atelier desktop timepiece (ADR-0465): a smoked-lacquer corner card
// showing a live gold-inlay solar progress arc, display timepiece in Zen Old
// Mincho, gold filigree divider, weekday, full date, and day-of-year badge.
//
// AGENT-CONTRACT: takes no pointer or keyboard input so desktop clicks,
// marquee selection, and context menus pass straight through to DesktopSurface.
Item {
    id: root

    property var settings: ({})
    property var outputRects: []
    property string screenName: ""
    property bool primary: true
    property real surfaceWidth: parent ? parent.width : 0
    property real surfaceHeight: parent ? parent.height : 0
    property rect avoidRect: Qt.rect(0, 0, 0, 0)
    property var fixedNow: null
    property var current: new Date()
    readonly property var instant: fixedNow !== null ? fixedNow : current

    readonly property string corner: {
        const requested = String(settings?.corner ?? "bottom-left")
        return ["bottom-left", "bottom-right", "top-left", "top-right"]
            .indexOf(requested) >= 0 ? requested : "bottom-left"
    }
    readonly property bool showSolarArc: settings?.showSolarArc !== false
    readonly property bool showDayCount: settings?.showDayCount !== false
    readonly property string timeFormat: {
        switch (String(settings?.format ?? "locale")) {
        case "12-hour": return "h:mm AP"
        case "24-hour": return "HH:mm"
        default: return Qt.locale().timeFormat(Locale.ShortFormat)
        }
    }

    readonly property string displayFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        return families.indexOf("Zen Old Mincho") >= 0 ? "Zen Old Mincho" : Tokens.type.fontFamily
    }
    readonly property bool darkSurface: Tokens.ready
        && Qt.color(Tokens.bg.raised).hslLightness < 0.5
    readonly property bool opaque: Tokens.accessibility.reducedTransparency
        || Tokens.accessibility.highContrast

    function dayOfYear(date) {
        const start = new Date(date.getFullYear(), 0, 0)
        const offset = (start.getTimezoneOffset() - date.getTimezoneOffset()) * 60000
        return Math.floor((date.getTime() - start.getTime() + offset) / 86400000)
    }
    readonly property int dayNumber: dayOfYear(instant)
    readonly property real dayProgress: Math.max(0.0, Math.min(1.0,
        (instant.getHours() * 60 + instant.getMinutes()) / 1440.0))
    readonly property string weekdayName: Qt.locale().dayName(instant.getDay(), Locale.LongFormat)
    readonly property string dateText: instant.getDate() + " "
        + Qt.locale().monthName(instant.getMonth(), Locale.LongFormat)
        + " " + instant.getFullYear()
    readonly property string timeText: Qt.formatTime(instant, timeFormat)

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
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)

    width: Math.max(Math.round(284 * growth), content.implicitWidth + 40)
    height: content.implicitHeight + 36
    x: corner.endsWith("left") ? areaX + inset
                               : areaX + Number(workArea.width) - inset - width
    y: corner.startsWith("top") ? areaY + inset
                                : areaY + Number(workArea.height) - inset - height

    readonly property bool overlapsAvoid: avoidRect.width > 0 && avoidRect.height > 0
        && x < avoidRect.x + avoidRect.width && x + width > avoidRect.x
        && y < avoidRect.y + avoidRect.height && y + height > avoidRect.y
    visible: primary && !overlapsAvoid

    objectName: "atelierCard"
    Accessible.role: Accessible.StaticText
    Accessible.name: weekdayName + " " + dateText + ", " + timeText
        + (showDayCount ? qsTr(", day %1").arg(dayNumber) : "")

    onDayProgressChanged: if (solarArc.visible) solarArc.requestPaint()
    onDarkSurfaceChanged: if (solarArc.visible) solarArc.requestPaint()

    Timer {
        id: minuteTimer
        objectName: "atelierCardMinuteTimer"
        running: root.fixedNow === null && root.visible
        repeat: false
        interval: 60000 - (Date.now() % 60000) + 20
        onTriggered: {
            root.current = new Date()
            interval = 60000 - (Date.now() % 60000) + 20
            restart()
        }
    }

    C.InlayPlate {
        objectName: "atelierCardPlate"
        anchors.fill: parent
        radius: 14
        color: Qt.alpha(Tokens.bg.raised, root.opaque ? 1.0 : 0.90)
        sheenColor: root.darkSurface ? Qt.rgba(1.0, 0.96, 0.88, 0.08)
                                     : Qt.rgba(1.0, 1.0, 1.0, 0.40)
        borderColor: Qt.alpha(Tokens.accent.default, root.darkSurface ? 0.45 : 0.38)
        borderWidth: 1
        insetColor: Qt.alpha(Tokens.fg.default, root.darkSurface ? 0.09 : 0.14)
        insetMargin: 3
        inlayColor: Tokens.accent.default
        inlayWidth: 2
        inlayEdge: C.InlayPlate.TopEdge
    }

    Item {
        id: content
        x: 20
        y: 18
        width: root.width - 40
        readonly property real arcBlock: root.showSolarArc ? Math.round(36 * root.growth) + 6 : 0
        implicitWidth: Math.max(timeLabel.implicitWidth + (root.showDayCount ? dayBadge.implicitWidth + 16 : 0),
                                weekdayLabel.implicitWidth + 16 + dateLabel.implicitWidth)
        implicitHeight: arcBlock + timeLabel.implicitHeight + 6 + divider.height + 8
                        + Math.max(weekdayLabel.implicitHeight, dateLabel.implicitHeight)

        Canvas {
            id: solarArc
            objectName: "atelierCardSolarArc"
            visible: root.showSolarArc
            width: content.width
            height: Math.round(36 * root.growth)
            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()
                const w = width
                const h = height
                const cx = w / 2
                const cy = h - 4
                const rx = Math.min(w * 0.44, h * 2.4)
                const ry = h - 10
                if (rx <= 4 || ry <= 4)
                    return

                // Horizon baseline.
                ctx.strokeStyle = Qt.alpha(Tokens.fg.muted, 0.28)
                ctx.lineWidth = 1
                ctx.beginPath()
                ctx.moveTo(cx - rx - 8, cy)
                ctx.lineTo(cx + rx + 8, cy)
                ctx.stroke()

                // Quiet arc track (180 degrees from left to right).
                ctx.strokeStyle = Qt.alpha(Tokens.fg.muted, 0.30)
                ctx.lineWidth = 1.2
                ctx.beginPath()
                for (let i = 0; i <= 48; ++i) {
                    const a = Math.PI + (Math.PI * i) / 48
                    const px = cx + Math.cos(a) * rx
                    const py = cy + Math.sin(a) * ry
                    if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py)
                }
                ctx.stroke()

                // Burnished gold progress arc.
                const p = root.dayProgress
                ctx.strokeStyle = Tokens.accent.default
                ctx.lineWidth = 2.0
                ctx.beginPath()
                const steps = Math.max(2, Math.round(48 * p))
                for (let i = 0; i <= steps; ++i) {
                    const a = Math.PI + (Math.PI * p * i) / steps
                    const px = cx + Math.cos(a) * rx
                    const py = cy + Math.sin(a) * ry
                    if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py)
                }
                ctx.stroke()

                // Luminous sun orb at current progress.
                const angle = Math.PI + Math.PI * p
                const sx = cx + Math.cos(angle) * rx
                const sy = cy + Math.sin(angle) * ry
                ctx.fillStyle = Qt.alpha(Tokens.accent.default, 0.30)
                ctx.beginPath()
                ctx.arc(sx, sy, 6.5, 0, Math.PI * 2)
                ctx.fill()
                ctx.fillStyle = Tokens.accent.default
                ctx.beginPath()
                ctx.arc(sx, sy, 3.2, 0, Math.PI * 2)
                ctx.fill()
            }
        }

        Item {
            id: timeRow
            y: content.arcBlock
            width: content.width
            height: timeLabel.implicitHeight

            Text {
                id: timeLabel
                objectName: "atelierCardTime"
                anchors.left: parent.left
                text: root.timeText
                color: Tokens.fg.default
                font.family: root.displayFace
                font.pointSize: (Tokens.type.body ?? 10) * 3.1
                font.weight: Font.Medium
                font.features: { "tnum": 1 }
                Accessible.ignored: true
            }

            Rectangle {
                id: dayBadge
                objectName: "atelierCardDayBadge"
                visible: root.showDayCount
                anchors.right: parent.right
                anchors.verticalCenter: timeLabel.verticalCenter
                implicitWidth: dayText.implicitWidth + 14
                implicitHeight: dayText.implicitHeight + 6
                radius: height / 2
                color: Qt.alpha(Tokens.accent.default, root.darkSurface ? 0.16 : 0.12)
                border.width: 1
                border.color: Qt.alpha(Tokens.accent.default, 0.55)

                Text {
                    id: dayText
                    objectName: "atelierCardDay"
                    anchors.centerIn: parent
                    text: qsTr("DAY %1").arg(root.dayNumber)
                    color: Tokens.accent.default
                    font.family: Tokens.type.fontFamily
                    font.pointSize: Math.max(8, (Tokens.type.caption ?? 8.5) * 0.92)
                    font.weight: Font.DemiBold
                    font.letterSpacing: 1.0
                    Accessible.ignored: true
                }
            }
        }

        C.InlayDivider {
            id: divider
            objectName: "atelierCardDivider"
            y: timeRow.y + timeRow.height + 6
            width: content.width
            height: 7
            orientation: Qt.Horizontal
            color: Qt.alpha(Tokens.accent.default, 0.58)
            knot: true
        }

        Item {
            id: dateRow
            y: divider.y + divider.height + 6
            width: content.width
            height: Math.max(weekdayLabel.implicitHeight, dateLabel.implicitHeight)

            Text {
                id: weekdayLabel
                objectName: "atelierCardWeekday"
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                text: root.weekdayName.toUpperCase()
                color: Tokens.accent.default
                font.family: Tokens.type.fontFamily
                font.pointSize: (Tokens.type.body ?? 10) * 0.95
                font.weight: Font.DemiBold
                font.letterSpacing: 1.4
                Accessible.ignored: true
            }

            Text {
                id: dateLabel
                objectName: "atelierCardDate"
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: root.dateText
                color: Tokens.fg.muted
                font.family: Tokens.type.fontFamily
                font.pointSize: (Tokens.type.body ?? 10) * 0.95
                Accessible.ignored: true
            }
        }
    }
}
