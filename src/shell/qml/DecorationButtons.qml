// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

Item {
    id: root

    required property var theme
    readonly property var decoration: theme.decoration ?? ({})
    readonly property var colors: theme.colors ?? ({})
    readonly property bool trafficLights: decoration.buttonStyle === "traffic-lights"
    readonly property bool stamps: decoration.buttonStyle === "stamps"
    readonly property bool dark: String(colors.canvas ?? "#101742").toLowerCase().startsWith("#0")
                              || String(colors.canvas ?? "#101742").toLowerCase().startsWith("#1")
    readonly property bool glyphsVisible: !trafficLights
                                          || !decoration.hoverGlyphs
                                          || clusterHover.hovered

    implicitWidth: stamps ? 68 : (trafficLights ? 58 : 74)
    implicitHeight: 30

    HoverHandler {
        id: clusterHover
    }

    Row {
        anchors.centerIn: parent
        spacing: root.stamps ? 7 : (root.trafficLights ? 7 : 10)

        Repeater {
            model: root.stamps
                   ? [
                         { "glyph": "×", "color": root.decoration.closeColor ?? "#FF4D6D" },
                         { "glyph": "—", "color": root.decoration.minimizeColor ?? "#38F2FF" },
                         { "glyph": "□", "color": root.decoration.maximizeColor ?? "#CEFF3A" }
                     ]
                   : root.trafficLights
                   ? [
                         { "glyph": "x", "color": root.decoration.closeColor },
                         { "glyph": "_", "color": root.decoration.minimizeColor },
                         { "glyph": "[]", "color": root.decoration.maximizeColor }
                     ]
                   : [
                         { "glyph": "—", "color": "transparent" },
                         { "glyph": "□", "color": "transparent" },
                         { "glyph": "×", "color": "transparent" }
                     ]

            Item {
                required property var modelData
                width: root.stamps ? 18 : (root.trafficLights ? 13 : 14)
                height: width

                Rectangle {
                    visible: root.stamps
                    x: 2; y: 2
                    width: parent.width - 2; height: parent.height - 2
                    radius: 3
                    color: root.dark ? "#030516" : "#15258F"
                }

                Rectangle {
                    width: root.stamps ? parent.width - 2 : parent.width
                    height: root.stamps ? parent.height - 2 : parent.height
                    radius: root.stamps ? 3 : (root.trafficLights ? width / 2 : 2)
                    color: modelData.color
                    border.width: root.stamps ? 1.5 : (root.trafficLights ? 1 : 0)
                    border.color: root.stamps
                        ? (root.dark ? "#F7F8FC" : "#0D154A")
                        : Qt.darker(modelData.color, 1.12)

                    Text {
                        anchors.centerIn: parent
                        anchors.verticalCenterOffset: root.trafficLights && modelData.glyph === "_" ? -2 : 0
                        visible: root.glyphsVisible
                        text: modelData.glyph
                        color: root.stamps ? "#090E29"
                             : root.trafficLights ? "#3A302D"
                             : root.colors.textMuted ?? "#a9afa9"
                        font.pixelSize: Math.round(parent.width * (root.stamps ? 0.68 : (root.trafficLights ? 0.62 : 0.93)))
                        font.bold: root.trafficLights || root.stamps
                    }
                }
            }
        }
    }
}
