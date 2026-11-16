// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
Rectangle {
    id: root
    property var readings: ({})
    property var display: ({})
    property bool compact: false
    property bool fresh: false
    property real sampleAgeMilliseconds: -1
    property bool embedded: false
    readonly property bool painted: embedded && parent && "painted" in parent && parent.painted
    // ADR-0458: the confirmed text size (SaverConfiguration.textGrowth), 1 = shipped.
    property real textGrowth: 1
    property real fontScale: embedded && parent && "fontScale" in parent ? Math.max(1,Math.min(2,parent.fontScale)) : 1
    readonly property real textUnit: fontScale * textGrowth
    readonly property var gpu: readings.gpus && readings.gpus.length ? readings.gpus[0] : ({})
    readonly property var disk: readings.disks && readings.disks.length ? readings.disks[0] : ({})
    function number(value, unit, decimals) {
        return typeof value === "number" && isFinite(value) ? value.toFixed(decimals === undefined ? 0 : decimals) + unit : "—"
    }
    function bytes(value) {
        if (typeof value !== "number" || !isFinite(value)) return "—"
        const units = ["B", "KiB", "MiB", "GiB", "TiB"]
        let i = 0
        while (value >= 1024 && i < units.length - 1) { value /= 1024; ++i }
        return value.toFixed(i > 1 ? 1 : 0) + " " + units[i]
    }
    color: painted ? "transparent" : embedded ? "#0d252f" : "#e5101925"; radius: embedded ? 2 : 6
    border.width: painted ? 0 : 1; border.color: embedded ? "#496a6b" : "#53647a"
    implicitHeight: content.implicitHeight + (embedded ? 20 : 30)
    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Live system and display telemetry")
    Rectangle { x: 0; y: 12; width: 3; height: 28; color: "#75e6d7" }
    ColumnLayout {
        id: content; anchors.fill: parent; anchors.margins: root.embedded ? 10 : 15; spacing: root.embedded ? 4 : 9
        RowLayout {
            Layout.fillWidth: true
            Text { text: root.fresh ? "SYSTEM / LIVE" : Object.keys(root.readings).length ? "SYSTEM / STALE" : "SYSTEM / SAMPLING"
                color: root.fresh ? "#85f0de" : "#f1c793"; font.family: "monospace"; font.pixelSize: Math.round(11 * root.textUnit); font.letterSpacing: 2 }
            Item { Layout.fillWidth: true }
            Text { text: root.sampleAgeMilliseconds>=0 ? root.number(root.sampleAgeMilliseconds/1000,"s age",1) : root.number(root.readings.sampleCostMicroseconds / 1000, " ms sample", 1); color: "#a7bacd"; font.family: "monospace"; font.pixelSize: Math.round(10 * root.textUnit) }
        }
        GridLayout {
            Layout.fillWidth: true; columns: 4; columnSpacing: 14; rowSpacing: root.embedded ? 4 : 8
            Repeater {
                model: [
                    ["CPU", root.number(root.readings.cpuUsagePercent, "%") + " · " + root.number(root.readings.cpuTemperatureCelsius, "°C")],
                    ["RAM", root.bytes(root.readings.memoryUsedBytes) + " / " + root.bytes(root.readings.memoryTotalBytes)],
                    ["GPU", root.number(root.gpu.usagePercent, "%") + " · " + root.number(root.gpu.temperatureCelsius, "°C")],
                    ["VRAM", root.bytes(root.gpu.memoryUsedBytes) + " / " + root.bytes(root.gpu.memoryTotalBytes)],
                    ["POWER", root.number(root.readings.batteryPercent, "%") + " · " + root.number(root.readings.batteryPowerWatts, " W", 1)],
                    ["LINK", "↓ " + root.bytes(root.readings.networkReceiveBytesPerSecond) + "/s  ↑ " + root.bytes(root.readings.networkTransmitBytesPerSecond) + "/s"]
                ]
                delegate: RowLayout {
                    required property var modelData
                    Layout.columnSpan: 2; Layout.fillWidth: true; spacing: 9
                    Text { text: modelData[0]; color: "#9aadc3"; font.family: "monospace"; font.pixelSize: Math.round(10 * root.textUnit); Layout.preferredWidth: 41 * root.textUnit }
                    Text { text: modelData[1]; color: "#edf4f6"; font.family: "monospace"; font.pixelSize: Math.round(11 * root.textUnit); Layout.fillWidth: true; elide: Text.ElideRight }
                }
            }
        }
        Shape {
            visible: !root.compact; Layout.fillWidth: true; Layout.preferredHeight: root.embedded ? 18 : 26
            ShapePath {
                strokeColor: "#75e6d7"; strokeWidth: 1.3; fillColor: "transparent"
                PathPolyline {
                    path: {
                        const values = root.readings.cpuHistory || []
                        let points = []
                        for (let i = 0; i < values.length; ++i)
                            points.push(Qt.point(i * (root.width - 30) / 59, 25 - values[i] * 0.24))
                        return points.length > 1 ? points : [Qt.point(0, 25), Qt.point(0, 25)]
                    }
                }
            }
        }
        Text {
            visible: !root.compact; Layout.fillWidth: true
            text: (root.disk.name || "DISK") + "  R " + root.bytes(root.disk.readBytesPerSecond) + "/s  W " + root.bytes(root.disk.writeBytesPerSecond) + "/s"
            color: "#b9c6d8"; font.family: "monospace"; font.pixelSize: Math.round(10 * root.textUnit); elide: Text.ElideRight
        }
        Text {
            visible: !root.compact; Layout.fillWidth: true
            text: "CPU0 " + root.number(root.readings.cpuFrequencyMHz, " MHz") + "  ·  " + (root.readings.batteryState || "POWER —")
            color: "#b9c6d8"; font.family: "monospace"; font.pixelSize: Math.round(10 * root.textUnit); elide: Text.ElideRight
        }
        Rectangle { Layout.fillWidth: true; height: 1; color: "#394656" }
        Text {
            Layout.fillWidth: true; color: "#bdccd9"; font.family: "monospace"; font.pixelSize: Math.round(10 * root.textUnit); elide: Text.ElideRight
            text: (root.display.name || "DISPLAY") + "  " + root.number(root.display.width, "") + "×" + root.number(root.display.height, "")
                + "  " + root.number(root.display.refreshHertz, " Hz", 1) + "  /  " + root.number(root.display.renderFramesPerSecond, " fps", 1)
                + "  ·  " + root.number(root.display.scale, "×", 2)
        }
        Text {
            visible: !root.compact; Layout.fillWidth: true; color: "#9aadc0"; font.family: "monospace"; font.pixelSize: Math.round(10 * root.textUnit)
            text: "RENDER BUFFER  " + root.number(root.display.bufferWidth, "") + "×" + root.number(root.display.bufferHeight, "")
                + "  ·  DPR " + root.number(root.display.renderScale, "", 2)
        }
    }
}
