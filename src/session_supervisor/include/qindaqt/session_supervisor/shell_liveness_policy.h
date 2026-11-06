// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <chrono>

namespace QindaQt::SessionSupervisor {

// Detection of a shell that is alive but no longer running its event loop
// (ADR-0445). The shell pings a private descriptor from its GUI thread and the
// supervisor decides how long silence is tolerated. A field of
// SessionProcessOptions so tests can use millisecond values.
//
// AGENT-GUARD: off by default. A fixture that stubs the shell must never be
// handed arguments it does not know; qindaqt-session turns the check on, and
// the shell's main() must then ping or a healthy shell is aborted after the
// startup grace (qindaqt.unit-recovery-policy pins both ends).
struct ShellLivenessPolicy final {
    bool enabled = false;
    // How often the shell pings (passed to it as --liveness-interval-ms).
    std::chrono::milliseconds heartbeatInterval{10'000};
    // Silence tolerated after the first ping; generous, because a shell under
    // heavy load is slow, not hung.
    std::chrono::milliseconds deadline{45'000};
    // The wait for the first ping after the shell starts (QML load at login).
    std::chrono::milliseconds startupGrace{180'000};
    // After SIGABRT, how long the shell may take to die (writing its core)
    // before it is killed outright.
    std::chrono::milliseconds abortGrace{15'000};
    // Consecutive hangs that are aborted so a core records them; later ones use
    // SIGKILL so a persistent hang cannot fill the disk with cores. The count
    // restarts after a stable shell run.
    int maximumCoreDumps = 3;
};

} // namespace QindaQt::SessionSupervisor
