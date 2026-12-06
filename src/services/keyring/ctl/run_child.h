// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>
#include <vector>

namespace qindaqt::keyring::ctl {
// Blocks SIGINT, SIGQUIT, SIGTERM, SIGHUP and SIGCHLD for the whole process.
// AGENT-GUARD: call it first thing in main() for `run`, before QCoreApplication
// or any D-Bus use. Signal masks are per thread and inherited at thread
// creation, so only a mask set while the process is still single-threaded keeps
// Qt's D-Bus worker thread from taking one of these signals (and losing it)
// while the child is being started. runChild() then receives them with
// sigwaitinfo on the calling thread.
void blockForwardedSignals();

// Starts `command` (searched in PATH) with inherited stdio and environment and
// waits for it. Returns its exit status, 128 + N when it was killed by signal N,
// 126 when it was found but cannot be executed, 127 when it was not found or
// could not be started (a message says why). If SIGINT, SIGQUIT, SIGTERM or
// SIGHUP arrived before it could start, the command is not started and 128 + N
// is returned.
//
// While it runs, each of those four signals sent to this process is forwarded to
// the command once, and the command's own signal state is its caller's:
// handlers are reset by exec, dispositions the caller set to ignore (nohup,
// background jobs) stay ignored, and the signal mask is the one in force before
// blockForwardedSignals(). With a controlling terminal the command shares this
// foreground process group, so terminal-generated signals reach it directly and
// are not forwarded again. Without one the command gets its own process group:
// nothing then reaches it except through this forwarding, so a signal sent to
// the whole group of this process is still delivered exactly once, and it is
// delivered to the command's whole group, as a terminal's Ctrl-C would.
// SIGCHLD is reset to its default action in this process and in the command.
int runChild(const std::vector<std::string> &command);
}
