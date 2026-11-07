// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qindaqt/compositor/shellpanelclientpolicy.h"

#include <QByteArray>
#include <QSet>

#include <unistd.h>

#include <utility>

namespace QindaQt::Compositor {

ShellPanelClientPolicy::ShellPanelClientPolicy(QString installedShellPath,
                                               bool developmentSession,
                                               ExecutableResolver resolver)
    : m_installedShellPath(std::move(installedShellPath))
    , m_developmentSession(developmentSession)
    , m_resolver(std::move(resolver))
{
}

bool ShellPanelClientPolicy::admits(qint64 processId) const
{
    if (processId <= 1) {
        return false;
    }
    if (m_developmentSession) {
        return true;
    }
    if (m_installedShellPath.isEmpty() || !m_resolver) {
        return false;
    }
    QString executable = m_resolver(processId);
    static const QString DeletedSuffix = QStringLiteral(" (deleted)");
    if (executable.endsWith(DeletedSuffix)) {
        executable.chop(DeletedSuffix.size());
    }
    return !executable.isEmpty()
        && (executable == m_installedShellPath
            || (!m_fixturePath.isEmpty() && executable == m_fixturePath));
}

std::optional<qint64> selectShellPanelOwner(const QList<ShellPanelCandidate> &candidates)
{
    QSet<qint64> owners;
    for (const ShellPanelCandidate &candidate : candidates) {
        if (!candidate.admitted) {
            continue;
        }
        if (candidate.processId <= 1) {
            return std::nullopt;
        }
        owners.insert(candidate.processId);
        if (owners.size() > 1) {
            return std::nullopt;
        }
    }
    return owners.size() == 1
        ? std::optional<qint64>(*owners.cbegin()) : std::nullopt;
}

QString ShellPanelClientPolicy::procExecutable(qint64 processId)
{
    if (processId <= 1) {
        return {};
    }
    const QByteArray link = "/proc/" + QByteArray::number(processId) + "/exe";
    QByteArray target(4096, Qt::Uninitialized);
    const ssize_t length = ::readlink(link.constData(), target.data(),
                                      static_cast<size_t>(target.size()));
    if (length <= 0 || length >= target.size()) {
        return {};
    }
    target.truncate(length);
    return QString::fromLocal8Bit(target);
}

} // namespace QindaQt::Compositor
