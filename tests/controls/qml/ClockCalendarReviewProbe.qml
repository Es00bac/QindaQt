// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls as T
import QtQuick.Layouts
import QindaQt.Controls 1.0 as C
import QindaQt.Tokens 1.0
import "../../../src/shell/qml" as Shell

Rectangle {
    id: root
    width: 460
    height: 620
    color: Tokens.bg.base

    Shell.PanelInlay {
        id: topStrip
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 36
        edge: "top"
    }

    Shell.ClockAtelier {
        id: barClock
        anchors.top: parent.top
        anchors.topMargin: 4
        anchors.right: parent.right
        anchors.rightMargin: 18
        height: 28
        dateText: "SUN 22 NOV"
        timeText: "21:35"
    }

    Item {
        id: reviewAnchor
        x: Math.round((root.width - popup.width) / 2)
        y: topStrip.height
        width: popup.width
        height: 10
    }

    Shell.ClockCalendarPopup {
        id: popup
        anchorItem: reviewAnchor
        panelEdge: "top"
        currentTime: new Date(2026, 10, 22, 21, 35, 18)
        timeFormatString: "HH:mm:ss"
        modal: false
        popupType: T.Popup.Item
        Component.onCompleted: open()
    }
}
