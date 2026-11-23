// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
Rectangle {
    property Item control: null
    color: "transparent"
    visible: Boolean(control && control.visualFocus)
}
