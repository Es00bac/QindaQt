import QtQuick
import QtQuick3D
import "RigMath.js" as Rig

Node {
    id: person
    property real seconds: 0
    property int action: 0
    z: action===2 ? seconds*64.5-258 : 0
    x: action===2 ? Math.sin(seconds*Math.PI*1.5)*1.2 : 0
    y: action===2 ? -4+Math.cos(seconds*Math.PI*3)*.6 : 0
    readonly property real anticipation: action<2 ? Rig.phase(seconds,0,.7)-Rig.phase(seconds,1,1.8) : 0
    readonly property real lean: action<2 ? (Rig.phase(seconds,.8,2.5)-Rig.phase(seconds,6.5,7.7))*3 : 0
    readonly property vector3d leftShoulder: Rig.v(-20,145-anticipation,lean)
    readonly property vector3d rightShoulder: Rig.v(20,145-anticipation,lean)
    readonly property vector3d leftWrist: Rig.wrist(seconds,-1,action)
    readonly property vector3d rightWrist: Rig.wrist(seconds,1,action)
    readonly property vector3d leftElbow: Rig.elbow(leftShoulder,leftWrist,action===2 ? Rig.v(-25,110,35) : Rig.v(-60,112,8),32,28)
    readonly property vector3d rightElbow: Rig.elbow(rightShoulder,rightWrist,action===2 ? Rig.v(25,110,35) : Rig.v(60,112,8),32,28)
    readonly property vector3d leftHip: Rig.v(-10,92,0)
    readonly property vector3d rightHip: Rig.v(10,92,0)
    readonly property vector3d leftFoot: action===2 ? Rig.add(Rig.foot(seconds,-1),Rig.v(-x,-y,0)) : Rig.v(-14,8,0)
    readonly property vector3d rightFoot: action===2 ? Rig.add(Rig.foot(seconds,1),Rig.v(-x,-y,0)) : Rig.v(15,8,-7)
    readonly property vector3d leftKnee: Rig.elbow(leftHip,leftFoot,Rig.v(-10,45,60),43,43)
    readonly property vector3d rightKnee: Rig.elbow(rightHip,rightFoot,Rig.v(10,45,60),43,43)

    component Joint: Model {
        property real radius: 4
        source: "#Sphere"
        scale: Qt.vector3d(radius/50,radius/50,radius/50)
        materials: PrincipledMaterial { baseColor: "#46525e"; roughness: .8 }
    }
    Model {
        position: Rig.v(0,124,lean*.55)
        source: "#Sphere"; scale: Rig.v(.35,.48,.19)
        eulerRotation.x: lean*1.5
        materials: PrincipledMaterial { baseColor: "#732f42"; roughness: .85 }
    }
    Model {
        position: Rig.v(0,94,0)
        source: "#Sphere"; scale: Rig.v(.30,.20,.20)
        materials: PrincipledMaterial { baseColor: "#303948"; roughness: .85 }
    }
    Bone { start: Rig.v(0,143,lean); end: Rig.v(0,157,lean+1); radius: 5 }
    Node {
        position: Rig.v(0,168,lean)
        eulerRotation.x: (Rig.phase(person.seconds,1.5,2.8)-Rig.phase(person.seconds,6.4,7.3))*12
        Model {
            source: "#Sphere"; scale: Rig.v(.18,.24,.18)
            materials: PrincipledMaterial { baseColor: "#cbb8a1"; roughness: .85 }
        }
        Model {
            source: "#Cube"; position: Rig.v(0,1,8.8); scale: Rig.v(.22,.025,.012)
            materials: PrincipledMaterial { baseColor: "#54d7dd"; lighting: PrincipledMaterial.NoLighting }
        }
        Model {
            source: "#Sphere"; position: Rig.v(0,-3,9.5); scale: Rig.v(.025,.05,.05)
            materials: PrincipledMaterial { baseColor: "#cbb8a1" }
        }
    }
    Bone { start: person.leftHip; end: person.leftKnee; radius: 7.5; color: "#303948" }
    Bone { start: person.leftKnee; end: person.leftFoot; radius: 5; color: "#303948" }
    Bone { start: person.rightHip; end: person.rightKnee; radius: 7.5; color: "#303948" }
    Bone { start: person.rightKnee; end: person.rightFoot; radius: 5; color: "#303948" }
    Joint { position: person.leftKnee; radius: 5.5 }
    Joint { position: person.rightKnee; radius: 5.5 }
    Node {
        position: person.leftFoot; eulerRotation.x: person.action===2 ? Rig.footPitch(person.seconds,-1) : 0
        Model { source: "#Cube"; position: Rig.v(0,-4,6); scale: Rig.v(.12,.08,.26); materials: PrincipledMaterial { baseColor: "#202530" } }
    }
    Node {
        position: person.rightFoot; eulerRotation.x: person.action===2 ? Rig.footPitch(person.seconds,1) : 0
        Model { source: "#Cube"; position: Rig.v(0,-4,6); scale: Rig.v(.12,.08,.26); materials: PrincipledMaterial { baseColor: "#202530" } }
    }
    Bone { start: person.leftShoulder; end: person.leftElbow; radius: 5; color: "#732f42" }
    Bone { start: person.leftElbow; end: person.leftWrist; radius: 3.5 }
    Bone { start: person.rightShoulder; end: person.rightElbow; radius: 5; color: "#732f42" }
    Bone { start: person.rightElbow; end: person.rightWrist; radius: 3.5; color: "#9d8970" }
    Joint { position: person.leftShoulder; radius: 6 }
    Joint { position: person.rightShoulder; radius: 6 }
    Joint { position: person.leftElbow }
    Joint { position: person.rightElbow }
    Model {
        position: person.leftWrist; source: "#Cube"; scale: Rig.v(.055,.065,.10)
        materials: PrincipledMaterial { baseColor: "#83939e" }
    }
    Model {
        position: person.rightWrist; source: "#Cube"; scale: Rig.v(.055,.065,.10)
        materials: PrincipledMaterial { baseColor: "#bea88e" }
    }
}
