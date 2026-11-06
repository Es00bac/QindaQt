// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include "shortcut_approval.h"
#include <QDBusConnection>
#include <QObject>
#include <functional>
namespace QindaQt::Services::Portal {
// Remembered GlobalShortcuts approvals over the frontend's existing
// PermissionStore (ADR-0446). Same-thread; the bus is borrowed for this
// object's lifetime and every call is asynchronous with a 2 s deadline, so
// the resident's event loop never waits on the store. Pending callbacks are
// dropped with this object. Failure is never authority: an unreadable store
// reads as "not remembered" (the user is asked) and a lost write only means
// the next bind asks again. Nothing here opens a database file.
class ShortcutApprovalStore final : public QObject {
    Q_OBJECT
public:
    struct Found {
        bool rowExists = false; // a row occupies this identity's id
        std::optional<ShortcutApproval> approval; // valid, for this app and identity
    };
    explicit ShortcutApprovalStore(QDBusConnection bus, QObject *parent = nullptr);
    // Calls done exactly once, unless this object is destroyed first.
    void lookup(const QString &app, const QString &identity, std::function<void(Found)> done);
    // Best effort. A new row is written only while the table holds fewer than
    // kShortcutApprovalLimit rows; an existing row is replaced in place.
    void remember(const QString &app, const ShortcutApproval &approval, bool rowExists);
private:
    void set(const QString &app, const ShortcutApproval &approval);
    void call(const QString &method, const QVariantList &arguments,
              std::function<void(const QDBusMessage &)> reply);
    QDBusConnection m_bus;
};
}
