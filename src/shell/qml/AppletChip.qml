// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Shell.Icons 1.0 as ShellIcons
import QindaQt.Tokens 1.0

Rectangle {
    id: root
    objectName: "appletChip"

    required property var applet
    required property var theme
    property bool vertical: false
    property bool liveApplets: false
    property var notificationCenterAppletAccess: null
    property var audioAppletAccess: null
    property var bluetoothAppletAccess: null
    property var networkAppletAccess: null
    property var agentUsageAppletAccess: null
    property var firewallAppletAccess: null
    property var linkAppletAccess: null
    property var keyringAppletAccess: null
    property var smartLightsAppletAccess: null
    property var voiceAppletAccess: null
    property var obsAppletAccess: null
    property var gatherOverviewAccess: null
    property var powerAppletAccess: null
    property var clipboardAppletAccess: null
    property var launcherAppletAccess: null
    property var globalMenuAppletAccess: null
    property var taskListAppletAccess: null
    property var statusNotifierAppletAccess: null
    property var desktopControlsAccess: null
    property bool dockMode: false
    property int dockTileSize: 60
    property bool reducedMotion: false
    property bool dockZoomEnabled: true
    property bool dockHasLauncherGroup: false
    // ADR-0265: forwarded to the task strip (see BuiltinAppletContent).
    property var dockClaimedTaskIds: []
    // Worn Luna taskbar (ADR-0124): set by PanelContent for the bliss-taskbar
    // panel only; every other host leaves it false and keeps the raised chip.
    property bool lunaMode: false
    // Enamel plates (ADR-0455): set by PanelContent when the theme asks for
    // cornerStyle "chamfer". Chips then rest on the panel plate with no
    // background of their own and raise a cut-corner plate on hover/selection.
    property bool plateMode: false
    property bool inlayMode: false
    property bool pressMode: false
    readonly property var colors: theme.colors ?? ({})
    readonly property var settings: applet.settings ?? ({})
    readonly property var runtime: applet.runtime ?? ({})
    readonly property string pluginId: String(applet.plugin)
    readonly property bool usesLiveContent: builtinContent.hasLiveContent
    readonly property bool runtimeUnavailable: liveApplets && runtime.ready !== true
    readonly property bool unavailableGlobalMenu:
        pluginId === "global-menu"
        && (globalMenuAppletAccess === null
            || !Boolean(globalMenuAppletAccess.available))
    readonly property bool emptyLiveContent:
        usesLiveContent && builtinContent.implicitWidth <= 0
        && (pluginId !== "global-menu" || unavailableGlobalMenu)
    // ADR-0458: the chip's minimum extent (32 px at 10 pt) grows with the text.
    readonly property int compactExtent: Math.round((Tokens.space["6"] + Tokens.space["2"])
        * Math.max(1.0, (Tokens.type.body ?? 10) / 10.0))
    readonly property int minimumLiveWidth:
        pluginId === "global-menu" ? compactExtent * 2 : compactExtent

    implicitWidth: emptyLiveContent ? 0
         : vertical ? compactExtent
         : Math.max(minimumLiveWidth,
                    usesLiveContent ? builtinContent.implicitWidth : compactExtent)
    implicitHeight: emptyLiveContent ? 0 : vertical
          ? Math.max(compactExtent,
                     usesLiveContent ? builtinContent.implicitHeight : compactExtent)
          : compactExtent
    radius: plateMode ? 0 : dockMode ? Tokens.radius.m : Math.min(theme.cornerRadius ?? 8, 8)
    // AGENT-GUARD: live applets size themselves against the panel row. A
    // second clip here cuts their token padding on the stock 26 px panel;
    // PanelContent remains the sole surface-extent clip authority.
    clip: !usesLiveContent
    // AGENT-NOTE: the Luna taskbar hosts applets directly on its gradient
    // (ADR-0124, "Luna taskbar rendering"): no raised chip, and hover or an
    // open notification center reads as a translucent white tint. Live strips
    // that paint their own per-control hover (start button, quick-launch
    // tiles, task buttons, tray items) take no chip tint, so pointing at one
    // control never lights the whole strip.
    readonly property bool lunaChipTint: !usesLiveContent
        || !["start-menu", "quick-launch", "task-list", "status-notifier"].includes(pluginId)
    color: (plateMode || inlayMode || pressMode) ? "transparent"
          : lunaMode
          ? ((builtinContent.selected || (hoverHandler.hovered && lunaChipTint))
             ? Qt.rgba(1, 1, 1, 0.18) : "transparent")
          : builtinContent.selected || hoverHandler.hovered
          ? (Tokens.ready ? Tokens.state.hover : colors.accent ?? "#8fc8b7")
          : settings.bare ? "transparent"
          : (Tokens.ready ? Tokens.bg.raised : colors.surfaceRaised ?? "#2c312e")

    function displayLabel(plugin) {
        const labels = {
            "dock-task-list": qsTr("Task list"),
            "grouped-task-list": qsTr("Task list"),
            "global-menu": qsTr("Application menu"),
            "system-menu": qsTr("System menu"),
            "system-status": qsTr("Network status"),
            "clock": qsTr("Clock"),
            "notification-center": qsTr("Notifications"),
            "bluetooth": "Bluetooth",
            "network": qsTr("Network"),
            "power": "Power",
            "audio": "Audio",
            "launcher": qsTr("Applications"),
            "application-launcher": qsTr("Applications")
        };
        return labels[plugin] ?? plugin.replace(/-/g, " ");
    }

    function iconName(plugin) {
        if (["launcher", "application-launcher", "system-menu", "classic-menu",
             "application-menu", "start-menu", "quick-launch"].includes(plugin))
            return "start-here-kde"
        if (plugin === "system-status" || plugin === "network") return networkIconName()
        if (plugin === "bluetooth") return "network-bluetooth-inactive-symbolic"
        if (plugin === "power") return "battery-missing"
        if (plugin === "audio") return "audio-volume-muted"
        if (plugin === "clipboard") return "edit-paste"
        if (plugin === "notification-center") return "notifications"
        if (plugin === "status-notifier") return "preferences-plugin"
        if (["dock-task-list", "grouped-task-list", "centered-task-list"].includes(plugin))
            return "preferences-system-windows"
        if (plugin === "workspace-pager") return "virtual-desktops"
        if (plugin === "show-desktop") return "user-desktop"
        if (["overview", "dashboard"].includes(plugin)) return "view-grid"
        if (["command-palette", "hud"].includes(plugin)) return "system-search"
        if (plugin === "active-application") return "application-x-executable"
        if (plugin === "clock-tile" || plugin === "clock") return "clock"
        return "applications-other"
    }

    function networkIconName() {
        if (root.liveApplets && root.runtime.ready !== true)
            return "network-wireless-off"
        const state = String(root.runtime.networkState
                             ?? root.settings.networkState ?? "disconnected")
        if (state === "unavailable") return "network-wireless-off"
        if (state !== "connected") return "network-wireless-disconnected"
        const strength = Number(root.runtime.strength
                                ?? root.settings.strength ?? 0)
        if (strength >= 75) return "network-wireless-signal-excellent"
        if (strength >= 50) return "network-wireless-signal-good"
        if (strength >= 25) return "network-wireless-signal-ok"
        return "network-wireless-signal-weak"
    }

    // The raised plate of a hovered or chosen chip (plate mode only). Chosen
    // wins over hover: Tokens.bg.highest, the marigold livery stripe on the
    // LEFT edge (also on vertical panels) and the fine inset line, so the
    // state never rests on colour alone.
    Loader {
        id: platePresentation
        objectName: "appletChipPlate"
        anchors.fill: parent
        // Quick launch lifts the hovered pin onto its own keycap and grows a
        // name tab from the bar (QuickLaunchHover.qml), so its chip takes no
        // whole-strip hover plate: pointing at one pin must not raise the
        // strip under the keycap. Every other chip keeps the hover plate.
        active: root.plateMode
                && (builtinContent.selected
                    || (hoverHandler.hovered && root.pluginId !== "quick-launch"))
        // AGENT-GUARD: a file URL, not a type name, so hosts of other themes
        // never resolve QindaQt.Controls just by instantiating a chip.
        source: "AppletChipPlate.qml"
        onLoaded: item.chosen = Qt.binding(() => builtinContent.selected)
    }

    Loader {
        id: inlayPresentation
        objectName: "appletChipInlay"
        anchors.fill: parent
        readonly property bool stripHoverExempt:
            ["quick-launch", "task-list", "status-notifier", "global-menu"].includes(root.pluginId)
        active: root.inlayMode
                && (builtinContent.selected
                    || (hoverHandler.hovered && !stripHoverExempt))
        source: "AppletChipInlay.qml"
        onLoaded: {
            item.chosen = Qt.binding(() => builtinContent.selected)
            item.vertical = Qt.binding(() => root.vertical)
        }
    }

    Loader {
        id: pressPresentation
        objectName: "appletChipPress"
        active: root.pressMode
        anchors.fill: parent
        source: "AppletChipPress.qml"
        onLoaded: {
            item.active = Qt.binding(() => builtinContent.selected)
            item.hovered = Qt.binding(() => hoverHandler.hovered && root.lunaChipTint)
            item.edge = Qt.binding(() => root.vertical ? "left" : "top")
        }
    }

    ShellIcons.Icon {
        id: fallbackIcon
        objectName: "staticAppletIcon"
        anchors.centerIn: parent
        name: root.iconName(root.pluginId)
        size: Math.min(Math.round(20 * Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)), root.height - Tokens.space["2"])
        // White glyphs read on the Luna gradient; other hosts keep tokens.
        color: root.lunaMode ? "white" : Tokens.fg.default
        symbolic: true
        fallbackText: root.displayLabel(root.pluginId)
        visible: !root.usesLiveContent
    }

    BuiltinAppletContent {
        id: builtinContent
        anchors.fill: parent
        visible: root.usesLiveContent
        applet: root.applet
        theme: root.theme
        vertical: root.vertical
        liveApplets: root.liveApplets
        notificationCenterAppletAccess: root.notificationCenterAppletAccess
        audioAppletAccess: root.audioAppletAccess
        bluetoothAppletAccess: root.bluetoothAppletAccess
        agentUsageAppletAccess: root.agentUsageAppletAccess
        firewallAppletAccess: root.firewallAppletAccess
        linkAppletAccess: root.linkAppletAccess
        keyringAppletAccess: root.keyringAppletAccess
        networkAppletAccess: root.networkAppletAccess
        smartLightsAppletAccess: root.smartLightsAppletAccess
        voiceAppletAccess: root.voiceAppletAccess
        obsAppletAccess: root.obsAppletAccess
        gatherOverviewAccess: root.gatherOverviewAccess
        powerAppletAccess: root.powerAppletAccess
        launcherAppletAccess: root.launcherAppletAccess
        globalMenuAppletAccess: root.globalMenuAppletAccess
        clipboardAppletAccess: root.clipboardAppletAccess
        taskListAppletAccess: root.taskListAppletAccess
        statusNotifierAppletAccess: root.statusNotifierAppletAccess
        desktopControlsAccess: root.desktopControlsAccess
        dockMode: root.dockMode
        dockTileSize: root.dockTileSize
        reducedMotion: root.reducedMotion
        dockZoomEnabled: root.dockZoomEnabled
        dockHasLauncherGroup: root.dockHasLauncherGroup
        dockClaimedTaskIds: root.dockClaimedTaskIds
        lunaMode: root.lunaMode
        inlayMode: root.inlayMode
        pressMode: root.pressMode
    }

    Rectangle {
        objectName: "appletUnavailableMarker"
        // AGENT-NOTE: an unavailable plug-in stays visible as profile content,
        // but the amber marker prevents a static mock from claiming to be live.
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 3
        width: 6
        height: 6
        radius: 3
        visible: root.runtimeUnavailable
        color: root.colors.warning ?? "#e5a84b"
        border.color: root.colors.surface ?? "#222624"
        border.width: 1
    }

    HoverHandler {
        id: hoverHandler
    }
}
