import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick3D
import "RigMath.js" as Rig

Window {
    id: window
    width: 1600; height: 980; visible: true; color: "#10141c"
    title: "Neon · 3D motion blocking reference"
    property real seconds: 0
    property int action: 0
    property bool illustrated: false
    property var referencePose: ({views:{}})
    property bool playing: true
    property int bakeFrame: 0
    function poseReference() {
        const joints={leftShoulder:actor.leftShoulder,rightShoulder:actor.rightShoulder,
            leftElbow:actor.leftElbow,rightElbow:actor.rightElbow,
            leftWrist:actor.leftWrist,rightWrist:actor.rightWrist,
            leftHip:actor.leftHip,rightHip:actor.rightHip,
            leftKnee:actor.leftKnee,rightKnee:actor.rightKnee,
            leftFoot:actor.leftFoot,rightFoot:actor.rightFoot,
            leftHeel:Rig.add(actor.leftFoot,Rig.rotateX(Rig.v(0,-8,-7),action===2 ? Rig.footPitch(seconds,-1) : 0)),
            leftToe:Rig.add(actor.leftFoot,Rig.rotateX(Rig.v(0,-8,19),action===2 ? Rig.footPitch(seconds,-1) : 0)),
            rightHeel:Rig.add(actor.rightFoot,Rig.rotateX(Rig.v(0,-8,-7),action===2 ? Rig.footPitch(seconds,1) : 0)),
            rightToe:Rig.add(actor.rightFoot,Rig.rotateX(Rig.v(0,-8,19),action===2 ? Rig.footPitch(seconds,1) : 0)),
            head:Rig.v(0,168,actor.lean),neck:Rig.v(0,151,actor.lean)};
        const refs={seconds:window.seconds,action:window.action,world:{},views:{}};
        for(const name in joints) {
            const p=actor.mapPositionToScene(joints[name]);refs.world[name]=[p.x,p.y,p.z];
        }
        if(action===0) {
            const prop=Rig.bowl(window.seconds); refs.world.prop=[prop.x,prop.y,prop.z];
        }
        for(const shot of [wide,medium,contact]) {
            const points={};
            for(const name in refs.world) {
                const p=shot.view.mapFrom3DScene(Rig.v(...refs.world[name]));
                points[name]=[p.x,p.y,p.z];
            }
            refs.views[shot.shotId]={width:shot.view.width,height:shot.view.height,joints:points};
        }
        return refs;
    }
    function syncReference() {
        if(illustrated && wide.view.width>0) referencePose=poseReference();
    }
    onSecondsChanged: Qt.callLater(syncReference)
    function bakeNext() {
        seconds=bakeFrame/24;
        Qt.callLater(function() {
            console.log("POSE_REFERENCE "+JSON.stringify(window.poseReference()));
            if(++window.bakeFrame<=192) window.bakeNext(); else Qt.quit();
        });
    }
    function option(name,fallback) {
        const args=Qt.application.arguments, i=args.indexOf(name);
        return i>=0 && i+1<args.length ? args[i+1] : fallback;
    }
    Component.onCompleted: {
        if(option("--at","")!=="") { playing=false; seconds=Number(option("--at","0")); }
        action=Number(option("--action","0"));
        illustrated=option("--illustration","")!=="";
        if(option("--snapshot","")!=="" || option("--bake","")!=="") { playing=false; capture.start(); }
        const duration=Number(option("--quit-after","0"));
        if(duration>0) { stop.interval=duration; stop.start(); }
    }
    Timer { id: stop; onTriggered: Qt.quit() }
    Timer {
        id: capture; interval: 1500
        onTriggered: {
            if(window.option("--bake","")!=="") { window.bakeNext(); return; }
            window.syncReference();
            console.log("POSE_REFERENCE "+JSON.stringify(window.poseReference()));
            window.contentItem.grabToImage(function(result) {
                const ok=result.saveToFile(window.option("--snapshot",""));
                console.log("CAPTURE_SAVED "+ok); Qt.quit();
            });
        }
    }
    FrameAnimation { running: window.playing; onTriggered: window.seconds=(window.seconds+frameTime)%8 }

    Node {
        id: stage
        DirectionalLight { eulerRotation: Qt.vector3d(-40,-35,0); brightness: 1.4; castsShadow: false }
        DirectionalLight { eulerRotation: Qt.vector3d(-15,130,0); color: "#6cb7cf"; brightness: .6 }
        Mannequin { id: actor; seconds: window.seconds; action: window.action }
        Model {
            source: "#Cube"; position: Rig.v(0,-3,20); scale: Rig.v(5,.05,9)
            materials: PrincipledMaterial { baseColor: "#252d37"; roughness: .95 }
        }
        Model {
            visible: window.action!==2
            source: "#Cube"; position: Rig.v(0,99,65); scale: Rig.v(1.75,.045,.75)
            materials: PrincipledMaterial { baseColor: "#343f4a"; roughness: .6 }
        }
        Model {
            visible: window.action!==2
            source: "#Cube"; position: Rig.v(-70,48,78); scale: Rig.v(.07,.96,.07)
            materials: PrincipledMaterial { baseColor: "#343f4a" }
        }
        Model {
            visible: window.action!==2
            source: "#Cube"; position: Rig.v(70,48,78); scale: Rig.v(.07,.96,.07)
            materials: PrincipledMaterial { baseColor: "#343f4a" }
        }
        Node {
            position: Rig.bowl(window.seconds); visible: window.action===0
            Model { source: "#Cylinder"; scale: Rig.v(.22,.08,.22); materials: PrincipledMaterial { baseColor: "#bcb5a7" } }
            Model { source: "#Cylinder"; y: 4.1; scale: Rig.v(.19,.003,.19); materials: PrincipledMaterial { baseColor: "#302c29" } }
        }
        Model {
            visible: window.action===1; source: "#Cube"; position: Rig.v(0,119,47)
            scale: Rig.v(.65,.12,.35); eulerRotation.x: -15
            materials: PrincipledMaterial { baseColor: "#343d49" }
        }
        Model {
            visible: window.action===1; source: "#Cube"; position: Rig.v(0,126,46)
            scale: Rig.v(.52,.005,.24); eulerRotation.x: -15
            materials: PrincipledMaterial { baseColor: "#50c6cf"; lighting: PrincipledMaterial.NoLighting }
        }
    }

    component Shot: Item {
        id: shot
        required property string shotId
        required property string label
        required property vector3d cameraPosition
        required property vector3d cameraAim
        property real lens: 37
        readonly property vector3d trackingAim: Rig.add(cameraAim,Rig.v(0,0,window.action===2 ? actor.z : 0))
        onTrackingAimChanged: camera.lookAt(trackingAim)
        readonly property alias view: view
        Rectangle { anchors.fill: parent; color: "#171e28" }
        View3D {
            id: view; anchors.fill: parent; anchors.margins: 1
            opacity: window.illustrated && window.action===2 && shot.shotId==="wide" ? 0 : 1
            importScene: stage; camera: camera
            environment: SceneEnvironment {
                backgroundMode: SceneEnvironment.Color; clearColor: "#171e28"
                antialiasingMode: SceneEnvironment.MSAA; antialiasingQuality: SceneEnvironment.High
            }
            PerspectiveCamera {
                id: camera; position: Rig.add(shot.cameraPosition,Rig.v(0,0,window.action===2 ? actor.z : 0)); fieldOfView: shot.lens; clipNear: 1
                Component.onCompleted: lookAt(shot.trackingAim)
                onPositionChanged: lookAt(shot.trackingAim)
            }
        }
        VectorCast {
            anchors.fill: view; visible: window.illustrated && window.action===2 && shot.shotId==="wide" && Object.keys(points).length>0
            points: window.referencePose.views[shot.shotId] ? window.referencePose.views[shot.shotId].joints : ({})
            seconds: window.seconds; action: window.action
        }
        Text { x: 15; y: 12; text: shot.label; color: "#dbe7ef"; font.pixelSize: 16 }
    }
    ColumnLayout {
        anchors.fill: parent; anchors.margins: 18; spacing: 12
        RowLayout {
            Text { text: "NEON / MOTION REFERENCE"; color: "#e2e9f0"; font.pixelSize: 22; Layout.fillWidth: true }
            ComboBox { model: ["Lift and return · counter","Operate a terminal","Walk · planted feet"]; onActivated: { window.action=currentIndex; window.seconds=0 } }
            CheckBox { text: "Illustrated walk"; enabled: window.action===2; checked: window.illustrated; onToggled: { window.illustrated=checked; window.syncReference(); } }
            Button { text: window.playing ? "Pause" : "Play"; onClicked: window.playing=!window.playing }
        }
        Item {
            Layout.fillWidth: true; Layout.fillHeight: true
            Shot { id: wide; shotId: "wide"; label: "01 / Three-quarter · proportions and silhouette"; cameraPosition: Rig.v(280,190,350); cameraAim: Rig.v(0,95,20); width: parent.width*.57-5; height: parent.height }
            ColumnLayout {
                anchors.right: parent.right; width: parent.width*.43-5; height: parent.height; spacing: 10
                Shot { id: medium; shotId: "profile"; label: "02 / Profile · reach and spine"; cameraPosition: Rig.v(320,160,100); cameraAim: Rig.v(0,127,25); lens: 25; Layout.fillWidth: true; Layout.fillHeight: true }
                Shot { id: contact; shotId: "contact"; label: "03 / Contact · shared prop position"; cameraPosition: Rig.v(70,186,210); cameraAim: Rig.v(0,117,39); lens: 25; Layout.fillWidth: true; Layout.fillHeight: true }
            }
        }
        RowLayout {
            Text { text: window.seconds.toFixed(2)+" s"; color: "#a1bdcf"; Layout.preferredWidth: 70 }
            Slider { Layout.fillWidth: true; from: 0; to: 7.999; value: window.seconds; onMoved: { window.playing=false; window.seconds=value } }
            Text { text: "Blocking only · same rig, action and prop in every camera"; color: "#8e9dab" }
        }
    }
}
