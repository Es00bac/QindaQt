// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QindaQt.Shell
import QindaQt.Shell.DesktopSurface 1.0 as DesktopSurfaceModule
import QindaQt.Tokens 1.0

Item {
    id: root

    required property var profile
    required property var theme
    readonly property var colors: theme.colors ?? ({})
    readonly property bool pressMode: String(theme?.cornerStyle ?? "") === "press"
    readonly property string canvasHex: String(colors.canvas ?? "#101742").toLowerCase()
    readonly property bool dark: canvasHex.startsWith("#0") || canvasHex.startsWith("#1")
    readonly property string pressWallpaperPath: {
        if (!pressMode) return ""
        const base = typeof wallpaperDirectoryUrl === "string" ? wallpaperDirectoryUrl : ""
        if (!base) return ""
        const fname = dark ? "kinetica-bauhaus-orbit.png" : "kinetica-riso-daylight.png"
        return base + "/" + fname
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.lighter(root.colors.canvas ?? "#171a18", 1.14) }
            GradientStop { position: 0.62; color: root.colors.canvas ?? "#171a18" }
            GradientStop { position: 1.0; color: Qt.darker(root.colors.canvas ?? "#171a18", 1.18) }
        }
    }

    Image {
        visible: root.pressMode && status === Image.Ready
        anchors.fill: parent
        source: root.pressWallpaperPath
        fillMode: Image.PreserveAspectCrop
        smooth: true
    }

    Rectangle {
        visible: !root.pressMode
        width: parent.width * 0.46
        height: width
        radius: width / 2
        x: parent.width * 0.38
        y: parent.height * 0.16
        color: root.colors.accent ?? "#8fc8b7"
        opacity: 0.055
    }

    WindowGroupPreview {
        width: Math.min(parent.width * 0.62, 980)
        height: Math.min(parent.height * 0.56, 580)
        x: root.pressMode ? Math.round(parent.width * 0.11) : Math.round((parent.width - width) / 2)
        y: root.pressMode ? Math.round(parent.height * 0.16) : Math.round((parent.height - height) / 2)
        theme: root.theme
        profile: root.profile
    }

    // Kinetica desktop poster widget preview in bottom-right clear area when pressMode is active.
    Loader {
        active: root.pressMode
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 42
        anchors.bottomMargin: 86
        z: 5
        sourceComponent: Component {
            DesktopSurfaceModule.KineticaCard {
                surfaceWidth: root.width
                surfaceHeight: root.height
                clockRunning: false
                currentTime: new Date(2026, 10, 22, 21, 35, 0)
                x: 0
                y: 0
            }
        }
    }

    Repeater {
        model: root.profile.panels ?? []

        PanelSurface {
            required property var modelData
            required property int index
            panel: modelData
            allPanels: root.profile.panels ?? []
            precedingPanels: (root.profile.panels ?? []).slice(0, index)
            theme: root.theme
            desktopWidth: root.width
            desktopHeight: root.height
        }
    }

    Rectangle {
        visible: root.profile.workflow?.overview === "activities"
        anchors.fill: parent
        anchors.margins: 72
        radius: root.theme.cornerRadius ?? 10
        color: root.colors.surface ?? "#222624"
        border.color: root.colors.border ?? "#3c433f"
        opacity: 0.92
        z: 8

        Text {
            anchors.centerIn: parent
            text: qsTr("Activities overview · Search applications and workspaces")
            color: root.colors.text ?? "white"
            font.pointSize: (Tokens.type.body ?? 10) * 1.65
        }
    }
}
