# SPDX-License-Identifier: GPL-3.0-or-later
"""Expectations that depend on how the test suite itself was started.

The suite may run under an SSH login (for example an agent on another machine
running it over `ssh`). The keyring then observes an sshd ancestor for every
process descended from the test and notes it in the prompt metadata, so
expected values must account for that. This mirrors the daemon rule: an
ancestor that is another user's, or hides its executable, and whose kernel
process name starts with `sshd`.
"""
import os

SSH_SUFFIX = " (arrived through an SSH login)"

def basename_of_self():
    return os.path.basename(os.readlink("/proc/self/exe"))

def observed_over_ssh():
    """True when this test process's own ancestry would be observed as an SSH login."""
    pid, uid, seen = os.getppid(), os.geteuid(), set()
    for _ in range(32):
        if pid <= 1 or pid in seen:
            return False
        seen.add(pid)
        try:
            with open("/proc/%d/stat" % pid, "rb") as stat:
                text = stat.read()
            foreign = os.stat("/proc/%d" % pid).st_uid != uid
        except OSError:
            return False
        comm, rest = text[text.index(b"(") + 1:text.rindex(b")")], text[text.rindex(b")") + 2:].split()
        try:
            os.readlink("/proc/%d/exe" % pid)
            hidden = False
        except OSError:
            hidden = True
        if (foreign or hidden) and comm.startswith(b"sshd"):
            return True
        if foreign:
            return False
        pid = int(rest[1])
    return False

def expected_source(pid, name=None):
    """The reasonSource of a declaration by `pid` (this interpreter unless `name` is given)."""
    return "%s (PID %d)" % (name or basename_of_self(), pid) + (SSH_SUFFIX if observed_over_ssh() else "")

def expected_unexplained_agent():
    return "A remote SSH session" if observed_over_ssh() else ""
