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
one-password login experience. Since [ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
two unlocked persistent collections no longer stay separate: see
[One keyring and one password](#one-keyring-and-one-password) below. See also
[ADR-0343](../adr/0343-unlock-matching-keyring-collections-with-one-password.md).

Authentication helpers are serialized across callers. Waiting standard and
portal unlock requests recheck the shared collection state before showing a
helper, including after KDF pacing: a collection unlocked by another application
or PAM needs no second password prompt. Each caller retains its own prompt and
completion; an unlocked collection reveals without fresh authentication
(ADR-0467), while a locked one still authenticates first. A queued portal
request cannot relock a collection it did not unlock when cancelled.

## One keyring and one password

[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
makes the `default`-aliased persistent collection the only persistent keyring.
Implementation owners: `CollectionRepository` (merge, backup hook, unlock
outcomes), `SecretService` (`automatic_merge.cpp`, `login_adoption.cpp`),
`LoginPasswordAdoption` (the sign-in hint) and `ControlServer` (the rejection
hook).

**Creation.** Standard `CreateCollection` returns the existing default
collection, locked or not, without a prompt and without renaming it; the
caller unlocks it through the ordinary `Unlock` path. The `session` alias still
yields the volatile collection (`ReadAlias("session")` agrees). Only a daemon
with no default collection raises the ordinary create prompt, and that prompt
always makes the new collection the default, whatever alias was requested.
Other aliases are not created. The native Settings page offers no create
control and the portal create path is unchanged: it only creates the fixed
`login` collection when no default exists.

**Automatic merge.** Whenever the default and any other persistent collection
are all unlocked, `SecretService::mergeUnlockedCollections` merges the others
into the default. It runs after every successful unlock (standard prompt,
control socket and each ADR-0343 fan-out step, all through
`notifyCollectionState`), on session attachment and at startup. Each merge:

0. runs only when the default alias resolves to the `login` collection. The PAM
   helper and the Secret portal hard-code `login`, so merging into another
   default would strand them; otherwise the merge is skipped and one line is
   logged;
1. plans the copy first and refuses before any mutation (locked or
   unauthenticated store, item limit). Capacity (1024 items, the 4 MiB
   plaintext bound) is judged from the originals before any secret is copied
   and before the backup, so a merge that can never fit throws `MergeRefused`
   without writing anything; its content fingerprint (inode, mtime and size of
   the target and source files) is remembered for the daemon's lifetime and is
   neither re-planned nor re-logged until one of those files changes;
2. writes the encrypted backup (`keyring_backup.cpp`): the source `.qkr` files,
   the **target `.qkr` as it was before the merge** and `catalog.json`, byte for
   byte, into
   `<data>/qindaqt/keyring-backups/<UTC yyyyMMddTHHmmssZ>/`. The directory is a
   sibling of the collection directory (`--backup-root` overrides it for
   fixtures), created 0700; files are 0600, written through
   `PrivateDirectory` and fsynced with their directories. An existing
   timestamp gets a `-N` suffix; nothing is overwritten. When the newest
   existing snapshot already holds byte-identical copies of every one of those
   files, no new snapshot is written and that one is reused, so a merge that
   keeps failing after its backup does not pile up duplicates. **Any backup
   failure aborts the merge with nothing changed**; the next unlock retries it.
   No plaintext, key or password enters the backup. Backups accumulate and
   pruning is manual;
3. commits one durable encrypted batch to the default (the ADR-0346 path). In
   merge mode a source item whose ID clashes with an existing item and whose
   label, attributes and secret differ keeps its data under a fresh ID; an
   item whose label, attributes and secret already exist in the default is
   skipped, so an interrupted run is retried without duplicates whether or not
   IDs were preserved. Two *different* secrets with the same label and
   attributes are both kept: no data is dropped on the owner's behalf;
4. repoints every alias at a source to the default, then retires each source
   catalog-first (the first catalog write also publishes the moved aliases);
5. emits `ItemCreated`, `Items` changes, `CollectionDeleted`, `Collections`
   and `CollectionStateChanged` for the default. Item object paths of a
   retired source change; clients rediscover items by attributes.

A separate collection with a different password merges the first time it is
unlocked (and the default unlocked). A prompt that was waiting for a collection
that merged away treats it as done; a queued create request that finds a default
keyring by the time it runs returns that keyring without asking for a password;
a queued reveal whose collection or item is gone is dismissed before any password
prompt.

**Delete.** The standard `Collection.Delete` refuses the default collection and
the last persistent collection with `org.freedesktop.DBus.Error.AccessDenied`.
Deleting the keyring would destroy every saved secret with no prompt and no
backup; a collection leaves only through the merge, whose backup precedes it.

**Failed checks never lock.** `CollectionStore::unlock` locks before it checks,
so a wrong password retires decrypted state. `CollectionStore::verify` derives,
authenticates and compares without changing any state, and
`CollectionRepository::tryUnlock` uses it whenever the collection is already
unlocked. A PAM screen-unlock re-authentication with a different sign-in
password, a wrong old password for `ChangePassword`/`ChangePasswordWithPrompt`
and a rejected control-socket rekey therefore leave an unlocked keyring
unlocked (and notify clients of whatever state the attempt left). A cancelled
control rekey restores the state it really started from, and a prompt relocks on
cancel only when its own password is what unlocked the collection and the
collection still exists.

Delayed callbacks (prompt expiry and start, the ADR-0343 fan-out, adoption and
password-change timers) run inside `guardedCallback`, so an exception cannot
unwind into the Qt event loop and end the daemon: persistence uncertainty exits
deliberately for a catalog reload, anything else is dropped. Decisions that would
otherwise be invisible log one fixed line to stderr (`keyringLog`; never secrets,
labels or paths) while the Qt message handler stays a no-op.

The explicit native `ConsolidateCollections` keeps its stricter ADR-0346 rules
(conflicting IDs and aliased sources are refused) through
`ConsolidationPolicy::Explicit`.

**One password.** The PAM bridge sends the sign-in token through the control
socket (op 1). When the default collection authenticates and *rejects* it
(`UnlockResult::Rejected`; pacing, bad input or an unreadable file are never a
rejection), `ControlServer` hands a move-only copy to `LoginPasswordAdoption`,
which holds it in the locked, wiped `SecureBuffer` pages **as a hint, never as a
credential**. The PAM reply is sent immediately and its deadline is unchanged.

AGENT-GUARD: nothing about the control socket proves who sent a token. Any
same-UID process can write the frame, and the real PAM helper cannot be told
from an impostor by `/proc/PID/exe` (it is non-dumpable, so the link is
unreadable for the same user; and an exe path can be forged by exec). The daemon
therefore never rekeys from a hint alone: a planted wrong token must not become
the keyring password at the next unlock. While a hint is retained, unlock and
portal-unlock prompts for that collection set QMP3 `adoptsLoginPassword`, and the
prompt window shows an optional second field, "Your sign-in password" (with the
existing explanation line). The helper then answers with the existing QKP1 frame
(old = keyring password, new = the typed sign-in password, possibly empty;
`splitAdoptionFrame` parses it, and the provider allows 8200 bytes for it). The
daemon unlocks with the keyring password and then:

- field empty: unlock only; the hint is kept;
- field typed and constant-time equal to the hint (`LoginPasswordAdoption::matches`):
  after the KDF gap and any ADR-0343 fan-out it calls the existing `rekey` path
  (durable save required), publishes the resulting state, logs a failure, and
  wipes the hint;
- field typed but different: nothing is rekeyed and the hint is wiped (it is stale
  or forged), so it does not nag again; a real PAM rejection plants a new one;
- the typed keyring password already equals the hint: the hint is wiped.

The hint is also wiped on any explicit lock (Secret Service `Lock` or control
op 3), loss of the session owner, daemon exit, a successful trusted unlock of the
default (the sign-in token matches again), a rekey, and any explicit password
change of that collection (the owner's choice always wins). It is never logged,
never written and never copied outside secure pages. A same-UID attacker can
therefore only make the unlock dialog show the extra field; to change the keyring
password they would have to make the owner type the planted text.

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
   - When the daemon offers sign-in adoption (`adoptsLoginPassword`) and the
     request is an unlock, an extra line says that after unlocking the keyring
     password becomes the sign-in password, so signing in unlocks it, and the
     window shows the optional "Your sign-in password" field (see
     [One keyring and one password](#one-keyring-and-one-password)).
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
- **An empty reason withdraws.** A reason that is empty after normalisation
  (`""`, or only whitespace) removes the caller's own declaration and returns
  true, also when it had none. It needs no provable process because it only
  touches the caller's own entry, and it never affects another connection's
  declaration. A caller can therefore stop attributing later requests to its
  earlier statement without disconnecting; withdrawing frees one of the 64
  slots.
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

The ADR-0467 behavior has its own rows: `keyring_collection_merge` (repository
backup, ID renaming, alias moves, idempotent retry, backup refusal and unlock
outcomes on private directories), `keyring_one_keyring` (private-bus creation,
merge and one-password adoption through a synthetic seed fixture),
`keyring_resident_policy` (no automatic locking, unlocked reveal without a
prompt, refusal while the screen is locked) and `keyring_lock_policy` (six-key
wire shape and the retired schema keys).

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
replacement restores actual native screen availability and the fixed policy
shape (retired stored lock preferences are ignored); a non-native display remains
unavailable and receives no Shutdown.
These rows make no prompt, secret or authentication requests.

## Native Settings prompt methods

[ADR-0302](../adr/0302-native-passwords-keys-client-and-policy.md) adds ListItems authenticated metadata, caller-owned ReadSecretWithPrompt, old-token-authenticated ChangePasswordWithPrompt, and explicit DeleteItemWithPrompt. Since ADR-0467 reveal no longer performs fresh password authentication while the collection is unlocked: `ReadSecretWithPrompt` still returns a prompt object and `Prompt.Completed` still carries the owner-session secret (the wire shape is unchanged), but the daemon completes it at once without starting a helper, provided native disclosure is allowed (screen not locked; otherwise it is dismissed). A locked collection still authenticates with its password first. Delete still confirms and `ChangePasswordWithPrompt` still needs the current and new passwords. Native mutation completion requires actual durable save. Labels/caller metadata travel through a bounded stdin pipe; passwords and approvals use bounded stdout frames, never process arguments. See the [public client boundary](keyring-client.md).

## Resident disclosure policy (no automatic locking)

[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
retires the resident auto-lock. The daemon never locks a collection by itself:
there is no idle lock, no screen-lock lock and no Settings1 client. A
collection locks only through an explicit Secret Service `Lock` (top-bar
applet, Passwords & Keys, `qindaqt-keyringctl lock` or a client), the control
socket's lock operation, or when the daemon ends at logout. The settings
`keyring.lockOnScreenLock` and `keyring.lockAfterIdleMinutes` are gone from the
schema, and values an older build stored are dropped on load without errors.

What remains is the independent native screen-lock **disclosure gate**.
`ResidentLockPolicy` composes the native lock-state monitor and
`KeyringLockPolicy` reports it; the names are historical. Native Settings
reveal/copy and Secret-portal secrets are refused while the screen is locked
or its state is unknown, even though the collection stays unlocked. The
ADR-0343 fan-out also stops while the screen is locked.

`GetPolicyState() -> a{sv}`, `RequestPolicyState` receipts and
`PolicyStateChanged(a{sv})` keep their wire shape because the client gateway and
the secret portal validate exactly six keys: booleans `SettingsAvailable`,
`ScreenLockAvailable`, `IdleAvailable`, `ScreenLocked`, `LockOnScreenLock` and the
integer `LockAfterIdleMinutes`. Their meaning is now: `SettingsAvailable` is
always true (nothing consults Settings1), `IdleAvailable` is always false (idle
is not observed), `LockOnScreenLock` is always false and `LockAfterIdleMinutes`
is always 0. Only `ScreenLockAvailable` and `ScreenLocked` carry information;
the daemon also reports unavailable/locked when no native lock port was
admitted. Consumers must not infer a lock setting from the other keys.

The daemon consumes the public [ordinary attachment module](compositor-attachment.md)
([ADR-0305](../adr/0305-public-ordinary-compositor-attachment.md)). Its thin
`SessionDisplayBinding` retains only accepted session selection and permanent
retirement of legacy inherited-display fallback after a metadata attempt.
The constructor-visible admission callback names the session owner already
accepted by SecretService's same-UID/first-owner boundary. Public attachment
joins that selected owner's retained liveness to exact compositor bus owner/PID
and actual ordinary socket/PIDFD. It does not attest executables or an independent
supervisor PID; privileged locker launch trust remains a separate boundary.
The keyring has no private Wayland implementation and no longer links the idle
module ([ADR-0307](../adr/0307-public-ordinary-fd-idle-observation.md) still
serves other consumers). Private fixtures cover the disclosure gate, the six-key
wire shape, screen-lock, idle-event and display-loss events that leave
collections unlocked, owner/peer loss and unlocked reveal. Native rendered-overlay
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
deletion. The same repository routine also serves the
[automatic merge](#one-keyring-and-one-password) in `ConsolidationPolicy::Merge`
mode, which renames clashing IDs, recognises identical items by content and
moves aliases instead. Exact target copies left by an interrupted retirement are recognized
on retry. The method returns the number of source items only after the source
collections are gone; clients then rediscover item paths by attributes. A
verified encrypted backup is required before live use. See [ADR-0346](../adr/0346-consolidate-unlocked-keyring-collections.md).

The separate [one-time importer](keyring-import.md) links its own confined libdbus reader and public catalog transaction. It runs before destination resident ownership, preserves source files and never performs a secrets-name switch. No legacy reader or bulk mutation wire is linked into the daemon.
