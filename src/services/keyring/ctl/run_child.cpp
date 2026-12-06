// SPDX-License-Identifier: GPL-3.0-or-later
#include "run_child.h"
#include "options.h"
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

namespace qindaqt::keyring::ctl {
namespace {
volatile sig_atomic_t childPid = 0;
extern "C" void forwardSignal(int number) {
    const pid_t child = childPid;
    if (child > 0) kill(child, number);
}
sigset_t signalSet(std::initializer_list<int> list) {
    sigset_t set; sigemptyset(&set);
    for (const int number : list) sigaddset(&set, number);
    return set;
}
}
int runChild(const std::vector<std::string> &command) {
    std::vector<char *> argv;
    for (const auto &argument : command) argv.push_back(const_cast<char *>(argument.c_str()));
    argv.push_back(nullptr);

    // AGENT-GUARD: the Qt/D-Bus worker thread is already running, so start the
    // child with posix_spawnp, never a bare fork that runs arbitrary code.
    // The child gets default dispositions and an empty mask for the signals
    // this wrapper handles, whatever the wrapper's own state is.
    const auto handled = signalSet({SIGINT, SIGQUIT, SIGTERM, SIGHUP});
    sigset_t previous;
    pthread_sigmask(SIG_BLOCK, &handled, &previous);
    struct sigaction forward{}, ignore{};
    forward.sa_handler = forwardSignal; sigemptyset(&forward.sa_mask); forward.sa_flags = SA_RESTART;
    ignore.sa_handler = SIG_IGN; sigemptyset(&ignore.sa_mask);
    struct sigaction oldInt{}, oldQuit{}, oldTerm{}, oldHup{};
    sigaction(SIGINT, &ignore, &oldInt); sigaction(SIGQUIT, &ignore, &oldQuit);
    sigaction(SIGTERM, &forward, &oldTerm); sigaction(SIGHUP, &forward, &oldHup);

    posix_spawnattr_t attributes;
    posix_spawnattr_init(&attributes);
    sigset_t none; sigemptyset(&none);
    posix_spawnattr_setsigmask(&attributes, &none);
    posix_spawnattr_setsigdefault(&attributes, &handled);
    posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF);
    pid_t child = 0;
    const int spawned = posix_spawnp(&child, argv.front(), nullptr, &attributes, argv.data(), environ);
    posix_spawnattr_destroy(&attributes);
    if (spawned != 0) {
        std::fprintf(stderr, "qindaqt-keyringctl: cannot run '%s': %s\n", argv.front(), std::strerror(spawned));
        pthread_sigmask(SIG_SETMASK, &previous, nullptr);
        return CannotExecute;
    }
    childPid = child;
    pthread_sigmask(SIG_SETMASK, &previous, nullptr); // Delivers any signal held while spawning.
    int status = 0;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) { std::perror("qindaqt-keyringctl: waitpid"); return Failure; }
    }
    childPid = 0;
    sigaction(SIGINT, &oldInt, nullptr); sigaction(SIGQUIT, &oldQuit, nullptr);
    sigaction(SIGTERM, &oldTerm, nullptr); sigaction(SIGHUP, &oldHup, nullptr);
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return WIFSIGNALED(status) ? 128 + WTERMSIG(status) : Failure;
}
}
