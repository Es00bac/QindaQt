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
    property bool useSharedTexture: false
    property Image sharedTexture: null
    readonly property bool ready: useSharedTexture ? !!sharedTexture && sharedTexture.status===Image.Ready
        : !source.toString() || texture.status===Image.Ready
    readonly property bool failed: useSharedTexture ? !!sharedTexture && sharedTexture.status===Image.Error
        : texture.status===Image.Error
    Image {
        id: texture
        source: root.useSharedTexture ? "" : root.source
        asynchronous: true; cache: false; visible: false
    }
    Shape {
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: "transparent"; fillRule: ShapePath.OddEvenFill
            fillItem: root.useSharedTexture ? root.sharedTexture : texture
            PathSvg { path: root.path }
        }
    }
}
