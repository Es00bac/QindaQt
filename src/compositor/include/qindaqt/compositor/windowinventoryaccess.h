// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include "qindaqt/compositor/shellwindowactions.h"

#include <QString>

namespace QindaQt::Compositor {

// Admission policy for the public Compositor1.Windows() inventory (ADR-0452).
//
// AGENT-CONTRACT: Windows() publishes captions, resource classes, geometry,
// active state and container ids. ADR-0073 rejected exposing that to every
// session-bus peer, so a D-Bus caller is admitted only when (a) the launcher
// created an isolated development/test session (the same gate as the Compositor1
// mutators, which the nested harness and probes rely on), or (b) the bus
// daemon's credentials put the caller in the process that owns the production
// shell panels (the same authority CompositorShell1 uses). Any other peer, an
// unresolvable credential, or a missing panel owner is denied: fail closed.
//
// Borrows both sources; they must outlive this object. Compositor thread only.
class WindowInventoryAccess final
{
public:
    WindowInventoryAccess(bool developmentSession,
                          ShellWindowCredentialSource &credentials,
                          ShellPanelOwnerSource &panelOwner);

    // callerUniqueName is the sender's bus-assigned unique name (":1.N"),
    // never a caller-supplied value.
    [[nodiscard]] bool admits(const QString &callerUniqueName) const;

private:
    bool m_developmentSession;
    ShellWindowCredentialSource &m_credentials;
    ShellPanelOwnerSource &m_panelOwner;
};

} // namespace QindaQt::Compositor
