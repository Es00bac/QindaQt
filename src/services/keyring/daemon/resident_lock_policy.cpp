// SPDX-License-Identifier: GPL-3.0-or-later
#include "resident_lock_policy.h"
#include "lock_policy.h"
#include "session_display_binding.h"
#include "secret_service.h"
#include <qindaqt/services/session_lock_state/qt_native_lock_transport.h>
#include <qindaqt/services/session_lock_state/native_lock_state_monitor.h>
namespace qindaqt::keyring::service {
namespace sl=QindaQt::Services::SessionLockState;
namespace {
class NativeScreenObservation final : public LockObservation {
public:
    NativeScreenObservation(SessionDisplayBinding &display,QDBusConnection bus)
        :transport(std::move(bus)),monitor(transport,[&display](const QString &owner,quint64 pid){
            return !display.basename().isEmpty() && display.live()
                && owner==display.compositorOwner() && pid==display.compositorPid();
        }) {
        connect(&monitor,&sl::NativeLockStateMonitor::stateChanged,this,[this]{emit changed();});
        connect(&display,&SessionDisplayBinding::attached,this,[this]{monitor.stop();(void)monitor.start();});
        connect(&display,&SessionDisplayBinding::revoked,this,[this]{monitor.stop();emit changed();});
        if(!display.basename().isEmpty()) (void)monitor.start();
    }
    sl::LockState state() const override{return monitor.state();}
private:
    sl::QtNativeLockTransport transport;
    sl::NativeLockStateMonitor monitor;
};
}
// AGENT-NOTE (ADR-0467): this composition only observes the native screen lock
// for the disclosure gate. There is no Settings1 client, no idle observation and
// no code path that locks a collection. Do not add one; the owner asked for a
// keyring that stays unlocked until it is locked by hand.
class ResidentLockPolicy::Private {
public:
    Private(SecretService &service,SessionDisplayBinding &display,QDBusConnection bus)
        :screen(display,std::move(bus)),policy(screen) {
        service.observeLockPolicy(&policy);
    }
    NativeScreenObservation screen;
    KeyringLockPolicy policy;
};
ResidentLockPolicy::ResidentLockPolicy(SecretService &service,SessionDisplayBinding &display,
    QDBusConnection bus,QObject *parent)
    :QObject(parent),d(std::make_unique<Private>(service,display,std::move(bus))) {}
ResidentLockPolicy::~ResidentLockPolicy()=default;
}
