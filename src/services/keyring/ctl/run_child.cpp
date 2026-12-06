// SPDX-License-Identifier: GPL-3.0-or-later
#include "run_child.h"
#include "options.h"
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

namespace qindaqt::keyring::ctl {
namespace {
constexpr int forwardedSignals[] = {SIGINT, SIGQUIT, SIGTERM, SIGHUP};
sigset_t originalMask;      // The mask in force before blockForwardedSignals().

sigset_t forwardedSet(bool withChildExit) {
    sigset_t set; sigemptyset(&set);
    for (const int number : forwardedSignals) sigaddset(&set, number);
    if (withChildExit) sigaddset(&set, SIGCHLD);
    return set;
}
// A controlling terminal can still be reached through /dev/tty even when stdio
// is redirected, so test for that, not for isatty on the three descriptors.
bool hasControllingTerminal() {
    const int fd = open("/dev/tty", O_RDONLY | O_NOCTTY | O_CLOEXEC);
    if (fd < 0) return false;
    close(fd);
    return true;
}
int statusOf(int waitStatus) {
    if (WIFEXITED(waitStatus)) return WEXITSTATUS(waitStatus);
    return WIFSIGNALED(waitStatus) ? 128 + WTERMSIG(waitStatus) : Failure;
}
// If one of the forwarded signals is already waiting, consumes it and returns its number.
int takePending() {
    sigset_t pending; sigemptyset(&pending);
    if (sigpending(&pending) != 0) return 0;
    for (const int number : forwardedSignals) {
        if (!sigismember(&pending, number)) continue;
        sigset_t one; sigemptyset(&one); sigaddset(&one, number);
        const timespec none{0, 0};
        sigtimedwait(&one, nullptr, &none);
        return number;
    }
    return 0;
}
}
void blockForwardedSignals() {
    const auto set = forwardedSet(true);
    pthread_sigmask(SIG_BLOCK, &set, &originalMask);
}
int runChild(const std::vector<std::string> &command) {
    if (const int early = takePending()) return 128 + early;
    std::vector<char *> argv;
    for (const auto &argument : command) argv.push_back(const_cast<char *>(argument.c_str()));
    argv.push_back(nullptr);

    // AGENT-GUARD: posix_spawnp, never a bare fork, because the Qt/D-Bus worker
    // thread already exists. Deliberately no POSIX_SPAWN_SETSIGDEF: that would
    // turn a caller's SIG_IGN (nohup, `cmd &` in a script) back into the default
    // action. exec already resets the handlers we never install, and only the
    // mask needs restoring.
    posix_spawnattr_t attributes;
    posix_spawnattr_init(&attributes);
    short flags = POSIX_SPAWN_SETSIGMASK;
    posix_spawnattr_setsigmask(&attributes, &originalMask);
    const bool sharedGroup = hasControllingTerminal();
    if (!sharedGroup) {
        flags = static_cast<short>(flags | POSIX_SPAWN_SETPGROUP);
        posix_spawnattr_setpgroup(&attributes, 0);
    }
    posix_spawnattr_setflags(&attributes, flags);
    // SIGCHLD ignored by the caller would auto-reap and make waitpid fail.
    struct sigaction defaults{};
    defaults.sa_handler = SIG_DFL; sigemptyset(&defaults.sa_mask);
    sigaction(SIGCHLD, &defaults, nullptr);

    pid_t child = 0;
    const int spawned = posix_spawnp(&child, argv.front(), nullptr, &attributes, argv.data(), environ);
    posix_spawnattr_destroy(&attributes);
    if (spawned != 0) {
        std::fprintf(stderr, "qindaqt-keyringctl: cannot run '%s': %s\n", argv.front(), std::strerror(spawned));
        return spawned == EACCES || spawned == ENOEXEC ? NotExecutable : CannotExecute;
    }

    const auto waitSet = forwardedSet(true);
    for (;;) {
        int waitStatus = 0;
        const pid_t done = waitpid(child, &waitStatus, WNOHANG);
        if (done == child) return statusOf(waitStatus);
        if (done < 0 && errno != EINTR) { std::perror("qindaqt-keyringctl: waitpid"); return Failure; }
        siginfo_t info{};
        const int received = sigwaitinfo(&waitSet, &info);
        if (received < 0 || received == SIGCHLD) continue;
        // A terminal sends these to the whole foreground group, which holds the
        // child too; forwarding would deliver them twice.
        if (sharedGroup && info.si_code == SI_KERNEL) continue;
        // Own group: the command may have started helpers of its own, which a
        // terminal's Ctrl-C would also have reached, so signal the group. A
        // command that moved itself out of the group is signalled directly.
        if (sharedGroup || kill(-child, received) != 0) kill(child, received);
    }
}
}
