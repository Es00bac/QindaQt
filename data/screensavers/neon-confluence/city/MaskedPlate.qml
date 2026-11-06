// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Shapes

// AGENT-CONTRACT: this mask selects unchanged pixels from the original layout.
// Source coordinates and the scene canvas stay identical; do not independently
// resize a person to fit an invented camera. The environment owns the clean plate.
Item {
    id: root
    property url source
    property string path: ""
    readonly property bool ready: !source.toString() || texture.status===Image.Ready
    readonly property bool failed: texture.status===Image.Error
    Shape {
        objectName: "mask.shape"
        preferredRendererType: Shape.CurveRenderer
        // AGENT-GUARD: the fill provider must outlive this Shape's renderer.
        // An external Repeater can delete its Image before the next shape
        // polish, crashing setFillTextureProvider/derefWindow on a live cut.
        // Qt's URL pixmap/texture cache shares immutable data; each Shape owns
        // its provider so scene replacement cannot leave a dangling fill item.
        Image {
            id: texture
            objectName: "mask.fill-provider"
            source: root.source
            asynchronous: true; cache: true; visible: false
        }
        ShapePath {
            strokeColor: "transparent"; fillRule: ShapePath.OddEvenFill
            fillItem: texture
            PathSvg { path: root.path }
        }
    }
}
