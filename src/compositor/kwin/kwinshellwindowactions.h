// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "qindaqt/compositor/shellwindowactions.h"
#include "qindaqt/compositor/shellwindowidentity.h"
#include "qindaqt/compositor/shelltaskfacts.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QList>
#include <QObject>
#include <QPointer>

#include <memory>

class QDBusServiceWatcher;

namespace QindaQt::Compositor {
class ShellCredentialCache;
class ShellPanelClientPolicy;
}

namespace KWin {
class LayerSurfaceV1Interface;
}

namespace QindaQt::Compositor::KWinIntegration {

class KWinHybridSession;
class KWinShellVisibilityPublisher;
class KWinShellWindowIdentityPublisher;
class KWinShellTaskFactsPublisher;
class ManagedWindowRegistry;

// Session-bus credentials for the shell endpoints (ADR-0383): one bounded
// GetConnectionCredentials round trip per unique name, then a cached answer
// until NameOwnerChanged reports that connection gone. Before the cache, every
// task-list read and every targeted change hint made a blocking call on the
// compositor thread with the default 25 s timeout.
// Owned and called on the plugin's (compositor) thread.
class QtBusShellCredentialSource final : public ShellWindowCredentialSource
{
public:
    explicit QtBusShellCredentialSource(QDBusConnection connection);
    ~QtBusShellCredentialSource() override;
    [[nodiscard]] std::optional<qint64> processIdForUniqueName(
        const QString &uniqueName) const override;

    // A slow bus daemon (swapped out) denies one request instead of stalling
    // the compositor; the next request retries because failures are not
    // cached.
    static constexpr int LookupTimeoutMilliseconds = 500;

private:
    [[nodiscard]] std::optional<qint64> lookup(const QString &uniqueName) const;

    QDBusConnection m_connection;
    std::unique_ptr<QDBusServiceWatcher> m_ownerWatch;
    std::unique_ptr<ShellCredentialCache> m_cache;
};

// Derives one live authority from committed production panel roles. Surface
// objects are borrowed QPointers and are never exposed outside this boundary.
class KWinShellPanelOwnerSource final : public QObject,
                                       public ShellPanelOwnerSource
{
    Q_OBJECT

public:
    // Borrows policy; it must outlive this source. Only clients it admits can
    // ever hold the panel authority (ADR-0453).
    explicit KWinShellPanelOwnerSource(const ShellPanelClientPolicy &policy,
                                       QObject *parent = nullptr);
    [[nodiscard]] std::optional<qint64> shellPanelProcessId() const override;

Q_SIGNALS:
    void shellPanelOwnerChanged();

private:
    void track(KWin::LayerSurfaceV1Interface *surface);
    void refreshPanelOwner();
    void retireClient();
    const ShellPanelClientPolicy &m_policy;
    struct TrackedPanel
    {
        QPointer<KWin::LayerSurfaceV1Interface> surface;
        bool admitted = false;   // ShellPanelClientPolicy verdict at creation
    };
    QList<TrackedPanel> m_surfaces;
    std::optional<qint64> m_lastPublishedOwner;
};

class KWinShellWindowRegistry final : public ShellWindowRegistry
{
public:
    KWinShellWindowRegistry(ManagedWindowRegistry &registry,
                            KWinShellVisibilityPublisher &visibility);
    [[nodiscard]] std::optional<ShellWindowGeneration>
    currentGeneration() const override;
    [[nodiscard]] std::optional<ShellWindowTarget> target(
        const QString &windowId) const override;

private:
    ManagedWindowRegistry &m_registry;
    KWinShellVisibilityPublisher &m_visibility;
};

class KWinShellWindowActionExecutor final : public ShellWindowActionExecutor
{
public:
    KWinShellWindowActionExecutor(ManagedWindowRegistry &registry,
                                  KWinHybridSession &hybridSession);
    [[nodiscard]] bool execute(ShellWindowAction action,
                               const ShellWindowTarget &target,
                               QString *error = nullptr) override;

private:
    ManagedWindowRegistry &m_registry;
    KWinHybridSession &m_hybridSession;
};

class KWinShellWindowActionsEndpoint final : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.qindaqt.CompositorShell1")

public:
    explicit KWinShellWindowActionsEndpoint(
        ShellWindowActionController &actionController,
        ShellWindowIdentityController &identityController,
        KWinShellWindowIdentityPublisher &identityPublisher,
        ShellTaskFactsController &taskFactsController,
        KWinShellTaskFactsPublisher &taskFactsPublisher,
        KWinShellPanelOwnerSource &panelOwner,
        QDBusConnection connection,
        QObject *parent = nullptr);

public Q_SLOTS:
    Q_SCRIPTABLE [[nodiscard]] QByteArray ActivateWindow(
        const QString &windowId, const QString &epoch, const QString &revision);
    Q_SCRIPTABLE [[nodiscard]] QByteArray MinimizeWindow(
        const QString &windowId, const QString &epoch, const QString &revision);
    Q_SCRIPTABLE [[nodiscard]] QByteArray UnminimizeWindow(
        const QString &windowId, const QString &epoch, const QString &revision);
    Q_SCRIPTABLE [[nodiscard]] QByteArray CloseWindow(
        const QString &windowId, const QString &epoch, const QString &revision);
    Q_SCRIPTABLE [[nodiscard]] QByteArray RaiseWindow(
        const QString &windowId, const QString &epoch, const QString &revision);
    Q_SCRIPTABLE [[nodiscard]] QByteArray ActiveWindowIdentity();
    Q_SCRIPTABLE [[nodiscard]] QByteArray TaskListSnapshot();

Q_SIGNALS:
    // AGENT-CONTRACT: This signal is exported for descriptor/live-object
    // parity but is never emitted through Qt, which would broadcast focus
    // timing. sendDirectedIdentityInvalidation() sends the same wire member
    // only to the authenticated shell owner.
    Q_SCRIPTABLE void ActiveWindowIdentityChanged();
    // Like identity invalidation, this is declared for parity and delivered
    // only as a targeted message to the authenticated task-list reader.
    Q_SCRIPTABLE void TaskListSnapshotChanged();

private Q_SLOTS:
    void sendDirectedIdentityInvalidation();
    void sendDirectedTaskFactsInvalidation();

private:
    [[nodiscard]] QByteArray submit(ShellWindowAction action,
                                    const QString &windowId,
                                    const QString &epoch,
                                    const QString &revision);
    ShellWindowActionController &m_actionController;
    ShellWindowIdentityController &m_identityController;
    ShellTaskFactsController &m_taskFactsController;
    QDBusConnection m_connection;
    QString m_boundIdentityOwner;
    QString m_boundTaskFactsOwner;
};

} // namespace QindaQt::Compositor::KWinIntegration
