// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls as T

T.Popup {
    property Item anchorItem: null
    property bool vertical: false
    property real maxWidth: 420
    property real maxHeight: 540
    focus: true
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
}
