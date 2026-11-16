// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import QindaQt.Tokens 1.0
import "../../../src/shell/qml" as Shell

// ADR-0458: shell text follows fonts.pointSize x accessibility.textScale.
// The Tokens double under imports/ exposes one settable base size, so each row
// renders the same item at the shipped 10 pt and at 15 pt.
Item {
    id: root
    width: 900
    height: 200

    function named(item, name) {
        let result = item.objectName === name ? [item] : []
        for (let child of item.children || [])
            result = result.concat(named(child, name))
        return result
    }
    function clockApplet(settings) {
        return { id: "clock", plugin: "clock", settings: settings,
            runtime: { ready: true, entryPoint: "qindaqt.applets.clock" } }
    }

    Shell.ClockApplet {
        id: plain
        applet: root.clockApplet({ showDate: true })
        theme: ({ colors: {} })
    }
    Shell.ClockApplet {
        id: tape
        y: 60
        applet: root.clockApplet({ presentation: "tape", showDate: true })
        theme: ({ colors: {} })
    }

    TestCase {
        name: "TextSize"
        when: windowShown

        function init() { Tokens.basePointSize = 10; wait(20) }
        function cleanup() { Tokens.basePointSize = 10 }

        function test_plainClockTextGrowsFrom10To15Points() {
            const label = root.named(plain, "clockAppletLabel")[0]
            compare(label.font.pointSize, Tokens.type.caption)
            fuzzyCompare(label.font.pointSize, 8.5, 0.001)
            const narrow = label.implicitWidth
            const short = plain.implicitHeight
            Tokens.basePointSize = 15
            wait(20)
            fuzzyCompare(label.font.pointSize, 12.75, 0.001)
            verify(label.implicitWidth > narrow * 1.3)
            verify(plain.implicitHeight > short)
            // The applet's own box still holds the text.
            verify(plain.implicitWidth >= label.implicitWidth)
            verify(plain.implicitHeight >= label.implicitHeight)
        }

        function test_plainClockKeepsTodaysSizeAtTheDefault() {
            const label = root.named(plain, "clockAppletLabel")[0]
            // 11 px at the default 10 pt, within one pixel.
            verify(Math.abs(label.font.pointSize * 96 / 72 - 11) < 1)
        }

        function test_tapeClockTextAndTapeGrowFrom10To15Points() {
            const body = root.named(tape, "clockTapeBody")[0]
            const time = root.named(tape, "clockTapeTime")[0]
            const date = root.named(tape, "clockTapeDate")[0]
            compare(body.height, 20)
            const px10 = time.font.pixelSize
            const width10 = tape.implicitWidth
            Tokens.basePointSize = 15
            wait(20)
            verify(time.font.pixelSize > px10 * 1.4)
            verify(date.font.pixelSize > px10 * 1.3)
            compare(body.height, 30)
            verify(tape.implicitWidth > width10)
            // The tape is tall enough for its text.
            verify(body.height >= time.implicitHeight)
        }
    }
}
