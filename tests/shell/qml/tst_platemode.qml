// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import QindaQt.Tokens 1.0
import "../../../src/shell/qml" as Shell

// Enamel-plate panel dressing (ADR-0455): the theme's cornerStyle "chamfer"
// paints the panel as a plate with seams, bare chips and a label-tape clock.
// With any other theme none of those items exist. The QindaQt.Controls plate
// items are property-compatible doubles under imports/; their pixels are
// covered by the review dumps and tests/controls, not here.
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

    function spec(id, plugin, zone, settings) {
        const merged = Object.assign({ zone: zone }, settings || {})
        return { id: id, plugin: plugin, settings: merged,
            runtime: { ready: true, entryPoint: "qindaqt.applets." + plugin } }
    }

    function ledger(extra) {
        return Object.assign({ id: "issue-ledger", edge: "top", alignment: "fill", rows: 1,
            thickness: 28, applets: [
                root.spec("menu", "start-menu", "start"),
                root.spec("tasks", "task-list", "center"),
                root.spec("clock", "clock", "end", { presentation: "tape" })
            ] }, extra || {})
    }

    readonly property var plateTheme: ({ colors: {}, cornerStyle: "chamfer" })
    readonly property var plainTheme: ({ colors: {}, cornerStyle: "rounded" })

    Shell.PanelContent {
        id: panel
        width: 800
        height: 28
        theme: root.plainTheme
        liveApplets: true
        panel: root.ledger()
    }

    Shell.AppletChipPlate {
        id: chosenPlate
        width: 40
        height: 24
        chosen: true
    }

    TestCase {
        name: "PlateMode"
        when: windowShown

        function init() {
            panel.width = 800
            panel.height = 28
            panel.theme = root.plainTheme
            panel.panel = root.ledger()
            wait(30)
        }

        function test_plateOffCreatesNoPlateItems() {
            verify(!panel.plateMode)
            compare(root.named(panel, "panelPlate").length, 0)
            compare(root.named(panel, "panelPlateSeams").length, 0)
            compare(root.named(panel, "appletChipPlateBody").length, 0)
            const material = findChild(panel, "panelMaterial")
            verify(Qt.colorEqual(material.color, Tokens.bg.base))
            compare(material.opacity, panel.materialTranslucent ? 0.8 : 1)
            // A rest chip keeps its raised background.
            const chip = root.named(panel, "appletChip")[0]
            verify(!chip.plateMode)
            verify(Qt.colorEqual(chip.color, Tokens.bg.raised))
        }

        function test_plateOnPaintsTheEnamelPlate() {
            panel.theme = root.plateTheme
            wait(30)
            verify(panel.plateMode)
            verify(!panel.materialTranslucent)
            const plates = root.named(panel, "panelPlate")
            compare(plates.length, 1)
            const body = root.named(panel, "panelPlateBody")[0]
            verify(Qt.colorEqual(body.color, Tokens.bg.raised))
            compare(body.chamfer, 0)
            compare(body.insetMargin, 3)
            fuzzyCompare(body.insetColor.a, 0.14, 0.01)
            // The material itself no longer paints.
            const material = findChild(panel, "panelMaterial")
            compare(material.radius, 0)
            compare(material.border.width, 0)
            compare(material.opacity, 1)
            verify(material.color.a === 0)
            // One hairline on the inner (bottom) edge of a top panel.
            const edge = root.named(panel, "panelPlateInnerEdge")[0]
            compare(edge.width, panel.width)
            compare(edge.height, 1)
            compare(edge.y, panel.height - 1)
            verify(Qt.colorEqual(edge.color, Tokens.outline.divider))
        }

        function test_innerEdgeFollowsThePanelEdge() {
            panel.theme = root.plateTheme
            panel.width = 48
            panel.height = 400
            panel.panel = root.ledger({ edge: "left" })
            wait(30)
            const edge = root.named(panel, "panelPlateInnerEdge")[0]
            compare(edge.width, 1)
            compare(edge.height, 400)
            compare(edge.x, 47)
            panel.panel = root.ledger({ edge: "right" })
            wait(30)
            compare(root.named(panel, "panelPlateInnerEdge")[0].x, 0)
        }

        function test_seamsMarkBothZoneBoundariesWhenBothNeighboursHaveContent() {
            panel.theme = root.plateTheme
            wait(30)
            const start = findChild(panel, "panelZoneStart")
            const end = findChild(panel, "panelZoneEnd")
            const first = root.named(panel, "panelSeamStart")[0]
            const second = root.named(panel, "panelSeamEnd")[0]
            verify(first.visible)
            verify(second.visible)
            compare(first.width, 7)
            compare(first.height, panel.height - 12)
            compare(first.y, 6)
            compare(first.orientation, Qt.Vertical)
            compare(first.stitches, 3)
            fuzzyCompare(first.color.a, 0.35, 0.01)
            compare(first.x, start.x + start.width)
            compare(second.x, end.x - 7)
            // Seams reserve their own band: the zones stay disjoint.
            const center = findChild(panel, "panelZoneCenter")
            verify(start.x + start.width + 7 <= center.x + 0.01)
            verify(center.x + center.width + 7 <= end.x + 0.01)
        }

        function test_seamsAppearOnlyBetweenZonesWithContent() {
            panel.theme = root.plateTheme
            panel.panel = root.ledger({ applets: [
                root.spec("menu", "start-menu", "start"),
                root.spec("clock", "clock", "end") ] })
            wait(30)
            verify(root.named(panel, "panelSeamStart")[0].visible)
            verify(!root.named(panel, "panelSeamEnd")[0].visible)
            panel.panel = root.ledger({ applets: [ root.spec("clock", "clock", "end") ] })
            wait(30)
            verify(!root.named(panel, "panelSeamStart")[0].visible)
            verify(!root.named(panel, "panelSeamEnd")[0].visible)
        }

        function test_verticalPanelSeamsRunAcross() {
            panel.theme = root.plateTheme
            panel.width = 48
            panel.height = 400
            panel.panel = root.ledger({ edge: "left", thickness: 48 })
            wait(30)
            const seam = root.named(panel, "panelSeamStart")[0]
            verify(seam.visible)
            compare(seam.orientation, Qt.Horizontal)
            compare(seam.height, 7)
            compare(seam.width, 36)
            compare(seam.x, 6)
        }

        function test_chipsRestBareOnThePlateWhateverBareSays() {
            panel.theme = root.plateTheme
            panel.panel = root.ledger({ applets: [
                root.spec("menu", "start-menu", "start", { bare: false }),
                root.spec("clock", "clock", "end", { bare: true }) ] })
            wait(30)
            const chips = root.named(panel, "appletChip")
            compare(chips.length, 2)
            for (const chip of chips) {
                verify(chip.plateMode)
                compare(chip.color.a, 0)
                compare(chip.radius, 0)
            }
        }

        function test_hoverRaisesAChamferedPlate() {
            panel.theme = root.plateTheme
            wait(30)
            const chip = root.named(panel, "appletChip")[0]
            compare(root.named(chip, "appletChipPlateBody").length, 0)
            const point = chip.mapToItem(panel, chip.width / 2, chip.height / 2)
            mouseMove(panel, point.x, point.y)
            wait(30)
            const plate = root.named(chip, "appletChipPlateBody")[0]
            verify(plate !== undefined)
            verify(Qt.colorEqual(plate.color, Tokens.state.hover))
            compare(plate.chamfer, 5)
            verify(plate.stripeColor.a === 0)
            mouseMove(panel, 790, 90)
            wait(30)
            compare(root.named(chip, "appletChipPlateBody").length, 0)
        }

        function test_chosenPlateCarriesTheLiveryStripe() {
            verify(Qt.colorEqual(chosenPlate.color, Tokens.bg.highest))
            verify(Qt.colorEqual(chosenPlate.stripeColor, Tokens.accent.default))
            compare(chosenPlate.stripeWidth, 3)
            compare(chosenPlate.stripeEdge, 0) // LeftEdge, also on vertical panels
            compare(chosenPlate.chamfer, 5)
            fuzzyCompare(chosenPlate.insetColor.a, 0.14, 0.01)
        }

        function test_dockShelfTakesTheIssuedCorners() {
            panel.theme = root.plateTheme
            panel.width = 600
            panel.height = 80
            panel.panel = { id: "dock", edge: "bottom", alignment: "center", rows: 1,
                applets: [ root.spec("tasks", "task-list", "center") ] }
            wait(30)
            verify(panel.dockMode)
            const body = root.named(panel, "panelPlateBody")[0]
            compare(body.chamfer, 10)
            compare(body.borderWidth, 1)
            compare(root.named(panel, "panelPlateSeams").length, 0)
            verify(!root.named(panel, "panelPlateInnerEdge")[0].visible)
        }

        function test_lunaWinsOverPlate() {
            panel.theme = root.plateTheme
            panel.panel = { id: "bliss-taskbar", edge: "bottom", alignment: "fill", rows: 1,
                applets: [ root.spec("start", "start-menu", "start") ] }
            wait(30)
            verify(panel.lunaMode)
            verify(!panel.plateMode)
            compare(root.named(panel, "panelPlate").length, 0)
        }

        function test_tapeClockShowsUpperCaseDateThenTime() {
            panel.theme = root.plateTheme
            wait(30)
            const tape = root.named(panel, "clockTape")[0]
            verify(tape !== undefined)
            verify(/^[^a-z]+$/.test(tape.dateText))
            verify(/[0-9]/.test(tape.dateText))
            verify(tape.timeText.length > 0)
            const body = root.named(tape, "clockTapeBody")[0]
            compare(body.height, 20)
            compare(body.notch, 3)
            // Dark plate: tape is the canvas role, ink is the text role.
            verify(Qt.colorEqual(body.color, Tokens.bg.base))
            verify(Qt.colorEqual(root.named(tape, "clockTapeTime")[0].color, Tokens.fg.default))
            fuzzyCompare(body.edgeColor.a, 0.18, 0.01)
            const date = root.named(tape, "clockTapeDate")[0]
            const time = root.named(tape, "clockTapeTime")[0]
            compare(date.font.weight, Font.DemiBold)
            compare(time.font.weight, Font.Bold)
            compare(time.font.pixelSize, date.font.pixelSize + 1)
            compare(time.x - (date.x + date.implicitWidth), 8)
            compare(date.x - body.x, 10)
            compare(tape.implicitWidth, Math.ceil(10 + date.implicitWidth + 8 + time.implicitWidth + 10))
        }

        function test_tapeClockHonoursShowDate() {
            panel.theme = root.plateTheme
            panel.panel = root.ledger({ applets: [
                root.spec("clock", "clock", "end", { presentation: "tape", showDate: false }) ] })
            wait(30)
            const tape = root.named(panel, "clockTape")[0]
            compare(tape.dateText, "")
            verify(!root.named(tape, "clockTapeDate")[0].visible)
        }

        function test_tapeFallsBackToTheStandardClockWhenVertical() {
            panel.theme = root.plateTheme
            panel.width = 48
            panel.height = 400
            panel.panel = root.ledger({ edge: "left" })
            wait(30)
            compare(root.named(panel, "clockTape").length, 0)
            const label = findChild(panel, "clockAppletLabel")
            verify(label.visible)
        }

        function test_tapePresentationRendersWhateverThePanelDressing() {
            // The tape is the clock's own presentation; the theme flag only
            // decides panel material. A tape clock still renders as tape.
            verify(root.named(panel, "clockTape").length === 1)
        }
    }
}
