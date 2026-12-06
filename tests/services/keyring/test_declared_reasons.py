#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Declared reasons and agent recognition (ADR-0467) on a private bus.

A real qindaqt-keyring runs on a throwaway dbus-daemon with the scripted prompt
helper, which records the QMP3 metadata it was given. Only synthetic
collections are used; the live session bus and keyring are never touched.
"""
import json
import os
import pathlib
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
import unittest

import secretstorage
from secretstorage.util import exec_prompt
import test_secret_service as protocol
from ssh_ancestry_fixture import SSH_SUFFIX, basename_of_self, expected_source, expected_unexplained_agent

# A process that declares a reason and then stays connected until stdin closes.
DECLARER = r"""
import sys, secretstorage
from jeepney import DBusAddress, new_method_call
c = secretstorage.dbus_init()
a = DBusAddress("/org/freedesktop/secrets", "org.freedesktop.secrets", "org.qindaqt.Keyring1")
print(c.send_and_get_reply(new_method_call(a, "DeclareReason", "s", (sys.argv[1],))).body[0], flush=True)
sys.stdin.read()
"""
# A process that unlocks the default collection (one keyring prompt).
UNLOCKER = r"""
import secretstorage
c = secretstorage.dbus_init()
secretstorage.get_default_collection(c).unlock()
"""
# Declares, then makes its own keyring request, then waits for stdin to close.
DECLARE_THEN_UNLOCK = DECLARER.replace("sys.stdin.read()", UNLOCKER + "\nprint('unlocked', flush=True)\nsys.stdin.read()")
# Stands in for an sshd session process: after a credential change the kernel
# marks such a process non-dumpable, so /proc/PID is root-owned and its
# executable unreadable, while its name stays readable.
FAKE_SSHD = r"""
import ctypes, subprocess, sys
libc = ctypes.CDLL(None, use_errno=True)
assert libc.prctl(4, 0, 0, 0, 0) == 0                                    # PR_SET_DUMPABLE
assert libc.prctl(15, ctypes.c_char_p(b"sshd-session"), 0, 0, 0) == 0    # PR_SET_NAME
sys.exit(subprocess.run(sys.argv[1:]).returncode)
"""

def wrap(shell, command):
    """argv running `command` (a shell line) under `shell` without exec-optimising it away."""
    return [shell, "-c", command + "; rc=$?; exit $rc"]

def shell_line(argv):
    return " ".join(shlex.quote(part) for part in argv)

class DeclaredReasonTest(unittest.TestCase):
    setUp = protocol.SecretServiceTest.setUp
    cleanup = protocol.SecretServiceTest.cleanup
    stop = protocol.SecretServiceTest.stop
    start = protocol.SecretServiceTest.start
    call = protocol.SecretServiceTest.call
    native = protocol.SecretServiceTest.native

    def declare(self, text, connection=None):
        return self.call("org.qindaqt.Keyring1", "/org/freedesktop/secrets", "DeclareReason", "s", text,
                         connection=connection)[0]

    def prompt_metadata(self):
        return json.loads((self.runtime / "prompt-request.json").read_text())

    def locked_collection(self):
        collection = secretstorage.create_collection(self.connection, "Synthetic reasons", "default")
        collection.lock()
        return collection

    def run_quietly(self, argv):
        subprocess.run(argv, env=self.env, check=True, timeout=40, stdin=subprocess.DEVNULL,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    def unlock_in_child(self, shell=None):
        """Unlock from a child process, optionally with `shell` sitting between it and this test."""
        python = [sys.executable, "-c", UNLOCKER]
        self.run_quietly(wrap(shell, shell_line(python)) if shell else python)

    def agent_binary(self, name):
        directory = pathlib.Path(tempfile.mkdtemp(prefix="agents-", dir=self.root))
        copy = directory / name           # exe resolves symlinks; only a real copy has this basename
        shutil.copy2(pathlib.Path(shutil.which("sh")).resolve(), copy)
        return str(copy)

    def declarer(self, text, script=DECLARER):
        process = subprocess.Popen([sys.executable, "-c", script, text], env=self.env, text=True,
                                   stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        def finish():
            process.stdin.close(); process.wait(timeout=10); process.stdout.close()
        self.addCleanup(finish)
        self.assertEqual(process.stdout.readline().strip(), "True")
        return process

    def test_reason_reaches_prompt_of_child_and_of_the_declarer_itself(self):
        collection = self.locked_collection()
        self.assertTrue(self.declare("  Sync the\n mail   index\t for Ada  "))
        self.unlock_in_child()
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["operation"], "unlock")
        self.assertEqual(metadata["reason"], "Sync the mail index for Ada")
        self.assertEqual(metadata["reasonSource"], expected_source(os.getpid()))
        self.assertNotEqual(metadata["pid"], os.getpid())   # the requester was the child
        self.assertEqual(metadata["agent"], "")             # a reason supplies the why; no agent was seen
        collection.lock()
        self.assertFalse(collection.unlock())                # the declarer asking itself
        self.assertEqual(self.prompt_metadata()["reason"], "Sync the mail index for Ada")
        self.assertEqual(self.prompt_metadata()["pid"], os.getpid())

    def test_reason_reaches_grandchild_and_native_operation(self):
        collection = self.locked_collection()
        collection.unlock()
        item = collection.create_item("fixture", {}, b"synthetic-value")
        self.assertTrue(self.declare("Remove a stale credential"))
        path = self.native("DeleteItemWithPrompt", "o", item.item_path)[0]
        exec_prompt(self.connection, path, timeout=5)
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["operation"], "confirm-delete")
        self.assertEqual(metadata["reason"], "Remove a stale credential")
        collection.lock()
        self.unlock_in_child(shutil.which("sh"))              # test -> sh -> python
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["operation"], "unlock")
        self.assertEqual(metadata["reason"], "Remove a stale credential")

    def test_no_declaration_means_empty_reason_and_agent(self):
        self.locked_collection()
        self.unlock_in_child()
        metadata = self.prompt_metadata()
        self.assertEqual((metadata["reason"], metadata["reasonSource"], metadata["agent"]),
                         ("", "", expected_unexplained_agent()))

    def test_non_descendant_does_not_get_declared_reason(self):
        self.locked_collection()
        self.declarer("Somebody else's task")        # a child of this test, not an ancestor of the requester
        self.unlock_in_child()                       # a sibling of the declarer
        metadata = self.prompt_metadata()
        self.assertEqual((metadata["reason"], metadata["reasonSource"]), ("", ""))

    def test_declaring_child_is_shown_and_its_parent_is_not(self):
        collection = self.locked_collection()
        process = self.declarer("Declared by the middle process", DECLARE_THEN_UNLOCK)
        self.assertEqual(process.stdout.readline().strip(), "unlocked")   # it asked for itself
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["reason"], "Declared by the middle process")
        self.assertEqual(metadata["pid"], process.pid)
        self.assertEqual(metadata["reasonSource"], expected_source(process.pid))
        collection.lock()
        self.assertFalse(collection.unlock())                # its parent, this test, asks: nothing declared
        self.assertEqual(self.prompt_metadata()["reason"], "")

    def test_later_declaration_replaces_and_failed_one_changes_nothing(self):
        collection = self.locked_collection()
        self.assertTrue(self.declare("First reason"))
        self.assertTrue(self.declare("Second reason"))
        self.assertFalse(self.declare("x" * 601))
        self.assertFalse(collection.unlock())
        self.assertEqual(self.prompt_metadata()["reason"], "Second reason")

    def test_empty_reason_withdraws_the_callers_declaration(self):
        collection = self.locked_collection()
        other = secretstorage.dbus_init()
        self.addCleanup(other.close)
        self.assertTrue(self.declare("Held by the second connection", connection=other))
        self.assertTrue(self.declare("Held by the first connection"))
        self.assertFalse(collection.unlock())
        self.assertEqual(self.prompt_metadata()["reason"], "Held by the first connection")   # newest wins
        collection.lock()
        self.assertTrue(self.declare(" \n\t "))             # only whitespace: withdraw this connection's
        self.assertTrue(self.declare(""))                      # idempotent
        self.assertFalse(collection.unlock())
        self.assertEqual(self.prompt_metadata()["reason"], "Held by the second connection")  # the other stands
        collection.lock()
        self.assertTrue(self.declare("", connection=other))
        self.assertFalse(collection.unlock())
        metadata = self.prompt_metadata()
        self.assertEqual((metadata["reason"], metadata["reasonSource"]), ("", ""))
        collection.lock()
        self.assertTrue(self.declare("Declared again after withdrawing"))
        self.assertFalse(collection.unlock())
        self.assertEqual(self.prompt_metadata()["reason"], "Declared again after withdrawing")

    def test_disconnect_removes_declaration(self):
        collection = self.locked_collection()
        other = secretstorage.dbus_init()
        self.assertTrue(self.declare("Declared on a second connection", connection=other))
        self.assertFalse(collection.unlock())
        self.assertEqual(self.prompt_metadata()["reason"], "Declared on a second connection")
        other.close()                                        # same PID, but the connection owned the declaration
        for _ in range(10):
            time.sleep(.2)
            collection.lock()
            collection.unlock()
            if self.prompt_metadata()["reason"] == "":
                return
        self.fail("a disconnected declaration is still shown")

    def test_text_bounds(self):
        emoji = "\U0001F600"
        for text, accepted in [("", True), (" \n\t ", True), ("x", True), ("x" * 600, True), ("x" * 601, False),
                               (" " * 400 + "x" * 600 + "\n" * 400, True), ("é" * 600, True),
                               (emoji * 512, True), (emoji * 513, False), (emoji * 600, False)]:
            with self.subTest(length=len(text), bytes=len(text.encode())):
                self.assertEqual(self.declare(text), accepted)

    def test_sixty_five_connections_the_last_is_refused(self):
        peers = []
        try:
            for index in range(64):
                peer = secretstorage.dbus_init()
                peers.append(peer)
                self.assertTrue(self.declare("Reason %d" % index, connection=peer), index)
            self.assertFalse(self.declare("One too many"))                       # the 65th live declaration
            self.assertTrue(self.declare("Replacement stays allowed", connection=peers[0]))
            peers.pop().close()
            deadline = time.monotonic() + 5
            while time.monotonic() < deadline and not self.declare("Room again"):
                time.sleep(.1)
            self.assertTrue(self.declare("Room again"))
        finally:
            for peer in peers:
                peer.close()

    def test_agent_recognised_from_ancestry_and_nearest_wins(self):
        collection = self.locked_collection()
        claude, codex = self.agent_binary("claude"), self.agent_binary("codex")
        self.unlock_in_child(claude)
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["agent"], "Claude Code")
        self.assertEqual(metadata["reason"], "")             # an agent alone supplies no reason
        collection.lock()
        self.unlock_in_child(codex)
        self.assertEqual(self.prompt_metadata()["agent"], "Codex")
        collection.lock()
        inner = wrap(claude, shell_line([sys.executable, "-c", UNLOCKER]))
        self.run_quietly(wrap(codex, shell_line(inner)))     # codex -> claude -> python
        self.assertEqual(self.prompt_metadata()["agent"], "Claude Code")

    def test_agent_and_reason_travel_together(self):
        self.locked_collection()
        self.assertTrue(self.declare("Nightly report"))
        self.unlock_in_child(self.agent_binary("hermes"))
        metadata = self.prompt_metadata()
        self.assertEqual((metadata["agent"], metadata["reason"]), ("Hermes", "Nightly report"))
        self.assertEqual(metadata["reasonSource"], expected_source(os.getpid()))

    def fake_sshd(self, *argv):
        self.run_quietly([sys.executable, "-c", FAKE_SSHD, *argv])

    def test_ssh_login_ancestor_is_reported_when_nothing_else_explains_it(self):
        self.locked_collection()
        self.fake_sshd(sys.executable, "-c", UNLOCKER)
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["agent"], "A remote SSH session")
        self.assertEqual((metadata["reason"], metadata["reasonSource"]), ("", ""))

    def test_ssh_login_is_noted_on_a_declared_reason(self):
        self.locked_collection()
        self.fake_sshd(sys.executable, "-c", DECLARE_THEN_UNLOCK, "Index the remote mail")
        metadata = self.prompt_metadata()
        self.assertEqual(metadata["reason"], "Index the remote mail")
        self.assertTrue(metadata["reasonSource"].endswith(" (arrived through an SSH login)"), metadata["reasonSource"])
        self.assertTrue(metadata["reasonSource"].startswith(basename_of_self() + " (PID "))
        self.assertEqual(metadata["reasonSource"].count(SSH_SUFFIX), 1)      # noted once, however it was reached
        self.assertEqual(metadata["agent"], "")

    def test_ssh_login_never_hides_a_recognised_agent(self):
        self.locked_collection()
        self.fake_sshd(*wrap(self.agent_binary("claude"), shell_line([sys.executable, "-c", UNLOCKER])))
        self.assertEqual(self.prompt_metadata()["agent"], "Claude Code")

    def test_a_non_ssh_process_that_hides_its_executable_is_not_reported_as_ssh(self):
        self.locked_collection()
        self.run_quietly([sys.executable, "-c", FAKE_SSHD.replace("sshd-session", "fakedaemon"), sys.executable, "-c", UNLOCKER])
        self.assertEqual(self.prompt_metadata()["agent"], expected_unexplained_agent())

if __name__ == "__main__":
    unittest.main()
