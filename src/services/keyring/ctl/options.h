// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QString>
#include <string>
#include <vector>

namespace qindaqt::keyring::ctl {
// Exit statuses of qindaqt-keyringctl itself. `run` instead returns its
// child's status (128 + signal when the child was killed, 126 when the command
// exists but cannot be executed, 127 when it cannot be found).
enum ExitCode { Success = 0, Failure = 1, Unavailable = 2, Usage = 64, NotExecutable = 126, CannotExecute = 127 };
enum class Verb { Help, Run, Unlock, Lock, Status };
struct Options {
    Verb verb = Verb::Help;
    QString reason;
    // `run` only: the program and its arguments, as raw bytes of argv (the
    // child must see exactly what the caller typed, whatever the encoding).
    std::vector<std::string> command;
    // Non-empty: a usage error message; nothing else in this struct applies.
    QString error;
};
// `argv` is the process's own argument vector including argv[0].
Options parseOptions(int argc, const char *const *argv);
QString usageText();
}
