// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls as T
import QindaQt.Tokens 1.0

Item {
    id: root

    objectName: "clockApplet"

    required property var applet
    required property var theme
    property bool vertical: false
    property date currentTime: new Date()
    readonly property var settings: applet.settings ?? ({})
    readonly property var colors: theme.colors ?? ({})
    readonly property bool showSeconds: settings.showSeconds ?? false
    readonly property bool showDate: settings.showDate ?? true
    // Worn Luna dressing (ADR-0124): the Bliss profile opts this instance in
    // through its own settings, and the Luna taskbar dispatcher sets it for
    // any clock it hosts; every other profile keeps the token colors.
    property bool luna: settings.presentation === "luna"
    // Label-tape clock (ADR-0455). A vertical panel has no room for a strip,
    // so it keeps the standard presentation there.
    readonly property bool tape: settings.presentation === "tape" && !vertical
    // Urushi Atelier bar clock (ADR-0465).
    readonly property bool atelier: settings.presentation === "atelier" && !vertical
    // Kinetica graphic-press ticket clock (ADR-0466).
    readonly property bool press: settings.presentation === "press" && !vertical
    // Reported to AppletChip so open calendar popup highlights the chip.
    readonly property bool popupOpen: Boolean(calendarLoader.item?.opened)
    readonly property var calendarPopup: calendarLoader.item
    property bool calendarRequested: false

    implicitWidth: tape ? tapeLoader.implicitWidth
                 : atelier ? atelierLoader.implicitWidth
                 : press ? pressLoader.implicitWidth
                 : Math.max(48, label.implicitWidth + 12)
    implicitHeight: Math.max(24, atelier ? atelierLoader.implicitHeight
                               : press ? pressLoader.implicitHeight
                               : label.implicitHeight + 6)

    function timeFormat() {
        if (settings.format === "12-hour")
            return showSeconds ? "h:mm:ss AP" : "h:mm AP";
        if (settings.format === "24-hour")
            return showSeconds ? "HH:mm:ss" : "HH:mm";
        return Qt.locale().timeFormat(showSeconds ? Locale.LongFormat
                                                   : Locale.ShortFormat);
    }

    function popupTimeFormat() {
        if (settings.format === "12-hour")
            return "h:mm:ss AP";
        if (settings.format === "24-hour")
            return "HH:mm:ss";
        return Qt.locale().timeFormat(Locale.LongFormat);
    }

    function displayText() {
        const time = Qt.formatTime(currentTime, timeFormat());
        if (!showDate)
            return time;
        const date = Qt.formatDate(currentTime,
                                   Qt.locale().dateFormat(Locale.ShortFormat));
        return vertical ? date + "\n" + time : date + "  " + time;
    }

    function tapeDateText() {
        return showDate ? Qt.locale().toString(currentTime, "ddd d MMM").toUpperCase() : "";
    }

    function toggleCalendar() {
        if (!calendarRequested) {
            calendarRequested = true
            Qt.callLater(() => {
                if (calendarLoader.item)
                    calendarLoader.item.open()
            })
            return
        }
        if (!calendarLoader.item)
            return
        if (calendarLoader.item.opened)
            calendarLoader.item.close()
        else
            calendarLoader.item.open()
    }

    T.AbstractButton {
        id: clockTrigger
        objectName: "clockButton"
        anchors.fill: parent
        focusPolicy: Qt.TabFocus
        hoverEnabled: true
        Accessible.role: Accessible.Button
        Accessible.name: root.displayText().replace("\n", " ")
        Accessible.description: qsTr("Opens calendar and focus timer")
        onClicked: root.toggleCalendar()
        Keys.onReturnPressed: root.toggleCalendar()
        Keys.onEnterPressed: root.toggleCalendar()
        Keys.onSpacePressed: root.toggleCalendar()
        Accessible.onPressAction: root.toggleCalendar()
        background: Item {}
        contentItem: Item {}
    }

    Loader {
        id: tapeLoader
        objectName: "clockTapeLoader"
        active: root.tape
        anchors.centerIn: parent
        source: "ClockTape.qml"
        onLoaded: {
            item.dateText = Qt.binding(() => root.tapeDateText())
            item.timeText = Qt.binding(() => Qt.formatTime(root.currentTime, root.timeFormat()))
        }
    }

    Loader {
        id: atelierLoader
        objectName: "clockAtelierLoader"
        active: root.atelier
        anchors.centerIn: parent
        source: "ClockAtelier.qml"
        onLoaded: {
            item.dateText = Qt.binding(() => root.tapeDateText())
            item.timeText = Qt.binding(() => Qt.formatTime(root.currentTime, root.timeFormat()))
        }
    }

    Loader {
        id: pressLoader
        objectName: "clockPressLoader"
        active: root.press
        anchors.centerIn: parent
        source: "ClockPress.qml"
        onLoaded: {
            item.dateText = Qt.binding(() => root.tapeDateText())
            item.timeText = Qt.binding(() => Qt.formatTime(root.currentTime, root.timeFormat()))
        }
    }

    Text {
        id: label
        objectName: "clockAppletLabel"
        anchors.centerIn: parent
        visible: !root.tape && !root.atelier && !root.press
        width: root.vertical ? parent.width - 4 : implicitWidth
        text: root.displayText()
        color: root.luna ? "white" : (root.colors.text ?? "white")
        font.pointSize: root.vertical ? (Tokens.type.caption ?? 8.5) * 0.8 : (Tokens.type.caption ?? 8.5)
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.NoWrap
    }

    Binding {
        target: label
        property: "font.family"
        value: "Tahoma"
        when: root.luna
    }

    // ADR-0396: idle clock owns no popup window until the user opens it.
    Loader {
        id: calendarLoader
        objectName: "clockCalendarLoader"
        active: root.calendarRequested
        source: "ClockCalendarPopup.qml"
        onLoaded: {
            item.anchorItem = clockTrigger
            item.vertical = Qt.binding(() => root.vertical)
            item.currentTime = Qt.binding(() => root.currentTime)
            item.timeFormatString = Qt.binding(() => root.popupTimeFormat())
            item.closed.connect(() => { clockTrigger.forceActiveFocus(Qt.PopupFocusReason) })
        }
    }

    Timer {
        interval: (root.showSeconds || root.popupOpen) ? 250 : 1000
        repeat: true
        running: root.visible || root.popupOpen
        triggeredOnStart: true
        onTriggered: root.currentTime = new Date()
    }
}
