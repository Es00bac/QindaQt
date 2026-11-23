// SPDX-License-Identifier: GPL-3.0-or-later
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Templates as T
import QindaQt.Controls 1.0 as C

// Root of the per-output desktop surface window (ADR-0125): place icons over
// the wallpaper, a styled right-click context menu, and a modifier-gated
// Applications popup. The controller keeps this window hidden until its
// layer-shell role is assigned.
//
// AGENT-GUARD: this window shares the wallpaper's background layer and the
// exact `desktop` scope (requested by the controller). Never set
// `visible: true` here, change `flags`, or paint an opaque background: the
// surface stays transparent over the wallpaper and must never become an
// ordinary toplevel.
Window {
    id: root

    // Resolved desktop applet inventory (ResolvedAppletInstance::toVariantMap
    // shape); the "desktop-icons" entry carries this applet's settings.
    required property var applets
    // Borrowed DesktopControlsAccess and LauncherAppletController facades.
    // Either may be null (fail-closed grant); every consumer disables itself
    // instead of dereferencing.
    required property var access
    required property var launcherAccess
    required property string screenName
    // The ONE shared placement store for the whole desktop, plus the global
    // output geometry that turns a global placement into this output's local
    // one. All three are injected by DesktopSurfaceController; see ADR-0167.
    required property var layoutStore
    // Borrowed LiveCustomizationController facade (Meta+right-click
    // customization menu, and Edit Panels in the context menu); may be null,
    // which keeps the chord inert and disables Edit Panels.
    property var customizationAccess: null
    property var outputRects: []
    property string primaryOutputName: screenName

    visible: false
    color: "transparent"
    title: qsTr("QindaQt desktop %1").arg(screenName)
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus

    // Settings of the first resolved "desktop-icons" applet instance, with
    // manifest defaults applied for anything missing or malformed. Matched
    // by plugin, not instance id: the stock layouts call it "desktop-icons",
    // but one re-added from the desktop menu is "desktop-icons-instance-N".
    readonly property var appletSettings: {
        for (let i = 0; i < applets.length; ++i) {
            if (String(applets[i].plugin) === "desktop-icons") {
                return applets[i].settings ?? {}
            }
        }
        return {}
    }
    // AGENT-NOTE (ADR-0125, ADR-0455): the desktop zone dispatches on the
    // applet's PLUGIN id, one dedicated renderer per plugin, and only for an
    // instance the resolver reported ready. `desktop-icons` is the surface's
    // own icon view (above); `chapter-card` is the date card. A new desktop
    // applet adds its resolved-instance lookup here and its renderer below;
    // an unresolved, unknown or duplicate instance renders nothing (the first
    // ready instance of a plugin wins).
    function resolvedDesktopApplet(plugin) {
        for (let i = 0; i < applets.length; ++i) {
            const candidate = applets[i]
            if (String(candidate.plugin) === plugin
                    && String((candidate.runtime ?? {}).status ?? "") === "ready") {
                return candidate
            }
        }
        return null
    }
    readonly property var chapterCardApplet: resolvedDesktopApplet("chapter-card")
    readonly property var atelierCardApplet: resolvedDesktopApplet("atelier-card")
    readonly property var kineticaCardApplet: resolvedDesktopApplet("kinetica-card")
    // AGENT-GUARD: the icons view used to be unconditional because a surface
    // existed only for a layout that placed desktop icons. A second desktop
    // applet (ADR-0455) can now keep the surface alive after the user removes
    // the icons, so the view yields exactly then: some desktop applet is
    // present and none of them is desktop-icons. An empty inventory keeps the
    // old behaviour for hosts and fixtures that pass none.
    readonly property bool desktopIconsPlaced: {
        if (applets.length === 0)
            return true
        for (let i = 0; i < applets.length; ++i) {
            if (String(applets[i].plugin) === "desktop-icons")
                return true
        }
        return false
    }
    // Surface-local rectangle of the shortcut note card (ADR-0084); the
    // chapter card yields instead of overlapping it.
    // AGENT-NOTE: NOTHING FEEDS THIS YET. The note card is anchored top-right
    // of the wallpaper surface, so only `corner: "top-right"` can ever meet
    // it. The seam and its test exist, but no runtime code publishes the
    // note's real rectangle (its height lives in the wallpaper window's QML,
    // not in ShortcutNoteController). Until it does, a top-right chapter card
    // can overlap the note: a documented limit (ADR-0455).
    property rect noteBounds: Qt.rect(0, 0, 0, 0)

    readonly property string contextMenuStyle: {
        const requested = appletSettings.contextMenuStyle ?? "windows"
        return requested === "mac" || requested === "traditional"
               ? requested : "windows"
    }
    // Qt.NoModifier disables the modifier-gated Applications menu entirely.
    readonly property int applicationsModifier: {
        switch (appletSettings.applicationsMenuModifier ?? "shift") {
        case "ctrl": return Qt.ControlModifier
        case "alt": return Qt.AltModifier
        case "shift": return Qt.ShiftModifier
        default: return Qt.NoModifier
        }
    }

    // Window-backed popups are positioned by their parent item's xdg anchor,
    // not Popup.x/y, on Wayland. Each popup is therefore parented to a 1x1
    // positioner whose top-right corner is the requested popup origin.
    // Keeping the anchor itself inside the desktop surface preserves a valid
    // xdg_positioner near output edges.
    function positionPopupAnchor(anchor, pointerX, pointerY, popupWidth,
                                 popupHeight) {
        const requestedX = Math.max(0, Math.min(pointerX,
            Math.max(0, root.width - popupWidth)))
        const requestedY = Math.max(0, Math.min(pointerY,
            Math.max(0, root.height - popupHeight)))
        anchor.x = Math.max(0, requestedX - anchor.width)
        anchor.y = requestedY
    }

    function openContextMenuAtPointer(pointerX, pointerY) {
        positionPopupAnchor(contextMenuAnchor, pointerX, pointerY,
                            contextMenu.width, contextMenu.height)
        contextMenu.popup()
    }

    // The live customization chord (Meta+right by default; one Settings1
    // key) is held when every configured modifier bit is down.
    function customizationChordHeld(modifiers) {
        if (customizationAccess === null || customizationAccess.available !== true) {
            return false
        }
        const chord = Number(customizationAccess.chordModifiers)
        return chord !== 0 && (modifiers & chord) === chord
    }

    // Opened a few pixels off the pointer so the popup never starts under it
    // (that would pre-hover its first entry and shift keyboard positions).
    function openCustomizeMenuAtPointer(pointerX, pointerY) {
        positionPopupAnchor(customizeMenuAnchor, pointerX + 6, pointerY + 6,
                            customizeMenu.width, customizeMenu.height)
        customizeMenu.popup()
    }

    // Opens the Applications popup at its fixed bottom-left default. The
    // traditional-style entry has no click coordinates of its own, and the
    // modifier path intentionally keeps this documented placement.
    function openApplicationsMenuAtDefault() {
        positionPopupAnchor(applicationsMenuAnchor, 8,
                            Math.max(8, root.height - applicationsMenu.height - 8),
                            applicationsMenu.width, applicationsMenu.height)
        applicationsMenu.open()
    }

    // Opens the Applications popup anchored at an empty-area click's local
    // coordinates (the same coordinate space as desktopSurfaceInput's
    // `mouse.x`/`mouse.y`, since both this popup's implicit parent and that
    // MouseArea fill the same root Window content item), clamped so the
    // popup stays fully inside the surface near the right/bottom edges.
    function openApplicationsMenuAtPointer(pointerX, pointerY) {
        positionPopupAnchor(applicationsMenuAnchor, pointerX, pointerY,
                            applicationsMenu.width, applicationsMenu.height)
        applicationsMenu.open()
    }

    // ADR-0260: requests from the global menu's desktop menu (the File
    // Manager's menu shown while no application is active). Each one runs
    // through the exact path this surface's own right-click menu uses, and
    // New Folder / Paste / Clean Up run on the primary output's surface only
    // so one request never becomes one per output. Hosts whose access facade
    // has no `desktopCommands` (previews, older tests) attach nothing.
    readonly property var desktopCommands: root.access !== null
        && root.access.desktopCommands !== undefined ? root.access.desktopCommands : null
    readonly property bool primarySurface: root.screenName === root.primaryOutputName

    function reportPasteAvailable() {
        if (root.desktopCommands !== null && root.primarySurface)
            root.desktopCommands.reportPasteAvailable(root.screenName,
                                                      desktopContents.canPaste === true)
    }

    function attachDesktopCommands() {
        if (root.desktopCommands === null)
            return
        root.desktopCommands.attachSurface(root.screenName, root.primarySurface)
        root.reportPasteAvailable()
    }

    onPrimarySurfaceChanged: attachDesktopCommands()
    Component.onCompleted: attachDesktopCommands()
    Component.onDestruction: {
        if (root.desktopCommands !== null)
            root.desktopCommands.detachSurface(root.screenName)
    }

    Connections {
        target: root.desktopCommands
        ignoreUnknownSignals: true
        function onCommandRequested(command, primaryOnly) {
            if (primaryOnly && !root.primarySurface)
                return
            switch (String(command)) {
            case "select-all":
                iconsView.selectAll()
                break
            case "new-folder":
                contextMenu.dispatch("newFolder", "", "")
                break
            case "paste":
                contextMenu.dispatch("paste", "", "")
                break
            case "clean-up":
                contextMenu.dispatch("reflow", "", "")
                break
            }
        }
    }

    Connections {
        target: desktopContents
        function onClipboardChanged() {
            root.reportPasteAvailable()
        }
    }

    NewFolderController {
        id: newFolderController
    }

    DesktopContentsController {
        id: desktopContents
        objectName: "desktopContentsController"
    }

    // The optional standard icons (Home, Trash, the XDG folders, Computer),
    // each one a desktop-icons setting (ADR-0282).
    DesktopPlacesController {
        id: desktopPlaces
        objectName: "desktopPlacesController"
        settings: root.appletSettings
    }

    // Full-surface input, stacked UNDER the icons view: a plain Item does not
    // accept pointer events, so tile clicks reach the tiles and empty-area
    // clicks fall through to here — except left clicks, which the icons
    // view's marquee band claims first (an empty-area click that drags
    // marquee-selects; one that does not drag clears the selection). This
    // handler keeps the remaining empty-area gestures: right clicks open the
    // context menu — or the Applications popup when the configured modifier
    // is held (XFCE behavior, any style) — and an unmodified middle click
    // opens the Applications popup directly at the pointer (clamped inside
    // the surface), independent of style/modifier, mirroring
    // traditional-desktop precedent.
    //
    // AGENT-GUARD: DesktopIconsView's tile MouseArea claims Qt.MiddleButton as
    // a no-op specifically so a middle click over a tile never falls through
    // to this handler. Removing that claim would make tile middle-clicks
    // reopen this popup, breaking the documented "tile middle click stays
    // inert" contract.
    MouseArea {
        objectName: "desktopSurfaceInput"
        anchors.fill: parent
        acceptedButtons: Qt.RightButton | Qt.MiddleButton
        onClicked: (mouse) => {
            if (mouse.button === Qt.MiddleButton) {
                // Fail closed (no popup) when the borrowed launcher facade is
                // absent, rather than opening an empty popup for an
                // unmodified gesture — same posture as the context menu's
                // needsLauncher entry gating.
                if (root.launcherAccess !== null) {
                    root.openApplicationsMenuAtPointer(mouse.x, mouse.y)
                }
                return
            }
            // The customization chord outranks the Applications modifier so
            // a "shift" applications modifier never shadows Meta+Shift chords.
            if (root.customizationChordHeld(mouse.modifiers)) {
                root.openCustomizeMenuAtPointer(mouse.x, mouse.y)
                return
            }
            if (root.applicationsModifier !== Qt.NoModifier
                    && (mouse.modifiers & root.applicationsModifier)) {
                root.openApplicationsMenuAtDefault()
                return
            }
            root.openContextMenuAtPointer(mouse.x, mouse.y)
        }
    }

    // A finger held on the empty desktop opens the same menu (ADR-0193). It sits
    // under the icon view, so a held tile keeps its own menu.
    C.TouchContextArea {
        objectName: "desktopSurfaceTouchContext"
        anchors.fill: parent
        onContextRequested: (position) => root.openContextMenuAtPointer(position.x, position.y)
    }

    // The chapter card: above the wallpaper and the input layer, below the
    // icons. It takes no input (see ChapterCard), so everything beneath it
    // still receives clicks, the context menu and marquee selection.
    Loader {
        id: chapterCardLoader
        objectName: "chapterCardLoader"
        active: root.chapterCardApplet !== null
        sourceComponent: ChapterCard {
            settings: root.chapterCardApplet?.settings ?? ({})
            outputRects: root.outputRects
            screenName: root.screenName
            primary: root.primarySurface
            surfaceWidth: root.width
            surfaceHeight: root.height
            avoidRect: root.noteBounds
        }
    }

    Loader {
        id: atelierCardLoader
        objectName: "atelierCardLoader"
        active: root.atelierCardApplet !== null
        sourceComponent: AtelierCard {
            settings: root.atelierCardApplet?.settings ?? ({})
            outputRects: root.outputRects
            screenName: root.screenName
            primary: root.primarySurface
            surfaceWidth: root.width
            surfaceHeight: root.height
            avoidRect: root.noteBounds
        }
    }

    Loader {
        id: kineticaCardLoader
        objectName: "kineticaCardLoader"
        active: root.kineticaCardApplet !== null
        sourceComponent: KineticaCard {
            settings: root.kineticaCardApplet?.settings ?? ({})
            outputRects: root.outputRects
            screenName: root.screenName
            primary: root.primarySurface
            surfaceWidth: root.width
            surfaceHeight: root.height
            avoidRect: root.noteBounds
        }
    }

    // The view fills the surface and anchors its flow against the edge the
    // placement setting picks.
    DesktopIconsView {
        id: iconsView
        objectName: "desktopIconsView"
        anchors.fill: parent
        visible: root.desktopIconsPlaced
        enabled: root.desktopIconsPlaced
        settings: root.appletSettings
        contents: desktopContents
        places: desktopPlaces
        layoutStore: root.layoutStore
        screenName: root.screenName
        outputRects: root.outputRects
        primaryOutputName: root.primaryOutputName
        dockAccess: root.access !== null ? (root.access.quickLaunch ?? null) : null
    }

    Item {
        id: contextMenuAnchor
        objectName: "desktopContextMenuAnchor"
        width: 1
        height: 1

        DesktopContextMenu {
            id: contextMenu
            objectName: "desktopContextMenu"
            style: root.contextMenuStyle
            placesAccess: root.access !== null && root.access.places !== null
                          ? root.access.places : null
            launcherAccess: root.launcherAccess
            newFolder: newFolderController
            iconsView: iconsView
            customizationAccess: root.customizationAccess
            onApplicationsRequested: root.openApplicationsMenuAtDefault()
        }
    }

    Item {
        id: customizeMenuAnchor
        objectName: "desktopCustomizeMenuAnchor"
        width: 1
        height: 1

        DesktopCustomizeMenu {
            id: customizeMenu
            controller: root.customizationAccess
        }
    }

    Item {
        id: applicationsMenuAnchor
        objectName: "desktopApplicationsMenuAnchor"
        width: 1
        height: 1

        DesktopApplicationsMenu {
            id: applicationsMenu
            objectName: "desktopApplicationsMenu"
            launcherAccess: root.launcherAccess
        }
    }
}
