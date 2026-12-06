// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <qindaqt/shell/keyring_applet/keyring_applet_presentation.h>
#include <qindaqt/shell/keyring_applet/keyring_client.h>

#include <QtCore/QObject>

#include <functional>

namespace QindaQt::Shell::KeyringApplet {

// Shell-private adapter from a KeyringClient to bounded QML values
// (docs/wiki/shell/keyring-applet.md, ADR-0467 "Top-bar indicator"). Borrows a
// same-thread client owned by shell composition; the client must outlive it.
//
// AGENT-CONTRACT: `keyringReadGranted` false means `client` may be null
// (composition constructs no client at all) and the controller presents
// permanently as Unavailable without touching it. `keyringControlGranted`
// false keeps the read view but makes Lock and Unlock no-ops (canLock and
// canUnlock stay false). Opening Passwords & Keys needs neither: it is only
// a launcher seam and discloses nothing.
//
// AGENT-GUARD: the unlock reason is a fixed constant, never text taken from
// QML or the user. The daemon shows it as the requester's own words next to
// the prompt (ADR-0467 "Declared reasons"), so a variable here would be a
// spoofing channel for anything that could reach this QObject.
class KeyringAppletController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY modelChanged)
    Q_PROPERTY(QString tooltip READ tooltip NOTIFY modelChanged)
    Q_PROPERTY(QString stateText READ stateText NOTIFY modelChanged)
    Q_PROPERTY(QString iconName READ iconName NOTIFY modelChanged)
    Q_PROPERTY(QString iconColorRole READ iconColorRole NOTIFY modelChanged)
    Q_PROPERTY(bool canLock READ canLock NOTIFY modelChanged)
    Q_PROPERTY(bool canUnlock READ canUnlock NOTIFY modelChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY modelChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY modelChanged)
    Q_PROPERTY(bool canOpenSettings READ canOpenSettings NOTIFY canOpenSettingsChanged)

public:
    using SettingsLaunch = std::function<bool()>;

    KeyringAppletController(KeyringClient *client, bool keyringReadGranted,
                            bool keyringControlGranted, QObject *parent = nullptr);
    ~KeyringAppletController() override;

    // The sentence declared before every Unlock started from the top bar.
    [[nodiscard]] static QString unlockReason();

    [[nodiscard]] QString state() const { return toString(m_model.state); }
    [[nodiscard]] QString tooltip() const { return m_model.tooltip; }
    [[nodiscard]] QString stateText() const { return m_model.stateText; }
    [[nodiscard]] QString iconName() const { return m_model.iconName; }
    [[nodiscard]] QString iconColorRole() const { return m_model.iconColorRole; }
    [[nodiscard]] bool canLock() const noexcept { return m_control && !m_busy && m_model.canLock; }
    [[nodiscard]] bool canUnlock() const noexcept
    {
        return m_control && !m_busy && m_model.canUnlock;
    }
    [[nodiscard]] bool busy() const noexcept { return m_busy; }
    [[nodiscard]] QString errorText() const { return m_error; }
    [[nodiscard]] bool canOpenSettings() const noexcept { return static_cast<bool>(m_settingsLaunch); }
    [[nodiscard]] const KeyringAppletModel &model() const noexcept { return m_model; }

    // Composition seam: opens the Settings "Passwords & Keys" route.
    void setSettingsLaunch(SettingsLaunch launch);

    Q_INVOKABLE void lockNow();
    Q_INVOKABLE void unlock();
    Q_INVOKABLE void openPasswordsAndKeys();
    // Re-reads the keyring state; the popup calls this when it opens so a
    // missed signal can never leave a stale padlock on screen.
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void modelChanged();
    void canOpenSettingsChanged();

private:
    void reproject();
    void onActionFinished(KeyringClient::Action action, KeyringClient::Outcome outcome);
    void setBusy(bool busy);

    KeyringClient *m_client = nullptr;
    bool m_read = false;
    bool m_control = false;
    bool m_busy = false;
    QString m_error;
    KeyringAppletModel m_model;
    SettingsLaunch m_settingsLaunch;
};

} // namespace QindaQt::Shell::KeyringApplet
