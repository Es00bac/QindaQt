// SPDX-License-Identifier: GPL-3.0-or-later
#include <qindaqt/shell/keyring_applet/keyring_applet_presentation.h>

namespace QindaQt::Shell::KeyringApplet {

QString toString(const AppletState state)
{
    switch (state) {
    case AppletState::Unavailable:
        return QStringLiteral("unavailable");
    case AppletState::Unknown:
        return QStringLiteral("unknown");
    case AppletState::NoKeyring:
        return QStringLiteral("none");
    case AppletState::Locked:
        return QStringLiteral("locked");
    case AppletState::Unlocked:
        return QStringLiteral("unlocked");
    }
    return QStringLiteral("unavailable");
}

namespace {

constexpr auto kLockedIcon = "object-locked-symbolic";
constexpr auto kUnlockedIcon = "object-unlocked-symbolic";

KeyringAppletModel neutral(const AppletState state, const QString &tooltip,
                           const QString &text, const char *icon)
{
    KeyringAppletModel model;
    model.state = state;
    model.tooltip = tooltip;
    model.stateText = text;
    model.iconName = QLatin1String(icon);
    model.iconColorRole = QStringLiteral("muted");
    return model;
}

} // namespace

KeyringAppletModel projectKeyringApplet(const KeyringStatus &status)
{
    // AGENT-GUARD: test the guards in this order. `locked` is only
    // meaningful once the default collection is known to exist, and a status
    // read is only meaningful while the service has an owner; reading a field
    // past a false guard would show "unlocked" for a keyring nobody can reach.
    if (!status.serviceAvailable) {
        return neutral(AppletState::Unavailable, QStringLiteral("Keyring service unavailable"),
                       QStringLiteral("The keyring service is not available right now, so there "
                                      "is nothing to lock or unlock."),
                       kLockedIcon);
    }
    if (!status.known) {
        return neutral(AppletState::Unknown, QStringLiteral("Keyring status unknown"),
                       QStringLiteral("The keyring has not said whether it is locked or unlocked."),
                       kLockedIcon);
    }
    if (!status.hasDefault) {
        return neutral(AppletState::NoKeyring, QStringLiteral("No keyring yet"),
                       QStringLiteral("You do not have a keyring yet. One is created the first "
                                      "time an app saves a password."),
                       kUnlockedIcon);
    }
    KeyringAppletModel model;
    model.canLock = !status.locked;
    model.canUnlock = status.locked;
    model.state = status.locked ? AppletState::Locked : AppletState::Unlocked;
    model.iconName = QLatin1String(status.locked ? kLockedIcon : kUnlockedIcon);
    model.iconColorRole = QLatin1String(status.locked ? "warning" : "success");
    if (status.locked) {
        model.tooltip = QStringLiteral("Keyring locked");
        model.stateText = QStringLiteral(
            "Your keyring is locked. Apps that need saved passwords will ask you to unlock it.");
    } else {
        model.tooltip = QStringLiteral("Keyring unlocked");
        model.stateText = QStringLiteral(
            "Your keyring is unlocked. It stays unlocked until you lock it.");
    }
    return model;
}

} // namespace QindaQt::Shell::KeyringApplet
