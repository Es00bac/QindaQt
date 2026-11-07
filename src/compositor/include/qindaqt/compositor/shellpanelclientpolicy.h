// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <QString>
#include <QtGlobal>

#include <QList>

#include <functional>
#include <optional>

namespace QindaQt::Compositor {

// Decides whether a Wayland client may contribute a "dock" layer surface to
// the CompositorShell1 panel authority (ADR-0453).
//
// AGENT-CONTRACT: layer-shell is open to every client and the scope string is
// client-chosen, so the scope proves nothing. The identity a client cannot
// forge is its executable: the compositor resolves /proc/<pid>/exe for the
// peer-credential pid and compares it with the one installed shell path baked
// in at build time (the same exact-path rule as the ScreenShot2 grant in
// org.qindaqt.Shell.desktop.in). A refused client is ignored, never counted,
// so it can neither jam the authority (two owners) nor capture it.
//
// AGENT-GUARD: a development/test session (the launcher-created
// QINDAQT_DEVELOPMENT_CONTROL + QINDAQT_TEST_SCENARIO gate, as for the
// Compositor1 mutators) admits every client because the nested harness maps
// its panel from a probe or build-tree binary. Production never sets it.
//
// Pure policy: the resolver is injected so tests need no /proc. Not thread
// safe; owned and called on the compositor thread.
class ShellPanelClientPolicy final
{
public:
    using ExecutableResolver = std::function<QString(qint64 processId)>;

    ShellPanelClientPolicy(QString installedShellPath, bool developmentSession,
                           ExecutableResolver resolver = &procExecutable);

    [[nodiscard]] bool admits(qint64 processId) const;

    // AGENT-GUARD: test builds only. The plugin calls this solely when CMake
    // defined QINDAQT_PRIVATE_SHELL_PANEL_FIXTURE (BUILD_TESTING=ON), so the
    // production-mode nested proof (compositor.kwin-shell-window-actions) can
    // map its panel from the build-tree probe. Packaged builds configure with
    // BUILD_TESTING=OFF and never admit anything but the installed shell.
    void admitFixtureExecutable(QString path) { m_fixturePath = std::move(path); }

    // Target of /proc/<pid>/exe, empty when unreadable (process gone or not
    // ours). A running binary replaced by a package upgrade reads back as
    // "<path> (deleted)"; that suffix is stripped so a shell that survives an
    // upgrade keeps its authority. It cannot be used to spoof: the remaining
    // path must still equal the root-owned installed path exactly.
    [[nodiscard]] static QString procExecutable(qint64 processId);

private:
    QString m_installedShellPath;
    QString m_fixturePath;
    bool m_developmentSession;
    ExecutableResolver m_resolver;
};

// One committed, live "dock" layer role as seen by the KWin adapter.
// admitted is ShellPanelClientPolicy::admits() for the owning client, decided
// when the surface was created.
struct ShellPanelCandidate
{
    qint64 processId = 0;
    bool admitted = false;
};

// The single process that owns the shell panels, or nullopt when there is no
// admitted panel, an admitted panel has an unusable pid, or two different
// admitted processes claim the role (ambiguity denies; never guess).
//
// AGENT-GUARD (ADR-0453): candidates that are not admitted are skipped before
// any counting. Counting them would let one extra client commit a "dock"
// surface to jam every shell action (two owners), or to become the owner when
// the real dock is absent or late.
[[nodiscard]] std::optional<qint64> selectShellPanelOwner(
    const QList<ShellPanelCandidate> &candidates);

} // namespace QindaQt::Compositor
