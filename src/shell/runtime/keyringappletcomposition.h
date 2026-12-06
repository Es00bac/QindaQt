// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <memory>

namespace QindaQt::Applets {
class ManifestCatalog;
}

namespace QindaQt::AppletHost {
class CapabilityPolicy;
}

namespace QindaQt::Shell::KeyringApplet {
class KeyringAppletController;
class SecretServiceKeyringClient;
}

namespace QindaQt::Shell {
class SettingsRouteLauncher;

// Shell-private ownership boundary for the Secret Service client and the
// Keyring applet facade (ADR-0467 "Top-bar indicator",
// docs/wiki/shell/keyring-applet.md). The audited manifest/registry/policy
// gates are evaluated once. A denied `keyring.read` grant constructs no
// client at all (Firewall and Link precedent): the controller then presents
// permanently as Unavailable and never touches the bus. `keyring.control` is
// evaluated separately.
class KeyringAppletComposition final
{
public:
    KeyringAppletComposition(const Applets::ManifestCatalog &catalog,
                             const AppletHost::CapabilityPolicy &policy);
    ~KeyringAppletComposition();

    KeyringAppletComposition(const KeyringAppletComposition &) = delete;
    KeyringAppletComposition &operator=(const KeyringAppletComposition &) = delete;

    [[nodiscard]] KeyringApplet::KeyringAppletController *access() const noexcept;

    // Wires "Open Passwords & Keys" to the Settings route. The launcher is
    // borrowed through a guarded pointer, so it may be destroyed first.
    void attachRoutes(SettingsRouteLauncher *launcher);

private:
    // AGENT-CONTRACT: reverse member destruction is controller -> client, so
    // the controller never outlives the client it borrows.
    std::unique_ptr<KeyringApplet::SecretServiceKeyringClient> m_client;
    std::unique_ptr<KeyringApplet::KeyringAppletController> m_access;
};

} // namespace QindaQt::Shell
