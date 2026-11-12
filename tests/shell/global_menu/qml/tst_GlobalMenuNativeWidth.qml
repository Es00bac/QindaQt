// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtTest
import QindaQt.Shell.GlobalMenu as MenuComponents

Item {
    id: root
    width: 800
    height: 600
    QtObject {
        id: access
        function activate(id, generation) {}
    }
    Component {
        id: menuComponent
        MenuComponents.GlobalMenuNativeMenu {
            parent: root
            horizontalRoom: 780
            verticalRoom: 550
            menuData: ({text: "AI", enabled: true, children: [
                {id: "read", text: "Allow Local Agents to Read This Company", enabled: true,
                    kind: "action", checkable: true, checked: false},
                {id: "edit", text: "Allow Local Agents to Control This Company", enabled: true,
                    kind: "action", checkable: true, checked: true, shortcutText: "Ctrl+Shift+F12"},
                {id: "nested", text: "A submenu with a descriptive application command", enabled: true,
                    kind: "submenu", children: [
                        {id: "child", text: "A longer command inside the submenu", enabled: true, kind: "action"}
                    ]}
            ]})
            access: access
            theme: ({colors: {text: "#eeeeee", surfaceRaised: "#202428", border: "#454a50"}})
        }
    }
    TestCase {
        name: "GlobalMenuNativeWidth"
        when: windowShown

        function openMenu() {
            const menu = createTemporaryObject(menuComponent, root)
            verify(menu !== null)
            menu.popup(20, 20)
            tryCompare(menu, "opened", true)
            return menu
        }
        function labelFor(menu, index) {
            const label = findChild(menu.itemAt(index), "globalMenuNativeLabel")
            verify(label !== null)
            return label
        }
        function test_fullLabelsAndShortcuts() {
            const menu = openMenu()
            verify(menu.width > 240)
            for (let index = 0; index < menu.count; ++index) {
                const label = labelFor(menu, index)
                tryCompare(label, "truncated", false)
                verify(label.width >= label.implicitWidth - 1)
            }
            const shortcut = findChild(menu.itemAt(1), "globalMenuNativeShortcut")
            compare(shortcut.truncated, false)
            compare(menu.itemAt(1).Accessible.checked, true)
            menu.dismiss()
        }
        function test_fontChangesResizeAnOpenMenu() {
            const menu = openMenu()
            const before = menu.width
            menu.itemAt(1).font.pixelSize = 22
            tryVerify(function() { return menu.width > before })
            tryCompare(labelFor(menu, 1), "truncated", false)
            menu.dismiss()
        }
        function test_narrowScreenCapsAndKeepsAccessibleText() {
            const menu = openMenu()
            menu.horizontalRoom = 220
            tryCompare(menu, "width", 220)
            compare(menu.implicitWidth, 220)
            const label = labelFor(menu, 1)
            tryCompare(label, "truncated", true)
            compare(menu.itemAt(1).Accessible.name, "Allow Local Agents to Control This Company")
            const shortcut = findChild(menu.itemAt(1), "globalMenuNativeShortcut")
            tryVerify(function() { return shortcut.x + shortcut.width <= menu.itemAt(1).availableWidth + 1 })
            compare(menu.menuAt(2).horizontalRoom, 220)
            menu.dismiss()
        }
    }
}
