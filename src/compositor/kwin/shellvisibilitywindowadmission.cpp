// SPDX-License-Identifier: GPL-3.0-or-later
#include "shellvisibilitywindowadmission.h"

namespace QindaQt::Compositor::KWinIntegration {

bool tracksShellVisibilityWindow(
    const ShellVisibilityWindowAdmission &window) noexcept
{
    const bool ordinaryUserWindow = window.normal || window.dialog || window.utility;
    return window.exists && window.managed && !window.deleted && !window.internal
        && !window.desktop && !window.dock && !window.splash && !window.tooltip
        && !window.menu && !window.popup && ordinaryUserWindow;
}

bool admitsShellVisibilityWindow(
    const ShellVisibilityWindowAdmission &window) noexcept
{
    // AGENT-GUARD: a fully transparent window paints nothing, so it can
    // neither cover a panel nor need one out of its way. xwaylandvideobridge
    // maps one at login (opacity 0, input-transparent, sized to span every
    // screen, fullscreen) and KWin activates it: Qt advertises WM_TAKE_FOCUS.
    // Admitted, it tripped the active-window-covers-output rule: the dock
    // stayed hidden and every edge, shortcut and popup reveal was vetoed until
    // another application took focus (ADR-0442). NaN compares false, so an
    // unreadable opacity keeps the window admitted as before.
    const bool fullyTransparent = window.opacity <= 0.0;
    return tracksShellVisibilityWindow(window) && !fullyTransparent;
}

} // namespace QindaQt::Compositor::KWinIntegration
