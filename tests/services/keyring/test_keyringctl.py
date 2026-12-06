#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""qindaqt-keyringctl (ADR-0467) against a real daemon on a private bus.

Only throwaway collections and the scripted prompt helper are used; the live
session bus, keyring and user processes are never touched.
"""
import json
import os
import pathlib
import pty
import select
import signal
import subprocess
import sys
import time
import unittest

import secretstorage
import test_secret_service as protocol
from ssh_ancestry_fixture import SSH_SUFFIX, observed_over_ssh

CTL = pathlib.Path(sys.argv.pop(1)).resolve()
UNLOCKER = r"""
import os, sys, time, secretstorage
time.sleep(float(os.environ.get("QINDAQT_TEST_DELAY", "0")))
secretstorage.get_default_collection(secretstorage.dbus_init()).unlock()
"""

# A command that counts how often it receives one signal, then lives on.
COUNTER = r"""
import signal, sys, time
path, number, seconds = sys.argv[1], getattr(signal, sys.argv[2]), float(sys.argv[3])
def note(*_):
    with open(path, "ab") as counted:
        counted.write(b"x")
signal.signal(number, note)
print("ready", flush=True)
time.sleep(seconds)
"""

def ignored_signals(text):
    """Set of signal numbers named in the SigIgn mask of a /proc status dump."""
    mask = int(next(line for line in text.splitlines() if line.startswith("SigIgn:")).split()[1], 16)
    return {number for number in range(1, 65) if mask & (1 << (number - 1))}

class KeyringctlTest(unittest.TestCase):
    setUp = protocol.SecretServiceTest.setUp
    cleanup = protocol.SecretServiceTest.cleanup
    stop = protocol.SecretServiceTest.stop
    call = protocol.SecretServiceTest.call
    native = protocol.SecretServiceTest.native
    helper = protocol.HELPER
    # The suite itself may run under an SSH login, which the keyring then notes.
    source_pattern = r"^qindaqt-keyringctl \(PID \d+\)" + (SSH_SUFFIX.replace("(", r"\(").replace(")", r"\)") if observed_over_ssh() else "") + "$"

    def start(self):
        previous = protocol.HELPER
        protocol.HELPER = self.helper
        try:
            protocol.SecretServiceTest.start(self)
        finally:
            protocol.HELPER = previous

    def ctl(self, *arguments, env=None, input=None, timeout=60):
        return subprocess.run([str(CTL), *arguments], env=env or self.env, input=input, text=True,
                              capture_output=True, timeout=timeout)

    def prompt_metadata(self):
        return json.loads((self.runtime / "prompt-request.json").read_text())

    def prompts_so_far(self):
        counter = self.runtime / "prompt-count"
        return len(counter.read_text().splitlines()) if counter.exists() else 0

    def collection(self):
        return secretstorage.create_collection(self.connection, "Synthetic keyringctl", "default")

    def test_status_lock_unlock_round_trip(self):
        collection = self.collection()
        result = self.ctl("status")
        self.assertEqual((result.returncode, result.stdout), (0, "unlocked\n"))
        self.assertEqual(self.ctl("lock").returncode, 0)
        self.assertTrue(collection.is_locked())
        result = self.ctl("status")
        self.assertEqual((result.returncode, result.stdout), (1, "locked\n"))
        result = self.ctl("unlock", "--reason", "Open the keyring\nfor tests")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(collection.is_locked())
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["operation"], "unlock")
        self.assertEqual(metadata["reason"], "Open the keyring for tests")
        self.assertRegex(metadata["reasonSource"], self.source_pattern)
        self.assertTrue(metadata["executable"].endswith("/qindaqt-keyringctl"))
        self.assertEqual(self.ctl("status").stdout, "unlocked\n")

    def test_unlock_of_an_unlocked_keyring_asks_nothing(self):
        self.collection()
        before = self.prompts_so_far()
        result = self.ctl("unlock", "--reason", "Already open")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.prompts_so_far(), before)

    def test_denied_unlock_exits_one_and_stays_locked(self):
        self.collection()
        self.stop()
        self.helper = pathlib.Path(__file__).with_name("denying_prompt.py")
        self.start()
        result = self.ctl("unlock", "--reason", "Will be refused")
        self.assertEqual(result.returncode, 1)
        self.assertIn("not unlocked", result.stderr)
        self.assertEqual(self.ctl("status").stdout, "locked\n")

    def test_run_declares_for_its_child_and_returns_child_status(self):
        self.collection()
        self.assertEqual(self.ctl("lock").returncode, 0)
        env = dict(self.env, QINDAQT_TEST_DELAY="1.5")          # the child works for a while first
        result = self.ctl("run", "--reason", "Run reason", "--", sys.executable, "-c", UNLOCKER, env=env)
        self.assertEqual(result.returncode, 0, result.stderr)
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["reason"], "Run reason")
        self.assertRegex(metadata["reasonSource"], self.source_pattern)
        self.assertEqual(self.ctl("status").stdout, "unlocked\n")

    def test_run_passes_through_status_stdio_and_environment(self):
        self.collection()
        self.assertEqual(self.ctl("run", "--reason", "x", "--", "sh", "-c", "exit 7").returncode, 7)
        result = self.ctl("run", "--reason", "x", "--", "sh", "-c", "cat; echo err >&2; echo $QINDAQT_TEST_MARK",
                          env=dict(self.env, QINDAQT_TEST_MARK="marked"), input="from stdin\n")
        self.assertEqual((result.returncode, result.stdout, result.stderr), (0, "from stdin\nmarked\n", "err\n"))
        result = self.ctl("run", "--reason", "x", "--", "sh", "-c", "kill -TERM $$")
        self.assertEqual(result.returncode, 128 + signal.SIGTERM)

    def test_run_exit_127_when_the_command_cannot_start(self):
        self.collection()
        result = self.ctl("run", "--reason", "x", "--", "/nonexistent/qindaqt-binary")
        self.assertEqual(result.returncode, 127)
        self.assertIn("cannot run", result.stderr)

    def test_run_exit_126_when_the_command_exists_but_is_not_executable(self):
        self.collection()
        plain = self.root / "not-executable"
        plain.write_text("#!/bin/sh\necho should not run\n")
        plain.chmod(0o644)
        for target in (plain, self.root):                  # a data file and a directory
            with self.subTest(target=target.name):
                result = self.ctl("run", "--reason", "x", "--", str(target))
                self.assertEqual((result.returncode, result.stdout), (126, ""))
                self.assertIn("cannot run", result.stderr)

    def spawn_wrapper(self, *command, shell_prefix=None, extra_env=None):
        """Start `run -- COMMAND` in its own session (no controlling terminal) and wait for its first output line."""
        argv = [str(CTL), "run", "--reason", "x", "--", *command]
        if shell_prefix:
            argv = ["sh", "-c", shell_prefix + '; exec "$@"', "sh", *argv]
        process = subprocess.Popen(argv, env=dict(self.env, **(extra_env or {})), text=True, start_new_session=True,
                                   stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        self.addCleanup(self.reap, process)
        self.assertEqual(process.stdout.readline().strip(), "ready")
        return process

    def reap(self, process):
        if process.poll() is None:
            process.kill()
        process.wait()
        process.stdout.close()

    def test_sigint_and_sigquit_sent_only_to_the_wrapper_reach_the_command(self):
        self.collection()
        for number in (signal.SIGINT, signal.SIGQUIT):
            with self.subTest(signal=number.name):
                process = self.spawn_wrapper("sh", "-c", "echo ready; exec sleep 60")
                process.send_signal(number)                 # to the wrapper alone, as `kill PID` would
                self.assertEqual(process.wait(timeout=10), 128 + number)

    def test_a_signal_to_the_wrappers_whole_group_reaches_the_command_once(self):
        self.collection()
        for number in (signal.SIGTERM, signal.SIGHUP):
            with self.subTest(signal=number.name):
                counted = self.root / ("count-" + number.name)
                process = self.spawn_wrapper(sys.executable, "-c", COUNTER, str(counted), number.name, "1.5")
                os.killpg(process.pid, number)              # the wrapper leads its session's only group
                self.assertEqual(process.wait(timeout=15), 0)
                self.assertEqual(counted.read_bytes(), b"x")

    def test_terminal_generated_interrupt_reaches_the_command_once(self):
        """With a controlling terminal the command shares the foreground group: the kernel delivers
        Ctrl-C to it directly, and the wrapper must not forward a second copy."""
        self.collection()
        counted = self.root / "count-tty"
        argv = [str(CTL), "run", "--reason", "x", "--", sys.executable, "-c", COUNTER, str(counted), "SIGINT", "2.5"]
        child, master = pty.fork()
        if child == 0:
            try:
                os.execve(str(CTL), argv, self.env)
            finally:
                os._exit(127)
        self.addCleanup(os.close, master)
        seen, deadline = b"", time.monotonic() + 20
        while b"ready" not in seen and time.monotonic() < deadline:
            if select.select([master], [], [], .2)[0]:
                seen += os.read(master, 4096)
        self.assertIn(b"ready", seen)
        os.write(master, b"\x03")                           # the terminal turns this into SIGINT for the group
        deadline = time.monotonic() + 20
        status = None
        while status is None and time.monotonic() < deadline:
            if select.select([master], [], [], .2)[0]:
                try:
                    os.read(master, 4096)
                except OSError:
                    pass
            done, waited = os.waitpid(child, os.WNOHANG)
            status = waited if done else None
        if status is None:
            os.kill(child, signal.SIGKILL); os.waitpid(child, 0)
            self.fail("wrapper did not exit")
        self.assertTrue(os.WIFEXITED(status) and os.WEXITSTATUS(status) == 0, status)
        self.assertEqual(counted.read_bytes(), b"x")

    def test_signals_the_caller_ignored_stay_ignored_for_the_command(self):
        """nohup and background jobs: the command must inherit SIG_IGN, not the default action."""
        self.collection()
        process = self.spawn_wrapper("sh", "-c", "echo ready; grep '^SigIgn' /proc/self/status", shell_prefix='trap "" HUP INT')
        ignored = ignored_signals(process.stdout.read())
        self.assertEqual(process.wait(timeout=10), 0)
        self.assertLessEqual({signal.SIGHUP, signal.SIGINT}, ignored)

    def test_a_hangup_does_not_kill_a_command_that_inherited_ignored_sighup(self):
        self.collection()
        process = self.spawn_wrapper("sh", "-c", "echo ready; sleep 1.5; echo survived", shell_prefix='trap "" HUP')
        process.send_signal(signal.SIGHUP)                   # forwarded, then ignored by the command
        self.assertEqual(process.stdout.read().strip(), "survived")
        self.assertEqual(process.wait(timeout=10), 0)

    def test_a_signal_during_the_declaration_stops_the_command_before_it_starts(self):
        """Signals are held from the first instruction, so one that arrives while the wrapper is
        still talking to the keyring is not lost and the command never runs."""
        self.collection()
        marker = self.root / "command-ran"
        self.daemon.send_signal(signal.SIGSTOP)              # the declaration call now blocks
        try:
            process = subprocess.Popen([str(CTL), "run", "--reason", "x", "--", "sh", "-c", "touch '%s'" % marker],
                                       env=self.env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                       start_new_session=True)
            self.addCleanup(lambda: process.poll() is None and process.kill())
            deadline = time.monotonic() + 20                # wait until SIGTERM is blocked (SigBlk bit 14)
            while time.monotonic() < deadline:
                blocked = next((int(line.split()[1], 16) for line in pathlib.Path("/proc/%d/status" % process.pid).read_text().splitlines()
                                if line.startswith("SigBlk:")), 0)
                if blocked & (1 << (signal.SIGTERM - 1)):
                    break
                time.sleep(.05)
            else:
                self.fail("wrapper never blocked its signals")
            process.send_signal(signal.SIGTERM)
            time.sleep(.3)
        finally:
            self.daemon.send_signal(signal.SIGCONT)
        self.assertEqual(process.wait(timeout=15), 128 + signal.SIGTERM)   # a normal exit, not death by signal
        self.assertFalse(marker.exists())

    def test_run_forwards_sigterm_to_the_child(self):
        self.collection()
        process = subprocess.Popen([str(CTL), "run", "--reason", "x", "--", "sh", "-c", "echo ready; exec sleep 60"],
                                   env=self.env, text=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        try:
            self.assertEqual(process.stdout.readline().strip(), "ready")
            process.send_signal(signal.SIGTERM)
            self.assertEqual(process.wait(timeout=10), 128 + signal.SIGTERM)
        finally:
            if process.poll() is None:
                process.kill(); process.wait()
            process.stdout.close()

    def test_rejected_reason_warns_and_the_command_still_runs(self):
        self.collection()
        result = self.ctl("run", "--reason", "x" * 601, "--", "sh", "-c", "echo ran")
        self.assertEqual((result.returncode, result.stdout), (0, "ran\n"))
        self.assertIn("warning", result.stderr)
        self.assertIn("rejected the reason", result.stderr)

    def test_usage_errors_exit_64_and_help_exits_0(self):
        for arguments in [(), ("bogus",), ("run", "--", "true"), ("run", "--reason", "x"), ("unlock",),
                          ("lock", "--reason", "x"), ("status", "extra")]:
            with self.subTest(arguments=arguments):
                result = self.ctl(*arguments)
                self.assertEqual(result.returncode, 64)
                self.assertIn("Usage", result.stderr)
        result = self.ctl("--help")
        self.assertEqual(result.returncode, 0)
        self.assertIn("--reason", result.stdout)

    def test_unavailable_service_exits_two_and_run_still_runs_the_command(self):
        self.stop()                                        # the bus stays up; no keyring owns the names
        for arguments in [("status",), ("lock",), ("unlock", "--reason", "x")]:
            with self.subTest(arguments=arguments):
                self.assertEqual(self.ctl(*arguments).returncode, 2)
        result = self.ctl("run", "--reason", "x", "--", "sh", "-c", "echo ran")
        self.assertEqual((result.returncode, result.stdout), (0, "ran\n"))
        self.assertIn("warning", result.stderr)

    def test_without_a_bus_socket_the_service_is_unavailable_and_nothing_is_autolaunched(self):
        """No DBUS_SESSION_BUS_ADDRESS and no usable $XDG_RUNTIME_DIR/bus: report unavailable (exit 2);
        never fall back to libdbus's X11 autolaunch or to a bus outside XDG_RUNTIME_DIR."""
        empty = self.root / "empty-runtime"
        empty.mkdir()
        env = {"PATH": os.environ["PATH"], "HOME": str(self.root), "XDG_RUNTIME_DIR": str(empty)}
        for variant in ("missing", "regular file"):
            if variant == "regular file":
                (empty / "bus").write_text("not a socket")     # must be a socket, not merely present
            with self.subTest(bus=variant):
                for arguments in [("status",), ("lock",), ("unlock", "--reason", "x")]:
                    self.assertEqual(self.ctl(*arguments, env=env, timeout=20).returncode, 2, arguments)
                result = self.ctl("run", "--reason", "x", "--", "sh", "-c", "echo ran", env=env, timeout=20)
                self.assertEqual((result.returncode, result.stdout), (0, "ran\n"))
                self.assertIn("warning", result.stderr)

    def test_run_works_from_an_sshd_like_environment(self):
        """No DBUS_SESSION_BUS_ADDRESS, DISPLAY or WAYLAND_DISPLAY: only XDG_RUNTIME_DIR/bus."""
        collection = self.collection()
        collection.lock()
        bus = self.env["DBUS_SESSION_BUS_ADDRESS"]
        env = {"PATH": os.environ["PATH"], "HOME": str(self.root), "XDG_RUNTIME_DIR": str(self.root)}
        self.assertTrue((self.root / "bus").is_socket())
        result = self.ctl("run", "--reason", "Started by sshd", "--", "env", "DBUS_SESSION_BUS_ADDRESS=" + bus,
                          sys.executable, "-c", UNLOCKER, env=env)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(self.prompt_metadata()["reason"], "Started by sshd")
        status = self.ctl("status", env=env)
        self.assertEqual((status.returncode, status.stdout), (0, "unlocked\n"))

if __name__ == "__main__":
    unittest.main()
