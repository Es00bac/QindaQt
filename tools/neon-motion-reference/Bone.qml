import QtQuick
import QtQuick3D
import "RigMath.js" as Rig

Node {
    id: root
    required property vector3d start
    required property vector3d end
    property real radius: 4
    property color color: "#8f9aa6"
    position: Rig.mul(Rig.add(start,end),.5)
    rotation: Rig.cylinderRotation(start,end)
    Model {
        source: "#Cylinder"
        scale: Qt.vector3d(root.radius/50,Rig.length(Rig.sub(root.end,root.start))/100,root.radius/50)
        materials: PrincipledMaterial { baseColor: root.color; roughness: .78 }
    }
}
