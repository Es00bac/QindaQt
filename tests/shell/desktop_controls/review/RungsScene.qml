// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QindaQt.Tokens 1.0
import "../../../../src/shell/desktop_controls/qml" as DesktopControls

// Vertical and horizontal rungs on the panel plate colour.
Rectangle {
    width: 190
    height: 90
    color: Tokens.bg.raised
    DesktopControls.WorkspaceRungs {
        x: 4
        y: 4
        width: 44
        height: 80
        vertical: true
        access: FakeWorkspaces {}
    }
    DesktopControls.WorkspaceRungs {
        x: 60
        y: 30
        width: 126
        height: 28
        access: FakeWorkspaces {}
    }
}
