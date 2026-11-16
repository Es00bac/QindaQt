// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
import QtQuick.Window
Item {
    id: root
    property var environment: null
    readonly property var config: environment ? environment.configuration : null
    // ADR-0458: confirmed text size factor; 1 until a snapshot is confirmed.
    readonly property real growth: config && typeof config.textGrowth === "number" ? config.textGrowth : 1
    readonly property real elapsed: environment ? environment.clock.seconds : 0
    readonly property var readings: environment ? ("readings" in environment ? environment.readings : environment.telemetry.readings) : ({})
    readonly property var instrumentMount: sceneLoader.status === Loader.Ready && sceneLoader.item
        && "telemetryMount" in sceneLoader.item && sceneLoader.item.telemetryMount
        ? sceneLoader.item.telemetryMount : root
    readonly property bool sceneTelemetry: sceneLoader.status === Loader.Ready && sceneLoader.item
        && "telemetryEmbedded" in sceneLoader.item && sceneLoader.item.telemetryEmbedded === true
        && "telemetryReadings" in sceneLoader.item && "displayReadings" in sceneLoader.item
        && "telemetryFresh" in sceneLoader.item
    Connections {
        target: root.environment && root.environment.clock
            && typeof root.environment.clock.advanced === "function" ? root.environment.clock : null
        // A held cel may change no scene-graph property. Presentation must
        // still request the next frame; otherwise the host clock stalls until
        // a sensor update. Effective visibility keeps inactive greeters quiet.
        function onAdvanced() {
            const window=root.Window.window
            if (root.visible && window) window.update()
        }
    }
    Rectangle { anchors.fill: parent; color: "#080f1a" }
    Loader {
        id: sceneLoader
        anchors.fill: parent
        asynchronous: true
        source: root.environment ? root.environment.scene : ""
        onLoaded: {
            // Declarative package boundary: the scene is a passive Quick item.
            // Hosts own sampling, timing and freshness. A trusted scene may draw
            // their read-only projections inside its physical equipment; it
            // never receives service clients, window or authentication objects.
            if ("configuration" in item) item.configuration = Qt.binding(function() { return root.config ? root.config.values : ({}) })
            if ("seconds" in item) item.seconds = Qt.binding(function() { return root.elapsed })
            if ("reducedMotion" in item) item.reducedMotion = Qt.binding(function() { return !root.config || root.config.reducedMotion })
            if ("telemetryReadings" in item) item.telemetryReadings = Qt.binding(function() { return root.readings })
            if ("telemetryFresh" in item) item.telemetryFresh = Qt.binding(function() { return root.environment ? root.environment.telemetry.fresh : false })
            if ("telemetryAgeMilliseconds" in item) item.telemetryAgeMilliseconds = Qt.binding(function() {
                const value=root.environment ? root.environment.telemetry.sampleAgeMilliseconds : undefined
                return typeof value==="number" && isFinite(value) ? value : -1
            })
            if ("displayReadings" in item) item.displayReadings = Qt.binding(function() { return typeof saverDisplay !== "undefined" ? saverDisplay.readings : ({}) })
        }
    }
    TelemetryPanel {
        objectName: "telemetry.fallback"
        parent: root.instrumentMount
        embedded: parent !== root
        visible: root.environment && root.environment.telemetryRequired && !root.sceneTelemetry
        readings: root.readings
        fresh: root.environment ? root.environment.telemetry.fresh : false
        sampleAgeMilliseconds: root.environment && typeof root.environment.telemetry.sampleAgeMilliseconds==="number" ? root.environment.telemetry.sampleAgeMilliseconds : -1
        display: typeof saverDisplay !== "undefined" ? saverDisplay.readings : ({})
        compact: root.config && root.config.values.hudDensity === "compact"
        textGrowth: root.growth
        anchors.left: parent.left
        anchors.bottom: embedded ? undefined : parent.bottom
        anchors.top: embedded ? parent.top : undefined
        anchors.margins: embedded ? 0 : Math.max(20, Math.min(root.width, root.height) * 0.035)
        width: embedded ? parent.width : Math.min(Math.round(510 * textGrowth), root.width - 40)
    }
    Text {
        anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 28
        text: root.environment ? root.environment.title.toUpperCase() : ""
        font.family: "monospace"; font.pixelSize: Math.round(11 * root.growth); font.letterSpacing: 3
        color: "#c3e9e7"; opacity: 0.8; style: Text.Outline; styleColor: "#151d29"
        visible: !root.sceneTelemetry
    }
}
