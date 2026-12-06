// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <qindaqt/services/session_lock_state/session_lock_state.h>
#include <QObject>
#include <QVariantMap>
namespace qindaqt::keyring::service {
class LockObservation : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual QindaQt::Services::SessionLockState::LockState state() const=0;
Q_SIGNALS:
    void changed();
};
// AGENT-NOTE (ADR-0467 "Never times out"): the daemon NEVER locks a collection by
// itself. Earlier versions locked everything on screen lock or idle according to
// keyring.lockOnScreenLock / keyring.lockAfterIdleMinutes; both settings are
// retired and any stored value is ignored. What remains is the independent
// native screen-lock DISCLOSURE gate: Settings reveal/copy and portal secrets are
// refused while the screen is locked or its state is unknown. The class keeps its
// historical name so the Keyring1 GetPolicyState/PolicyStateChanged consumers
// (client gateway, secret portal) stay wire compatible.
//
// One thread. The observation outlives this policy.
class KeyringLockPolicy final : public QObject {
    Q_OBJECT
public:
    explicit KeyringLockPolicy(LockObservation &screen,QObject *parent=nullptr);
    // AGENT-CONTRACT: exactly six keys, the Keyring1 policy wire shape. Settings1 is no
    // longer consulted (SettingsAvailable stays true), idle is no longer observed
    // (IdleAvailable false), and LockOnScreenLock false / LockAfterIdleMinutes 0 always.
    QVariantMap status() const;
Q_SIGNALS:
    void changed();
private:
    LockObservation &screen_;
};
}
