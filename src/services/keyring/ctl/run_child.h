// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>
#include <vector>

namespace qindaqt::keyring::ctl {
// Starts `command` (searched in PATH) with inherited stdio and environment and
// waits for it. Returns its exit status, 128 + signal if it was killed, or
// CannotExecute after printing why when it could not be started.
// SIGTERM and SIGHUP are forwarded to the child; SIGINT and SIGQUIT are only
// held off, because a terminal already delivers them to the whole foreground
// group, child included. Without this the wrapper would die first and drop the
// declared reason while the child still runs.
int runChild(const std::vector<std::string> &command);
}
