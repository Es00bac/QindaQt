// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service.h"
namespace qindaqt::keyring::service {
// org.qindaqt.Keyring1.DeclareReason(s) -> b. handleMessage has already
// admitted only same-UID callers. The declaration binds to the caller's
// process as read from /proc now, so a later PID reuse cannot inherit it.
bool SecretService::reasonMethod(const QDBusMessage &m) {
    if (m.member() != "DeclareReason" || m.signature() != "s") return false;
    const auto declarer = identifyBusProcess(bus_, m.service());
    reply(m, {reasons_.declare(m.service(), declarer, m.arguments().value(0).toString())});
    return true;
}
}
