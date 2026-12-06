// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <qindaqt/shell/keyring_applet/keyring_client.h>

#include <QtCore/QStringList>

namespace QindaQt::Shell::KeyringApplet::TestSupport
{

inline KeyringStatus unavailable() { return {}; }
inline KeyringStatus unknown()
{
    KeyringStatus s;
    s.serviceAvailable = true;
    return s;
}
inline KeyringStatus noDefault()
{
    KeyringStatus s = unknown();
    s.known = true;
    return s;
}
inline KeyringStatus locked()
{
    KeyringStatus s = noDefault();
    s.hasDefault = true;
    s.locked = true;
    return s;
}
inline KeyringStatus unlocked()
{
    KeyringStatus s = locked();
    s.locked = false;
    return s;
}

// Deterministic KeyringClient. Every call is recorded in `calls` in order.
// With `autoFinish` (the default) an action reports `nextOutcome` before the
// call returns, the harshest ordering for a controller; clear it to finish an
// action later with finish().
class FakeKeyringClient final : public KeyringClient
{
    Q_OBJECT
public:
    [[nodiscard]] KeyringStatus status() const override { return current; }
    void refresh() override { calls.append(QStringLiteral("refresh")); }
    void lockAll() override
    {
        calls.append(QStringLiteral("lock"));
        if (autoFinish) {
            Q_EMIT actionFinished(Action::Lock, nextOutcome);
        }
    }
    void unlockDefault(const QString &reason) override
    {
        calls.append(QStringLiteral("unlock:") + reason);
        if (autoFinish) {
            Q_EMIT actionFinished(Action::Unlock, nextOutcome);
        }
    }

    void setStatus(const KeyringStatus &status)
    {
        current = status;
        Q_EMIT statusChanged();
    }
    void finish(const Action action, const Outcome outcome)
    {
        Q_EMIT actionFinished(action, outcome);
    }

    KeyringStatus current;
    QStringList calls;
    bool autoFinish = true;
    Outcome nextOutcome = Outcome::Succeeded;
};

} // namespace QindaQt::Shell::KeyringApplet::TestSupport
