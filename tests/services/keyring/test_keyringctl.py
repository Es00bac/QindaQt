#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""qindaqt-keyringctl (ADR-0467) against a real daemon on a private bus.

Only throwaway collections and the scripted prompt helper are used; the live
session bus, keyring and user processes are never touched.
"""
import json
import os
import pathlib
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
