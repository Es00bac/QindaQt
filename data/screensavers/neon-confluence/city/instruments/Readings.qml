// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
QtObject {
    property var readings: ({})
    property var display: ({})
    property bool fresh: false
    property real age: -1
    readonly property var gpu: readings.gpus && readings.gpus.length ? readings.gpus[0] : ({})
    readonly property var disk: readings.disks && readings.disks.length ? readings.disks[0] : ({})
    readonly property bool sampled: Object.keys(readings).length>0
    readonly property string ageText: age>=0 ? number(age/1000,"s",1) : "AGE —"
    readonly property string status: (fresh ? "LIVE" : sampled ? "STALE" : "SAMPLING")+" / "+ageText
    readonly property var history: readings.cpuHistory || []
    readonly property var main: [
        {label:"CPU",value:number(readings.cpuUsagePercent,"%"),detail:number(readings.cpuTemperatureCelsius,"°C"),percent:readings.cpuUsagePercent},
        {label:"GPU 0",value:number(gpu.usagePercent,"%"),detail:number(gpu.temperatureCelsius,"°C"),percent:gpu.usagePercent},
        {label:"RAM",value:bytes(readings.memoryUsedBytes),detail:"/ "+bytes(readings.memoryTotalBytes),percent:ratio(readings.memoryUsedBytes,readings.memoryTotalBytes)},
        {label:"BAT",value:number(readings.batteryPercent,"%"),detail:number(readings.batteryPowerWatts,"W",1),percent:readings.batteryPercent}
    ]
    readonly property string network: "NET ↓"+bytes(readings.networkReceiveBytesPerSecond)+"/s ↑"+bytes(readings.networkTransmitBytesPerSecond)+"/s"
    readonly property string storage: (disk.name || "DISK")+" R "+bytes(disk.readBytesPerSecond)+"/s W "+bytes(disk.writeBytesPerSecond)+"/s"
    readonly property string device: (gpu.name || "GPU 0")+" VRAM "+bytes(gpu.memoryUsedBytes)+"/"+bytes(gpu.memoryTotalBytes)
    readonly property string mode: (display.name || "OUTPUT")+" "+number(display.width)+"×"+number(display.height)+"  "+number(display.refreshHertz,"Hz",1)
    readonly property string render: "MODE SCALE "+number(display.scale,"×",2)+"  RENDER "+number(display.renderFramesPerSecond,"fps",1)
    readonly property string buffer: "BUFFER "+number(display.bufferWidth)+"×"+number(display.bufferHeight)+"  DPR "+number(display.renderScale,"",2)
    readonly property string power: "CPU "+number(readings.cpuFrequencyMHz,"MHz")+" / "+(readings.batteryState || "POWER —")
    readonly property var footer: [network,storage,device,mode,render,buffer,power]
    readonly property var boardFooter: [network+" / "+storage,device+" / "+power,mode+" / "+render,buffer]
    function known(value) { return typeof value==="number" && isFinite(value) }
    function number(value,unit,decimals) { return known(value) ? value.toFixed(decimals===undefined ? 0 : decimals)+(unit || "") : "—" }
    function ratio(used,total) { return known(used) && known(total) && total>0 ? 100*used/total : undefined }
    function bytes(value) {
        if (!known(value) || value<0) return "—"
        const units=["B","KiB","MiB","GiB","TiB"]
        let i=0
        while (value>=1024 && i<4) { value/=1024; ++i }
        return value.toFixed(i>1 ? 1 : 0)+units[i]
    }
}
