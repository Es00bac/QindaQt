// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound
import QtQuick
import QindaQt.Tokens 1.0

Item {
    id: root
    required property url source
    required property var controls
    required property bool editable
    signal controlChosen(var control)
    readonly property real inset: Tokens.space["2"]
    readonly property real railWidth: Math.min(174, Math.max(0, width * 0.235))
    readonly property real rowHeight: Math.max(42, Tokens.touch.minimumTarget ?? 0)
    readonly property bool showSummary: railWidth >= 116
    readonly property var leftCallouts: controls.filter(control => control.left).sort((a, b) => a.y - b.y)
    readonly property var rightCallouts: controls.filter(control => !control.left).sort((a, b) => a.y - b.y)
    implicitHeight: Math.max(width >= 600 ? 330 : 245,
                             Math.max(leftCallouts.length, rightCallouts.length) * (rowHeight + 3) + 2 * inset)
    onControlsChanged: leaders?.requestPaint()
    onWidthChanged: leaders?.requestPaint()
    onHeightChanged: leaders?.requestPaint()

    Rectangle {
        anchors.fill: parent
        color: Tokens.bg.raised
        border.color: Tokens.outline.strong
        border.width: 1
        radius: Tokens.radius.m
        Accessible.ignored: true
    }

    Image {
        id: photo
        objectName: "controllerPhoto"
        x: (root.width - width) / 2
        y: root.inset * 3
        width: Math.min(540, Math.max(0, root.width - 2 * (root.inset * 3 + root.railWidth)))
        height: Math.max(0, root.height - 2 * y)
        fillMode: Image.PreserveAspectFit
        source: root.source
        mipmap: true
        onPaintedWidthChanged: leaders.requestPaint()
        onPaintedHeightChanged: leaders.requestPaint()
        Accessible.ignored: true

        TapHandler {
            enabled: root.editable && photo.status === Image.Ready
            onTapped: point => {
                const px = point.position.x - (photo.width - photo.paintedWidth) / 2
                const py = point.position.y - (photo.height - photo.paintedHeight) / 2
                let nearest = null
                let distance = Math.min(20, photo.paintedWidth * 0.07)
                for (const control of root.controls) {
                    const candidate = Math.hypot(px - control.x * photo.paintedWidth,
                                                 py - control.y * photo.paintedHeight)
                    if (candidate < distance) {
                        nearest = control
                        distance = candidate
                    }
                }
                if (nearest !== null) root.controlChosen(nearest.binding)
            }
        }
    }

    Canvas {
        id: leaders
        anchors.fill: parent
        Accessible.ignored: true
        readonly property color idleColor: Tokens.fg.muted
        readonly property color highlightColor: Tokens.accent.default
        readonly property color outlineColor: Tokens.bg.base
        onIdleColorChanged: requestPaint()
        onHighlightColorChanged: requestPaint()
        onOutlineColorChanged: requestPaint()

        function drawLeader(context, callout) {
            const left = callout.modelData.left
            const startX = left ? callout.x + callout.width + 2 : callout.x - 2
            const startY = callout.y + callout.height / 2
            const endX = photo.x + (photo.width - photo.paintedWidth) / 2 + photo.paintedWidth * callout.modelData.x
            const endY = photo.y + (photo.height - photo.paintedHeight) / 2 + photo.paintedHeight * callout.modelData.y
            const elbow = startX + (left ? 1 : -1) * Math.min(16, Math.abs(endX - startX) * 0.25)
            const angle = Math.atan2(endY - startY, endX - elbow)
            const tip = callout.linkActive ? 8 : 5
            context.lineJoin = "round"
            context.beginPath()
            context.moveTo(startX, startY)
            context.lineTo(elbow, startY)
            context.lineTo(endX, endY)
            context.lineTo(endX - tip * Math.cos(angle + 0.52), endY - tip * Math.sin(angle + 0.52))
            context.moveTo(endX, endY)
            context.lineTo(endX - tip * Math.cos(angle - 0.52), endY - tip * Math.sin(angle - 0.52))
            // A light shell and a black grip can sit on the same path.
            context.globalAlpha = 0.67
            context.strokeStyle = outlineColor
            context.lineWidth = callout.linkActive ? 4 : 2.6
            context.stroke()
            context.globalAlpha = callout.linkActive ? 1 : 0.72
            context.strokeStyle = callout.linkActive ? highlightColor : idleColor
            context.lineWidth = callout.linkActive ? 2 : 1.2
            context.stroke()
        }
        onPaint: {
            const context = getContext("2d")
            context.clearRect(0, 0, width, height)
            if (photo.status !== Image.Ready) return
            const active = []
            for (let i = 0; i < callouts.count; ++i) {
                const callout = callouts.itemAt(i)
                if (callout === null) continue
                if (callout.linkActive) active.push(callout)
                else drawLeader(context, callout)
            }
            for (const callout of active) drawLeader(context, callout)
        }
    }

    Repeater {
        id: callouts
        model: root.leftCallouts.concat(root.rightCallouts)
        onItemAdded: leaders.requestPaint()
        onItemRemoved: leaders.requestPaint()
        delegate: ControllerMapButton {
            required property int index
            required property var modelData
            readonly property int rank: modelData.left ? index : index - root.leftCallouts.length
            readonly property int railCount: modelData.left ? root.leftCallouts.length : root.rightCallouts.length
            x: modelData.left ? root.inset : root.width - root.inset - width
            y: (root.height - root.rowHeight * railCount - 3 * (railCount - 1)) / 2 + rank * (root.rowHeight + 3)
            width: root.railWidth
            height: root.rowHeight
            objectName: "controllerMapControl_" + modelData.binding.id
            text: modelData.binding.label
            summary: modelData.binding.summary
            showSummary: root.showSummary
            available: root.editable
            onLinkActiveChanged: leaders.requestPaint()
            onClicked: root.controlChosen(modelData.binding)
        }
    }
}
