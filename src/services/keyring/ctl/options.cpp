// SPDX-License-Identifier: GPL-3.0-or-later
#include "options.h"
#include <cstring>

namespace qindaqt::keyring::ctl {
QString usageText() {
    return QStringLiteral(
        "Usage:\n"
        "  qindaqt-keyringctl run --reason TEXT -- COMMAND [ARGS...]\n"
        "  qindaqt-keyringctl unlock --reason TEXT\n"
        "  qindaqt-keyringctl lock\n"
        "  qindaqt-keyringctl status\n"
        "\n"
        "Commands:\n"
        "  run      Declare why COMMAND needs the keyring, run it with inherited stdio,\n"
        "           and exit with its status (126 if it is not executable, 127 if it\n"
        "           cannot be found). The reason is shown in the keyring dialog for\n"
        "           requests made by COMMAND and its descendants while it runs.\n"
        "           SIGINT, SIGQUIT, SIGTERM and SIGHUP sent to this process are\n"
        "           forwarded to COMMAND.\n"
        "  unlock   Declare the reason, then unlock the default keyring through the\n"
        "           standard Secret Service prompt. Exit 0 once it is unlocked.\n"
        "  lock     Lock every keyring collection.\n"
        "  status   Print 'unlocked' or 'locked' for the default keyring.\n"
        "\n"
        "--reason TEXT is required for run and unlock: one English sentence, 1 to 600\n"
        "characters, saying why the work needs keyring access. It is the requester's own\n"
        "unverified statement and is shown as such.\n"
        "\n"
        "Exit status: 0 success (status: unlocked), 1 failure or denied (status: locked),\n"
        "2 keyring service unavailable, 64 usage error.\n");
}
namespace {
Options fail(const QString &message) { Options options; options.error = message; return options; }
}
Options parseOptions(int argc, const char *const *argv) {
    if (argc < 2) return fail(QStringLiteral("a command is required"));
    const std::string verb = argv[1];
    Options options;
    if (verb == "help" || verb == "--help" || verb == "-h") return options;
    if (verb == "run") options.verb = Verb::Run;
    else if (verb == "unlock") options.verb = Verb::Unlock;
    else if (verb == "lock") options.verb = Verb::Lock;
    else if (verb == "status") options.verb = Verb::Status;
    else return fail(QStringLiteral("unknown command '%1'").arg(QString::fromLocal8Bit(verb.c_str())));
    const bool takesReason = options.verb == Verb::Run || options.verb == Verb::Unlock;
    bool reasonSeen = false;
    for (int i = 2; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "-h" || argument == "--help") { Options help; return help; }
        if (argument == "--") {
            if (options.verb != Verb::Run) return fail(QStringLiteral("unexpected '--' after '%1'").arg(QString::fromLocal8Bit(verb.c_str())));
            for (++i; i < argc; ++i) options.command.emplace_back(argv[i]);
            break;
        }
        const bool inlineValue = argument.rfind("--reason=", 0) == 0;
        if (argument == "--reason" || inlineValue) {
            if (!takesReason) return fail(QStringLiteral("--reason is not used by '%1'").arg(QString::fromLocal8Bit(verb.c_str())));
            if (reasonSeen) return fail(QStringLiteral("--reason given twice"));
            reasonSeen = true;
            if (inlineValue) options.reason = QString::fromUtf8(argument.c_str() + std::strlen("--reason="));
            else if (i + 1 < argc) options.reason = QString::fromUtf8(argv[++i]);
            else return fail(QStringLiteral("--reason needs a value"));
            continue;
        }
        return fail(QStringLiteral("unexpected argument '%1'").arg(QString::fromLocal8Bit(argument.c_str())));
    }
    if (takesReason && options.reason.simplified().isEmpty())
        return fail(QStringLiteral("--reason TEXT is required: say why the keyring is needed"));
    if (options.verb == Verb::Run && options.command.empty())
        return fail(QStringLiteral("run needs a command after '--'"));
    return options;
}
}
