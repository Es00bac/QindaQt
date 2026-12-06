# Passwords & Keys Settings

The Passwords & Keys route is a native Settings presentation over the public
KeyringGateway and KeyringSettingsModel. It lists Secret Service collections
and authenticated item metadata, while the service owns storage and prompts.
The page never accepts a collection password. Unlock, password change and
delete invoke native or standard Secret Service prompts through the client
boundary. The daemon first shows a [request review](../architecture/keyring-daemon.md#request-identity-and-informed-approval)
with the requesting program, operation and shared access scope. Password entry
requires Continue; Deny request is focused initially.

[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
makes this one keyring that never locks by itself, and the page says so
plainly: "Your keyring stays unlocked until you lock it here or from the top
bar." It has Lock, Unlock and Change password for the selected collection,
Reload, and no control to create a collection (a second keyring cannot exist;
a legacy collection merges into the default the first time both are unlocked).
**Reveal and Copy no longer launch a password prompt while the collection is
unlocked**: the daemon answers at once, provided the native screen is not locked.
Delete still confirms and Change password still asks for the current and new
passwords. The revealed secret is shown only while the model's bounded
reveal window remains active; leaving the route deactivates the model and wipes
its retained SecureBuffer.

Copy uses the GUI-only SensitiveClipboard MIME provider. The route acknowledges
a copy only after that provider takes ownership of the secure buffer. Its
secret marker excludes existing clipboard-history capture, its deadline is
bounded, and teardown clears the platform selection only while the provider
still owns it. A clipboard replacement is preserved. Gateway authority loss or
secret invalidation clears the provider.

The lock-timeout preferences `keyring.lockOnScreenLock` and
`keyring.lockAfterIdleMinutes`, their `KeyringPreferences` adapter and their two
controls are retired: there is no timeout to configure. The schema no longer
defines them and a value stored by an older build is dropped on load without an
error. A visible note still appears when the native screen-lock state is
unavailable or locked, because Reveal and Copy are then disabled
independently of the collection's lock state.

Composition owns a private uniquely named session-bus connection and one
KeyringGateway (no Settings1 client any more). Model, clipboard provider and
gateway are destroyed before that connection is disconnected. This route lifetime prevents its request-token domains from
colliding with other Settings routes and prevents it from disconnecting their
bus.

The public client, prompt and clipboard contracts are described in
[Keyring client](../architecture/keyring-client.md),
[Keyring storage](../architecture/keyring-storage.md), and
[ADR-0302](../adr/0302-native-passwords-keys-client-and-policy.md). Settings
route identity and ordering are in [Settings Center](settings-center.md).

The focused presentation checks construct the route through the normal
Settings QML module and verify the empty/degraded state without reading a real
wallet, entering a password, or connecting to a user's Secret Service. The model
tests check that the creation and preference surfaces are gone.

Reveal and Copy also require the model's public `secretsAllowed` state. The
controls retire their affordance immediately when native privacy authority is
unknown or locked, independently of the collection's lock state;
the backend remains authoritative for every attempted operation. Displayed
availability uses user-facing key store wording.

The installed QML module includes the generated
`qindaqt_settings_keyring_qml.qmltypes` file named by its `qmldir`. The install
rule must use the Qt QML target name so the package installs the metadata that
Qt actually generates. A successful compilation alone does not verify this
contract; package image installation must succeed too.
