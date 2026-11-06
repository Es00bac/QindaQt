// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
Item {
    id: root
    property url source
    property real headAngle: 0
    property url halfSource
    property url closedSource
    property url expressionSource
    property int eyeDrawing: 0
    property vector4d faceRect: Qt.vector4d(0.24,0.18,0.18,0.10)
    property vector4d neck: Qt.vector4d(0.5,0.4,0.32,0.48)
    readonly property bool software: GraphicsInfo.api === GraphicsInfo.Software
    readonly property bool ready: painting.status === Image.Ready && halfPainting.status === Image.Ready
        && closedPainting.status === Image.Ready && expressionPainting.status === Image.Ready
    // One contiguous painted drawing keeps the neck/collar intact. The bounded
    // grid bends only a small neck transition; larger turns need new drawings.
    // No texture painting, image readback, timers, blur or offscreen layers.
    Image { id: painting; anchors.fill: parent; source: root.source; asynchronous: true; cache: true; visible: root.software }
    Image { id: halfPainting; source: root.halfSource.toString().length > 0 ? root.halfSource : root.source; asynchronous: true; cache: true; visible: false }
    Image { id: closedPainting; source: root.closedSource.toString().length > 0 ? root.closedSource : root.source; asynchronous: true; cache: true; visible: false }
    Image { id: expressionPainting; source: root.expressionSource.toString().length > 0 ? root.expressionSource : root.source; asynchronous: true; cache: true; visible: false }
    readonly property int exposed: root.eyeDrawing === 1 && halfPainting.status === Image.Ready ? 1
        : root.eyeDrawing === 2 && closedPainting.status === Image.Ready ? 2
        : root.eyeDrawing === 3 && expressionPainting.status === Image.Ready ? 3 : 0
    Item {
        visible: root.software && root.exposed > 0
        x: root.width*root.faceRect.x; y: root.height*root.faceRect.y
        width: root.width*root.faceRect.z; height: root.height*root.faceRect.w; clip: true
        Image {
            x: -parent.x; y: -parent.y; width: root.width; height: root.height
            source: root.exposed === 1 ? root.halfSource : root.exposed === 2 ? root.closedSource : root.expressionSource
        }
    }
    ShaderEffect {
        anchors.fill: parent; visible: !root.software
        property var sourceImage: painting
        property var halfImage: halfPainting
        property var closedImage: closedPainting
        property var expressionImage: expressionPainting
        property vector4d parameters: Qt.vector4d(width,height,Math.max(-3,Math.min(3,root.headAngle)),0)
        property vector4d neck: root.neck
        property vector4d faceRect: root.faceRect
        property vector4d states: Qt.vector4d(root.exposed,0,0,0)
        mesh: GridMesh { resolution: Qt.size(24,40) }
        vertexShader: "qrc:/qindaqt/animation/shaders/painted_bust.vert.qsb"
        fragmentShader: "qrc:/qindaqt/animation/shaders/painted_bust.frag.qsb"
    }
}
