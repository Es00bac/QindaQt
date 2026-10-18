// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
Item {
    id: root
    property var readings: ({})
    property var display: ({})
    property bool fresh: false
    property color phosphor: "#a9c59b"
    property string station: "SERVICE"
    readonly property bool board: width/height > 3
    readonly property bool portrait: width/height < 1.35
    readonly property int columns: portrait ? 2 : 4
    readonly property real rowTop: board ? 96 : portrait ? 263 : 183
    readonly property var gpu: readings.gpus && readings.gpus.length ? readings.gpus[0] : ({})
    readonly property var disk: readings.disks && readings.disks.length ? readings.disks[0] : ({})
    width: 640; height: 360; clip: true
    function number(value,unit,decimals) {
        return typeof value === "number" && isFinite(value) ? value.toFixed(decimals === undefined ? 0 : decimals)+(unit || "") : "—"
    }
    function bytes(value) {
        if (typeof value !== "number" || !isFinite(value) || value<0) return "—"
        const units=["B","KiB","MiB","GiB","TiB"]
        let i=0
        while (value>=1024 && i<4) { value/=1024; ++i }
        return value.toFixed(i>1 ? 1 : 0)+" "+units[i]
    }
    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Live system and monitor readings in scene equipment")
    // The plate supplies the glass, housing, cables and perspective. Only light
    // emitted by the glass is drawn here. No screen-space frame or fake data.
    Rectangle { anchors.fill: parent; color: "#05100c"; opacity: 0.68; radius: 12 }
    Item {
        anchors.fill: parent; anchors.margins: 17; opacity: root.fresh ? 0.94 : 0.6
        Text {
            id: header; color: root.phosphor; font.family: "monospace"; font.pixelSize: 19; font.letterSpacing: 1
            text: "LOCAL SYSTEM / " + (root.fresh ? "LIVE" : Object.keys(root.readings).length ? "STALE" : "SAMPLING")
        }
        Text {
            anchors.right: parent.right; color: root.phosphor; font.family: "monospace"; font.pixelSize: 15; opacity: 0.7
            text: root.station
        }
        Rectangle { y: 31; width: parent.width; height: 1; color: root.phosphor; opacity: 0.45 }
        Repeater {
            model: [
                ["CPU",root.number(root.readings.cpuUsagePercent,"%"),root.number(root.readings.cpuTemperatureCelsius,"°")],
                ["GPU",root.number(root.gpu.usagePercent,"%"),root.number(root.gpu.temperatureCelsius,"°")],
                ["RAM",root.number(root.readings.memoryUsedBytes/1073741824,"",1),"GiB /"+root.number(root.readings.memoryTotalBytes/1073741824,"",1)],
                ["BAT",root.number(root.readings.batteryPercent,"%"),root.number(root.readings.batteryPowerWatts,"W",1)]
            ]
            delegate: Item {
                required property var modelData
                required property int index
                x: (index%root.columns)*(root.width-34)/root.columns
                y: 43+Math.floor(index/root.columns)*92
                width: (root.width-34)/root.columns-5; height: 85
                Text { color: root.phosphor; opacity: 0.7; font.family: "monospace"; font.pixelSize: 17; text: parent.modelData[0] }
                Text { x: root.board ? 60 : 0; y: root.board ? -4 : 22; color: root.phosphor; font.family: "monospace"; font.pixelSize: 35; text: parent.modelData[1] }
                Text { x: root.board ? 195 : 0; y: root.board ? 8 : 62; color: root.phosphor; opacity: 0.8; font.family: "monospace"; font.pixelSize: 18; text: parent.modelData[2] }
            }
        }
        Shape {
            x: 0; y: root.portrait ? 231 : 137; width: parent.width; height: 24
            visible: !root.board
            ShapePath {
                strokeColor: root.phosphor; strokeWidth: 1.6; fillColor: "transparent"
                PathPolyline {
                    path: {
                        const history=root.readings.cpuHistory || [], points=[]
                        for (let i=0;i<history.length;++i)
                            if (typeof history[i] === "number" && isFinite(history[i]))
                                points.push(Qt.point(i*(root.width-34)/59,22-Math.max(0,Math.min(100,history[i]))*0.21))
                        return points.length>1 ? points : [Qt.point(0,22),Qt.point(0,22)]
                    }
                }
            }
        }
        Column {
            y: root.rowTop; spacing: 3
            Repeater {
                model: root.board ? [
                    "NET ↓"+root.bytes(root.readings.networkReceiveBytesPerSecond)+"/s ↑"+root.bytes(root.readings.networkTransmitBytesPerSecond)+"/s   DISK R"+root.bytes(root.disk.readBytesPerSecond)+"/s W"+root.bytes(root.disk.writeBytesPerSecond)+"/s",
                    "VRAM "+root.bytes(root.gpu.memoryUsedBytes)+"/"+root.bytes(root.gpu.memoryTotalBytes)+"   CPU "+root.number(root.readings.cpuFrequencyMHz,"MHz")+"   "+(root.readings.batteryState || "POWER —"),
                    (root.display.name || "DISPLAY")+" "+root.number(root.display.width)+"×"+root.number(root.display.height)+"  "+root.number(root.display.refreshHertz,"Hz",1)+" SCALE "+root.number(root.display.scale,"×",2)+"  RENDER "+root.number(root.display.renderFramesPerSecond,"fps",1),
                    "BUFFER "+root.number(root.display.bufferWidth)+"×"+root.number(root.display.bufferHeight)+"  DPR "+root.number(root.display.renderScale,"",2)
                ] : [
                    "NET ↓"+root.bytes(root.readings.networkReceiveBytesPerSecond)+"/s  ↑"+root.bytes(root.readings.networkTransmitBytesPerSecond)+"/s",
                    (root.disk.name || "DISK")+" R "+root.bytes(root.disk.readBytesPerSecond)+"/s W "+root.bytes(root.disk.writeBytesPerSecond)+"/s",
                    "VRAM "+root.bytes(root.gpu.memoryUsedBytes)+"/"+root.bytes(root.gpu.memoryTotalBytes)+" CPU "+root.number(root.readings.cpuFrequencyMHz,"MHz"),
                    (root.display.name || "DISPLAY")+" "+root.number(root.display.width)+"×"+root.number(root.display.height)+"  "+root.number(root.display.refreshHertz,"Hz",1)+"  SCALE "+root.number(root.display.scale,"×",2),
                    "RENDER "+root.number(root.display.renderFramesPerSecond,"fps",1)+"   BUFFER "+root.number(root.display.bufferWidth)+"×"+root.number(root.display.bufferHeight)+"  DPR "+root.number(root.display.renderScale,"",2),
                    root.readings.batteryState || "POWER STATE —"
                ]
                delegate: Text {
                    required property string modelData
                    text: modelData; color: root.phosphor; font.family: "monospace"; font.pixelSize: root.board ? 20 : root.portrait ? 15 : 18
                }
            }
        }
    }
}
