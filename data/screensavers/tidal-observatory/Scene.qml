// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick3D
import QtQuick3D.Helpers
Item {
    id: root
    property var configuration: ({})
    property real seconds: 0
    property bool reducedMotion: false
    readonly property real time: reducedMotion || configuration.motion === false ? 0 : seconds
    readonly property color light: configuration.palette === "amber" ? "#dfb377" : configuration.palette === "dusk" ? "#bb9cdb" : "#7bd9c9"
    readonly property color bodyColor: configuration.palette === "amber" ? "#baa079" : configuration.palette === "dusk" ? "#9691b9" : "#73aaa6"
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: "#0e1a2b" }
            GradientStop { position: 0.55; color: "#081520" }
            GradientStop { position: 1; color: "#03080f" }
        }
    }
    // AGENT-GUARD: geometry and materials are built once. Only rigid poses
    // move at the host clock's cap; no texture regeneration, screen blur,
    // shadow maps, postprocessing or independent animation timers.
    View3D {
        anchors.fill: parent
        environment: SceneEnvironment {
            backgroundMode: SceneEnvironment.Transparent
            antialiasingMode: SceneEnvironment.MSAA
            antialiasingQuality: SceneEnvironment.Medium
        }
        PerspectiveCamera {
            position: Qt.vector3d(0, 100, 950 + Math.sin(root.time * 0.025) * 32)
            eulerRotation.x: -6
            fieldOfView: 43
            clipNear: 10; clipFar: 2500
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(-35, -25, 0)
            color: "#fff0d5"; brightness: 1.5; ambientColor: "#253848"
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(15, 150, 15)
            color: root.light; brightness: 1.1
        }
        DirectionalLight {
            eulerRotation: Qt.vector3d(-10, 70, -20)
            color: "#829cca"; brightness: 0.65
        }
        Node {
            id: instrument
            position: Qt.vector3d(195, 0, 0)
            eulerRotation: Qt.vector3d(0, 0, -13)
            Model {
                source: "#Sphere"
                scale: Qt.vector3d(2.35, 2.35, 2.35)
                eulerRotation: Qt.vector3d(0, root.time * 0.8, 18)
                materials: PrincipledMaterial {
                    baseColor: root.bodyColor
                    baseColorMap: Texture { source: "assets/tidal-marble.svg" }
                    metalness: 0.32; roughness: 0.3
                }
            }
            // Every satellite follows its own physical ring plane. The quiet
            // camera drift and counterrotation preserve contact/occlusion.
            Repeater3D {
                model: 3
                delegate: Node {
                    id: orbit
                    required property int index
                    readonly property real radius: 204 + index * 52
                    readonly property real angle: root.time * (0.055 - index * 0.008) + index * 2.3
                    eulerRotation: Qt.vector3d(32 + index * 21, root.time * 0.6 + index * 15, 17 - index * 23)
                    Model {
                        geometry: TorusGeometry {
                            radius: orbit.radius; tubeRadius: orbit.index === 1 ? 2.4 : 1.3
                            rings: 128; segments: 10
                        }
                        materials: PrincipledMaterial {
                            baseColor: orbit.index === 1 ? "#d4b88c" : root.light
                            metalness: 0.75; roughness: 0.24
                        }
                    }
                    Model {
                        source: "#Sphere"
                        position: Qt.vector3d(Math.cos(orbit.angle) * orbit.radius, 0, Math.sin(orbit.angle) * orbit.radius)
                        scale: Qt.vector3d(0.22 + orbit.index * 0.05, 0.22 + orbit.index * 0.05, 0.22 + orbit.index * 0.05)
                        materials: PrincipledMaterial {
                            baseColor: orbit.index === 1 ? "#e6d8b9" : "#89c6bd"
                            metalness: 0.25; roughness: 0.25
                        }
                    }
                    Model {
                        source: "#Sphere"
                        position: Qt.vector3d(Math.cos(orbit.angle + Math.PI) * orbit.radius, 0, Math.sin(orbit.angle + Math.PI) * orbit.radius)
                        scale: Qt.vector3d(0.07, 0.07, 0.07)
                        materials: PrincipledMaterial { baseColor: "#b2bec0"; metalness: 0.7; roughness: 0.22 }
                    }
                }
            }
            Model {
                source: "#Cylinder"
                y: -270
                scale: Qt.vector3d(0.52, 0.9, 0.52)
                materials: PrincipledMaterial { baseColor: "#22343d"; metalness: 0.6; roughness: 0.35 }
            }
            Model {
                geometry: TorusGeometry { radius: 80; tubeRadius: 2; rings: 96; segments: 10 }
                y: -315
                materials: PrincipledMaterial { baseColor: "#cdb38c"; metalness: 0.6; roughness: 0.3 }
            }
        }
    }
    Column {
        x: root.width * 0.045; y: root.height * 0.16
        spacing: 12
        Text { text: "TIDAL"; color: "#dae4df"; font.pixelSize: Math.max(30, root.height * 0.065); font.letterSpacing: 9; font.weight: Font.ExtraLight }
        Text { text: "O B S E R V A T O R Y"; color: root.light; font.family: "monospace"; font.pixelSize: 11 }
        Rectangle { width: 62; height: 1; color: root.light; opacity: 0.7 }
        Text { text: "KINETIC STUDY / 01\nCERAMIC · BRASS · LIGHT"; color: "#79929f"; font.family: "monospace"; font.pixelSize: 10; lineHeight: 1.55 }
    }
    Text {
        anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 32
        text: "THE ORBIT IS A KIND OF RETURN"; font.family: "monospace"; font.pixelSize: 10; font.letterSpacing: 2; color: root.light; opacity: 0.7
    }
}
