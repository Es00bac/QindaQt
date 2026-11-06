// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "shellvisibilitywindowadmission.h"

#include "qindaqt/compositor/shellvisibilitysnapshot.h"

#include <QByteArray>
#include <QHash>
#include <QMetaObject>
#include <QObject>
#include <QSet>
#include <QVector>

#include <memory>
#include <functional>
#include <optional>

namespace KWin {
class LogicalOutput;
class Window;
}

namespace QindaQt::Compositor::KWinIntegration {

class ShellVisibilityRefreshScheduler;
class KWinOutputInventory;
class ManagedWindowRegistry;

// AGENT-CONTRACT: the one KWin projection behind both the visibility snapshot
// and KWinShellWindowIdentityPublisher's active window. Do not copy it: a copy
// that drifts lets the identity name a window the snapshot leaves out. A null
// window projects to a non-existent one.
[[nodiscard]] ShellVisibilityWindowAdmission
shellVisibilityAdmission(const KWin::Window *window);

class KWinShellVisibilityPublisher final : public QObject
{
    Q_OBJECT

public:
    using HybridMaximizedProvider = std::function<bool(const QString &)>;

    explicit KWinShellVisibilityPublisher(ManagedWindowRegistry &registry,
                                          KWinOutputInventory &outputInventory,
                                          QObject *parent = nullptr);
    ~KWinShellVisibilityPublisher() override;

    [[nodiscard]] const QByteArray &snapshotJson() const noexcept;
    [[nodiscard]] const QString &epoch() const noexcept;
    [[nodiscard]] quint64 revision() const noexcept;
    [[nodiscard]] bool available() const noexcept;
    // Synchronously closes the invalidation window before a Windows/action
    // generation fence is published or compared. Returns whether the latest
    // sample was valid; ADR-0384 consumers use revision() > 0 instead, so a
    // rejected sample keeps the last published generation usable.
    [[nodiscard]] bool refreshForActionFence();
    void setHybridMaximizedProvider(HybridMaximizedProvider provider);
    void invalidate();

Q_SIGNALS:
    void snapshotChanged();

private:
    void trackWindow(KWin::Window *window);
    void forgetWindow(KWin::Window *window);
    void scheduleRefresh();
    void handleFailure(const QString &code, const QString &message);
    void refresh();
    // ADR-0384: logs each per-window degradation once when it starts, and
    // once when that window is consistent again, instead of once per sample.
    void reportDegradations(const QVector<ShellVisibilityDegradation> &degradations);
    [[nodiscard]] std::optional<ShellVisibilitySnapshotCandidate>
    sample(QString *error, QVector<ShellVisibilityDegradation> *excluded) const;

    ManagedWindowRegistry &m_registry;
    KWinOutputInventory &m_outputInventory;
    ShellVisibilitySnapshotStore m_store;
    std::unique_ptr<ShellVisibilityRefreshScheduler> m_scheduler;
    QHash<KWin::Window *, QVector<QMetaObject::Connection>> m_windowConnections;
    HybridMaximizedProvider m_hybridMaximized;
    // "<window id>/<degradation kind>" for every degradation currently logged.
    QSet<QString> m_reportedDegradations;
    QString m_lastFailure;
    bool m_outage = false;
};

} // namespace QindaQt::Compositor::KWinIntegration
