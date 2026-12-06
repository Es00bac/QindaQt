// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <qindaqt/shell/keyring_applet/keyring_client.h>

#include <QtCore/QObject>
#include <QtCore/QTimer>
#include <QtDBus/QDBusConnection>
#include <QtDBus/QDBusObjectPath>
#include <QtDBus/QDBusVariant>

namespace QindaQt::Shell::KeyringApplet {

struct OperationTimeouts final {
    // Every individual D-Bus call.
    int callMs = 5000;
    // How long the owner may take over a password prompt before the request
    // is dismissed. The prompt is a window the owner types into, so this is
    // minutes, not seconds.
    int promptMs = 5 * 60 * 1000;
};

// One Lock or Unlock request against the standard Secret Service
// (docs/wiki/shell/keyring-applet.md). Created, started once, and discarded
// by SecretServiceKeyringClient after `finished`.
//
//   Lock:    Service.Collections -> Service.Lock(all) -> [Prompt]
//   Unlock:  Keyring1.DeclareReason(reason)  (failure ignored)
//            -> Service.ReadAlias("default") -> Service.Unlock([default])
//            -> [Prompt("") and wait for Completed]
//
// AGENT-CONTRACT: every call is asynchronous with a timeout, so the GUI
// thread never waits on the keyring. `bus` is the connection all calls and
// the Completed subscription use; for Unlock the owner passes a connection
// that nothing else uses (see SecretServiceKeyringClient), because the
// daemon binds a declared reason to the declaring connection.
//
// AGENT-GUARD: DeclareReason must be sent and answered before Unlock, on
// the same connection. The daemon reads the declaration when it admits the
// Unlock request; sending them back-to-back without waiting would let a
// slow DeclareReason lose the race and the prompt would say "no reason".
class SecretServiceOperation final : public QObject
{
    Q_OBJECT
public:
    SecretServiceOperation(const QDBusConnection &bus, KeyringClient::Action action,
                           QString reason, OperationTimeouts timeouts, QObject *parent = nullptr);
    ~SecretServiceOperation() override;

    void start();

Q_SIGNALS:
    // Emitted exactly once.
    void finished(KeyringClient::Outcome outcome);

private Q_SLOTS:
    void onPromptCompleted(bool dismissed, const QDBusVariant &result);

private:
    void declareReason();
    void readDefaultCollection();
    void callUnlock(const QDBusObjectPath &collection);
    void readCollections();
    void callLock(const QList<QDBusObjectPath> &collections);
    void handleLockOrUnlockReply(const QDBusMessage &reply);
    void runPrompt(const QString &promptPath);
    void onPromptTimeout();
    void finish(KeyringClient::Outcome outcome);

    QDBusConnection m_bus;
    KeyringClient::Action m_action;
    QString m_reason;
    OperationTimeouts m_timeouts;
    QTimer m_promptTimer;
    QString m_promptPath;
    bool m_finished = false;
};

} // namespace QindaQt::Shell::KeyringApplet
