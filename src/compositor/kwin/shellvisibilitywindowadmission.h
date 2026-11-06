// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace QindaQt::Compositor::KWinIntegration {

// Platform-value projection kept independent of KWin headers so the
// visibility boundary can be qualified without constructing a compositor.
struct ShellVisibilityWindowAdmission final
{
    bool exists = false;
    bool deleted = false;
    bool internal = false;
    bool managed = false;
    bool desktop = false;
    bool dock = false;
    bool splash = false;
    bool tooltip = false;
    bool menu = false;
    bool popup = false;
    bool normal = false;
    bool dialog = false;
    bool utility = false;
    bool transient = false;
    // KWin's window opacity in [0, 1]: the client's _NET_WM_WINDOW_OPACITY or
    // a window rule. Compositor effects never change it and KWin's opacity
    // shortcuts stop at 0.1, so zero means the window asked to be invisible.
    double opacity = 1.0;
};

// Visibility observes ordinary managed user windows, not only windows eligible
// to become Hybrid leaves. In particular, a dialog or transient can obscure a
// panel and must participate in dodge policy. The publisher watches every
// window of such a kind, including one that is invisible right now, so a later
// change of any participating fact schedules a new generation.
[[nodiscard]] bool tracksShellVisibilityWindow(
    const ShellVisibilityWindowAdmission &window) noexcept;

// Membership in one published visibility generation and in the active-window
// identity: a tracked window that is not fully transparent (ADR-0442).
[[nodiscard]] bool admitsShellVisibilityWindow(
    const ShellVisibilityWindowAdmission &window) noexcept;

} // namespace QindaQt::Compositor::KWinIntegration
