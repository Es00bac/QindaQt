// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QindaQt.Tokens 1.0

// Compact virtual-desktop switcher (MATE, XFCE, Unity, minimal, QindaQt
// presets): numbered buttons, current workspace highlighted, arrow keys move
// between buttons, Space/Return switch through the workspace facade.
// `presentation: "rungs"` (ADR-0455) swaps the strip for a ladder of
// cut-corner plates; every other value keeps the standard strip.
Item {
    id: root

    required property var access
    property bool vertical: false
    property string presentation: "standard"
    property bool showNames: false
    property bool inlayMode: false
    property bool pressMode: false

    readonly property bool rungs: presentation === "rungs"

    objectName: "workspaceSwitcherApplet"
    implicitWidth: (rungs ? rungsLoader.implicitWidth : strip.implicitWidth) + Tokens.space["2"]
    implicitHeight: vertical ? (rungs ? rungsLoader.implicitHeight : strip.implicitHeight) + Tokens.space["2"] : 28

    // AGENT-GUARD: an inactive presentation must not keep tiles alive. The
    // strip is switched off through a null facade (it then builds no tile and
    // is invisible) so the standard path keeps its original structure.
    WorkspaceStrip {
        id: strip
        objectName: "workspaceSwitcherStrip"
        anchors.fill: parent
        anchors.margins: Tokens.space["1"] / 2
        visible: !root.rungs
        access: root.rungs ? null : root.access
        vertical: root.vertical
        tiles: false
    }

    Loader {
        id: rungsLoader
        objectName: "workspaceSwitcherRungsLoader"
        active: root.rungs
        anchors.fill: parent
        anchors.margins: Tokens.space["1"] / 2
        // Loader reports the loaded item's size so the applet can size to it.
        sourceComponent: WorkspaceRungs {
            objectName: "workspaceSwitcherRungs"
            access: root.access
            vertical: root.vertical
            showNames: root.showNames
            inlayMode: root.inlayMode
            pressMode: root.pressMode
        }
    }
}
