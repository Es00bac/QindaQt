// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "private_directory.h"
#include <QCoreApplication>
#include <cstdio>
#include <exception>
#include <utility>

namespace qindaqt::keyring::service {
// One line on stderr (the user journal under systemd) for a daemon decision that would
// otherwise be invisible: a skipped merge, a failed adoption rekey, a swallowed timer
// error. AGENT-GUARD: the argument is a fixed string literal describing an event. Never
// pass a password, token, label, attribute, item value or path; main() installs a
// no-op Qt message handler precisely so that nothing private can reach a log.
inline void keyringLog(const char *event) noexcept {
    std::fprintf(stderr, "qindaqt-keyring: %s\n", event);
}
// Runs the body of a delayed callback (QTimer::singleShot and friends). An exception that
// leaves such a lambda reaches the Qt event loop and terminates the daemon; durability
// uncertainty must instead end it deliberately so the catalog is reloaded (ADR-0296), and
// anything else is logged and dropped. The body must be self-contained: nothing is retried.
// cleanup (optional) runs after the log line for a non-persistence failure, e.g. to finish a
// prompt that would otherwise stay active; it is itself shielded from throwing.
template <class Body, class Cleanup>
void guardedCallback(const char *what, Body &&body, Cleanup &&cleanup) noexcept {
    try {
        body();
    } catch (const PersistenceError &) {
        keyringLog("persistence not acknowledged; exiting to reload");
        QCoreApplication::exit(1);
    } catch (...) {
        keyringLog(what);
        try { cleanup(); } catch (...) { keyringLog("cleanup after a failed callback also failed"); }
    }
}
template <class Body>
void guardedCallback(const char *what, Body &&body) noexcept {
    guardedCallback(what, std::forward<Body>(body), [] {});
}
}
