// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_route_composition.h"

#include <qindaqt/apps/settings_keyring/keyring_settings_model.h>
#include <qindaqt/apps/settings_keyring/sensitive_clipboard.h>
#include <qindaqt/services/keyring_client/qt_keyring_gateway.h>

#include <QDBusConnection>
#include <QUuid>

#include <memory>

namespace QindaQt::Apps::SettingsKeyring {
class KeyringRouteComposition::Private final {
public:
    Private()
        : connectionName(QStringLiteral("qindaqt-settings-keyring-%1")
                             .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)))
        , bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus,
                                            connectionName))
        , gateway(std::make_unique<Services::KeyringClient::QtKeyringGateway>(bus))
        , model(std::make_unique<KeyringSettingsModel>(*gateway))
        , clipboard(std::make_unique<SensitiveClipboard>())
    {
        QObject::connect(model.get(), &KeyringSettingsModel::copyRequested,
                         model.get(), [this](const std::shared_ptr<qindaqt::keyring::SecureBuffer> &bytes) {
            const bool copied = clipboard->copy(bytes);
            model->acknowledgeCopy(copied);
        });
        QObject::connect(model.get(), &KeyringSettingsModel::deactivated,
                         clipboard.get(), &SensitiveClipboard::clear);
        QObject::connect(gateway.get(), &Services::KeyringClient::KeyringGateway::authorityChanged,
                         clipboard.get(), &SensitiveClipboard::clear);
        QObject::connect(gateway.get(), &Services::KeyringClient::KeyringGateway::secretsInvalidated,
                         clipboard.get(), &SensitiveClipboard::clear);
    }

    ~Private()
    {
        // Teardown follows the borrowed-lifetime chain before disconnecting the
        // route-private bus; no other Settings route loses its transport.
        model->deactivate();
        gateway->cancel();
        clipboard->clear();
        model.reset();
        clipboard.reset();
        gateway.reset();
        QDBusConnection::disconnectFromBus(connectionName);
    }

    QString connectionName;
    QDBusConnection bus;
    std::unique_ptr<Services::KeyringClient::QtKeyringGateway> gateway;
    std::unique_ptr<KeyringSettingsModel> model;
    std::unique_ptr<SensitiveClipboard> clipboard;
};

KeyringRouteComposition::KeyringRouteComposition(QObject *parent)
    : QObject(parent), d(std::make_unique<Private>()) {}
KeyringRouteComposition::~KeyringRouteComposition() = default;
QObject *KeyringRouteComposition::model() const { return d->model.get(); }
} // namespace QindaQt::Apps::SettingsKeyring
