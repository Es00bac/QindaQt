// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <qindaqt/shell/keyring_applet/keyring_applet_types.h>

#include <QtCore/QObject>
#include <QtCore/QString>

namespace QindaQt::Shell::KeyringApplet {

// The narrow seam between the applet controller and whatever talks to the
// keyring (docs/wiki/shell/keyring-applet.md). The shipped implementation is
// SecretServiceKeyringClient over the standard Secret Service; tests use a
// fake. The controller sees nothing else: no D-Bus types, no object paths, no
// secret material.
//
// AGENT-CONTRACT:
// - Threading: every method and signal belongs to the owner's thread (the GUI
//   thread in the shell). No method blocks; every action is asynchronous and
//   reports exactly one actionFinished().
// - Ownership: the client outlives any controller that borrows it.
// - Errors: a failed read leaves status().known false; a failed action is an
//   Outcome, never an exception and never a silent drop.
class KeyringClient : public QObject
{
    Q_OBJECT
public:
    enum class Action { Lock, Unlock };
    Q_ENUM(Action)
    // Dismissed: the owner cancelled the unlock prompt. Not an error.
    enum class Outcome { Succeeded, Dismissed, Failed, TimedOut };
    Q_ENUM(Outcome)

    using QObject::QObject;
    ~KeyringClient() override;

    [[nodiscard]] virtual KeyringStatus status() const = 0;

    // Re-reads the status. Idempotent and cheap; never activates a stopped
    // keyring service.
    virtual void refresh() = 0;
    // Locks every collection.
    virtual void lockAll() = 0;
    // Unlocks the default collection, first declaring `reason` (one English
    // sentence, ADR-0467 "Declared reasons") so the prompt can say why.
    virtual void unlockDefault(const QString &reason) = 0;

Q_SIGNALS:
    void statusChanged();
    void actionFinished(KeyringClient::Action action, KeyringClient::Outcome outcome);
};

} // namespace QindaQt::Shell::KeyringApplet
