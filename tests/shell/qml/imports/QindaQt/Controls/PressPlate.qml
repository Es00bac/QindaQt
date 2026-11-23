import QtQuick
Rectangle {
    property color fill: "#101742"
    property color inkColor: "#6E82FF"
    property color shadowColor: "#030516"
    property color accentColor: "#FF527B"
    property color secondaryAccent: "#CEFF3A"
    property color tertiaryAccent: "#38F2FF"
    property real radius: 6
    property real borderWidth: 2
    property real shadowOffset: 4
    property bool halftone: true
    property bool pressed: false
    property string registrationEdge: "left"
    color: fill
    border.color: inkColor
    border.width: borderWidth
}
