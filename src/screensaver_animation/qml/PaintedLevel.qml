// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick
Item {
    id: level
    // Passive drawing level. The score/exposure sheet supplies drawing and pins;
    // refresh rate never advances a cel. All crops are resident before a cut.
    property url source
    property size cellSize: Qt.size(384,512)
    property int columns: 4
    property int drawingCount: 8
    property real drawing: 0
    property var pins: []
    property var cels: []
    property bool dissolve: false
    property rect animatedRegion: Qt.rect(0,0,0,0)
    // Optional local soft-joint bend: registered pin-space pivot, degrees,
    // enabled flag; X/Y transition intervals leave the attachment untouched.
    property vector4d joint: Qt.vector4d(0,0,0,0)
    property vector4d jointTransition: Qt.vector4d(0,1,0,1)
    property vector2d jointReplacement: Qt.vector2d(-10000,-9999)
    readonly property bool regionRequested: animatedRegion.width>0 && animatedRegion.height>0
    readonly property bool regionRegistered: {
        if (!regionRequested) return true
        const first=cels[0] || ({}),cp=first.crop || [0,0,cellSize.width,cellSize.height],pin=first.pin || pins[0] || [0,0]
        for (let i=1;i<boundedCount;++i) {
            const cel=cels[i] || ({}),c=cel.crop || [0,0,cellSize.width,cellSize.height],p=cel.pin || pins[i] || [0,0]
            if (c[2]!==cp[2] || c[3]!==cp[3] || p[0]!==pin[0] || p[1]!==pin[1] || (cel.scale || 1)!==(first.scale || 1)) return false
        }
        return true
    }
    readonly property bool patching: regionRequested && regionRegistered && GraphicsInfo.api !== GraphicsInfo.Software
    readonly property bool bending: joint.w>0.5 && !patching && GraphicsInfo.api !== GraphicsInfo.Software
    property int loadRevision: 0
    readonly property int boundedCount: Math.max(1,Math.min(64,drawingCount))
    readonly property int boundedColumns: Math.max(1,Math.min(64,columns))
    readonly property real position: ((drawing % boundedCount)+boundedCount) % boundedCount
    readonly property int exposed: Math.floor(position)
    readonly property real fraction: dissolve ? position-exposed : 0
    readonly property bool ready: {
        loadRevision
        if (!regionRegistered) return false
        for (let i=0;i<drawings.count;++i) {
            const image = drawings.itemAt(i)
            if (!image || image.status !== Image.Ready) return false
        }
        return drawings.count === boundedCount
    }
    readonly property bool failed: {
        loadRevision
        if (!regionRegistered) return true
        for (let i=0;i<drawings.count;++i) {
            const image = drawings.itemAt(i)
            if (image && image.status === Image.Error) return true
        }
        return false
    }
    Repeater {
        id: drawings
        model: level.boundedCount
        onItemAdded: level.loadRevision++
        onItemRemoved: level.loadRevision++
        delegate: Image {
            required property int index
            readonly property var cel: level.cels[index] || ({})
            readonly property var pin: cel.pin || level.pins[index] || [0,0]
            readonly property var crop: cel.crop || [(index % level.boundedColumns)*level.cellSize.width,
                Math.floor(index/level.boundedColumns)*level.cellSize.height,level.cellSize.width,level.cellSize.height]
            readonly property real registrationScale: Math.max(0.1,Math.min(4,cel.scale || 1))
            x: -pin[0]*registrationScale; y: -pin[1]*registrationScale
            width: crop[2]; height: crop[3]
            scale: registrationScale; transformOrigin: Item.TopLeft
            source: cel.source || level.source
            sourceClipRect: Qt.rect(crop[0],crop[1],width,height)
            asynchronous: true; cache: false; smooth: true
            visible: !level.patching && !level.bending && opacity > 0
            opacity: index === level.exposed ? 1-level.fraction
                : level.dissolve && index === (level.exposed+1) % level.boundedCount ? level.fraction : 0
            onStatusChanged: level.loadRevision++
        }
    }
    QtObject {
        id: textures
        readonly property var base: { level.loadRevision; return drawings.itemAt(0) }
        readonly property var current: { level.loadRevision; return drawings.itemAt(level.exposed) }
    }
    ShaderEffect {
        id: bend
        objectName: "drawing.bend"
        visible: level.bending && level.ready
        function bounds(image) { return image ? Qt.vector4d(image.x,image.y,image.width*image.scale,image.height*image.scale) : Qt.vector4d(0,0,1,1) }
        x: Math.min(baseRect.x,currentRect.x); y: Math.min(baseRect.y,currentRect.y)
        width: Math.max(baseRect.x+baseRect.z,currentRect.x+currentRect.z)-x
        height: Math.max(baseRect.y+baseRect.w,currentRect.y+currentRect.w)-y
        mesh: Qt.size(64,40)
        property var baseImage: textures.base
        property var currentImage: textures.current
        property vector4d joint: level.joint
        property vector4d transition: level.jointTransition
        property vector4d baseRect: bounds(textures.base)
        property vector4d currentRect: bounds(textures.current)
        property vector4d canvas: Qt.vector4d(x,y,width,height)
        property vector2d replacement: level.jointReplacement
        vertexShader: "qrc:/qindaqt/animation/shaders/painted_joint.vert.qsb"
        fragmentShader: "qrc:/qindaqt/animation/shaders/painted_joint.frag.qsb"
    }
    ShaderEffect {
        visible: level.patching && level.ready
        x: textures.base ? textures.base.x : 0; y: textures.base ? textures.base.y : 0
        width: textures.base ? textures.base.width : 0; height: textures.base ? textures.base.height : 0
        scale: textures.base ? textures.base.scale : 1; transformOrigin: Item.TopLeft
        property var sourceImage: textures.base
        property var halfImage: textures.current
        property var closedImage: textures.current
        property var expressionImage: textures.current
        property vector4d parameters: Qt.vector4d(width,height,0,0)
        property vector4d neck: Qt.vector4d(0,0,0,0)
        property vector4d faceRect: Qt.vector4d(level.animatedRegion.x/Math.max(1,width),level.animatedRegion.y/Math.max(1,height),
            level.animatedRegion.width/Math.max(1,width),level.animatedRegion.height/Math.max(1,height))
        property vector4d states: Qt.vector4d(level.exposed===0 ? 0 : 3,0,0,0)
        // AGENT-CONTRACT: optional region replacement requires identically
        // registered crop sizes/pins. It preserves a held torso's ink/detail
        // while exposing actual drawn head/eye poses, without texture edits.
        // Full-body performances leave animatedRegion empty. Software displays
        // the complete drawn cel and does not qualify this GPU compositing.
        fragmentShader: "qrc:/qindaqt/animation/shaders/painted_bust.frag.qsb"
    }
}
