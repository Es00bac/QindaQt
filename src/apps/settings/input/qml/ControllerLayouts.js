// SPDX-License-Identifier: GPL-3.0-or-later
.pragma library

// Positions are percentages of the cropped image, measured from its top left.
// Each row is x, y, an optional physical label, and an optional callout side.
// AGENT-GUARD: changing a picture crop requires checking its anchor positions.
const dualSense = {
    lefttrigger: [34, 2, "L2"], leftshoulder: [30, 5, "L1"],
    dpup: [35.5, 6], dpleft: [29.5, 9], dpright: [37, 12.5], dpdown: [31.5, 14.5],
    back: [44, 5.5, qsTr("Create")], leftstick: [42, 26, "L3"], guide: [55, 34, "PS", "left"],
    "touchpad-touch": [54, 16, qsTr("Touchpad contact"), "left"],
    touchpad: [66, 23, qsTr("Touchpad click")], misc1: [52, 40, qsTr("Mute"), "left"],
    righttrigger: [83, 19, "R2"], rightshoulder: [87, 23, "R1"],
    start: [83, 23, qsTr("Options")], rightstick: [70, 40, "R3"],
    north: [90, 28, qsTr("Triangle")], west: [82.5, 32, qsTr("Square")],
    east: [95, 38, qsTr("Circle")], south: [86, 40, qsTr("Cross")]
}
const dualShock = {
    lefttrigger: [37, 2, "L2"], leftshoulder: [27, 6, "L1"],
    dpup: [34, 8], dpleft: [27, 11], dpright: [36, 15], dpdown: [28, 18],
    back: [45, 13, qsTr("Share")], leftstick: [36, 29, "L3"], guide: [51, 40, "PS", "left"],
    "touchpad-touch": [52, 22, qsTr("Touchpad contact"), "left"],
    touchpad: [64, 26, qsTr("Touchpad click")], rightstick: [64, 43, "R3"],
    righttrigger: [90, 26, "R2"], rightshoulder: [95, 29, "R1"], start: [79, 25, qsTr("Options")],
    north: [88, 31, qsTr("Triangle")], west: [78, 35, qsTr("Square")],
    east: [91, 41, qsTr("Circle")], south: [81, 45, qsTr("Cross")]
}
const xbox360 = {
    lefttrigger: [41, 2, "LT"], leftshoulder: [49, 6, "LB", "left"],
    leftstick: [37, 10, qsTr("Left stick click")], rightstick: [62, 36, qsTr("Right stick click")],
    back: [51, 17, qsTr("Back"), "left"], guide: [59, 20, qsTr("Xbox button"), "left"],
    start: [68, 23, qsTr("Start")], righttrigger: [87, 12, "RT"], rightshoulder: [93, 14, "RB"],
    dpup: [39, 22], dpleft: [32, 26], dpright: [43, 28], dpdown: [38, 33],
    north: [88, 20, "Y"], west: [77, 25, "X"], east: [91, 30, "B"], south: [81, 34, "A"]
}
const xboxOne = {
    lefttrigger: [17, 13, "LT"], leftshoulder: [12, 20, "LB"],
    leftstick: [21, 30, qsTr("Left stick click")], rightstick: [65, 33, qsTr("Right stick click")],
    back: [39, 27, qsTr("View")], guide: [40, 14, qsTr("Xbox button")], start: [51, 23, qsTr("Menu")],
    righttrigger: [58, 2, "RT"], rightshoulder: [66, 4, "RB"],
    dpup: [38, 40], dpleft: [35, 47], dpright: [44, 44], dpdown: [41, 52],
    north: [65, 11, "Y"], west: [62, 20, "X"], east: [73, 16, "B"], south: [70, 25, "A"]
}
const xboxSeries = {
    lefttrigger: [39, 1, "LT"], leftshoulder: [30, 3, "LB"],
    leftstick: [35, 12, qsTr("Left stick click")], rightstick: [68, 43, qsTr("Right stick click")],
    back: [53, 20, qsTr("View"), "left"], guide: [63, 14, qsTr("Xbox button"), "left"],
    start: [67, 25, qsTr("Menu")], misc1: [58, 29, qsTr("Share")],
    righttrigger: [86, 14, "RT"], rightshoulder: [91, 18, "RB"],
    dpup: [42, 31], dpleft: [35, 36], dpright: [48, 38], dpdown: [41, 44],
    north: [86, 26, "Y"], west: [78, 30, "X"], east: [90, 36, "B"], south: [83, 39, "A"]
}
const snes = {
    leftshoulder: [22, 2, "L"], rightshoulder: [79, 2, "R"],
    dpup: [21, 35], dpleft: [15, 50], dpright: [27, 50], dpdown: [21, 65],
    back: [41, 57, qsTr("Select")], start: [51, 57, qsTr("Start")],
    north: [78, 34, "X"], west: [69, 51, "Y"], east: [87, 51, "A"], south: [78, 67, "B"]
}
const stratus = {
    lefttrigger: [22, 4, "LT"], leftshoulder: [26, 12, "LB"],
    righttrigger: [78, 4, "RT"], rightshoulder: [75, 12, "RB"],
    dpup: [25, 25], dpleft: [19, 34], dpright: [30, 34], dpdown: [25, 42],
    back: [41, 37, qsTr("Back")], guide: [50, 37, qsTr("Home"), "left"], start: [59, 37, qsTr("Menu")],
    leftstick: [36, 56, qsTr("Left stick click")], rightstick: [64, 56, qsTr("Right stick click")],
    north: [77, 24, "Y"], west: [71, 33, "X"], east: [83, 33, "B"], south: [77, 42, "A"]
}
const logitech = {
    lefttrigger: [29, 1, "LT"], leftshoulder: [19, 4, "LB"],
    righttrigger: [76, 23, "RT"], rightshoulder: [86, 24, "RB"],
    dpup: [33, 10], dpleft: [25, 13], dpright: [39, 15], dpdown: [32, 20],
    back: [47, 20, qsTr("Back")], guide: [57, 25, qsTr("Logitech button"), "left"],
    start: [67, 27, qsTr("Start")], misc1: [48, 26, qsTr("Mode")],
    leftstick: [35, 31, qsTr("Left stick click")], rightstick: [61, 43, qsTr("Right stick click")],
    north: [85, 34, "Y"], west: [75, 36, "X"], east: [89, 43, "B"], south: [79, 46, "A"]
}
const steam = {
    lefttrigger: [21, 10, "LT"], leftshoulder: [18, 14, "LB"],
    righttrigger: [77, 8, "RT"], rightshoulder: [82, 14, "RB"],
    dpup: [27, 14, qsTr("Left pad up")], dpleft: [21, 22, qsTr("Left pad left")],
    dpright: [33, 22, qsTr("Left pad right")], dpdown: [27, 29, qsTr("Left pad down")],
    back: [43, 19, qsTr("Back")], guide: [50, 17, qsTr("Steam button"), "left"],
    start: [58, 19, qsTr("Start")], leftstick: [40, 39, qsTr("Stick click")],
    rightstick: [73, 24, qsTr("Right pad click")], "button-14": [73, 24, qsTr("Right pad click")],
    leftpaddle1: [12, 74, qsTr("Left rear grip")], rightpaddle1: [88, 74, qsTr("Right rear grip")],
    north: [61, 34, "Y"], west: [56, 39, "X"], east: [67, 40, "B"], south: [62, 47, "A"]
}
const legends = {
    back: [18, 19, qsTr("Rewind")], guide: [28, 22, qsTr("Home")], start: [38, 19, qsTr("P1 Start")],
    dpup: [28, 50, qsTr("Stick up")], dpleft: [24, 56, qsTr("Stick left")],
    dpright: [32, 56, qsTr("Stick right")], dpdown: [28, 63, qsTr("Stick down")],
    west: [50, 50, "X"], north: [59, 49, "Y"], rightshoulder: [68, 42, "RB"], leftshoulder: [77, 42, "LB"],
    south: [50, 71, "A"], east: [59, 70, "B"], righttrigger: [68, 64, "RT"], lefttrigger: [77, 64, "LT"]
}

function hat(cx, cy, dx, dy) {
    return {
        "hat-1-up": [cx, cy - dy], "hat-1-up-right": [cx + dx * 0.7, cy - dy * 0.7],
        "hat-1-right": [cx + dx, cy], "hat-1-down-right": [cx + dx * 0.7, cy + dy * 0.7],
        "hat-1-down": [cx, cy + dy], "hat-1-down-left": [cx - dx * 0.7, cy + dy * 0.7],
        "hat-1-left": [cx - dx, cy], "hat-1-up-left": [cx - dx * 0.7, cy - dy * 0.7]
    }
}

function numbered(points) {
    const anchors = {}
    for (let index = 0; index < points.length; ++index)
        anchors["button-" + (index + 1)] = points[index]
    return anchors
}

const t16000m = [
    [50, 2.5, qsTr("Trigger · 1")], [50, 32.5], [35, 21], [65, 21],
    [11, 34], [17, 40], [22, 45], [20, 57], [15, 51], [9, 45],
    [89, 34], [83, 40], [78, 45], [80, 57], [85, 51], [91, 45]
]
const tflight = [
    [38, 23, qsTr("Trigger · 1")], [51, 7], [38, 15], [61, 8],
    [23.5, 51], [28, 52], [19, 56], [24, 56], [17, 60], [21, 60], [69, 74], [78, 70]
]
const legendsUsb = {
    "button-1": "west", "button-2": "south", "button-3": "east", "button-4": "north",
    "button-6": "rightshoulder", "button-8": "righttrigger", "button-10": "start",
    "button-13": "back", "button-14": "leftshoulder", "button-15": "lefttrigger"
}

function layout(id, name, anchors, image) {
    return { id: id, name: name, anchors: anchors, image: image ?? id }
}

const catalog = [
    layout("dualsense", qsTr("PlayStation 5 · DualSense"), dualSense),
    layout("dualshock4", qsTr("PlayStation 4 · DualShock 4"), dualShock),
    layout("xbox-360", qsTr("Xbox 360"), xbox360),
    layout("xbox-one", qsTr("Xbox One"), xboxOne),
    layout("xbox-series", qsTr("Xbox Series X|S"), xboxSeries),
    layout("snes", qsTr("Super Nintendo style"), snes),
    layout("stratus-xl", qsTr("SteelSeries Stratus XL"), stratus),
    layout("logitech-f310", qsTr("Logitech F310 / Dual Action style"), logitech),
    layout("t16000m", qsTr("Thrustmaster T.16000M · right-handed"), Object.assign(hat(50, 19, 5, 4), numbered(t16000m))),
    layout("t16000m-left", qsTr("Thrustmaster T.16000M · left-handed"),
           Object.assign(hat(50, 19, 5, 4), numbered(t16000m.slice(0, 4).concat(t16000m.slice(10), t16000m.slice(4, 10)))), "t16000m"),
    layout("tflight-stick-x", qsTr("Thrustmaster T.Flight Stick X"), Object.assign(hat(42, 9, 4, 3), numbered(tflight))),
    layout("legends-gamer-mini", qsTr("AtGames Legends Gamer Mini"), Object.assign(hat(28, 56, 4, 6), legends)),
    layout("steam-controller", qsTr("Steam Controller · 2015"), steam),
    layout("list", qsTr("Control list"), {}, "")
]

function byId(id) {
    return catalog.find(picture => picture.id === id)
}

function pictures() {
    return catalog
}

function automatic(device) {
    const name = (device.name ?? "").toLowerCase()
    const vendor = device.vendor ?? 0
    const product = device.product ?? 0
    if (name.includes("legends gamer mini") || /control deck[- ]p1/.test(name)
            || (vendor === 0x0838 && product === 0x8918)) return byId("legends-gamer-mini")
    if (name.includes("t.16000") || name.includes("t16000") || (vendor === 0x044f && product === 0xb10a))
        return byId("t16000m")
    if (/t[. -]?flight.*stick x/.test(name) && !name.includes("hotas")) return byId("tflight-stick-x")
    if (name.includes("stratus xl") || (vendor === 0x1038 && product === 0x1418)
            || (vendor === 0x0111 && [0x1417, 0x1419].includes(product))) return byId("stratus-xl")
    if ((name.includes("logitech") && (name.includes("f310") || name.includes("dual action")))
            || (vendor === 0x046d && [0xc216, 0xc21d].includes(product))) return byId("logitech-f310")
    if (/super nintendo|super famicom|\bsnes\b|\bsn30\b/.test(name) && !name.includes("pro")) return byId("snes")
    if ((vendor === 0x28de && [0x1102, 0x1105, 0x1106, 0x1142, 0x1201, 0x1202].includes(product))
            || (vendor === 0 && name === "steam controller")) return byId("steam-controller")
    if (device.family === "dualsense") return byId("dualsense")
    if (device.family === "playstation" && device.gamepadType !== "ps3") return byId("dualshock4")
    if (device.family === "xbox") {
        if (device.gamepadType === "xbox360" || name.includes("360")) return byId("xbox-360")
        if (name.includes("series") || (vendor === 0x045e && [0x0b12, 0x0b13].includes(product))) return byId("xbox-series")
        return byId("xbox-one")
    }
    return byId("list")
}

function project(picture, device, buttons, macros) {
    const wiredLegends = picture.id === "legends-gamer-mini" && device.vendor === 0x0838 && device.product === 0x8918
    const ids = buttons.map(button => button.id)
    return buttons.map(button => {
        // The wired Control Deck has a documented raw SDL mapping. Keep a
        // standard input's location if SDL already assigned that position.
        const logical = wiredLegends ? legendsUsb[button.id] : undefined
        const control = logical && !ids.includes(logical) ? logical : button.id
        const anchor = picture.anchors[control]
        const label = anchor?.[2] ?? button.label
        const summary = button.action === "macro"
            ? qsTr("Run %1").arg(macros.find(macro => macro.id === button.macro)?.name ?? qsTr("unavailable macro"))
            : button.summary
        return {
            binding: Object.assign({}, button, {label: label, summary: summary}),
            hasAnchor: Boolean(anchor),
            x: anchor ? anchor[0] / 100 : 0,
            y: anchor ? anchor[1] / 100 : 0,
            left: anchor ? (anchor[3] ?? (anchor[0] < 50 ? "left" : "right")) === "left" : false
        }
    })
}
