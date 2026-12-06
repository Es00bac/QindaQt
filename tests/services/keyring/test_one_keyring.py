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
        target_before = self.login_file()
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
        # The source, the target as it was before the merge, and the catalog.
        self.assertEqual(sorted(entry.name for entry in snapshots[0].iterdir()),["catalog.json","login.qkr","second.qkr"])
        self.assertEqual(stat.S_IMODE(backups.stat().st_mode),0o700)
        self.assertEqual(stat.S_IMODE(snapshots[0].stat().st_mode),0o700)
        for entry in snapshots[0].iterdir():
            self.assertEqual(stat.S_IMODE(entry.stat().st_mode),0o600)
        self.assertEqual((snapshots[0]/"second.qkr").read_bytes(),before)
        self.assertEqual((snapshots[0]/"login.qkr").read_bytes(),target_before)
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
    # AGENT-NOTE: nothing here relies on who the control peer is. The daemon cannot tell the PAM helper
    # from any same-UID process, so a rejected token is only a hint and the keyring is re-keyed
    # solely to a sign-in password the owner TYPES into the unlock prompt and that equals the hint.
    def hinted_daemon(self):
        self.seed([self.one_login([self.entry("a","kept","kept-secret")])])

    def wait_for_rekey(self, original):
        self.wait_until(lambda: self.login_file()!=original,12)
        time.sleep(0.3)

    def test_typing_the_observed_sign_in_password_re_keys_the_keyring(self):
        self.hinted_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01") # sign-in password differs from the keyring password
        self.passwords({"login":PASSWORD,"signin":SIGN_IN.decode()})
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
        # Adoption happens once: the hint was wiped after the rekey.
        self.assertEqual(self.control(3),b"QKR1\x00")
        self.passwords({"login":SIGN_IN.decode()})
        self.assertFalse(self.default().unlock())
        self.assertFalse(self.requests()[-1]["adoptsLoginPassword"])
        # The previous keyring password no longer opens it.
        self.assertEqual(self.control(3),b"QKR1\x00")
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x01")

    def test_a_planted_token_is_never_adopted(self):
        # Any process can plant a hint. The owner's real sign-in password is not the planted text,
        # so nothing may change; the stale hint is dropped instead of nagging again.
        self.hinted_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=b"attacker-chosen-token"),b"QKR1\x01")
        self.passwords({"login":PASSWORD,"signin":"the-owners-real-sign-in"})
        self.assertFalse(self.default().unlock())
        self.assertTrue(self.requests()[-1]["adoptsLoginPassword"])
        time.sleep(2.5)
        self.assertEqual(self.login_file(),original)
        self.assertEqual(self.control(3),b"QKR1\x00")
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=b"attacker-chosen-token"),b"QKR1\x01") # not the keyring password
        self.assertEqual(self.control(3),b"QKR1\x00")
        self.assertFalse(self.default().unlock())
        self.assertEqual(self.items(self.default()),{"kept":b"kept-secret"})

    def test_leaving_the_sign_in_field_empty_just_unlocks(self):
        self.hinted_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        self.passwords({"login":PASSWORD,"signin":""})
        default = self.default()
        self.assertFalse(default.unlock())
        self.assertTrue(self.requests()[-1]["adoptsLoginPassword"])
        time.sleep(2.5)
        self.assertEqual(self.login_file(),original)
        self.assertFalse(default.is_locked())
        self.assertEqual(self.items(default),{"kept":b"kept-secret"})

    def test_a_wrong_keyring_password_changes_nothing_even_with_a_matching_sign_in_password(self):
        self.hinted_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        self.passwords({"login":"not-the-keyring-password","signin":SIGN_IN.decode()})
        default = self.default()
        self.assertTrue(default.unlock()) # dismissed: the keyring password was wrong
        time.sleep(2.5)
        self.assertTrue(default.is_locked())
        self.assertEqual(self.login_file(),original)

    def assert_not_adopted(self, original):
        self.passwords({"login":PASSWORD,"signin":SIGN_IN.decode()})
        self.assertFalse(self.default().unlock())
        self.assertFalse(self.requests()[-1]["adoptsLoginPassword"]) # nothing was offered
        time.sleep(2.5)
        self.assertEqual(self.login_file(),original)

    def test_an_explicit_secret_service_lock_wipes_the_hint(self):
        self.hinted_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        self.default().lock()
        self.assert_not_adopted(original)

    def test_an_explicit_control_lock_wipes_the_hint(self):
        self.hinted_daemon()
        original = self.login_file()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        self.assertEqual(self.control(3),b"QKR1\x00")
        self.assert_not_adopted(original)

    def test_an_explicit_password_change_is_never_overridden_by_the_sign_in_hint(self):
        self.hinted_daemon()
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01")
        session = self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","OpenSession","sv","plain",("s",""))[1]
        self.assertEqual(self.native("ChangePassword","o(oayays)(oayays)",self.path_of("login"),
            (session,b"",PASSWORD.encode(),"text/plain"),(session,b"",b"owner-chosen-password","text/plain")),(True,))
        changed = self.login_file()
        time.sleep(2.5)
        self.assertEqual(self.login_file(),changed) # nothing re-keyed it to the sign-in password
        self.assertEqual(self.control(3),b"QKR1\x00")
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=b"owner-chosen-password"),b"QKR1\x00")
        self.assertEqual(self.control(3),b"QKR1\x00")
        self.passwords({"login":"owner-chosen-password","signin":SIGN_IN.decode()})
        self.assertFalse(self.default().unlock())
        self.assertFalse(self.requests()[-1]["adoptsLoginPassword"])

    # -- an unlocked keyring is never locked by a failed password check -------------------------
    def test_pam_reauthentication_with_another_password_leaves_an_unlocked_keyring_unlocked(self):
        self.hinted_daemon()
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x00")
        default = self.default()
        self.assertFalse(default.is_locked())
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=SIGN_IN),b"QKR1\x01") # the screen-unlock re-authentication
        self.assertFalse(default.is_locked())
        self.assertEqual(self.items(default),{"kept":b"kept-secret"})
        time.sleep(0.6)
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x00") # the right one still works

    def test_a_wrong_old_password_leaves_an_unlocked_keyring_unlocked(self):
        self.hinted_daemon()
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x00")
        original = self.login_file()
        time.sleep(0.6)
        session = self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","OpenSession","sv","plain",("s",""))[1]
        self.assertEqual(self.native("ChangePassword","o(oayays)(oayays)",self.path_of("login"),
            (session,b"",b"not-the-password","text/plain"),(session,b"",b"never-applied","text/plain")),(False,))
        default = self.default()
        self.assertFalse(default.is_locked())
        self.assertEqual(self.items(default),{"kept":b"kept-secret"})
        self.assertEqual(self.login_file(),original)

    def test_a_password_change_for_a_collection_that_merges_away_ends_cleanly(self):
        # Unlocking `second` for the change merges it into the unlocked default at once, so the
        # prompt's later rekey and relock find no such collection. That used to throw out of a
        # timer callback and end the daemon.
        from secretstorage.util import exec_prompt
        self.passwords({"login":PASSWORD,"second":OTHER})
        self.seed([self.one_login([self.entry("a","kept","kept-secret")]),
                   {"id":"second","label":"Second","password":OTHER,"items":[self.entry("b","moved","moved-secret")]}])
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x00")
        time.sleep(1.3) # let the ADR-0343 fan-out try (and fail) its password so KDF pacing is clear
        prompt = self.native("ChangePasswordWithPrompt","o",self.path_of("second"))[0]
        dismissed,_ = exec_prompt(self.connection,prompt,timeout=10)
        self.assertTrue(dismissed)
        time.sleep(0.5)
        self.assertIsNone(self.daemon.poll())
        self.assertEqual(self.collection_ids(),{"login","session"})
        self.assertEqual(self.items(self.default()),{"kept":b"kept-secret","moved":b"moved-secret"})

    # -- deleting the keyring ---------------------------------------------------------------------
    def test_standard_delete_refuses_the_default_and_the_last_persistent_collection(self):
        self.extra_daemon_args = self.unmergeable_backup_root()
        self.seed([self.one_login([self.entry("a","kept","kept-secret")]),
                   {"id":"second","label":"Second","password":PASSWORD,"items":[self.entry("b","extra","extra-secret")]}])
        default = self.default()
        second = secretstorage.Collection(self.connection,self.path_of("second"))
        self.assertEqual(self.control(1,old=PASSWORD.encode()),b"QKR1\x00")
        self.wait_until(lambda: not second.is_locked())
        time.sleep(0.4)
        self.assertEqual(self.collection_ids(),{"login","second","session"}) # merge refused: no backup
        with self.assertRaises(DBusErrorResponse):
            secretstorage.Collection(self.connection,self.path_of("login")).delete()
        self.assertTrue((self.storage/"login.qkr").exists())
        second.delete() # a non-default collection may still be deleted while another persistent one remains
        self.assertEqual(self.collection_ids(),{"login","session"})
        self.assertFalse((self.storage/"second.qkr").exists())
        self.assertEqual(self.items(default),{"kept":b"kept-secret"})

    def test_standard_delete_refuses_the_only_persistent_collection_even_without_a_default(self):
        self.seed([{"id":"second","label":"Second","password":PASSWORD,"items":[self.entry("b","extra","extra-secret")]}],aliases={})
        second = secretstorage.Collection(self.connection,self.path_of("second"))
        self.assertEqual(self.control(1,collection="second",old=PASSWORD.encode()),b"QKR1\x00")
        with self.assertRaises(DBusErrorResponse):
            second.delete()
        self.assertTrue((self.storage/"second.qkr").exists())

    # -- the merge only runs into the login collection --------------------------------------------
    def test_no_automatic_merge_when_the_default_is_not_login(self):
        # The PAM helper and the Secret portal hard-code `login`; merging into another default would strand them.
        self.seed([{"id":"main","label":"Main","password":PASSWORD,"items":[self.entry("a","kept","kept-secret")]},
                   {"id":"second","label":"Second","password":PASSWORD,"items":[self.entry("b","extra","extra-secret")]}],
                  aliases={"default":"main"})
        self.assertEqual(self.control(1,collection="main",old=PASSWORD.encode()),b"QKR1\x00")
        second = secretstorage.Collection(self.connection,self.path_of("second"))
        self.wait_until(lambda: not second.is_locked())
        time.sleep(1.0)
        self.assertEqual(self.collection_ids(),{"main","second","session"})
        self.assertFalse((self.root/"keyring-backups").exists())

    # -- queued requests whose premise is gone ----------------------------------------------------
    def test_a_queued_create_request_is_answered_with_the_default_created_meanwhile(self):
        from jeepney import DBusAddress, new_method_call, MessageType
        from jeepney.bus_messages import MatchRule
        service = "org.freedesktop.Secret.Service"
        root = "/org/freedesktop/secrets"
        properties = {"org.freedesktop.Secret.Collection.Label":("s","Queued keyring")}
        first = self.call(service,root,"CreateCollection","a{sv}s",properties,"")[1]
        second = self.call(service,root,"CreateCollection","a{sv}s",properties,"")[1]
        self.assertNotEqual(first,"/"); self.assertNotEqual(second,"/")
        rules = [MatchRule(type=MessageType.signal,interface="org.freedesktop.Secret.Prompt",member="Completed",path=path)
                 for path in (first,second)]
        with self.connection.filter(rules[0]) as queue_first, self.connection.filter(rules[1]) as queue_second:
            for path in (first,second):
                self.connection.send_and_get_reply(new_method_call(
                    DBusAddress(path,"org.freedesktop.secrets","org.freedesktop.Secret.Prompt"),"Prompt","s",("",)))
            one = self.connection.recv_until_filtered(queue_first,timeout=8)
            two = self.connection.recv_until_filtered(queue_second,timeout=8)
        self.assertFalse(one.body[0]); self.assertFalse(two.body[0])
        self.assertEqual(one.body[1][1],self.path_of("login"))
        self.assertEqual(two.body[1][1],self.path_of("login")) # no second keyring, no second password prompt
        self.assertEqual(len(self.requests()),1)
        self.assertEqual(self.collection_ids(),{"login","session"})

    def test_a_queued_reveal_whose_collection_merged_away_fails_before_asking_for_a_password(self):
        from jeepney import DBusAddress, new_method_call, MessageType
        from jeepney.bus_messages import MatchRule
        self.passwords({"login":PASSWORD,"second":OTHER})
        self.seed([self.one_login(),{"id":"second","label":"Second","password":OTHER,
                                    "items":[self.entry("a","moved","moved-secret")]}])
        session = self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","OpenSession","sv","plain",("s",""))[1]
        item = self.path_of("second")+"/i"+b"a".hex()
        prompt = self.native("ReadSecretWithPrompt","oo",item,session)[0]   # queued while "second" still exists
        self.assertFalse(self.default().unlock())
        second = secretstorage.Collection(self.connection,self.path_of("second"))
        self.assertFalse(second.unlock())                                     # the merge removes it
        self.wait_until(lambda: self.collection_ids()=={"login","session"})
        asked = len(self.requests())
        rule = MatchRule(type=MessageType.signal,interface="org.freedesktop.Secret.Prompt",member="Completed",path=prompt)
        with self.connection.filter(rule) as queue:
            self.connection.send_and_get_reply(new_method_call(
                DBusAddress(prompt,"org.freedesktop.secrets","org.freedesktop.Secret.Prompt"),"Prompt","s",("",)))
            result = self.connection.recv_until_filtered(queue,timeout=8)
        self.assertTrue(result.body[0])                       # dismissed
        self.assertEqual(result.body[1][1][2],b"")            # no secret
        self.assertEqual(len(self.requests()),asked)          # and no password prompt was started

    def unmergeable_backup_root(self):
        return protocol.SecretServiceTest.unmergeable_backup_root(self)

if __name__ == "__main__":
    unittest.main(verbosity=2)
