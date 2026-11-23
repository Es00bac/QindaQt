// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0

// Interactive Calendar, Date/Time & Focus Timer popup for ClockApplet (ADR-0465).
// Supports touch, trackpad, mouse, keyboard arrows, and gamepad D-pad across the
// 42-day calendar grid, month stepping, Jump to Today, and the built-in timer.
C.PanelPopup {
    id: popup
    objectName: "clockCalendarPopup"

    property date currentTime: new Date()
    property string timeFormatString: Qt.locale().timeFormat(Locale.LongFormat)
    property int viewYear: currentTime.getFullYear()
    property int viewMonth: currentTime.getMonth()
    property int selectedDay: currentTime.getDate()
    property int selectedMonth: currentTime.getMonth()
    property int selectedYear: currentTime.getFullYear()

    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property string displayFace: {
        const families = typeof Qt.fontFamilies === "function" ? Qt.fontFamilies() : []
        return families.indexOf("Zen Old Mincho") >= 0 ? "Zen Old Mincho" : Tokens.type.fontFamily
    }
    readonly property bool isCurrentMonth:
        viewYear === currentTime.getFullYear() && viewMonth === currentTime.getMonth()

    function dayOfYear(date) {
        const start = new Date(date.getFullYear(), 0, 0)
        const offset = (start.getTimezoneOffset() - date.getTimezoneOffset()) * 60000
        return Math.floor((date.getTime() - start.getTime() + offset) / 86400000)
    }

    function stepMonth(delta) {
        const d = new Date(viewYear, viewMonth + delta, 1)
        viewYear = d.getFullYear()
        viewMonth = d.getMonth()
    }

    function jumpToToday() {
        viewYear = currentTime.getFullYear()
        viewMonth = currentTime.getMonth()
        selectedYear = viewYear
        selectedMonth = viewMonth
        selectedDay = currentTime.getDate()
    }

    function buildCells(year, month) {
        const first = new Date(year, month, 1)
        const lead = first.getDay()
        const out = []
        for (let i = 0; i < 42; ++i) {
            const d = new Date(year, month, 1 - lead + i)
            out.push({
                year: d.getFullYear(),
                month: d.getMonth(),
                day: d.getDate(),
                inMonth: d.getMonth() === month && d.getFullYear() === year,
                label: Qt.locale().toString(d, "dddd, d MMMM yyyy")
            })
        }
        return out
    }

    readonly property var calendarCells: buildCells(viewYear, viewMonth)
    readonly property var weekdayHeaders: {
        const out = []
        for (let i = 0; i < 7; ++i)
            out.push(Qt.locale().dayName(i, Locale.ShortFormat))
        return out
    }

    function focusCell(index) {
        if (index < 0) {
            stepMonth(-1)
            Qt.callLater(() => {
                const target = dayRepeater.itemAt(Math.min(41, index + 35))
                if (target) target.forceActiveFocus(Qt.TabFocusReason)
            })
            return
        }
        if (index >= 42) {
            stepMonth(1)
            Qt.callLater(() => {
                const target = dayRepeater.itemAt(Math.max(0, index - 35))
                if (target) target.forceActiveFocus(Qt.TabFocusReason)
            })
            return
        }
        const item = dayRepeater.itemAt(index)
        if (item !== null)
            item.forceActiveFocus(Qt.TabFocusReason)
    }

    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
                 | T.Popup.CloseOnPressOutsideParent
    padding: Tokens.ready ? Tokens.space["3"] : 12
    width: Math.max(Math.round(368 * growth), Math.ceil(implicitWidth))

    onAboutToShow: jumpToToday()
    onOpened: Qt.callLater(() => {
        for (let i = 0; i < calendarCells.length; ++i) {
            const c = calendarCells[i]
            if (c.inMonth && c.day === selectedDay) {
                const cell = dayRepeater.itemAt(i)
                if (cell) {
                    cell.forceActiveFocus(Qt.PopupFocusReason)
                    return
                }
            }
        }
        prevMonthButton.forceActiveFocus(Qt.PopupFocusReason)
    })

    background: Rectangle {
        radius: Tokens.ready ? Tokens.radius.l : 12
        color: Tokens.ready ? Tokens.bg.raised : "#231D25"
        border.width: 1
        border.color: Tokens.ready ? Tokens.outline.divider : "#5A4D5E"
    }

    contentItem: ColumnLayout {
        spacing: Tokens.ready ? Tokens.space["2"] : 8

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.ready ? Tokens.space["2"] : 8

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    objectName: "clockPopupTime"
                    text: Qt.formatTime(popup.currentTime, popup.timeFormatString)
                    color: Tokens.fg.default
                    font.family: popup.displayFace
                    font.pointSize: (Tokens.type.body ?? 10) * 2.1
                    font.weight: Font.Medium
                    font.features: { "tnum": 1 }
                    Accessible.role: Accessible.Heading
                    Accessible.name: text
                }

                C.Label {
                    objectName: "clockPopupDate"
                    text: Qt.locale().toString(popup.currentTime, "dddd, d MMMM yyyy")
                          + "  ·  " + qsTr("Day %1").arg(popup.dayOfYear(popup.currentTime))
                    muted: true
                }
            }

            Item { Layout.fillWidth: true }

            C.Button {
                id: todayButton
                objectName: "clockPopupTodayButton"
                Layout.alignment: Qt.AlignTop | Qt.AlignRight
                text: qsTr("Today")
                emphasized: !popup.isCurrentMonth
                implicitHeight: 32
                onClicked: popup.jumpToToday()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Tokens.ready ? Tokens.space["1"] : 4

            C.Button {
                id: prevMonthButton
                objectName: "clockPopupPrevMonth"
                text: "‹"
                emphasized: false
                implicitWidth: 36
                implicitHeight: 34
                Accessible.name: qsTr("Previous month")
                onClicked: popup.stepMonth(-1)
            }

            Text {
                objectName: "clockPopupMonthLabel"
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: Qt.locale().monthName(popup.viewMonth, Locale.LongFormat)
                      + " " + popup.viewYear
                color: Tokens.fg.default
                font.family: Tokens.type.fontFamily
                font.pointSize: Tokens.type.body ?? 10
                font.weight: Font.DemiBold
                Accessible.role: Accessible.Heading
                Accessible.name: text
            }

            C.Button {
                id: nextMonthButton
                objectName: "clockPopupNextMonth"
                text: "›"
                emphasized: false
                implicitWidth: 36
                implicitHeight: 34
                Accessible.name: qsTr("Next month")
                onClicked: popup.stepMonth(1)
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 7
            uniformCellWidths: true
            rowSpacing: 2
            columnSpacing: 2

            Repeater {
                model: popup.weekdayHeaders
                delegate: Text {
                    required property string modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    color: Tokens.fg.muted
                    font.family: Tokens.type.fontFamily
                    font.pointSize: (Tokens.type.caption ?? 8.5) * 0.9
                    font.weight: Font.DemiBold
                    Accessible.ignored: true
                }
            }
        }

        GridLayout {
            id: calendarGrid
            objectName: "clockPopupCalendarGrid"
            Layout.fillWidth: true
            columns: 7
            uniformCellWidths: true
            rowSpacing: 2
            columnSpacing: 2

            Repeater {
                id: dayRepeater
                model: popup.calendarCells

                delegate: T.AbstractButton {
                    id: dayCell
                    required property var modelData
                    required property int index

                    readonly property bool isToday:
                        modelData.year === popup.currentTime.getFullYear()
                        && modelData.month === popup.currentTime.getMonth()
                        && modelData.day === popup.currentTime.getDate()
                    readonly property bool isSelected:
                        modelData.year === popup.selectedYear
                        && modelData.month === popup.selectedMonth
                        && modelData.day === popup.selectedDay

                    objectName: "clockCalendarDay"
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    implicitHeight: Math.round(34 * popup.growth)
                    focusPolicy: Qt.TabFocus
                    hoverEnabled: true

                    Accessible.role: Accessible.Button
                    Accessible.name: modelData.label + (isToday ? qsTr(", today") : "")
                    Accessible.checked: isSelected

                    function selectCell() {
                        popup.selectedYear = modelData.year
                        popup.selectedMonth = modelData.month
                        popup.selectedDay = modelData.day
                        if (!modelData.inMonth) {
                            popup.viewYear = modelData.year
                            popup.viewMonth = modelData.month
                        }
                    }

                    onClicked: selectCell()
                    Keys.onReturnPressed: selectCell()
                    Keys.onEnterPressed: selectCell()
                    Keys.onSpacePressed: selectCell()
                    Accessible.onPressAction: selectCell()
                    Keys.onLeftPressed: popup.focusCell(index - 1)
                    Keys.onRightPressed: popup.focusCell(index + 1)
                    Keys.onUpPressed: popup.focusCell(index - 7)
                    Keys.onDownPressed: popup.focusCell(index + 7)
                    Keys.onPressed: (event) => {
                        if (event.key === Qt.Key_PageUp) {
                            popup.stepMonth(-1)
                            event.accepted = true
                        } else if (event.key === Qt.Key_PageDown) {
                            popup.stepMonth(1)
                            event.accepted = true
                        } else if (event.key === Qt.Key_Home) {
                            popup.jumpToToday()
                            event.accepted = true
                        }
                    }

                    background: Rectangle {
                        radius: Tokens.ready ? Tokens.radius.m : 6
                        color: dayCell.isToday ? Tokens.accent.default
                             : dayCell.down ? Tokens.state.pressed
                             : dayCell.hovered ? Tokens.state.hover
                             : dayCell.isSelected ? Qt.alpha(Tokens.accent.default, 0.16)
                             : "transparent"
                        border.width: dayCell.isSelected && !dayCell.isToday ? 1.5 : 0
                        border.color: Tokens.accent.default
                        C.FocusRing { anchors.fill: parent; control: dayCell }
                    }

                    contentItem: Text {
                        text: String(dayCell.modelData.day)
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        color: dayCell.isToday ? Tokens.accent.fg
                             : dayCell.modelData.inMonth ? Tokens.fg.default
                             : Qt.alpha(Tokens.fg.muted, 0.52)
                        font.family: Tokens.type.fontFamily
                        font.pointSize: Tokens.type.caption ?? 8.5
                        font.weight: dayCell.isToday || dayCell.isSelected ? Font.Bold : Font.Normal
                        font.features: { "tnum": 1 }
                        Accessible.ignored: true
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Tokens.ready ? Tokens.outline.divider : "#5A4D5E"
        }

        ClockTimerSection {
            Layout.fillWidth: true
        }
    }
}
