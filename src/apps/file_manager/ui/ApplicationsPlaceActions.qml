// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// The Applications place's window actions (ADR-0262), kept out of Main.qml:
// Get Info (file.properties there), Show Desktop Entry File, Group by
// Category and Keep in Dock (ADR-0273). Open is the window-wide file.open
// (ADR-0269, FileActions), which activates application rows through the
// same NavigationController path. Availability is decided in C++
// (file_manager_application_actions, file_manager_dock_actions); this item
// only carries each action out and owns the Get Info dialog.
Item {
    id: root

    required property var applicationsController
    // runtime/application_dock_pins; null without Settings1 (probes, tests).
    property var dockPins: null
    required property var navigationController
    // The window's EntrySelection and FolderViewStack (Main.qml's instances).
    required property var selection
    required property var views

    // Returns true when actionId belongs to the Applications place and was
    // handled here; every other action stays with Main.qml's dispatch.
    function handle(actionId) {
        const navigation = root.navigationController
        if (navigation.applicationsPlace !== true)
            return false
        const entries = root.selection.selectedEntries()
        if (actionId === "file.properties") {
            if (entries.length > 0)
                infoDialog.show(root.applicationsController.describe(entries[0].applicationId))
            return true
        }
        if (actionId === "application.show-entry-file") {
            if (entries.length === 1)
                root.revealFile(root.applicationsController.describe(
                    entries[0].applicationId).desktopFilePath || "")
            return true
        }
        if (actionId === "application.keep-in-dock") {
            if (root.dockPins !== null)
                root.dockPins.toggle()
            return true
        }
        if (actionId === "view.group-by-category") {
            // Grouping is the category sort plus the views' section breaks.
            navigation.setSortColumn(navigation.sortColumn === "kind" ? "name" : "kind")
            return true
        }
        return false
    }

    // A file to select once its folder's off-thread read lands (ADR-0451).
    property string pendingReveal: ""
    Connections {
        target: root.navigationController
        function onEntriesChanged() {
            if (root.pendingReveal.length === 0 || root.navigationController.listingPending)
                return
            const path = root.pendingReveal
            root.pendingReveal = ""
            const folder = path.substring(0, path.lastIndexOf("/")) || "/"
            if (root.navigationController.currentPath === folder)
                root.selectFile(path)
        }
    }

    // Opens the folder holding path and selects and reveals it there.
    function revealFile(path) {
        const slash = path.lastIndexOf("/")
        if (slash < 0)
            return
        root.pendingReveal = ""
        root.navigationController.navigateTo(slash === 0 ? "/" : path.substring(0, slash))
        if (root.navigationController.listingPending)
            root.pendingReveal = path
        else
            root.selectFile(path)
    }

    function selectFile(path) {
        const slash = path.lastIndexOf("/")
        const index = root.navigationController.indexOfName(path.substring(slash + 1))
        if (index < 0)
            return
        root.selection.selectOnly(index)
        const view = root.views.activeView
        view.focusView()
        view.revealIndex(index)
    }

    // Keep in Dock acts on the one selected application, and on nothing
    // outside this place or with no or several rows selected.
    Binding {
        target: root.dockPins
        when: root.dockPins !== null
        property: "applicationId"
        value: {
            if (root.navigationController.applicationsPlace !== true)
                return ""
            const entries = root.selection.selectedEntries()
            return entries.length === 1 ? String(entries[0].applicationId ?? "") : ""
        }
    }

    ApplicationInfoDialog {
        id: infoDialog
    }
}
