// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qindaqt/services/portal/idle_inhibition.h>
#include <qindaqt/services/power_client/idle_inhibitor_client.h>
namespace QindaQt::Services::Portal {
class PowerIdleInhibition::Private {
public:
    QindaQt::Power::IdleInhibitorClient client;
    Private(QindaQt::Power::PowerTransport &transport, std::function<bool()> admission)
        : client(transport, std::move(admission)) {}
};
PowerIdleInhibition::PowerIdleInhibition(QindaQt::Power::PowerTransport &transport,
    std::function<bool()> admission, QObject *parent)
    : IdleInhibition(parent), d(std::make_unique<Private>(transport, std::move(admission))) {
    connect(&d->client, &QindaQt::Power::IdleInhibitorClient::acquired,
            this, &IdleInhibition::acquired);
    connect(&d->client, &QindaQt::Power::IdleInhibitorClient::revoked,
            this, &IdleInhibition::unavailable);
}
PowerIdleInhibition::~PowerIdleInhibition() {
    disconnect(&d->client, nullptr, this, nullptr);
}
void PowerIdleInhibition::acquire(RequestToken token, const QString &app, const QString &reason) {
    d->client.acquire(token, app, reason);
}
void PowerIdleInhibition::cancel(RequestToken token) { d->client.cancel(token); }
void PowerIdleInhibition::revoke() { d->client.revoke(); }
} // namespace QindaQt::Services::Portal
