// SPDX-License-Identifier: LGPL-3.0-or-later
import QtQuick

ListModel {
    id: rows

    required property var sourceRows
    required property string keyRole
    dynamicRoles: true

    // AGENT-GUARD: a QVariantList Repeater model replaces every delegate on
    // refresh. Reconcile by identity so a refresh cannot destroy a focused
    // control or turn an in-progress gesture into an action on a different row.
    function reconcile() {
        const snapshot = rows.sourceRows ?? []
        const keys = new Set()
        for (const row of snapshot) {
            const key = row[rows.keyRole]
            if (key === undefined || key === null || key === "" || keys.has(key)) {
                rows.clear()
                return
            }
            keys.add(key)
        }

        for (let index = rows.count - 1; index >= 0; --index) {
            if (!keys.has(rows.get(index).rowKey))
                rows.remove(index)
        }
        for (let index = 0; index < snapshot.length; ++index) {
            const row = snapshot[index]
            const key = row[rows.keyRole]
            let existing = index
            while (existing < rows.count && rows.get(existing).rowKey !== key)
                ++existing
            if (existing === rows.count) {
                rows.insert(index, { rowKey: key, rowData: row })
            } else {
                if (existing !== index)
                    rows.move(existing, index, 1)
                rows.setProperty(index, "rowData", row)
            }
        }
    }

    onSourceRowsChanged: reconcile()
    onKeyRoleChanged: reconcile()
}
