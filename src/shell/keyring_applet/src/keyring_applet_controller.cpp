// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_applet_controller.h"

#include <utility>

namespace QindaQt::Shell::KeyringApplet {

KeyringAppletController::KeyringAppletController(KeyringClient *client,
                                                 const bool keyringReadGranted,
                                                 const bool keyringControlGranted, QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_read(keyringReadGranted && client != nullptr)
    , m_control(m_read && keyringControlGranted)
{
    if (m_read) {
        Q_ASSERT(m_client->thread() == thread());
        connect(m_client, &KeyringClient::statusChanged, this,
                &KeyringAppletController::reproject);
        connect(m_client, &KeyringClient::actionFinished, this,
                &KeyringAppletController::onActionFinished);
    }
    reproject();
}

KeyringAppletController::~KeyringAppletController() = default;

QString KeyringAppletController::unlockReason()
{
    return QStringLiteral("You chose Unlock in the top bar.");
}

void KeyringAppletController::setSettingsLaunch(SettingsLaunch launch)
{
    const bool could = canOpenSettings();
    m_settingsLaunch = std::move(launch);
    if (could != canOpenSettings()) {
        Q_EMIT canOpenSettingsChanged();
    }
}

void KeyringAppletController::reproject()
{
    // AGENT-NOTE: a denied read grant leaves the status at its defaults
    // (service absent), which projects to Unavailable without ever reading
    // `m_client`.
    KeyringAppletModel next = projectKeyringApplet(m_read ? m_client->status() : KeyringStatus{});
    if (next == m_model) {
        return;
    }
    m_model = std::move(next);
    Q_EMIT modelChanged();
}

void KeyringAppletController::setBusy(const bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    Q_EMIT modelChanged();
}

void KeyringAppletController::lockNow()
{
    if (!canLock()) {
        return;
    }
    m_error.clear();
    // AGENT-GUARD: mark busy before calling. A client (or a fake) may report
    // actionFinished synchronously, and busy must not outlive that report.
    setBusy(true);
    m_client->lockAll();
}

void KeyringAppletController::unlock()
{
    if (!canUnlock()) {
        return;
    }
    m_error.clear();
    setBusy(true);
    m_client->unlockDefault(unlockReason());
}

void KeyringAppletController::onActionFinished(const KeyringClient::Action action,
                                               const KeyringClient::Outcome outcome)
{
    const QString previous = m_error;
    switch (outcome) {
    case KeyringClient::Outcome::Succeeded:
    case KeyringClient::Outcome::Dismissed:
        m_error.clear();
        break;
    case KeyringClient::Outcome::Failed:
    case KeyringClient::Outcome::TimedOut:
        m_error = action == KeyringClient::Action::Lock
            ? QStringLiteral("Could not lock your keyring.")
            : QStringLiteral("Could not unlock your keyring.");
        break;
    }
    if (m_busy) {
        setBusy(false);
    } else if (previous != m_error) {
        Q_EMIT modelChanged();
    }
    reproject();
}

void KeyringAppletController::openPasswordsAndKeys()
{
    if (m_settingsLaunch) {
        m_settingsLaunch();
    }
}

void KeyringAppletController::refresh()
{
    if (!m_read) {
        return;
    }
    if (!m_error.isEmpty() && !m_busy) {
        m_error.clear();
        Q_EMIT modelChanged();
    }
    m_client->refresh();
}

} // namespace QindaQt::Shell::KeyringApplet
