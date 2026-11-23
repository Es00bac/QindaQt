// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as T
import QindaQt.Controls 1.0 as C
import QindaQt.Shell.Icons 1.0 as ShellIcons
import QindaQt.Tokens 1.0

// AGENT-NOTE: the `rungs` presentation of the workspace switcher (ADR-0455):
// the virtual desktops as the rungs of a ladder, in the compositor's order.
// It mirrors WorkspaceStrip's contract exactly (facade rows, switchTo with the
// row's revision, canSwitch gate, accessible radio buttons, arrow-key focus)
// and only changes what a desktop looks like. The current rung is also wider,
// so the state never rests on colour alone.
// AGENT-GUARD: every gesture re-enters the facade with the row's revision;
// do not cache a row id or revision across a rows change.
Item {
    id: ladder

    required property var access
    property bool vertical: false
    // Horizontal panels may show the desktop's name (elided) instead of its
    // number; a vertical rail is too narrow for names.
    property bool showNames: false
    property bool inlayMode: false
    property bool pressMode: false

    readonly property bool ready: access !== null && Tokens.ready
    readonly property string phase: ready ? String(access.phaseText) : "unavailable"
    readonly property var rows: ready ? access.rows : []
    readonly property bool showRows: ready && phase === "ready" && rows.length > 0
    readonly property bool namesShown: showNames && !vertical
    // Decided once per instance: the signage face when installed.
    readonly property string signageFace:
        Qt.fontFamilies().includes("Barlow") ? "Barlow" : Tokens.type.fontFamily

    // ADR-0458: rung metrics are authored at the default 10 pt and grow with
    // the confirmed text size like the panel (growth = max(1, body / 10)), so
    // the numeral never outgrows its plate.
    readonly property real growth: Math.max(1.0, (Tokens.type.body ?? 10) / 10.0)
    readonly property real rungGap: Math.round(4 * growth)
    readonly property real rungHeight: Math.round(((inlayMode || pressMode) ? 22 : (vertical ? 14 : 16)) * growth)
    readonly property real rungWidth: Math.round(((inlayMode || pressMode) ? (vertical ? 36 : 28) : (vertical ? 28 : 22)) * growth)
    readonly property real currentWidth: rungWidth + Math.round((vertical ? 8 : 6) * growth)

    implicitWidth: showRows ? layout.implicitWidth : placeholder.implicitWidth
    implicitHeight: showRows ? layout.implicitHeight : placeholder.implicitHeight

    Accessible.role: Accessible.Grouping
    Accessible.name: ready ? String(access.accessibleName) : qsTr("Workspaces")
    Accessible.description: ready ? String(access.accessibleDescription)
                                  : qsTr("Workspace controls are not connected")

    function focusIndex(index) {
        if (index < 0 || index >= repeater.count)
            return
        const item = repeater.itemAt(index)
        if (item !== null)
            item.forceActiveFocus(Qt.TabFocusReason)
    }

    function stepWorkspace(delta) {
        if (!showRows || !access.canSwitch || rows.length < 2)
            return
        let cur = -1
        for (let i = 0; i < rows.length; ++i) {
            if (Boolean(rows[i].current)) { cur = i; break }
        }
        const next = Math.max(0, Math.min(rows.length - 1, (cur < 0 ? 0 : cur) + delta))
        if (next !== cur)
            access.switchTo(String(rows[next].id), rows[next].revision)
    }

    WheelHandler {
        objectName: "workspaceRungsWheel"
        enabled: ladder.showRows && ladder.access.canSwitch
        property real accum: 0
        onWheel: (event) => {
            const d = event.angleDelta.y !== 0 ? event.angleDelta.y : event.angleDelta.x
            if (d === 0)
                return
            accum += d
            if (Math.abs(accum) >= 120) {
                ladder.stepWorkspace(accum < 0 ? 1 : -1)
                accum = 0
            }
        }
    }

    ShellIcons.Icon {
        id: placeholder
        objectName: "workspaceRungsPlaceholder"
        visible: !ladder.showRows
        anchors.centerIn: parent
        name: "virtual-desktops"
        size: Math.round(18 * ladder.growth)
        color: Tokens.fg.muted
        symbolic: true
        fallbackText: qsTr("Workspaces")
        Accessible.ignored: true
    }

    // The two side rails of the ladder, behind the rungs. They sit on the
    // standard rung's ends, so the wider current rung pokes through them.
    Repeater {
        model: ladder.showRows && ladder.vertical ? 2 : 0
        delegate: Rectangle {
            required property int index
            objectName: "workspaceRail"
            width: 1
            height: layout.implicitHeight
            x: Math.round((ladder.width - ladder.currentWidth) / 2)
               + (ladder.currentWidth - ladder.rungWidth) / 2
               + (index === 0 ? 0 : ladder.rungWidth - 1)
            y: layout.y
            color: Qt.alpha(Tokens.fg.default, 0.14)
        }
    }

    Grid {
        id: layout
        objectName: "workspaceRungsLayout"
        visible: ladder.showRows
        columns: ladder.vertical ? 1 : -1
        rows: ladder.vertical ? -1 : 1
        spacing: ladder.rungGap
        horizontalItemAlignment: Grid.AlignHCenter
        verticalItemAlignment: Grid.AlignVCenter
        x: Math.round((ladder.width - implicitWidth) / 2)
        y: ladder.vertical ? 0 : Math.round((ladder.height - implicitHeight) / 2)

        Repeater {
            id: repeater
            model: ladder.rows

            delegate: T.Button {
                id: rung

                required property var modelData
                required property int index

                readonly property bool current: Boolean(modelData.current)
                readonly property string name: String(modelData.name)
                readonly property real plateWidth: {
                    if (ladder.namesShown) {
                        const natural = Math.ceil(numeral.implicitWidth) + 10
                        return Math.max(ladder.rungWidth,
                                        Math.min(Math.round(64 * ladder.growth), natural))
                            + (current ? Math.round(6 * ladder.growth) : 0)
                    }
                    return current ? ladder.currentWidth : ladder.rungWidth
                }

                objectName: "workspaceRung"
                width: plateWidth
                height: ladder.rungHeight
                padding: 0
                focusPolicy: Qt.TabFocus
                hoverEnabled: true
                enabled: ladder.ready && ladder.access.canSwitch || rung.current
                checkable: false

                Accessible.role: Accessible.RadioButton
                Accessible.name: String(modelData.accessibleName)
                Accessible.description: rung.current
                                        ? qsTr("Current workspace")
                                        : qsTr("Switch to this workspace")
                Accessible.checked: rung.current

                function activate() {
                    if (ladder.ready)
                        ladder.access.switchTo(String(modelData.id), modelData.revision)
                }

                onClicked: activate()
                Keys.onReturnPressed: activate()
                Keys.onEnterPressed: activate()
                Accessible.onPressAction: activate()
                Keys.onLeftPressed: if (!ladder.vertical) ladder.focusIndex(index - 1)
                Keys.onRightPressed: if (!ladder.vertical) ladder.focusIndex(index + 1)
                Keys.onUpPressed: if (ladder.vertical) ladder.focusIndex(index - 1)
                Keys.onDownPressed: if (ladder.vertical) ladder.focusIndex(index + 1)

                contentItem: Text {
                    id: numeral
                    objectName: "workspaceRungLabel"
                    text: ladder.namesShown ? rung.name : String(rung.index + 1)
                    color: rung.current ? Tokens.accent.fg
                         : rung.enabled ? Tokens.fg.muted : Tokens.fg.disabled
                    font.family: ladder.signageFace
                    font.pointSize: (Tokens.type.caption ?? 8.5) * 0.8
                    font.weight: Font.Bold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }

                background: Item {
                    C.ChamferPlate {
                        objectName: "workspaceRungPlate"
                        anchors.fill: parent
                        visible: !ladder.inlayMode && !ladder.pressMode
                        color: rung.current ? Tokens.accent.default : Tokens.bg.highest
                        chamfer: 3
                        corners: C.ChamferPlate.Issued
                    }
                    Rectangle {
                        objectName: "workspaceRungInlayPlate"
                        anchors.fill: parent
                        visible: ladder.inlayMode || ladder.pressMode
                        radius: height / 2
                        color: rung.current ? Tokens.accent.default : Qt.alpha(Tokens.bg.highest, 0.78)
                        border.width: 1
                        border.color: rung.current ? Tokens.accent.default
                                                   : Qt.alpha(Tokens.outline.divider, 0.55)
                    }
                    C.ChamferPlate {
                        objectName: "workspaceRungTint"
                        anchors.fill: parent
                        visible: !ladder.inlayMode && !ladder.pressMode && !rung.current && (rung.down || rung.hovered)
                        color: rung.down ? Tokens.state.pressed : Tokens.state.hover
                        chamfer: 3
                        corners: C.ChamferPlate.Issued
                    }
                    Rectangle {
                        objectName: "workspaceRungInlayTint"
                        anchors.fill: parent
                        visible: ladder.inlayMode || ladder.pressMode && !rung.current && (rung.down || rung.hovered)
                        radius: height / 2
                        color: rung.down ? Tokens.state.pressed : Tokens.state.hover
                    }
                    C.FocusRing {
                        anchors.fill: parent
                        control: rung
                    }
                }
            }
        }
    }
}
