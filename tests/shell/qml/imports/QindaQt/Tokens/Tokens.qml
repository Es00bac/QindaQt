// SPDX-License-Identifier: GPL-3.0-or-later
pragma Singleton
import QtQuick

QtObject {
    readonly property bool ready: true
    readonly property var space: ({
        "1": 2, "2": 4, "3": 8, "4": 12, "5": 16, "6": 24
    })
    readonly property var fg: ({
        "default": "#f0f4f1",
        "muted": "#aeb8b2",
        "disabled": "#748079"
    })
    readonly property var bg: ({
        "base": "#171a18",
        "raised": "#2c312e",
        "highest": "#3c433f"
    })
    readonly property var state: ({
        "hover": "#31483f",
        "pressed": "#26382f"
    })
    readonly property var accent: ({
        "default": "#f6be4a",
        "fg": "#0a1218"
    })
    // ADR-0458: same ramp as QST-1 (token_deriver.cpp), driven by one
    // settable base so a test can render the shell at 10 and 15 pt.
    property real basePointSize: 10
    readonly property var type: ({
        "fontFamily": "Fira Sans",
        "monoFontFamily": "Fira Mono",
        "caption": basePointSize * 0.85,
        "body": basePointSize,
        "subtitle": basePointSize * 1.25,
        "title": basePointSize * 1.5,
        "display": basePointSize * 2.0
    })
    readonly property var radius: ({
        "s": 4,
        "m": 8,
        "l": 12
    })
    readonly property var outline: ({
        "divider": "#3c433f",
        "strong": "#f0f4f1"
    })
    readonly property var accessibility: ({
        "reducedMotion": false,
        "reducedTransparency": false,
        "highContrast": false
    })
}
