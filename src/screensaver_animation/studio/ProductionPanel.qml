// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
ColumnLayout {
    id: root
    required property var artwork
    property var trackNames: []
    property real previewSeconds: -1
    property int drawing: 0
    property int frame: 0
    property bool compare: false
    readonly property var cel: visible && artwork.drawings[drawing] ? artwork.drawings[drawing] : ({crop:[0,0,1,1],pin:[0,0],scale:1})
    readonly property var previousCel: visible && artwork.drawings[Math.max(0,drawing-1)] ? artwork.drawings[Math.max(0,drawing-1)] : cel
    spacing: 7
    enabled: !artwork.busy
    function chooseDrawing(index) {
        drawing=index
    }
    function chooseExposure(row) { frame=row.frame; chooseDrawing(row.drawing); previewSeconds=frame/24 }
    Connections { target: root.artwork
        function onSelectionChanged() { root.chooseDrawing(0); root.frame=0; root.previewSeconds=-1 }
    }
    RowLayout {
        Label { text: "DRAWINGS / EXPOSURE SHEET"; color: "#7dd8cb"; font.bold: true; Layout.fillWidth: true }
        Button { text: "Use cut time"; onClicked: root.previewSeconds=-1 }
    }
    Label { text: artwork.selection; color: "#bdcbc8"; elide: Text.ElideMiddle; Layout.fillWidth: true }
    ComboBox { model: artwork.performers; currentIndex: artwork.performer; Layout.fillWidth: true
        onActivated: artwork.performer=currentIndex }
    ScrollView {
        Layout.fillWidth: true; Layout.preferredHeight: 119
        ScrollBar.vertical.policy: ScrollBar.AlwaysOff
        Row { spacing: 5
            Repeater {
                model: root.visible ? root.artwork.drawings : []
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    width: 70; height: 100; color: "#1b2931"
                    border.color: root.drawing===index ? "#7dd8cb" : "#37414b"
                    Image { anchors.fill: parent; anchors.margins: 3; source: parent.modelData.url
                        sourceClipRect: Qt.rect(parent.modelData.crop[0],parent.modelData.crop[1],parent.modelData.crop[2],parent.modelData.crop[3])
                        fillMode: Image.PreserveAspectFit; asynchronous: true; cache: false }
                    Text { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.margins: 3; text: parent.index; color: "#ffffff"; style: Text.Outline; styleColor: "#000000" }
                    MouseArea { anchors.fill: parent; onClicked: root.chooseDrawing(parent.index) }
                }
            }
        }
    }
    RowLayout {
        Label { text: "Frame"; color: "#b3c2c0" }
        SpinBox { from: 0; to: root.artwork.durationFrames; value: root.frame; editable: true
            onValueModified: { root.frame=value; root.previewSeconds=value/24 } }
        Button { text: "Expose #"+root.drawing; enabled: root.artwork.drawings.length>0; onClicked: root.artwork.expose(root.frame,root.drawing) }
        Button { text: "Delete"; enabled: root.frame>0; onClicked: root.artwork.removeExposure(root.frame) }
    }
    ListView {
        id: sheet
        Layout.fillWidth: true; Layout.preferredHeight: 116; clip: true
        model: root.visible ? root.artwork.sheet : []
        ScrollBar.vertical: ScrollBar {}
        delegate: ItemDelegate {
            required property var modelData
            width: sheet.width; height: 28
            text: "F "+modelData.frame+"   → drawing "+modelData.drawing+"   · hold "+modelData.hold+" frames"
            onClicked: root.chooseExposure(modelData)
        }
    }
    TabBar { id: tabs; Layout.fillWidth: true
        TabButton { text: "Register" } TabButton { text: "Place" } TabButton { text: "Motion" } TabButton { text: "Glass" }
    }
    StackLayout {
        currentIndex: tabs.currentIndex; Layout.fillWidth: true; Layout.fillHeight: true
        ColumnLayout {
            Label { text: "Click the same contact landmark on each drawing."; color: "#b3c2c0"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            CheckBox { text: "Compare previous drawing at its registered pin"; checked: root.compare; onToggled: root.compare=checked }
            Rectangle {
                id: registration
                Layout.fillWidth: true; Layout.fillHeight: true; Layout.minimumHeight: 130; color: "#26323d"; clip: true
                readonly property real fit: Math.min(width/Math.max(1,root.cel.crop[2]),height/Math.max(1,root.cel.crop[3]))
                Image {
                    visible: root.compare; opacity: 0.4
                    readonly property real ratio: (root.previousCel.scale || 1)/(root.cel.scale || 1)
                    x: drawingImage.x+(root.cel.pin[0]-root.previousCel.pin[0]*ratio)*registration.fit
                    y: drawingImage.y+(root.cel.pin[1]-root.previousCel.pin[1]*ratio)*registration.fit
                    width: root.previousCel.crop[2]*registration.fit*ratio; height: root.previousCel.crop[3]*registration.fit*ratio
                    source: root.previousCel.url || ""
                    sourceClipRect: Qt.rect(root.previousCel.crop[0],root.previousCel.crop[1],root.previousCel.crop[2],root.previousCel.crop[3])
                    cache: false; asynchronous: true
                }
                Image {
                    id: drawingImage
                    x: (registration.width-width)/2; y: (registration.height-height)/2
                    width: root.cel.crop[2]*registration.fit; height: root.cel.crop[3]*registration.fit
                    source: root.cel.url || ""
                    opacity: root.compare ? 0.65 : 1
                    sourceClipRect: Qt.rect(root.cel.crop[0],root.cel.crop[1],root.cel.crop[2],root.cel.crop[3])
                    cache: false; asynchronous: true
                    Rectangle { x: root.cel.pin[0]*registration.fit-9; y: root.cel.pin[1]*registration.fit; width: 18; height: 1; color: "#ffbd63" }
                    Rectangle { x: root.cel.pin[0]*registration.fit; y: root.cel.pin[1]*registration.fit-9; width: 1; height: 18; color: "#ffbd63" }
                    MouseArea { anchors.fill: parent
                        onClicked: function(mouse) {
                            root.artwork.registerDrawing(root.drawing,mouse.x/registration.fit,mouse.y/registration.fit,Number(regScale.text))
                        }
                    }
                }
            }
            RowLayout {
                TextField { id: pinX; placeholderText: "Pin x"; Layout.fillWidth: true; text: Number(root.cel.pin[0]).toFixed(2) }
                TextField { id: pinY; placeholderText: "Pin y"; Layout.fillWidth: true; text: Number(root.cel.pin[1]).toFixed(2) }
                TextField { id: regScale; placeholderText: "Scale"; Layout.fillWidth: true; text: Number(root.cel.scale || 1).toFixed(4) }
                Button { text: "Set"; onClicked: root.artwork.registerDrawing(root.drawing,Number(pinX.text),Number(pinY.text),Number(regScale.text)) }
            }
        }
        ColumnLayout {
            Label { text: "One world anchor and uniform scale for the drawing level."; color: "#b3c2c0"; Layout.fillWidth: true; wrapMode: Text.Wrap }
            TextField { id: worldX; text: Number(root.artwork.placement.x).toFixed(2); placeholderText: "World x"; Layout.fillWidth: true }
            TextField { id: worldY; text: Number(root.artwork.placement.y).toFixed(2); placeholderText: "World y"; Layout.fillWidth: true }
            TextField { id: worldScale; text: Number(root.artwork.placement.scale).toFixed(4); placeholderText: "World scale"; Layout.fillWidth: true }
            CheckBox { id: front; text: "In front of counter / foreground"; checked: root.artwork.placement.front }
            Button { text: "Apply placement"; onClicked: root.artwork.place(Number(worldX.text),Number(worldY.text),Number(worldScale.text),front.checked) }
            Item { Layout.fillHeight: true }
        }
        ColumnLayout {
            Label { text: "Bind this level to score tracks. X/Y are offsets at its pin; rotation is degrees; scale multiplies placement. Key the selected track in the score editor."; color: "#b3c2c0"; wrapMode: Text.Wrap; Layout.fillWidth: true }
            RowLayout {
                Label { text: "Base angle"; color: "#c6d6d0" }
                SpinBox { from: -180; to: 180; editable: true; value: Math.round(root.artwork.placement.rotation || 0)
                    onValueModified: root.artwork.orient(value) }
            }
            Repeater {
                model: ["x","y","rotation","scale"]
                delegate: RowLayout {
                    required property string modelData
                    Label { text: parent.modelData; color: "#c6d6d0"; Layout.preferredWidth: 56 }
                    ComboBox {
                        id: bindingChoice
                        Layout.fillWidth: true; editable: true
                        model: {
                            const names=["— none —"]
                            for (let i=0;i<root.trackNames.length;++i) names.push(root.trackNames[i])
                            return names
                        }
                        editText: root.artwork.channels[parent.modelData] || ""
                        onAccepted: root.artwork.bindMotion(parent.modelData,editText.trim())
                        onActivated: root.artwork.bindMotion(parent.modelData,currentIndex===0 ? "" : currentText)
                    }
                    Button { text: "Clear"; onClicked: root.artwork.bindMotion(parent.modelData,"") }
                }
            }
            Item { Layout.fillHeight: true }
        }
        ColumnLayout {
            Label { text: "Glass corners clockwise: upper left, upper right, lower right, lower left. Enable rig guides to inspect."; wrapMode: Text.Wrap; Layout.fillWidth: true; color: "#b3c2c0" }
            Repeater {
                model: root.artwork.corners
                delegate: RowLayout {
                    required property var modelData
                    required property int index
                    Label { text: parent.index+1; color: "#c6d6d0" }
                    TextField { id: glassX; text: Number(parent.modelData[0]).toFixed(2); Layout.fillWidth: true }
                    TextField { id: glassY; text: Number(parent.modelData[1]).toFixed(2); Layout.fillWidth: true }
                    Button { text: "Set"; onClicked: root.artwork.setCorner(parent.index,Number(glassX.text),Number(glassY.text)) }
                }
            }
            Item { Layout.fillHeight: true }
        }
    }
}
