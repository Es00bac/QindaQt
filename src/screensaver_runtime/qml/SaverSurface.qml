// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
Item {
    id: root
    property var environment: null
    readonly property var config: environment ? environment.configuration : null
    readonly property real elapsed: environment ? environment.clock.seconds : 0
    readonly property var instrumentMount: sceneLoader.status === Loader.Ready && sceneLoader.item
        && "telemetryMount" in sceneLoader.item && sceneLoader.item.telemetryMount
        ? sceneLoader.item.telemetryMount : root
    Rectangle { anchors.fill: parent; color: "#080f1a" }
    Loader {
        id: sceneLoader
        anchors.fill: parent
        asynchronous: true
        source: root.environment ? root.environment.scene : ""
        onLoaded: {
            // Declarative package boundary: the scene is a passive Quick item.
            // Hosts own sampling, timing and the required HUD above the scene.
            if ("configuration" in item) item.configuration = Qt.binding(function() { return root.config ? root.config.values : ({}) })
            if ("seconds" in item) item.seconds = Qt.binding(function() { return root.elapsed })
            if ("reducedMotion" in item) item.reducedMotion = Qt.binding(function() { return !root.config || root.config.reducedMotion })
        }
    }
    TelemetryPanel {
        parent: root.instrumentMount
        embedded: parent !== root
        visible: root.environment && root.environment.telemetryRequired
        readings: root.environment ? root.environment.telemetry.readings : ({})
        fresh: root.environment ? root.environment.telemetry.fresh : false
        display: typeof saverDisplay !== "undefined" ? saverDisplay.readings : ({})
        compact: root.config && root.config.values.hudDensity === "compact"
        anchors.left: parent.left
        anchors.bottom: embedded ? undefined : parent.bottom
        anchors.top: embedded ? parent.top : undefined
        anchors.margins: embedded ? 0 : Math.max(20, Math.min(root.width, root.height) * 0.035)
        width: embedded ? parent.width : Math.min(510, root.width - 40)
    }
    Text {
        anchors.right: parent.right; anchors.top: parent.top; anchors.margins: 28
        text: root.environment ? root.environment.title.toUpperCase() : ""
        font.family: "monospace"; font.pixelSize: 11; font.letterSpacing: 3
        color: "#c3e9e7"; opacity: 0.8; style: Text.Outline; styleColor: "#151d29"
    }
}
