// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/compositor/windowinventoryaccess.h"

#include <QJsonObject>

namespace QindaQt::Compositor {

WindowInventoryAccess::WindowInventoryAccess(bool developmentSession,
                                             ShellWindowCredentialSource &credentials,
                                             ShellPanelOwnerSource &panelOwner)
    : m_developmentSession(developmentSession)
    , m_credentials(credentials)
    , m_panelOwner(panelOwner)
{
}

bool WindowInventoryAccess::admits(const QString &callerUniqueName) const
{
    if (m_developmentSession) {
        return true;
    }
    // AGENT-GUARD: Mirror ShellWindowIdentityController::authorized(): a
    // missing or init-level panel PID must never match a caller whose
    // credentials also failed to resolve.
    const auto panelPid = m_panelOwner.shellPanelProcessId();
    if (!panelPid || *panelPid <= 1 || !callerUniqueName.startsWith(u':')) {
        return false;
    }
    const auto callerPid = m_credentials.processIdForUniqueName(callerUniqueName);
    return callerPid && *callerPid == *panelPid;
}

QJsonArray WindowInventoryAccess::peerView(const QJsonArray &windows)
{
    QJsonArray reduced;
    for (const auto &value : windows) {
        const QJsonObject window = value.toObject();
        if (!window.value(QStringLiteral("active")).toBool()) {
            continue;
        }
        reduced.append(QJsonObject{
            {QStringLiteral("applicationId"), window.value(QStringLiteral("applicationId")).toString()},
            {QStringLiteral("active"), true}});
        break;
    }
    return reduced;
}

} // namespace QindaQt::Compositor
