// SPDX-License-Identifier: GPL-3.0-or-later
#include "lock_policy.h"
namespace qindaqt::keyring::service {
namespace sl=QindaQt::Services::SessionLockState;
KeyringLockPolicy::KeyringLockPolicy(LockObservation &screen,QObject *parent)
    :QObject(parent),screen_(screen) {
    connect(&screen,&LockObservation::changed,this,&KeyringLockPolicy::changed);
}
QVariantMap KeyringLockPolicy::status() const {
    return {{"SettingsAvailable",true},{"ScreenLockAvailable",screen_.state()!=sl::LockState::Unknown},
        {"IdleAvailable",false},{"ScreenLocked",screen_.state()!=sl::LockState::Unlocked},
        {"LockOnScreenLock",false},{"LockAfterIdleMinutes",0}};
}
}
