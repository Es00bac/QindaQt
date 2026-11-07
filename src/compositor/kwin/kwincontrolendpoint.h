// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "developmentinputprotocol.h"
#include "kwindevelopmentoutputseam.h"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QtDBus/QDBusContext>
#include <QPointer>

#include <functional>
#include <memory>
#include <optional>

namespace QindaQt::Compositor {
class ContainerControlBridge;
class ControlEndpoint;
class WindowInventoryAccess;
}

namespace KWin {
class LayerSurfaceV1Interface;
}

namespace QindaQt::Compositor::KWinIntegration {

class CoalescedChangeNotifier;
class ManagedWindowRegistry;
class KWinInputAdapter;
class KWinOutputInventory;
class KWinShellVisibilityPublisher;

// AGENT-CONTRACT: QDBusContext gives the exported methods the calling
// message, and through it the caller's authenticated PID. ADR-0172 needs it:
// a window may ask to replace ITSELF with an application, and "itself" can
// only be established from the bus daemon's credentials - never from an
// argument the caller supplies.
class KWinControlEndpoint final : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.qindaqt.Compositor1")

public:
    using HybridDiagnosticsProvider = std::function<QJsonObject()>;
    using HybridContainersProvider = std::function<QJsonArray()>;
    using HybridSnapshotProvider =
        std::function<std::optional<QJsonObject>(const QString &)>;

    void announceEdgeGesture(const QString &edge, const QString &action);
    using DevelopmentCompositorReinitializer = std::function<bool()>;
    // ADR-0165: resolves a workspace picker's application choice. The handler
    // (the Hybrid session) validates that the ACTIVE window is a registered
    // picker placeholder before touching topology; an unset handler disables
    // the route entirely.
    // (desktopEntryId, callerProcessId). The PID is the bus daemon's
    // credential for the calling connection, or 0 when it could not be
    // established; the handler must refuse a self-replacement in that case
    // rather than fall back to trusting the active window (ADR-0172).
    using WorkspaceChooserHandler =
        std::function<QByteArray(const QString &, qint64)>;

    KWinControlEndpoint(ContainerControlBridge &bridge,
                        ManagedWindowRegistry &registry,
                        KWinInputAdapter &inputAdapter,
                        KWinOutputInventory &outputInventory,
                        KWinShellVisibilityPublisher &shellVisibility,
                        bool mutationsEnabled,
                        bool developmentOutputEnabled,
                        DevelopmentInputSink *developmentInputSink = nullptr,
                        DevelopmentOutputMutator *developmentOutputMutator = nullptr,
                        QObject *parent = nullptr);
    ~KWinControlEndpoint() override;

    // ADR-0383: WindowsChanged reaches the session bus at most this often,
    // with a trailing flush after the last change.
    static constexpr qint64 WindowsChangedIntervalMilliseconds = 250;

    // The provider is invoked synchronously by Capabilities() and must not
    // retain endpoint references. An empty provider omits the optional field.
    void setHybridDiagnosticsProvider(HybridDiagnosticsProvider provider);
    // These providers expose the process-local Hybrid authority through the
    // existing read-only inventory. They must never be reused by Submit or
    // ReleaseContainer, whose external production gate remains authoritative.
    void setHybridStateProviders(HybridContainersProvider containers,
                                 HybridSnapshotProvider snapshot);
    // This callback exists only for isolated nested-session qualification. The
    // public slot rejects production sessions before invoking it.
    void setDevelopmentCompositorReinitializer(
        DevelopmentCompositorReinitializer reinitializer);
    void setWorkspaceChooserHandler(WorkspaceChooserHandler handler);
    // ADR-0452: admission policy for Windows(). Borrowed; must outlive the
    // endpoint. Unset means every D-Bus caller is denied (fail closed).
    void setWindowInventoryAccess(const WindowInventoryAccess *access);


    // Process-local compositor policy uses this path during lifecycle
    // reconciliation. It deliberately bypasses only the external D-Bus gate;
    // validation, scene rollback, and ownership rules remain identical.
    [[nodiscard]] QByteArray releaseContainerForCompositor(const QString &containerId);
    void shutdownDevelopmentOutputs();

public Q_SLOTS:
    Q_SCRIPTABLE [[nodiscard]] QByteArray Capabilities() const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray Windows() const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray Outputs() const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray InputCapabilities() const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray ShellVisibilitySnapshot() const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray DevelopmentShellSurfaces() const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray Containers() const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray DockWindows(const QString &targetWindowId,
                                                      const QString &incomingWindowId,
                                                      const QString &orientation,
                                                      const QString &position,
                                                      double ratio);
    Q_SCRIPTABLE [[nodiscard]] QByteArray ReleaseContainer(const QString &containerId);
    Q_SCRIPTABLE QByteArray ChooseApplicationForActivePicker(
        const QString &desktopEntryId);
    Q_SCRIPTABLE [[nodiscard]] QByteArray Snapshot(const QString &containerId) const;
    Q_SCRIPTABLE [[nodiscard]] QByteArray Submit(const QByteArray &requestJson);
    Q_SCRIPTABLE [[nodiscard]] QByteArray InjectTestInput(const QByteArray &requestJson);
    Q_SCRIPTABLE [[nodiscard]] QByteArray AddVirtualOutputForTest(
        const QString &name, int width, int height, double scale);
    Q_SCRIPTABLE [[nodiscard]] QByteArray RemoveVirtualOutputForTest(
        const QString &name);
    Q_SCRIPTABLE [[nodiscard]] QByteArray ReinitializeCompositingForTest();

Q_SIGNALS:
    Q_SCRIPTABLE void ContainerCommitted(const QByteArray &eventJson);
    // AGENT-CONTRACT (ADR-0383): a no-payload "re-read Windows()" hint
    // broadcast to every session-bus peer, rate-limited to at most one per
    // WindowsChangedIntervalMilliseconds plus a final flush. Never emit it
    // directly; go through m_windowsChanged.
    Q_SCRIPTABLE void WindowsChanged();
    Q_SCRIPTABLE void OutputsChanged();
    Q_SCRIPTABLE void InputCapabilitiesChanged();
    Q_SCRIPTABLE void ShellVisibilityChanged();
    // ADR-0205: a completed touch swipe from a screen edge, as (edge, action);
    // the shell decides what the action opens.
    Q_SCRIPTABLE void EdgeGestureTriggered(const QString &edge, const QString &action);

private:
    ContainerControlBridge &m_bridge;
    ManagedWindowRegistry &m_registry;
    KWinInputAdapter &m_inputAdapter;
    KWinOutputInventory &m_outputInventory;
    KWinShellVisibilityPublisher &m_shellVisibility;
    ControlEndpoint *m_coreEndpoint = nullptr;
    HybridDiagnosticsProvider m_hybridDiagnostics;
    HybridContainersProvider m_hybridContainers;
    HybridSnapshotProvider m_hybridSnapshot;
    DevelopmentCompositorReinitializer m_developmentCompositorReinitializer;
    // Bus-daemon credential for the current call; 0 when unavailable.
    [[nodiscard]] qint64 callerProcessId() const;

    const WindowInventoryAccess *m_windowInventoryAccess = nullptr;
    WorkspaceChooserHandler m_workspaceChooser;
    DevelopmentInputController m_developmentInput;
    DevelopmentOutputController m_developmentOutput;
    QList<QPointer<KWin::LayerSurfaceV1Interface>> m_developmentLayerSurfaces;
    std::unique_ptr<CoalescedChangeNotifier> m_windowsChanged;
    bool m_mutationsEnabled = false;
};

} // namespace QindaQt::Compositor::KWinIntegration
