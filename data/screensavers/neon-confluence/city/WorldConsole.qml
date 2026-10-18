// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import "instruments" as Instrument
Item {
    id: root
    property var readings: ({})
    property var display: ({})
    property bool fresh: false
    property real sampleAgeMilliseconds: -1
    property color phosphor: "#a9c59b"
    property string station: "LOCAL"
    property string instrumentStyle: "crt"
    readonly property bool ready: instrument.status===Loader.Ready && !!instrument.item
    width: 384; height: 256; clip: true
    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Live system and monitor readings in scene equipment")
    Instrument.Readings {
        id: feed
        objectName: "instrument.values"
        readings: root.readings; display: root.display; fresh: root.fresh; age: root.sampleAgeMilliseconds
    }
    Loader {
        id: instrument
        anchors.fill: parent; opacity: root.fresh ? 0.98 : 0.65
        sourceComponent: root.width/root.height>3 ? strip : root.instrumentStyle==="trace" ? trace : root.instrumentStyle==="meters" ? meters
            : root.instrumentStyle==="dispatch" ? dispatch : root.instrumentStyle==="matrix" ? matrix
            : root.instrumentStyle==="banks" ? banks : crt
    }
    Component { id: crt; Instrument.Crt { values: feed; ink: root.phosphor; station: root.station } }
    Component { id: trace; Instrument.Trace { values: feed; ink: root.phosphor; station: root.station } }
    Component { id: meters; Instrument.Meters { values: feed; ink: root.phosphor; station: root.station } }
    Component { id: dispatch; Instrument.Dispatch { values: feed; ink: root.phosphor; station: root.station } }
    Component { id: matrix; Instrument.Matrix { values: feed; ink: root.phosphor; station: root.station } }
    Component { id: banks; Instrument.Banks { values: feed; ink: root.phosphor; station: root.station } }
    Component { id: strip; Instrument.Strip { values: feed; ink: root.phosphor; station: root.station } }
}
