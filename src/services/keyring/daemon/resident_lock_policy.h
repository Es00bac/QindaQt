// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QObject>
#include <QDBusConnection>
#include <memory>
namespace qindaqt::keyring::service {
class SecretService;
class SessionDisplayBinding;
// QCore-only production composition of the native screen-lock DISCLOSURE gate.
// Borrows same-thread service and binding until destruction; both outlive it.
// The native lock port admits only binding's current unique owner/PID/ordinary-
// peer lineage. No display-env guess and no legacy lock quorum. It never locks a
// collection and observes no idle state (ADR-0467 "Never times out").
class ResidentLockPolicy final : public QObject {
    Q_OBJECT
public:
    ResidentLockPolicy(SecretService &,SessionDisplayBinding &,
                       QDBusConnection,QObject *parent=nullptr);
    ~ResidentLockPolicy() override;
private:
    class Private;
    std::unique_ptr<Private> d;
};
}
