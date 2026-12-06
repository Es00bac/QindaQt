#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""ADR-0467: the resident daemon never locks by itself; screen privacy still gates disclosure."""
import json
import pathlib
import select
import subprocess
import sys
import time
import unittest
import test_secret_service as protocol
SETTINGS=pathlib.Path(sys.argv.pop(1)).resolve()
COMPOSITOR=pathlib.Path(sys.argv.pop(1)).resolve()
SCHEMAS=pathlib.Path(sys.argv.pop(1)).resolve()
import secretstorage
from secretstorage.util import exec_prompt
from jeepney import DBusAddress,new_method_call,MessageType
class ResidentTest(unittest.TestCase):
    setUp=protocol.SecretServiceTest.setUp
    call=protocol.SecretServiceTest.call
    native=protocol.SecretServiceTest.native
    control=protocol.SecretServiceTest.control
    stop=protocol.SecretServiceTest.stop
    seed=protocol.SecretServiceTest.seed
    def cleanup(self):
        if hasattr(self,"settings") and self.settings.poll() is None:
            self.settings.terminate();self.settings.wait(timeout=5)
        protocol.SecretServiceTest.cleanup(self)
    def start(self):
        # AGENT-NOTE (ADR-0467): the private Settings1 service stays so the portal tests that
        # reuse this harness keep their environment. Its user file carries the retired
        # keyring.lockOnScreenLock/keyring.lockAfterIdleMinutes values an older build stored:
        # neither the settings service nor the daemon may act on them.
        self.env["XDG_CONFIG_HOME"]=str(self.root/"config")
        self.env["QINDAQT_SETTINGS_SCHEMA_DIR"]=str(SCHEMAS)
        if not hasattr(self,"settings"):
            preferences={"keyring.lockOnScreenLock":True,"keyring.lockAfterIdleMinutes":1}
            target=self.root/"config/qindaqt/settings-v2.json";target.parent.mkdir(parents=True)
            target.write_text(json.dumps({"schemaVersion":2,"layer":"user-overrides","values":preferences}))
            self.settings=subprocess.Popen([str(SETTINGS)],env=self.env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        previous=protocol.HELPER;previous_popen=protocol.subprocess.Popen
        protocol.HELPER=pathlib.Path(__file__).with_name("native_scripted_prompt.py")
        def policy(args,*a,**kw):
            if args[0]==str(protocol.DAEMON): args=args+["--policy-fixture"]
            return previous_popen(args,*a,**kw)
        protocol.subprocess.Popen=policy
        try: protocol.SecretServiceTest.start(self)
        finally: protocol.HELPER=previous;protocol.subprocess.Popen=previous_popen
    def state(self):
        return {key:value[1] for key,value in self.native("GetPolicyState")[0].items()}
    def until(self,predicate):
        deadline=time.monotonic()+5
        while time.monotonic()<deadline:
            if predicate(): return
            time.sleep(.05)
        self.fail("private resident policy did not reach expected state")
    def compositor(self):
        child=subprocess.Popen([str(COMPOSITOR),"qindaqt-7"],env=self.env,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.DEVNULL)
        def stop():
            if child.poll() is None: child.terminate()
            child.wait(timeout=5);child.stdin.close();child.stdout.close()
        self.addCleanup(stop)
        self.assertTrue(select.select([child.stdout],[],[],5)[0]);self.assertEqual(child.stdout.readline(),b"ready\n")
        self.assertTrue(self.native("AttachSessionWithDisplay","s","qindaqt-7")[0])
        self.until(lambda:self.state()["ScreenLockAvailable"] and not self.state()["ScreenLocked"])
        return child
    def command(self,child,value,expected=b"done\n"):
        child.stdin.write(value.encode()+b"\n");child.stdin.flush()
        self.assertTrue(select.select([child.stdout],[],[],5)[0]);self.assertEqual(child.stdout.readline(),expected)
    def collection(self):
        return secretstorage.create_collection(self.connection,"Synthetic login","default")
    def unlock(self):
        deadline=time.monotonic()+5
        while time.monotonic()<deadline:
            if self.control(1,old=b"synthetic-keyring-password")==b"QKR1\0": return
            time.sleep(.6)
        self.fail("private unlock did not succeed")
    def prompts(self):
        count=self.runtime/"prompt-count"
        return len(count.read_text().splitlines()) if count.exists() else 0
    def session(self):
        return self.call("org.freedesktop.Secret.Service","/org/freedesktop/secrets","OpenSession","sv","plain",("s",""))[1]
    def reveal(self,item,session=None):
        prompt=self.native("ReadSecretWithPrompt","oo",item.item_path,session or self.session())[0]
        return exec_prompt(self.connection,prompt,timeout=5)
    def test_state_keeps_the_wire_shape_but_reports_no_automatic_locking(self):
        peer=self.compositor()
        self.until(lambda:self.state()["SettingsAvailable"])
        state=self.state()
        self.assertEqual(set(state),{"SettingsAvailable","ScreenLockAvailable","IdleAvailable","ScreenLocked","LockOnScreenLock","LockAfterIdleMinutes"})
        self.assertFalse(state["LockOnScreenLock"]);self.assertEqual(state["LockAfterIdleMinutes"],0);self.assertFalse(state["IdleAvailable"])
        self.command(peer,"lock");self.until(lambda:self.state()["ScreenLocked"])
        self.assertFalse(self.state()["LockOnScreenLock"]);self.assertEqual(self.state()["LockAfterIdleMinutes"],0)
    def test_screen_lock_idle_and_display_loss_never_lock_a_collection(self):
        peer=self.compositor()
        collection=self.collection();item=collection.create_item("fixture",{},b"synthetic-value")
        for event in ("locking","lock"):
            self.command(peer,event);self.until(lambda:self.state()["ScreenLocked"])
            time.sleep(.3);self.assertFalse(collection.is_locked())
            self.command(peer,"unlock");self.until(lambda:not self.state()["ScreenLocked"])
        self.command(peer,"timeout",b"timeout:0\n") # Nothing ever asked the compositor for idle notifications.
        self.command(peer,"idle");self.command(peer,"resume");time.sleep(.3)
        self.assertFalse(collection.is_locked());self.assertEqual(item.get_secret(),b"synthetic-value")
        self.command(peer,"release");self.until(lambda:not self.state()["ScreenLockAvailable"]);time.sleep(.3)
        self.assertFalse(collection.is_locked());self.assertEqual(item.get_secret(),b"synthetic-value")
    def test_unlocked_reveal_returns_the_secret_without_a_password_prompt(self):
        peer=self.compositor()
        collection=self.collection();item=collection.create_item("fixture",{},b"synthetic-value")
        prompts=self.prompts();session=self.session()
        dismissed,(signature,wire)=self.reveal(item,session)
        self.assertFalse(dismissed);self.assertEqual(signature,"(oayays)")
        self.assertEqual(wire[0],session);self.assertEqual(wire[2],b"synthetic-value")
        self.assertEqual(self.prompts(),prompts);self.assertFalse(collection.is_locked())
    def test_reveal_is_refused_while_the_screen_is_locked_though_the_collection_stays_unlocked(self):
        peer=self.compositor()
        collection=self.collection();item=collection.create_item("fixture",{},b"synthetic-value")
        prompts=self.prompts()
        self.command(peer,"lock");self.until(lambda:self.state()["ScreenLocked"])
        dismissed,(_,wire)=self.reveal(item)
        self.assertTrue(dismissed);self.assertEqual(wire[2],b"")
        self.assertFalse(collection.is_locked());self.assertEqual(self.prompts(),prompts)
        self.command(peer,"unlock");self.until(lambda:not self.state()["ScreenLocked"])
        dismissed,(_,wire)=self.reveal(item)
        self.assertFalse(dismissed);self.assertEqual(wire[2],b"synthetic-value")
    def test_reveal_is_refused_when_the_native_screen_state_is_lost(self):
        peer=self.compositor()
        collection=self.collection();item=collection.create_item("fixture",{},b"synthetic-value")
        # Releasing the compositor's bus name leaves no native lock authority (a dropped
        # socket would heal itself within a moment, ADR-0379, so it is not a stable fixture).
        self.command(peer,"release");self.until(lambda:not self.state()["ScreenLockAvailable"])
        dismissed,(_,wire)=self.reveal(item)
        self.assertTrue(dismissed);self.assertEqual(wire[2],b"");self.assertFalse(collection.is_locked())
    def test_a_locked_collection_still_authenticates_before_reveal(self):
        peer=self.compositor()
        collection=self.collection();item=collection.create_item("fixture",{},b"synthetic-value")
        self.assertEqual(self.control(3),b"QKR1\0");self.assertTrue(collection.is_locked())
        prompts=self.prompts()
        dismissed,(_,wire)=self.reveal(item)
        self.assertFalse(dismissed);self.assertEqual(wire[2],b"synthetic-value")
        self.assertEqual(self.prompts(),prompts+1);self.assertFalse(collection.is_locked())
    def test_fixture_policy_requires_explicit_private_roots(self):
        self.stop()
        result=subprocess.run([str(protocol.DAEMON),"--policy-fixture","--storage-root",str(self.root/"other")],env=self.env,capture_output=True,timeout=5)
        # Current owner collision may reject earlier; either path cannot start
        # another policy process or reach a live Settings bus/user directory.
        self.assertEqual(result.returncode,2)
if __name__=="__main__": unittest.main()
