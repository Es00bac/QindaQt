// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes
import QindaTK as Tk

// A 270-degree radial gauge: track, value arc, and whatever the caller puts
// in the middle. `fraction` is 0..1; the colour is the caller's (magnitude
// ramp or threshold level), never decided here.
Item {
    id: gauge

    property real fraction: 0
    property color color: Tk.Theme.color.accent
    property color trackColor: Tk.Theme.color.divider
    property real thickness: Math.max(3, Math.min(width, height) * 0.12)
    default property alias center: centerHost.data

    implicitWidth: Tk.Theme.size.row * 3
    implicitHeight: Tk.Theme.size.row * 3
    Accessible.role: Accessible.ProgressBar

    Shape {
        id: shape
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        readonly property real radius: Math.max(1, Math.min(width, height) / 2 - gauge.thickness / 2)

        ShapePath {
            strokeColor: gauge.trackColor
            strokeWidth: gauge.thickness
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: gauge.width / 2
                centerY: gauge.height / 2
                radiusX: shape.radius
                radiusY: shape.radius
                startAngle: 135
                sweepAngle: 270
            }
        }
        ShapePath {
            strokeColor: gauge.color
            strokeWidth: gauge.thickness
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: gauge.width / 2
                centerY: gauge.height / 2
                radiusX: shape.radius
                radiusY: shape.radius
                startAngle: 135
                sweepAngle: 270 * Math.max(0.001, Math.min(1, gauge.fraction))
            }
        }
    }
    Item {
        id: centerHost
        anchors.centerIn: parent
        width: parent.width - gauge.thickness * 3
        height: parent.height - gauge.thickness * 3
    }
}
