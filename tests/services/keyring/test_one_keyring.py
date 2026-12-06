#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ADR-0467 one keyring / one password on private buses and synthetic collections only."""
import json
import os
import pathlib
import stat
import sys
import time
import unittest
import test_secret_service as protocol
import secretstorage
from jeepney import DBusErrorResponse

PASSWORD = protocol.PASSWORD
OTHER = "second-synthetic-password"
SIGN_IN = b"synthetic-sign-in-token"
PYTHON = os.path.realpath(sys.executable)

class OneKeyringTest(unittest.TestCase):
    setUp = protocol.SecretServiceTest.setUp
    cleanup = protocol.SecretServiceTest.cleanup
    call = protocol.SecretServiceTest.call
    native = protocol.SecretServiceTest.native
    control = protocol.SecretServiceTest.control
    stop = protocol.SecretServiceTest.stop
    seed = protocol.SecretServiceTest.seed
    path_of = protocol.SecretServiceTest.path_of
    collection_ids = protocol.SecretServiceTest.collection_ids
    wait_until = protocol.SecretServiceTest.wait_until
    extra_daemon_args = ()

    def start(self):
        previous = protocol.HELPER
        protocol.HELPER = pathlib.Path(__file__).with_name("one_keyring_prompt.py")
        try: protocol.SecretServiceTest.start(self)
        finally: protocol.HELPER = previous

    # -- helpers -------------------------------------------------------------------------
    def passwords(self, table):
        (self.runtime/"prompt-passwords.json").write_text(json.dumps(table))

    def requests(self):
        log = self.runtime/"prompt-requests.jsonl"
        return [json.loads(line) for line in log.read_text().splitlines()] if log.exists() else []

    def default(self):
        return secretstorage.get_default_collection(self.connection)

    def items(self, collection):
        return {item.get_attributes()["app"]: item.get_secret() for item in collection.get_all_items()}

    def login_file(self):
        return (self.storage/"login.qkr").read_bytes()

    def one_login(self, items=()):
        return {"id":"login","label":"Login","password":PASSWORD,"items":list(items)}

    def entry(self, item_id, app, secret):
        return {"id":item_id,"label":app,"attributes":{"app":app},"secret":secret}

    # -- one keyring: creation -------------------------------------------------------------
    def test_creation_returns_the_default_without_a_prompt_or_a_rename(self):
        first = secretstorage.create_collection(self.connection,"Synthetic login","default")
        self.assertEqual(first.collection_path,self.path_of("login"))
        self.assertEqual(len(self.requests()),1) # Only the very first creation asked for a password.
        for label, alias in (("Another keyring",""),("Imported wallet","imported"),("Third","default")):
            again = secretstorage.create_collection(self.connection,label,alias)
            self.assertEqual(again.collection_path,first.collection_path)
        self.assertEqual(first.get_label(),"Synthetic login")
        self.assertEqual(self.collection_ids(),{"login","session"})
        self.assertEqual(len(self.requests()),1)
        self.assertEqual(list(self.storage.glob("*.qkr")),[self.storage/"login.qkr"])

    def test_creation_returns_a_locked_default_too_and_session_alias_is_volatile(self):
        self.seed([self.one_login()])
        locked = secretstorage.create_collection(self.connection,"Other","")
        self.assertEqual(locked.collection_path,self.path_of("login"))
        self.assertTrue(locked.is_locked())
        volatile = secretstorage.create_collection(self.connection,"ignored","session")
        self.assertEqual(volatile.collection_path,self.path_of("session"))
        self.assertEqual(self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","ReadAlias","s","session"),
                         (self.path_of("session"),))
        self.assertFalse(self.requests())

    def test_first_creation_without_alias_still_becomes_the_default(self):
        collection = secretstorage.create_collection(self.connection,"First keyring","")
        self.assertEqual(self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","ReadAlias","s","default"),
                         (collection.collection_path,))
        self.assertEqual(self.collection_ids(),{"login","session"})

    # -- one keyring: automatic merge --------------------------------------------------------
    def test_unlocking_a_separate_collection_merges_it_with_backup_ids_aliases_and_restart(self):
        self.passwords({"login":PASSWORD,"second":OTHER})
        self.seed([self.one_login([self.entry("shared","kept","kept-secret")]),
                   {"id":"second","label":"Second","password":OTHER,"items":[
                       self.entry("shared","moved","moved-secret"),self.entry("only-second","extra","extra-secret")]}],
                  aliases={"default":"login","legacy":"second"})
        before = (self.storage/"second.qkr").read_bytes()
        default = self.default()
        second = secretstorage.Collection(self.connection,self.path_of("second"))
        self.assertTrue(default.is_locked() and second.is_locked())
        self.assertFalse(default.unlock())
        self.assertEqual(self.collection_ids(),{"login","second","session"}) # the default alone merges nothing
        self.assertFalse(second.unlock())  # A different password: this unlock is the merge.
        self.wait_until(lambda: self.collection_ids()=={"login","session"})
        self.assertEqual(self.items(default),{"kept":b"kept-secret","moved":b"moved-secret","extra":b"extra-secret"})
        # The clashing ID kept the default's item; the other copy has a fresh ID.
        item_ids = {item.item_path.rsplit("/",1)[1] for item in default.get_all_items()}
        self.assertIn("i"+b"shared".hex(),item_ids)
        self.assertEqual(len(item_ids),3)
        self.assertEqual(self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","ReadAlias","s","legacy"),
                         (self.path_of("login"),))
        # Encrypted backup first: source file and catalog, 0700/0600.
        backups = self.root/"keyring-backups"
        snapshots = [entry for entry in backups.iterdir()]
        self.assertEqual(len(snapshots),1)
        self.assertEqual(sorted(entry.name for entry in snapshots[0].iterdir()),["catalog.json","second.qkr"])
        self.assertEqual(stat.S_IMODE(backups.stat().st_mode),0o700)
        self.assertEqual(stat.S_IMODE(snapshots[0].stat().st_mode),0o700)
        for entry in snapshots[0].iterdir():
            self.assertEqual(stat.S_IMODE(entry.stat().st_mode),0o600)
        self.assertEqual((snapshots[0]/"second.qkr").read_bytes(),before)
        self.assertNotIn(b"moved-secret",(snapshots[0]/"second.qkr").read_bytes())
        self.assertEqual([file.name for file in self.storage.glob("*.qkr")],["login.qkr"])
        # Durable: one collection after a restart, with every item.
        self.stop(); self.start()
        self.assertEqual(self.collection_ids(),{"login","session"})
        default = self.default()
        self.assertFalse(default.unlock())
        self.assertEqual(self.items(default),{"kept":b"kept-secret","moved":b"moved-secret","extra":b"extra-secret"})

    def test_merge_waits_for_the_default_to_be_unlocked_too(self):
        self.passwords({"login":PASSWORD,"second":OTHER})
        self.seed([self.one_login(),{"id":"second","label":"Second","password":OTHER,
                                    "items":[self.entry("a","moved","moved-secret")]}])
        second = secretstorage.Collection(self.connection,self.path_of("second"))
        self.assertFalse(second.unlock())
        time.sleep(0.5)
        self.assertEqual(self.collection_ids(),{"login","second","session"})
        self.assertFalse(self.default().unlock())
        self.wait_until(lambda: self.collection_ids()=={"login","session"})
        self.assertEqual(self.items(self.default()),{"moved":b"moved-secret"})

    def test_failed_backup_prevents_the_merge_and_the_next_unlock_retries_it(self):
        readonly = self.root/"readonly"
        readonly.mkdir(mode=0o500)
        self.addCleanup(lambda: readonly.chmod(0o700))
        self.extra_daemon_args = ["--backup-root",str(readonly/"keyring-backups")]
        self.seed([self.one_login([self.entry("a","kept","kept-secret")]),
                   {"id":"second","label":"Second","password":PASSWORD,"items":[self.entry("b","moved","moved-secret")]}])
        second = secretstorage.Collection(self.connection,self.path_of("second"))
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x00")
        self.wait_until(lambda: not second.is_locked())
        time.sleep(0.6)
        self.assertEqual(self.collection_ids(),{"login","second","session"}) # nothing merged without a backup
        self.assertFalse((readonly/"keyring-backups").exists())
        self.assertEqual(self.items(self.default()),{"kept":b"kept-secret"})
        readonly.chmod(0o700)
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x00") # the next unlock retries
        self.wait_until(lambda: self.collection_ids()=={"login","session"})
        self.assertEqual(self.items(self.default()),{"kept":b"kept-secret","moved":b"moved-secret"})
        self.assertEqual(len(list((readonly/"keyring-backups").iterdir())),1)

    # -- one password -------------------------------------------------------------------------
    def adoption_daemon(self, trusted=True):
        if trusted: self.extra_daemon_args = ["--pam-helper",PYTHON]
        self.seed([self.one_login([self.entry("a","kept","kept-secret")])])

    def wait_for_rekey(self, original):
        self.wait_until(lambda: self.login_file()!=original,12)
        time.sleep(0.3)

    def test_pam_rejected_token_becomes_the_keyring_password_after_the_next_unlock(self):
        self.adoption_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01") # sign-in password differs from the keyring password
        default = self.default()
        self.assertTrue(default.is_locked())
        self.assertFalse(default.unlock())
        self.assertTrue(self.requests()[-1]["adoptsLoginPassword"])
        self.wait_for_rekey(original)
        self.assertFalse(default.is_locked())
        self.assertEqual(self.items(default),{"kept":b"kept-secret"})
        # Signing in now unlocks the keyring.
        self.assertEqual(self.control(3),b"QKR1\x00")
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x00")
        self.assertEqual(self.items(self.default()),{"kept":b"kept-secret"})
        # Adoption happens once: the token was wiped after the rekey.
        self.assertEqual(self.control(3),b"QKR1\x00")
        self.passwords({"login":SIGN_IN.decode()})
        self.assertFalse(self.default().unlock())
        self.assertFalse(self.requests()[-1]["adoptsLoginPassword"])
        # The previous keyring password no longer opens it.
        self.assertEqual(self.control(3),b"QKR1\x00")
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x01")

    def test_a_token_from_any_other_peer_is_never_retained(self):
        self.adoption_daemon(trusted=False)  # The Python peer is not the configured PAM helper.
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        self.assertFalse(self.default().unlock())
        self.assertFalse(self.requests()[-1]["adoptsLoginPassword"])
        time.sleep(2.5)
        self.assertEqual(self.login_file(),original)

    def assert_not_adopted(self, original):
        self.assertFalse(self.default().unlock())
        self.assertFalse(self.requests()[-1]["adoptsLoginPassword"])
        time.sleep(2.5)
        self.assertEqual(self.login_file(),original)

    def test_an_explicit_secret_service_lock_wipes_the_retained_token(self):
        self.adoption_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        self.default().lock()
        self.assert_not_adopted(original)

    def test_an_explicit_control_lock_wipes_the_retained_token(self):
        self.adoption_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        self.assertEqual(self.control(3),b"QKR1\x00")
        self.assert_not_adopted(original)

    def test_an_explicit_password_change_is_never_overridden_by_the_sign_in_token(self):
        self.adoption_daemon()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        session = self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","OpenSession","sv","plain",("s",""))[1]
        self.assertEqual(self.native("ChangePassword","o(oayays)(oayays)",self.path_of("login"),
            (session,b"",PASSWORD.encode(),"text/plain"),(session,b"",b"owner-chosen-password","text/plain")),(True,))
        changed = self.login_file()
        time.sleep(2.5)
        self.assertEqual(self.login_file(),changed) # nothing re-keyed it to the sign-in token
        self.assertEqual(self.control(3),b"QKR1\x00")
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=b"owner-chosen-password"),b"QKR1\x00")
        self.assertEqual(self.control(3),b"QKR1\x00")
        self.passwords({"login":"owner-chosen-password"})
        self.assertFalse(self.default().unlock())
        self.assertFalse(self.requests()[-1]["adoptsLoginPassword"])

if __name__ == "__main__":
    unittest.main(verbosity=2)
