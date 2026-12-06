// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service_keyring_client.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QTimer>
#include <QtCore/QUuid>

#include <utility>

namespace QindaQt::Shell::KeyringApplet {

SecretServiceKeyringClient::Options SecretServiceKeyringClient::sessionBusOptions()
{
    Options options{QDBusConnection::sessionBus(),
                    [](const QString &name) {
                        return QDBusConnection::connectToBus(QDBusConnection::SessionBus, name);
                    },
                    OperationTimeouts{}};
    return options;
}

SecretServiceKeyringClient::SecretServiceKeyringClient(Options options, QObject *parent)
    : KeyringClient(parent)
    , m_options(std::move(options))
    , m_reader(m_options.statusBus, m_options.timeouts.callMs)
{
    connect(&m_reader, &SecretServiceStatusReader::statusChanged, this,
            &KeyringClient::statusChanged);
}

SecretServiceKeyringClient::~SecretServiceKeyringClient()
{
    // Drop the in-flight request first so its private connection is closed
    // before the status reader and the shared bus handle go away.
    m_operation.reset();
    if (!m_privateConnection.isEmpty()) {
        QDBusConnection::disconnectFromBus(m_privateConnection);
    }
}

void SecretServiceKeyringClient::start()
{
    m_reader.start();
}

void SecretServiceKeyringClient::refresh()
{
    m_reader.refresh();
}

void SecretServiceKeyringClient::lockAll()
{
    run(Action::Lock, m_options.statusBus, QString(), QString());
}

void SecretServiceKeyringClient::unlockDefault(const QString &reason)
{
    if (m_operation) {
        // One request at a time; the controller's busy flag normally prevents
        // this, and a caller that races it still gets exactly one report.
        QTimer::singleShot(0, this, [this] { Q_EMIT actionFinished(Action::Unlock, Outcome::Failed); });
        return;
    }
    // AGENT-GUARD: a connection used for nothing else; see the class comment.
    const QString name = QStringLiteral("qindaqt-shell-keyring-unlock-%1-%2")
                             .arg(++m_unlockSerial)
                             .arg(QUuid::createUuid().toString(QUuid::Id128));
    const QDBusConnection bus = m_options.unlockConnection
        ? m_options.unlockConnection(name)
        : QDBusConnection(QStringLiteral("qindaqt-keyring-unlock-unavailable"));
    run(Action::Unlock, bus, reason, name);
}

void SecretServiceKeyringClient::run(const Action action, const QDBusConnection &bus,
                                     const QString &reason, const QString &privateConnectionName)
{
    if (m_operation) {
        QTimer::singleShot(0, this, [this, action] { Q_EMIT actionFinished(action, Outcome::Failed); });
        return;
    }
    m_privateConnection = privateConnectionName;
    m_operation = std::make_unique<SecretServiceOperation>(bus, action, reason,
                                                            m_options.timeouts);
    connect(m_operation.get(), &SecretServiceOperation::finished, this,
            [this, action](const Outcome outcome) {
                // Delete the operation outside its own signal emission.
                QTimer::singleShot(0, this, [this, action, outcome] { endOperation(action, outcome); });
            });
    m_operation->start();
}

void SecretServiceKeyringClient::endOperation(const Action action, const Outcome outcome)
{
    // AGENT-GUARD: destroy the operation (and with it every pending call and
    // the Completed subscription) before closing the connection under it.
    m_operation.reset();
    if (!m_privateConnection.isEmpty()) {
        QDBusConnection::disconnectFromBus(m_privateConnection);
        m_privateConnection.clear();
    }
    // The state changed (or the request was refused); re-read rather than
    // trust the signals alone.
    m_reader.refresh();
    Q_EMIT actionFinished(action, outcome);
}

} // namespace QindaQt::Shell::KeyringApplet
