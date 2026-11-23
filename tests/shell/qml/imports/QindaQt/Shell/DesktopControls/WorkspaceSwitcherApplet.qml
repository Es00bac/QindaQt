// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Dispatcher-only double for the compiled QindaQt.Shell.DesktopControls
// module (see tests/shell/qml/imports/QindaQt/Shell/GlobalMenu for the
// precedent). It mirrors the production boundary exactly: `access` and
// `vertical` plus the profile-supplied `presentation` / `showNames` (ADR-0455);
// tokens come from QindaQt.Tokens, never a theme map.
Item {
    required property var access
    property bool vertical: false
    property string presentation: "standard"
    property bool showNames: false
    property bool inlayMode: false
    property bool pressMode: false

    objectName: "workspaceSwitcherApplet"
    implicitWidth: 48
    implicitHeight: 28
    enabled: access !== null
}
