# Native keyring daemon

`qindaqt-keyring` provides the standard Secret Service and native
`org.qindaqt.Keyring1` interfaces at `/org/freedesktop/secrets`. Its
[storage core](keyring-storage.md) is a separate transport-free target;
the daemon only consumes that public API. This source delivery is qualified
on private buses with synthetic collections. Packaging, live provider
replacement, installed PAM integration, full Passwords & Keys Settings, Secret portal routing and
existing-wallet import are separate program boundaries. Nothing in these
tests reads a real wallet or activates a live service.

[ADR-0296](../adr/0296-native-keyring-daemon-boundary.md) supersedes the
provider/lifecycle/prompt choice in ADR-0135 for native deployments. A
distribution must reconcile its Secret Service activation files before
deploying; two providers are not a supported configuration.

## QtKeychain clients

QindaMail and other QtKeychain applications can use this standard Secret
Service provider under `XDG_CURRENT_DESKTOP=QindaQt`. Gentoo must build
`dev-libs/qtkeychain` with `USE=keyring` to include the libsecret backend;
without it, QtKeychain 0.17.0 can activate KWallet despite native Secret Service
ownership. The native overlay profile enables this flag. Rebuild the package
through Portage after syncing the profile, then restart affected applications:
QtKeychain caches backend selection for the lifetime of each process. This
feature change does not migrate credentials or enable plaintext fallback.

Preserved KWallet `Password` imports retain their original folder/key/type
attributes and serialized `QString` value. A QtKeychain plaintext-schema lookup
alone does not locate or decode these records. QindaOffice's October 4 Mail
adapter (`f1f3492b`, Office decision D-067) attempts this compatibility read only
after the primary lookup returns NotFound. It pins equal native and standard
service owners, requires a unique exact type-1 import, uses the ordinary native
Unlock/Prompt path, and bounds and validates the typed value before delivery.
New writes remain in QtKeychain's primary namespace; preserved imports are
immutable. Account removal reports a visible cleanup warning when an imported
credential remains. Office's integrated 12 Mail CTests/246 Qt checks cover this
client contract; they do not qualify live collection unlock or server sign-in.

The user service and socket install to `${KDE_INSTALL_SYSTEMDUSERUNITDIR}`.
On multilib hosts, `${CMAKE_INSTALL_LIBDIR}/systemd/user` can resolve to
`lib64/systemd/user`, outside systemd's user-unit search path. D-Bus activation
then fails even though the service files are present.

## Components and ownership

The repository owns encrypted collection persistence, aliases and catalog
visibility. The virtual-object dispatcher owns wire methods and properties;
session crypto owns only negotiated keys; prompt policy owns owner-scoped
requests; the asynchronous prompt-process adapter owns helper lifetime; and
the peer control server owns one bounded frame per connection. These
collaborators run on one Qt event-loop thread. Borrowed repository item/secret
views expire on mutation, lock, load or destruction and must not cross an
event-loop boundary. Prompt callbacks transfer move-only secure password
buffers. QObject context and ticket generations fence delayed callbacks.

The standard XML in `src/services/keyring/data/api.xml` declares services,
collections, items, sessions, aliases, prompts, properties and signals.
The virtual-object dispatcher answers the standard
`org.freedesktop.DBus.Introspectable.Introspect` call with a complete XML node
for the requested object. Clients can discover `org.qindaqt.Keyring1` at the
service root and the Secret Service collection interface at collection paths;
unknown paths still fail closed.
Plain sessions and actual DH negotiation are supported. Encryption follows
the [Secret Service specification](https://specifications.freedesktop.org/secret-service/latest-single/):
RFC2409 group2 DH, a padded 128-byte shared value, HKDF-SHA256 and
AES128-CBC/PKCS7. OpenSSL EVP performs key agreement, HKDF and cipher work.
This legacy wire algorithm has no message authentication and uses a
1024-bit group; it is a compatibility transport, not a stronger replacement
for the authenticated AES256-GCM storage format. Plain sessions deliberately
carry plaintext on the user bus.

All callers must have the daemon's effective UID. Sessions and prompts
additionally belong to a unique bus owner; another connection cannot close a
session, use its key or dismiss its prompt. Disconnect destroys those keys
and cancels active helpers. Unlocked collections are shared by same-user
clients, as required for ordinary Secret Service interoperability.
Fresh locked search results can be unverified. Native `ListCollections`
and `CollectionStateChanged` expose `IndexAuthenticated`; search never
authorizes disclosure and unlock authenticates the complete stored snapshot.

## Persistence and metadata

The daemon holds an exclusive nonblocking flock on a no-follow, singly linked
0600 `.writer.lock` in the euid-owned 0700 collection directory. Even
owners on independent buses cannot concurrently write that directory. Path
components are traversed with no-follow directory descriptors; missing private
components are created 0700 and parent-fsynced. Insecure directories are
rejected, never silently repaired.

A bounded 128KiB version1 `catalog.json` stores only declared collection
IDs, labels, creation/modification dates and alias mappings. These values are
public metadata: a file reader can see them and tamper with them. Item labels,
raw attributes, creators, MIME types and secrets are not copied into the
catalog. The storage index separately leaks counts, equality and dictionary
guesses described on the storage page. Catalog metadata and aliases grant no
decryption authority. Rollback of an older authentic collection remains possible.

The catalog is the cross-file visibility commit. Creation durably saves the
encrypted collection, then publishes its catalog entry and alias. Deletion
durably removes its catalog entry/aliases before unlinking the encrypted file.
A crash between these steps leaves an encrypted orphan, never an advertised
collection. Restart removes undeclared native files under the sole-writer
lock. A referenced missing/corrupt collection fails startup. An absent catalog
may adopt only this module's own native collection files; this is not an import
of another provider's wallet. Catalog publication errors terminate the broker
before another mutation. Save/rekey errors reload and retire uncertain secret
state. A successful reply means the actual durable save was acknowledged;
`DurabilityUnknown` is never reported as success.

Persistent limits inherit PK1; at most64 persistent collections and64 aliases
are admitted. The volatile `session` collection creates no encrypted file,
is bounded to4MiB including metadata, and discards all items on lock.
All KDF admission is serialized with a global minimum500ms gap. Owner-scoped
prompts wait before collecting a password; native rekey waits between old-password
authentication and new derivation.

After a successful standard or trusted-control unlock, matching locked
persistent collections are tried with the same token in 550ms-paced steps.
Each encrypted store authenticates independently; nonmatching collections stay
locked. The move-only secure token is wiped on completion, supersession or
session loss, and explicit Secret Service locking cancels pending attempts.
Multi-collection prompts wait for matching attempts before asking again. This
preserves imported collection identities and item paths while giving a
one-password login experience. See [ADR-0343](../adr/0343-unlock-matching-keyring-collections-with-one-password.md).

Authentication helpers are serialized across callers. Waiting standard and
portal unlock requests recheck the shared collection state before showing a
helper, including after KDF pacing: a collection unlocked by another application
or PAM needs no second password prompt. Each caller retains its own prompt and
completion; explicit reveal still requires fresh authentication. A queued portal
request cannot relock a collection it did not unlock when cancelled.

## Native control and session lifetime

Keyring1 provides `ListCollections() -> a{sv}`, `ChangePassword(o,secret,secret)
-> b`, `AttachSession() -> b`, additive
`AttachSessionWithDisplay(s) -> b` and `Shutdown()`. ChangePassword requires two
secrets using caller-owned sessions, nonempty bounded passwords, and authenticates
the old password. Owner disconnect or session close invalidates delayed work.
The [native PAM bridge](keyring-pam.md) uses the socket through its trusted
system-owner boundary; ordinary same-UID admission alone never authorizes
PAM login-token disclosure. Full UI integration remains separate.

The peer socket is `$XDG_RUNTIME_DIR/qindaqt-keyring/control`, mode0600
under a0700 directory with its own writer lock. Kernel `SO_PEERCRED` must
match euid. Each connection sends one header: four bytes `QKR1`, operation
u8, ID-length u8, old/new password lengths as big-endian u16, then ID/old/new
bytes. Operations1/2/3 are unlock/rekey/lock; ID length1–60, each password
at most4096 bytes. No creation or empty-password unlock/rekey is allowed.
Reply is `QKR1` plus byte0 acknowledged or1 rejected. Frames, peer counts
(max8), receive pages and deadlines (2s) are bounded. Passwords stay in secure
receive pages; deferred rekey checks connection generation and disconnect.
Activated descriptor3 is accepted only for one listening Unix socket at the
exact owned mode0600 runtime path.

The session supervisor starts an optional native child only when the native
executable is installed; `qindaqt-session --no-keyring` explicitly disables it
for private/diagnostic runs. A dedicated supervisor bus connection invokes
AttachSessionWithDisplay for its current WAYLAND_DISPLAY basename; legacy
AttachSession remains available when there is no declared display. One unique
owner is accepted, including an already activated
daemon; loss of that owner exits and wipes the daemon. The supervisor watches
native keyring owner replacement on that same retained connection and starts a
fresh bounded attachment batch for each current same-UID unique owner. The
retained display declaration is admitted again by the replacement daemon; a
previous acceptance does not carry display or observer authority across owners.
A delayed reply or queued owner advertisement cannot accept an old generation.
Logout retires the watcher and pending replies before stopping its child, sends
Shutdown only to the still-current exact admitted unique owner, and disconnects
that bus connection. A replacement that has not accepted attachment never
receives Shutdown. See [ADR-0348](../adr/0348-reattach-keyring-after-owner-replacement.md).
Bus loss or loss of Secret Service ownership also terminates the
daemon. Both are events since ADR-0379 — a name watcher and the bus's local
`Disconnected` signal — replacing a 250 ms `GetNameOwner` poll; the supervisor's
attachment batches use asynchronous owner/UID lookups. Source units use `PartOf=graphical-session.target`; that alone is
insufficient because QindaQt does not activate that target. D-Bus activation
and explicit supervisor ownership are the startup paths. Distribution
`gnome-keyring-daemon` Exec entries are superseded only when this native
executable is selected, preserving the existing polkit filter.

## Prompt display authority

A system-started owner requires validated session display attachment before
launching any prompt helper. Native basenames use the public CompositorNames
prefix and canonical slots0–4095; absolute paths, malformed names, symlinks,
nonprivate runtime roots and peers that differ from the active native compositor
bus PID/UID are rejected. The session and compositor unique-owner lineage,
probe connection and kernel peer pidfd remain pinned. Owner loss or dead/socket
lineage loss revokes in-flight approval. Since
[ADR-0379](../adr/0379-make-session-liveness-event-driven-and-self-healing.md)
the retained selection then re-proves the compositor for the same display and
binds a new lineage; prompts resume only after that full proof, and a different
or missing compositor keeps them denied. Every prompt gets a fresh validated
connection inherited as WAYLAND_SOCKET; no helper reconnects by pathname.
Replacing the socket path after admission cannot substitute a different process.
Failed metadata admission permanently disables inherited-display fallback;
untouched legacy activation remains compatible with prior prompt behavior.
The system launcher supplies no guessed or caller-controlled display.

This is the ordinary compositor display transport that the prompt window of
[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
uses, separate from the locker's private sealed client connection. Active compositor lineage is a session
binding contract, not executable attestation or PAM delivery authority. The
[trusted PAM boundary](keyring-pam.md) authenticates the system owner separately.
Rendered native output/role qualification remains a deployment/PK4 gate.

## Prompt and memory boundaries

The default helper is the compiled `qindaqt-keyring-prompt`. Since
[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
it shows one ordinary, decorated, movable `xdg_toplevel` window with app ID
`qindaqt-keyring-prompt`, not a layer-shell overlay. The window is about 560 px
wide; its height fits the content up to 80% of the screen height, and longer
content scrolls while the buttons stay in view. The title reads
"Keyring request — <operation headline>" and the background is the QindaTK panel
colour; there is no transparent full-output backdrop. The
[authentication overlay](authentication-overlay.md) is now used by polkit only.
The helper still fails closed: it pins the ordinary `xdg-shell` role, exits
with status 2 unless Qt reports a Wayland platform (offscreen, xcb and every
other platform are refused, and nothing falls back to an unvalidated display),
and requests activation when it shows.

It uses QindaTK password fields, confirmation for creation, accessible field
names, Enter and Escape, and clears fields after each attempt. Closing the
window, Escape, the Deny request button and the three-minute timeout all deny.
A newly active prompt focuses Deny request. Password fields remain hidden and
disabled until the user reviews the requester, operation and access scope and
chooses Continue. Direct controller approval also requires that review.
A missing helper cancels, never creates an empty-password collection.
The minimal factory is replaceable by later PK4 scripted/native policy.
Helper arguments contain bounded non-secret request metadata only; approved
password bytes travel over an inherited pipe and are copied into secure pages.

Daemon and helper disable core dumps and set `PR_SET_DUMPABLE=0`.
Owned wire QByteArrays and controller copies are scrubbed on their shortest
practical scope, including rejected decoding. Qt/D-Bus/QML/QProcess, OpenSSL
internals and client applications may allocate independent ordinary copies
that this module cannot lock or fully erase. We do not claim universal secure
memory. No secret is placed in argv, environment, temporary files, logs or
error text. This does not isolate secrets from compromised same-user clients
of an unlocked collection, root, or memory snapshots.

## Request identity and informed approval

[ADR-0432](../adr/0432-review-keyring-requester-before-credentials.md) requires
request review before password entry for unlock, creation, reveal, password
change, deletion and the native importer. [ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
keeps that gate and changes the window around it. The window identifies the
immediate requester's executable, PID, user ID and unique bus connection. Up to six
same-user parent processes provide observed context for helpers started by
agents; ancestry does not prove an agent's task or intent. No command arguments,
environment variables, script contents or credentials are inspected or logged.

The daemon captures PID/UID from the bus and executable/start time from bounded
`/proc` reads when admitting a prompt. It rechecks that identity before starting
a queued helper and before consuming approval. Disconnect retains its existing
cancellation behavior. Missing process identity disables approval. Protected processes can hide their
executable path; the window explicitly warns about that missing evidence and
requires Continue without executable identity instead of claiming a program name. Parent
context can be incomplete, and neither a process path nor a bus credential
attests software safety. Interpreters identify the interpreter executable,
not an authenticated script. This is request transparency, not a secure-attention
mechanism or per-agent credential isolation.

### What the window says, in order

1. **Headline.** The operation in plain words: "Unlock your keyring", "Create a
   keyring", "Reveal a saved secret", "Change keyring password" or "Delete a
   saved item". The importer and portal variants map to unlock or create and
   keep their own explanatory sentence.
2. **Why this is appearing**, in a prominent block that is never omitted:
   - A declared reason is shown in quotation marks, then
     "— written by `<reason source>`, running under `<agent>`. The system has
     not verified this explanation." The agent clause appears only when the
     daemon recognised an agent in the requester's ancestry. The reason is the
     requester's own words; the helper never presents it as daemon-attested.
   - No reason but a recognised agent: "`<agent>` asked for your keyring but did
     not say why. Deny unless you expected this."
   - Neither: the daemon's operation sentence followed by "No reason was given."
   - When the daemon will adopt the sign-in password (`adoptsLoginPassword`) and
     the request is an unlock, an extra line says that after unlocking the
     keyring password becomes the sign-in password, so signing in unlocks it.
3. **Who is asking.** Requester, executable, UID and connection, any observed
   agent, the missing-executable warning, the portal-reported application and the
   keyring or item label. Labels and caller-supplied window strings never
   identify the requester.
4. **What approval allows.** The scope sentence (below).
5. **Details** (collapsed until opened): the parent-process chain and its caveat.

Reason, source, agent, label and every other dynamic value are plain text, and
control/bidirectional format characters become visible escapes. A blank reason
counts as none. Long content scrolls while Deny stays visible.

Standard Secret Service has no agent-task or reason field. A request that uses
it reaches the window with no declared reason, so the window says exactly that
instead of implying an explanation; requesters that want one declare it through
[DeclareReason](#declared-reasons-and-agent-recognition), normally via
`qindaqt-keyringctl`. Portal application IDs are separately labelled
as reported by the portal.

Unlock approval discloses that collections become available to other programs
running as the same user and that the keyring stays unlocked until the owner locks
it from the top bar or Passwords & Keys. It is not a one-program or one-task
grant. Reveal, password change, deletion and import have their own
operation/scope explanations.
The helper allows three minutes for review/input and an outstanding prompt is
bounded to five minutes including queuing. Client-side deadlines may be shorter.

The private daemon/helper metadata pipe uses bounded QMP3 (maximum 16 KiB),
carrying label, bus owner, executable, operation, portal app, PID/UID, parent
context, the declared reason and its source, the observed agent and a flag set
holding `adoptsLoginPassword`. Both executables must be deployed together; mixed
QMP2/QMP3 versions reject instead of silently dropping identity or reason.
Password output remains unchanged.
Restart/adoption of a newly installed daemon is a separate step from replacing
its helper on disk; never restart the user's desktop as a test.

## Declared reasons and agent recognition

[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
lets a same-UID process say, in English, why it needs the keyring. Standard
Secret Service has no field for that, so the daemon adds one native method and
carries the result to the dialog in the QMP3 `reason`, `reasonSource` and
`agent` fields. The text is the requester's own unverified statement; the
dialog labels it so. Declared reasons and agent names are display context only:
nothing is revalidated at approval time and they change nothing about what
approval permits.

`org.qindaqt.Keyring1.DeclareReason(s reason) -> b`:

- Only same-UID callers reach it (the existing admission). The caller must be
  provable: PID and process start time are read from `/proc` through the same
  bounded reader as requester identity, otherwise the call returns false.
- Whitespace is normalised (runs, newlines and tabs become one space) and the
  text trimmed. It must then be 1 to 600 characters (code points) and at most
  `MaxPromptReasonBytes` (2048) UTF-8 bytes, else false. Lone surrogates are
  refused because QMP3 could not encode them.
- The declaration is keyed by the caller's unique bus name and bound to its PID
  and start time. A later call from the same connection replaces it. A false
  return changes nothing, including an earlier declaration.
- Disconnect removes it: `SecretService::ownerLost` forgets the unique name on
  `NameOwnerChanged`, next to the existing session and prompt cleanup.
- At most 64 declarations are live. A 65th connection gets false; a connection
  that already has one may always replace it.

**Resolution.** When any prompt is admitted (every operation: standard unlock
and create, native reveal, delete and password change, portal prompts), the
daemon records the requester's *lineage*: the requester followed through up to
32 same-UID ancestors, each with PID and start time. The nearest process in that
chain that has a live declaration supplies `reason` and `reasonSource`
(`<executable basename> (PID n)`). If one process has several connections that
declared, the most recent declaration wins. A recycled PID does not match
because the start time differs. The lineage is deliberately separate from the
six-entry `parents` list shown to the owner; it is never displayed. The result
is captured at admission, so a queued request keeps what was true when it was
made, and is not looked up again when it is approved.

**Agent recognition.** The first executable basename in that same lineage
(requester first, nearest ancestor next) that matches a small fixed table
becomes `agent`: `claude` to Claude Code, `codex` to Codex, `gemini` to Gemini
CLI, `agy` and `antigravity` to Antigravity, `hermes` to Hermes. Names are exact
and case-sensitive; a trailing ` (deleted)` from a binary replaced while running
is ignored. A renamed copy of any binary matches, and an agent that runs
through an interpreter does not; this is observed context, not attestation. When
an agent is recognised but no reason was declared, the dialog says that the agent
asked without saying why.

**SSH.** Sshd session processes change credentials, so the kernel marks them
non-dumpable: their `/proc` entry is root-owned and their executable unreadable,
which is where the ancestry walk would otherwise stop. At such a parent, and only
there, the walk reads the world-readable process name; a name starting `sshd`
records "arrived over SSH". No environment, argv, socket or remote host is read.
It reaches the dialog without a protocol change: ` (arrived through an SSH login)`
is appended to `reasonSource` when a reason exists, otherwise `agent` becomes
`A remote SSH session` unless a local agent was recognised.

`qindaqt-keyringctl` is the supported declarer; see its
[reference page](../reference/qindaqt-keyringctl.md). Agent instructions require
keyring consumers to use `qindaqt-keyringctl run --reason`.

Source map (`src/services/keyring/daemon/`):

| File | Responsibility |
|---|---|
| `reason_registry.*` | Declarations: normalisation, bounds, binding, replacement, 64 limit, resolution over a lineage |
| `agent_recognition.*` | The executable-name table and the nearest-match rule |
| `prompt_context.*` | The reason, source and agent captured per prompt and copied into `PromptMetadata` |
| `reason_methods.cpp` | The `DeclareReason` wire method |
| `requester_identity.*` | `/proc` reads: displayed parents, the 32-ancestor lineage, the SSH observation |

Tests: `keyring_reason_registry` (bounds, binding, nearest match, limit, agent table,
SSH wording) is pure; `keyring_declared_reasons` drives a real daemon on a private
bus with the scripted prompt helper (a child process and a grandchild get the reason,
a non-descendant and the declarer's parent do not, disconnect removes it, the 65th
connection is refused, agents are recognised from ancestry, a simulated sshd
ancestor is observed). The suite may itself run under SSH; its expectations account
for that.

## Verification

Focused CTest rows `keyring_secret_service`, `keyring_prompt_qml`, PK1's four
storage rows, `qindaqt.session-autostart-catalog`,
`qindaqt.session-child-startup` and the polkit dialog/QML gate use disposable
fixtures. Protocol tests execute installed `secret-tool` (libsecret) and
Python SecretStorage, with real encrypted negotiation, persistence/restart,
lock/search/tamper, caller isolation, cancellation/disconnect, control
rekey/bounds/activation, catalog recovery, sole-writer arbitration, session
attachment and dump policy. Native rendering/output selection remains a
nested/live Wayland qualification boundary; no live bus or unit is used here.

`qindaqt.session-keyring-lifetime` exercises real private-bus owner changes,
bounded refusal/replacement admission, delayed replies, transient registry
lookup recovery without a new owner event, and exact-owner stop races. `qindaqt.session-keyring-owner-replacement` runs the production resident,
Settings and a software ordinary-compositor fixture with empty private storage:
replacement restores actual native screen/idle availability and retains enabled
policy; a non-native display remains unavailable and receives no Shutdown.
These rows make no prompt, secret or authentication requests.

## Native Settings prompt methods

[ADR-0302](../adr/0302-native-passwords-keys-client-and-policy.md) adds ListItems authenticated metadata, caller-owned ReadSecretWithPrompt, old-token-authenticated ChangePasswordWithPrompt, and explicit DeleteItemWithPrompt. Reveal performs fresh password authentication even while unlocked. Native mutation completion requires actual durable save. Labels/caller metadata travel through a bounded stdin pipe; passwords and approvals use bounded stdout frames, never process arguments. See the [public client boundary](keyring-client.md).

## Resident lock policy source checkpoint

The in-progress PK4 composition consumes only confirmed typed Settings1
`keyring.lockOnScreenLock` and `keyring.lockAfterIdleMinutes` values. It keeps
last confirmed policy across Settings1 loss. Enabled screen policy locks on any
state other than admitted native Unlocked. Enabled idle policy locks on actual
`ext-idle-notify-v1` idle events and on observation uncertainty; resume never
unlocks a collection. Standard Secret Service sharing still follows the
collection preference, including the default false screen-lock preference.

`GetPolicyState() -> a{sv}` and `PolicyStateChanged(a{sv})` carry exactly five
booleans SettingsAvailable, ScreenLockAvailable, IdleAvailable, ScreenLocked,
LockOnScreenLock, and one signed integer LockAfterIdleMinutes (0–1440). Native
Settings disclosure requires admitted Unlocked independently of the collection
preference. The client rechecks pinned-daemon policy before publishing a reveal.

The daemon consumes the public [ordinary attachment and idle modules](compositor-attachment.md)
([ADR-0305](../adr/0305-public-ordinary-compositor-attachment.md),
[ADR-0307](../adr/0307-public-ordinary-fd-idle-observation.md)). Its thin
`SessionDisplayBinding` retains only accepted session selection and permanent
retirement of legacy inherited-display fallback after a metadata attempt.
The constructor-visible admission callback names the session owner already
accepted by SecretService's same-UID/first-owner boundary. Public attachment
joins that selected owner's retained liveness to exact compositor bus owner/PID
and actual ordinary socket/PIDFD. It does not attest executables or an independent
supervisor PID; privileged locker launch trust remains a separate boundary.

Keyring's private idle names alias the public module; no daemon-local Wayland
implementation remains. Resident policy borrows an ordinary FD opener and
selected-lineage predicate. It never receives a locker connection or guesses a
display. Private keyring fixtures cover five resident policy cases, eleven native
prompt cases, real idle events, owner/peer loss and late reveal privacy even with
collection screen-lock disabled. Public hostile attachment/idle gates additionally
cover dynamic ambiguity and reentrant lifetime changes. Native rendered-overlay
qualification remains a separate PK4 acceptance boundary.


## Native Secret portal boundary

The separate [native Secret portal](secret-portal.md) uses fixed login app records and fresh targeted nonce receipts for authenticated policy/secret results. Successful Qt RPC replies confer no native disclosure policy authority. The UI gateway reuses RequestPolicyState/PolicyStateReceipt before publishing revealed bytes; standard Secret Service sharing remains independent. PK5 fresh-native-32 records do not preserve legacy encrypted app data by themselves. The PK6 public planner/persistence boundary imports exact legacy-opaque-64 records with strict provenance and whole-batch conflicts (ADR0312); runtime retrieval preserves either exact version length. Native portal prompt receipts distinguish cancellation from record/persistence failure while standard Prompt.Completed remains compatible. Actual wallet acquisition and installation/live replacement remain separate authorized gates.

The one-time [owning collection import transaction](keyring-storage.md#one-time-collection-import-transaction)
shares the catalog lease and private schema through `QindaQt::KeyringImportStore`.
It must be destroyed before the resident starts or claims the secrets name. No
resident bulk import method is added. Optional source provenance is metadata,
never source authentication or unrelated item disclosure authority.

## Explicit collection consolidation

The native `ConsolidateCollections(target, sources)` method moves unlocked,
unaliased persistent collections into one unlocked persistent target. The
resident uses its sole-writer lease and protected storage pages: it commits
one encrypted target batch before retiring any source catalog entry or file.
Conflicting IDs, locked stores and aliased sources are refused without source
deletion. Exact target copies left by an interrupted retirement are recognized
on retry. The method returns the number of source items only after the source
collections are gone; clients then rediscover item paths by attributes. A
verified encrypted backup is required before live use. See [ADR-0346](../adr/0346-consolidate-unlocked-keyring-collections.md).

The separate [one-time importer](keyring-import.md) links its own confined libdbus reader and public catalog transaction. It runs before destination resident ownership, preserves source files and never performs a secrets-name switch. No legacy reader or bulk mutation wire is linked into the daemon.
