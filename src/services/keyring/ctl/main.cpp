// SPDX-License-Identifier: GPL-3.0-or-later
#include "keyring_bus.h"
#include "options.h"
#include "run_child.h"
#include <QCoreApplication>
#include <cstdio>

using namespace qindaqt::keyring::ctl;

namespace {
// Matches the daemon's own bound: an outstanding prompt lives at most five
// minutes including queueing.
constexpr int PromptTimeoutMs = 310000;
void say(const QString &text) { std::fprintf(stderr, "qindaqt-keyringctl: %s\n", text.toLocal8Bit().constData()); }
void declare(KeyringBus &bus, const QString &reason) {
    QString problem;
    if (!bus.declareReason(reason, problem))
        say(QStringLiteral("warning: %1; keyring prompts will not show your reason").arg(problem));
}
int exitFor(Result result) {
    return result == Result::Ok ? Success : result == Result::Unavailable ? Unavailable : Failure;
}
int status() {
    KeyringBus bus(false);
    const auto state = bus.defaultCollection();
    if (state.result == Result::Unavailable) { say(QStringLiteral("the keyring service is not available")); return Unavailable; }
    if (state.result == Result::Ok && state.path.isEmpty()) say(QStringLiteral("no default keyring exists yet"));
    std::puts(state.result == Result::Ok && !state.path.isEmpty() && !state.locked ? "unlocked" : "locked");
    return state.result == Result::Ok && !state.path.isEmpty() && !state.locked ? Success : Failure;
}
int unlock(const QString &reason) {
    KeyringBus bus(true);
    declare(bus, reason);
    const auto state = bus.defaultCollection();
    if (state.result != Result::Ok) { say(QStringLiteral("the keyring service is not available")); return Unavailable; }
    if (state.path.isEmpty()) { say(QStringLiteral("no default keyring exists yet; create it from Passwords & Keys")); return Failure; }
    if (!state.locked) return Success;
    const auto result = bus.unlock(state.path, PromptTimeoutMs);
    if (result == Result::Refused) say(QStringLiteral("the keyring was not unlocked"));
    if (result == Result::Unavailable) say(QStringLiteral("the keyring service is not available"));
    return exitFor(result);
}
int lock() {
    KeyringBus bus(false);
    const auto result = bus.lockAll();
    if (result == Result::Unavailable) say(QStringLiteral("the keyring service is not available"));
    if (result == Result::Refused) say(QStringLiteral("not every collection could be locked"));
    return exitFor(result);
}
int run(const Options &options) {
    // AGENT-GUARD: the declaration is bound to this connection. KeyringBus must
    // stay alive until the child has exited, or the daemon forgets the reason
    // while the command is still making requests.
    KeyringBus bus(true);
    declare(bus, options.reason);
    return runChild(options.command);
}
}
int main(int argc, char **argv) {
    const auto options = parseOptions(argc, argv);
    if (!options.error.isEmpty()) {
        say(options.error);
        std::fputs(usageText().toLocal8Bit().constData(), stderr);
        return Usage;
    }
    if (options.verb == Verb::Help) { std::fputs(usageText().toLocal8Bit().constData(), stdout); return Success; }
    // Must precede QCoreApplication and every D-Bus call: it is the last moment
    // the process has one thread, and only then does the mask cover Qt's worker.
    if (options.verb == Verb::Run) blockForwardedSignals();
    QCoreApplication application(argc, argv);
    switch (options.verb) {
    case Verb::Run: return run(options);
    case Verb::Unlock: return unlock(options.reason);
    case Verb::Lock: return lock();
    case Verb::Status: return status();
    case Verb::Help: break;
    }
    return Usage;
}
