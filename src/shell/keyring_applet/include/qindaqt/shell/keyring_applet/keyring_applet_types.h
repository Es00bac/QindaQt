// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QtCore/QString>

namespace QindaQt::Shell::KeyringApplet {

// The closed set of presentation states (docs/wiki/shell/keyring-applet.md,
// ADR-0467 "Top-bar indicator"). Every KeyringStatus lands in exactly one of
// these; there is no "unhandled" bucket and no state that shows a secret.
enum class AppletState {
    // The keyring service has no owner on the bus. Neutral, actions disabled.
    Unavailable,
    // The service is on the bus but has not (yet) said what the default
    // collection's state is, or the last read failed.
    Unknown,
    // The service answers, but there is no `default` collection to lock.
    NoKeyring,
    Locked,
    Unlocked,
};

[[nodiscard]] QString toString(AppletState state);

// What a KeyringClient can truthfully report about the default collection.
// AGENT-CONTRACT: `locked` is meaningful only when `known && hasDefault`;
// `hasDefault` only when `known`; `known` only when `serviceAvailable`. The
// presentation never reads a field whose guard is false, so a client may
// leave the guarded fields at their defaults.
struct KeyringStatus final {
    bool serviceAvailable = false;
    bool known = false;
    bool hasDefault = false;
    bool locked = false;

    friend bool operator==(const KeyringStatus &, const KeyringStatus &) = default;
};

struct KeyringAppletModel final {
    AppletState state = AppletState::Unavailable;
    // Panel tooltip, e.g. "Keyring unlocked".
    QString tooltip;
    // One sentence of state for the popup.
    QString stateText;
    // Themed glyph name (ships in the QindaQt icon theme, status group).
    QString iconName;
    // Closed theme-role vocabulary QML maps to QindaTK tokens
    // ("muted" | "success" | "warning"); never a literal colour.
    QString iconColorRole;
    // State-only affordances; the controller additionally applies the
    // `keyring.control` grant and the in-flight flag.
    bool canLock = false;
    bool canUnlock = false;

    friend bool operator==(const KeyringAppletModel &, const KeyringAppletModel &) = default;
};

} // namespace QindaQt::Shell::KeyringApplet
