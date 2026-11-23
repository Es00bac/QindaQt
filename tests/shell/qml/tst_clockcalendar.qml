// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import QindaQt.Tokens 1.0
import "../../../src/shell/qml" as Shell

// Interactive Clock Calendar + Focus Timer/Stopwatch popup and Urushi panel
// inlay mode (ADR-0465): verifies atelier clock presentation, calendar month
// navigation, 4-way keyboard/gamepad D-pad day selection, focus timer &
// stopwatch controls, and inlayMode panel dressing.
Item {
    id: root
    width: 900
    height: 600

    function named(item, name) {
        let result = item && item.objectName === name ? [item] : []
        const list = item ? (item.children || []) : []
        for (let child of list)
            result = result.concat(named(child, name))
        return result
    }

    function spec(id, plugin, zone, settings) {
        const merged = Object.assign({ zone: zone }, settings || {})
        return { id: id, plugin: plugin, settings: merged,
            runtime: { ready: true, entryPoint: "qindaqt.applets." + plugin } }
    }

    readonly property var inlayTheme: ({ colors: {}, cornerStyle: "inlay" })
    readonly property var plainTheme: ({ colors: {}, cornerStyle: "rounded" })

    Shell.PanelContent {
        id: panel
        width: 820
        height: 36
        theme: root.inlayTheme
        liveApplets: true
        panel: ({
            id: "atelier-bar",
            edge: "top",
            alignment: "fill",
            rows: 1,
            thickness: 36,
            applets: [
                root.spec("menu", "system-menu", "start"),
                root.spec("clock", "clock", "end", { presentation: "atelier", showDate: true, format: "24-hour" })
            ]
        })
    }

    Shell.ClockApplet {
        id: clockHost
        x: 420
        y: 60
        width: 160
        height: 32
        theme: root.inlayTheme
        applet: root.spec("clock-1", "clock", "end", { presentation: "atelier", showDate: true, format: "24-hour" })
    }

    TestCase {
        name: "ClockCalendarAndInlay"
        when: windowShown

        function test_inlayPanelDressingFollowsThemeCornerStyle() {
            panel.theme = root.inlayTheme
            tryVerify(function() { return named(panel, "panelInlay").length === 1 })
            verify(named(panel, "panelInlay")[0].visible)
            verify(named(panel, "panelInlaySeams").length === 1)
            verify(named(panel, "clockAtelier").length === 1)

            panel.theme = root.plainTheme
            tryVerify(function() { return named(panel, "panelInlay").length === 0 })
        }

        function test_clockPopupCalendarAndFourWayNavigation() {
            const trigger = named(clockHost, "clockButton")[0]
            verify(trigger !== undefined)
            verify(!clockHost.popupOpen)

            mouseClick(trigger)
            tryVerify(function() { return clockHost.popupOpen })

            const popup = clockHost.calendarPopup
            verify(popup !== null)
            tryVerify(function() { return popup.opened })
            wait(10)

            const initialMonth = popup.viewMonth
            const initialYear = popup.viewYear
            popup.stepMonth(1)
            compare(popup.viewMonth, (initialMonth + 1) % 12)
            popup.jumpToToday()
            compare(popup.viewMonth, initialMonth)
            compare(popup.viewYear, initialYear)

            // 4-way keyboard / gamepad D-pad stepping on calendar grid cells.
            const days = named(popup.contentItem, "clockCalendarDay")
            compare(days.length, 42)
            days[15].forceActiveFocus()
            tryVerify(function() { return days[15].activeFocus })
            keyClick(Qt.Key_Right)
            tryVerify(function() { return days[16].activeFocus })
            keyClick(Qt.Key_Down)
            tryVerify(function() { return days[23].activeFocus })
            keyClick(Qt.Key_Left)
            tryVerify(function() { return days[22].activeFocus })
            keyClick(Qt.Key_Up)
            tryVerify(function() { return days[15].activeFocus })
            keyClick(Qt.Key_Return)
            compare(popup.selectedDay, days[15].modelData.day)

            popup.close()
            tryVerify(function() { return !clockHost.popupOpen })
        }

        function test_focusTimerAndStopwatchControls() {
            if (!clockHost.popupOpen)
                clockHost.toggleCalendar()
            tryVerify(function() { return clockHost.popupOpen })
            const popup = clockHost.calendarPopup
            verify(popup !== null)
            tryVerify(function() { return popup.opened })

            const timerSection = named(popup.contentItem, "clockTimerSection")[0]
            verify(timerSection !== undefined)
            compare(timerSection.stopwatchMode, false)
            timerSection.selectMinutes(15)
            compare(timerSection.durationSeconds, 900)
            compare(timerSection.remainingSeconds, 900)
            timerSection.toggleRun()
            verify(timerSection.running)
            timerSection.toggleRun()
            verify(!timerSection.running)
            timerSection.reset()
            compare(timerSection.remainingSeconds, 900)

            timerSection.stopwatchMode = true
            timerSection.toggleRun()
            verify(timerSection.running)
            timerSection.reset()
            verify(!timerSection.running)
            compare(timerSection.elapsedTenths, 0)

            popup.close()
            tryVerify(function() { return !clockHost.popupOpen })
        }
    }
}
