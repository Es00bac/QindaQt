// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "secret_service_operation.h"
#include "secret_service_status_reader.h"

#include <qindaqt/shell/keyring_applet/keyring_client.h>

#include <QtDBus/QDBusConnection>

#include <functional>
#include <memory>

namespace QindaQt::Shell::KeyringApplet {

// KeyringClient over the standard Secret Service on the session bus
// (docs/wiki/shell/keyring-applet.md, ADR-0467 "Top-bar indicator").
//
// Status comes from SecretServiceStatusReader on `statusBus` (the shell's own
// session-bus connection). Actions run as a SecretServiceOperation, one at a
// time.
//
// AGENT-CONTRACT: Unlock never runs on `statusBus`. It opens a connection of
// its own through `unlockConnection`, declares the reason and unlocks on it,
// and closes it when the request ends. The keyring daemon binds a declared
// reason to the declaring bus connection AND keeps it until that connection
// disconnects (ADR-0467), so declaring on the shell's long-lived connection
// would make every later keyring prompt raised by the shell or an app it
// launched say "You chose Unlock in the top bar". Lock needs no declaration
// and uses `statusBus`.
//
// AGENT-NOTE: `unlockConnection` is injected so a test can point it at a
// private bus; the production factory opens QDBusConnection::SessionBus.
class SecretServiceKeyringClient final : public KeyringClient
{
    Q_OBJECT
public:
    using ConnectionFactory = std::function<QDBusConnection(const QString &connectionName)>;

    struct Options final {
        QDBusConnection statusBus;
        ConnectionFactory unlockConnection;
        OperationTimeouts timeouts;
    };

    // Production options: the session bus for status and Lock, a fresh
    // session-bus connection per Unlock.
    [[nodiscard]] static Options sessionBusOptions();

    explicit SecretServiceKeyringClient(Options options, QObject *parent = nullptr);
    ~SecretServiceKeyringClient() override;

    // Subscribes and performs the first read. Call once, after construction.
    void start();

    [[nodiscard]] KeyringStatus status() const override { return m_reader.status(); }
    void refresh() override;
    void lockAll() override;
    void unlockDefault(const QString &reason) override;

private:
    void run(KeyringClient::Action action, const QDBusConnection &bus, const QString &reason,
             const QString &privateConnectionName);
    void endOperation(KeyringClient::Action action, KeyringClient::Outcome outcome);

    Options m_options;
    SecretServiceStatusReader m_reader;
    std::unique_ptr<SecretServiceOperation> m_operation;
    QString m_privateConnection;
    quint64 m_unlockSerial = 0;
};

} // namespace QindaQt::Shell::KeyringApplet
