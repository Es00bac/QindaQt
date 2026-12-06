// SPDX-License-Identifier: GPL-3.0-or-later

#include "keyringappletcomposition.h"

#include "keyring_applet_controller.h"
#include "secret_service_keyring_client.h"
#include "settingsroutelauncher.h"

#include "qindaqt/applet_host/capability_policy_loader.h"
#include "qindaqt/applet_host/host_selection.h"
#include "qindaqt/applet_runtime/builtin_applet_registry.h"
#include "qindaqt/applets/manifest_catalog.h"

#include <QtCore/QPointer>

namespace QindaQt::Shell
{
namespace
{

struct Grants {
    bool read = false;
    bool control = false;
};

Grants keyringGrants(const Applets::ManifestCatalog &catalog,
                     const AppletHost::CapabilityPolicy &policy)
{
    Grants out;
    const auto *manifest = catalog.findById(QStringLiteral("keyring"));
    if (manifest == nullptr) {
        return out;
    }
    const AppletHost::PackageIdentity package{
        manifest->id, AppletHost::PackageTrust::AuditedBuiltin};
    const auto host = AppletHost::HostSelector::select(*manifest, package);
    const auto registry = AppletRuntime::BuiltinAppletRegistry::firstParty();
    if (host.mode != AppletHost::HostMode::InProcessAuditedBuiltin
        || !registry.contains(manifest->entryPoint.value)) {
        return out;
    }
    const auto evaluated = policy.evaluate(*manifest, package);
    if (!evaluated.ok) {
        return out;
    }
    for (const auto &decision : evaluated.decisions) {
        if (!decision.granted()) {
            continue;
        }
        if (decision.capability == Applets::Capability::KeyringRead) {
            out.read = true;
        } else if (decision.capability == Applets::Capability::KeyringControl) {
            out.control = true;
        }
    }
    return out;
}

} // namespace

KeyringAppletComposition::KeyringAppletComposition(const Applets::ManifestCatalog &catalog,
                                                   const AppletHost::CapabilityPolicy &policy)
{
    const Grants grants = keyringGrants(catalog, policy);
    // AGENT-GUARD: a denied read grant constructs no client rather than an
    // unstarted one, so there is no bus watch to forget to stop. Control
    // without read is meaningless and is dropped by the controller.
    if (grants.read) {
        // AGENT-NOTE: the keyring service may start after the shell, or be
        // restarted. The client watches the service name's owner and re-reads
        // on every change, so nothing here reads the service once.
        m_client = std::make_unique<KeyringApplet::SecretServiceKeyringClient>(
            KeyringApplet::SecretServiceKeyringClient::sessionBusOptions());
    }
    m_access = std::make_unique<KeyringApplet::KeyringAppletController>(
        m_client.get(), grants.read, grants.control);
    if (m_client) {
        m_client->start();
    }
}

KeyringAppletComposition::~KeyringAppletComposition() = default;

KeyringApplet::KeyringAppletController *KeyringAppletComposition::access() const noexcept
{
    return m_access.get();
}

void KeyringAppletComposition::attachRoutes(SettingsRouteLauncher *launcher)
{
    if (!m_access || launcher == nullptr) {
        return;
    }
    // The Settings route id for the page titled "Passwords & Keys"
    // (src/apps/settings_center/settings_route_registry.cpp).
    m_access->setSettingsLaunch([guard = QPointer<SettingsRouteLauncher>(launcher)] {
        return guard && guard->openRoute(QStringLiteral("passwords-keys"));
    });
}

} // namespace QindaQt::Shell
