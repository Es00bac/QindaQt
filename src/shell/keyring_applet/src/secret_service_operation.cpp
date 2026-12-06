// SPDX-License-Identifier: GPL-3.0-or-later
#include "secret_service_operation.h"

#include "secret_service_wire.h"

#include <QtDBus/QDBusArgument>

#include <utility>

namespace QindaQt::Shell::KeyringApplet {

namespace Wire = SecretServiceWire;
using Outcome = KeyringClient::Outcome;

SecretServiceOperation::SecretServiceOperation(const QDBusConnection &bus,
                                               const KeyringClient::Action action, QString reason,
                                               const OperationTimeouts timeouts, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
    , m_action(action)
    , m_reason(std::move(reason))
    , m_timeouts(timeouts)
{
    Wire::registerWireTypes();
    m_promptTimer.setSingleShot(true);
    connect(&m_promptTimer, &QTimer::timeout, this, &SecretServiceOperation::onPromptTimeout);
}

SecretServiceOperation::~SecretServiceOperation() = default;

void SecretServiceOperation::start()
{
    if (!m_bus.isConnected()) {
        // Deferred so the owner has returned from lockAll()/unlockDefault()
        // before it sees `finished` (it deletes this object from the slot).
        QTimer::singleShot(0, this, [this] { finish(Outcome::Failed); });
        return;
    }
    if (m_action == KeyringClient::Action::Unlock) {
        declareReason();
    } else {
        readCollections();
    }
}

void SecretServiceOperation::declareReason()
{
    // AGENT-NOTE: org.qindaqt.Keyring1.DeclareReason is being added to the
    // daemon alongside this applet (ADR-0467). Until it lands the call fails
    // with UnknownMethod; the unlock still works and the prompt simply says no
    // reason was given. Any reply, success or error, moves the sequence on.
    Wire::callAsync(
        m_bus,
        Wire::serviceCall(QString(Wire::RootPath), QString(Wire::NativeInterface),
                          QStringLiteral("DeclareReason"), {m_reason}),
        m_timeouts.callMs, this, [this](const QDBusMessage &) { readDefaultCollection(); });
}

void SecretServiceOperation::readDefaultCollection()
{
    Wire::callAsync(
        m_bus,
        Wire::serviceCall(QString(Wire::RootPath), QString(Wire::ServiceInterface),
                          QStringLiteral("ReadAlias"), {QStringLiteral("default")}),
        m_timeouts.callMs, this, [this](const QDBusMessage &reply) {
            const QDBusObjectPath path = Wire::pathArgument(reply, 0);
            if (!Wire::isOk(reply) || path.path().isEmpty() || path.path() == Wire::NoObject) {
                finish(Outcome::Failed); // nothing to unlock
                return;
            }
            callUnlock(path);
        });
}

void SecretServiceOperation::callUnlock(const QDBusObjectPath &collection)
{
    Wire::callAsync(
        m_bus,
        Wire::serviceCall(QString(Wire::RootPath), QString(Wire::ServiceInterface),
                          QStringLiteral("Unlock"),
                          {QVariant::fromValue(QList<QDBusObjectPath>{collection})}),
        m_timeouts.callMs, this,
        [this](const QDBusMessage &reply) { handleLockOrUnlockReply(reply); });
}

void SecretServiceOperation::readCollections()
{
    Wire::callAsync(
        m_bus,
        Wire::serviceCall(QString(Wire::RootPath), QString(Wire::PropertiesInterface),
                          QStringLiteral("Get"),
                          {QString(Wire::ServiceInterface), QStringLiteral("Collections")}),
        m_timeouts.callMs, this, [this](const QDBusMessage &reply) {
            if (!Wire::isOk(reply)) {
                finish(Outcome::Failed);
                return;
            }
            const QVariant value = Wire::propertyValue(reply);
            QList<QDBusObjectPath> collections;
            if (value.canConvert<QDBusArgument>()) {
                collections = qdbus_cast<QList<QDBusObjectPath>>(value.value<QDBusArgument>());
            } else {
                collections = value.value<QList<QDBusObjectPath>>();
            }
            callLock(collections);
        });
}

void SecretServiceOperation::callLock(const QList<QDBusObjectPath> &collections)
{
    if (collections.isEmpty()) {
        finish(Outcome::Succeeded); // nothing exists, so nothing is unlocked
        return;
    }
    Wire::callAsync(m_bus,
                    Wire::serviceCall(QString(Wire::RootPath), QString(Wire::ServiceInterface),
                                      QStringLiteral("Lock"),
                                      {QVariant::fromValue(collections)}),
                    m_timeouts.callMs, this,
                    [this](const QDBusMessage &reply) { handleLockOrUnlockReply(reply); });
}

void SecretServiceOperation::handleLockOrUnlockReply(const QDBusMessage &reply)
{
    if (!Wire::isOk(reply)) {
        finish(Outcome::Failed);
        return;
    }
    // Both replies are (ao changed, o prompt); the prompt is the second value.
    const QString prompt = Wire::pathArgument(reply, 1).path();
    if (prompt.isEmpty() || prompt == Wire::NoObject) {
        finish(Outcome::Succeeded);
        return;
    }
    runPrompt(prompt);
}

void SecretServiceOperation::runPrompt(const QString &promptPath)
{
    m_promptPath = promptPath;
    // AGENT-GUARD: subscribe to Completed before calling Prompt. A prompt that
    // is already satisfied can complete before the Prompt reply reaches us, and
    // a late subscription would then wait for a signal that never comes.
    m_bus.connect(QString(Wire::ServiceName), promptPath, QString(Wire::PromptInterface),
                  QStringLiteral("Completed"), this,
                  SLOT(onPromptCompleted(bool,QDBusVariant)));
    m_promptTimer.start(m_timeouts.promptMs);
    Wire::callAsync(m_bus,
                    Wire::serviceCall(promptPath, QString(Wire::PromptInterface),
                                      QStringLiteral("Prompt"), {QString()}),
                    m_timeouts.callMs, this, [this](const QDBusMessage &reply) {
                        if (!Wire::isOk(reply)) {
                            finish(Outcome::Failed);
                        }
                    });
}

void SecretServiceOperation::onPromptCompleted(const bool dismissed, const QDBusVariant &)
{
    finish(dismissed ? Outcome::Dismissed : Outcome::Succeeded);
}

void SecretServiceOperation::onPromptTimeout()
{
    if (m_finished || m_promptPath.isEmpty()) {
        return;
    }
    // Close the window the owner never answered, then report the timeout.
    QDBusMessage dismiss = Wire::serviceCall(m_promptPath, QString(Wire::PromptInterface),
                                             QStringLiteral("Dismiss"));
    m_bus.asyncCall(dismiss, m_timeouts.callMs);
    finish(Outcome::TimedOut);
}

void SecretServiceOperation::finish(const Outcome outcome)
{
    if (m_finished) {
        return;
    }
    m_finished = true;
    m_promptTimer.stop();
    if (!m_promptPath.isEmpty()) {
        m_bus.disconnect(QString(Wire::ServiceName), m_promptPath, QString(Wire::PromptInterface),
                         QStringLiteral("Completed"), this,
                         SLOT(onPromptCompleted(bool,QDBusVariant)));
    }
    Q_EMIT finished(outcome);
}

} // namespace QindaQt::Shell::KeyringApplet
