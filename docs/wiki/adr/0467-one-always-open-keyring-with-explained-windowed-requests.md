# ADR-0467: One always-open keyring with explained, windowed requests

- **Status:** Accepted
- **Date:** 2026-12-06
- **Owners:** Platform / keyring
- **Supersedes:** The presentation choice of [ADR-0296](0296-native-keyring-daemon-boundary.md)
  and [ADR-0432](0432-review-keyring-requester-before-credentials.md) (full-output
  overlay, "no ordinary password window"); the "reveal performs fresh
  authentication" rule of [ADR-0302](0302-native-passwords-keys-client-and-policy.md);
  the resident auto-lock policy (`keyring.lockOnScreenLock`,
  `keyring.lockAfterIdleMinutes`); the "consolidation is never implicit" limit of
  [ADR-0343](0343-unlock-matching-keyring-collections-with-one-password.md) and
  [ADR-0346](0346-consolidate-unlocked-keyring-collections.md)
- **Superseded by:** None

## Context

The owner's requirements (2026-12-06), verbatim in intent:

1. The keyring prompt must not be a full-screen pop-up. It must be an ordinary,
   movable window.
2. It must be abundantly clear why it is popping up. When an agent is the reason,
   the agent must write, in English, why it needs access, and the dialog shows it.
3. One keyring, one password. Type it once to unlock. It never times out; it stays
   unlocked until the owner relocks it by hand.
4. The keyring has an icon in the top bar beside the clock, volume and clipboard.

Observed state on the same day: on qinda-top the single `login` collection was
still locked after a password sign-in, so the trusted PAM unlock was rejected (the
imported keyring password differs from the sign-in password) and the first
credential consumer of every session raised the prompt. qinda held three persistent
collections (`login`, `gogcli`, and an empty imported `session` copy). Standard
Secret Service has no field for a reason, so ADR-0432's dialog could only say
"Agent task / reason: not supplied".

## Decision

### Presentation

`qindaqt-keyring-prompt` shows an ordinary decorated `xdg_toplevel` window (app ID
`qindaqt-keyring-prompt`), not a layer-shell overlay. The owner can move it. Closing
it denies the request. Its first line names the operation in plain words ("Unlock
your keyring", "Create…", "Delete…"). The second block says **why**: the declared
reason in quotation marks with who declared it, or an explicit statement that no
reason was given. Requester identity, parent context and access scope follow. The
review step and the initial focus on Deny from ADR-0432 stay. The daemon's display
authority is unchanged: the helper still receives one validated `WAYLAND_SOCKET`
connection and still fails closed without a Wayland display. Polkit keeps the
shared authentication overlay; this decision changes only the keyring consumer.

### Declared reasons

`org.qindaqt.Keyring1.DeclareReason(s reason) -> b` lets a same-UID caller attach
one English sentence to keyring requests made by itself or its descendants. The
daemon normalises whitespace (newlines and tabs become single spaces), trims, and
accepts 1–600 characters (at most `MaxPromptReasonBytes` UTF-8 bytes). The
declaration is bound to the caller's unique bus name, PID and process start time.
A later call from the same connection replaces it. An empty reason (empty after
normalisation) withdraws the caller's declaration and returns true. Disconnect
removes it. At most 64 declarations are live; further calls return false. On prompt admission the daemon
walks the requester and up to 32 same-UID ancestors, checking each PID's start time.
It selects the nearest live declaration whose declaring process is in that chain.
The reason and its source ("`<executable basename>` (PID n)") travel in QMP3. The
dialog labels them as the requester's own words, not verified by the system.

`qindaqt-keyringctl` is the supported way to declare a reason:

- `qindaqt-keyringctl run --reason "…" -- COMMAND [ARGS…]` declares, runs the
  command as its child with inherited stdio, holds the bus connection until the
  child exits, and exits with the child's status.
- `qindaqt-keyringctl unlock --reason "…"` declares, then unlocks the default keyring
  through the standard Unlock/Prompt path.
- `qindaqt-keyringctl lock` locks every collection. `status` prints `unlocked` or
  `locked` for the default keyring, with exit codes 0 and 1.

`--reason` is required for `run` and `unlock`.

### Agent recognition

When an executable basename in the observed ancestry matches a known agent
(`claude` → Claude Code, `codex` → Codex, `gemini` → Gemini CLI, `agy` and
`antigravity` → Antigravity, `hermes` → Hermes), the daemon sends its display name.
If no reason was declared, the dialog's why-block says that this agent asked
without saying why. This is observed context, not attestation, and it does not
change what approval permits.

Requests started through an SSH login are named too. This happened on the day
of this decision: an agent on qinda ran Python on qinda-top over SSH, and the
parent walk stopped at the root-owned `sshd-session`. When the walk reaches a
parent it may not read, the daemon reads only that process's world-readable
`comm`. If it starts with `sshd`, the request is marked as arriving through an
SSH login: the marker is appended to `reasonSource`, or `agent` becomes
`RemoteSshAgentName` when there is no reason and no local agent. The dialog
words that case as an SSH origin, not as an AI agent. An agent working over SSH
wraps the remote command with `qindaqt-keyringctl run --reason`. Agent instructions on both hosts require keyring
consumers to run under `qindaqt-keyringctl run --reason`.

### One keyring

The `default`-aliased persistent collection is the only persistent keyring.

- Standard and native collection creation return the existing default collection
  without a prompt. The `session` alias still yields the volatile collection. A user
  with no default collection gets one created through the ordinary create prompt.
- Whenever the default collection and another persistent collection are both
  unlocked, the daemon merges the other into the default automatically. First it
  copies the encrypted source file and catalog into
  `$XDG_DATA_HOME/qindaqt/keyring-backups/<UTC timestamp>/` (0700 directory, 0600
  files, fsynced). Then it runs the ADR-0346 consolidation path. Conflicting item IDs
  receive fresh IDs instead of refusing the merge. Aliases that pointed at the source
  move to the default. A retry after interruption recognises identical items by
  label, attributes and secret, not by ID.
- A separate collection with a different password merges the first time it is
  unlocked. Its prompt says so.

### One password

When the PAM sign-in token is rejected by the default collection, the daemon keeps
that token in its existing locked, wiped secure pages as a **hint**, never as a
credential. Nothing about the control socket identifies its sender (any same-UID
process can write a frame, and the real PAM helper is non-dumpable, so even its
`/proc/PID/exe` is unreadable and any path check is forgeable), so a hint alone never
changes a password. While a hint is retained, QMP3's `adoptsLoginPassword` flag makes the
unlock dialog show an optional second field, "Your sign-in password", with the line:
"After you unlock, your keyring password becomes your sign-in password, so signing in
unlocks it automatically." The helper answers with the existing QKP1 frame (old = keyring
password, new = the typed sign-in password, possibly empty). The daemon unlocks with the
keyring password. Only if the typed sign-in password constant-time equals the hint does
it rekey the default collection to it (durable save required) and wipe the hint. An empty
field just unlocks and keeps the hint; a different typed password changes nothing and
drops the hint. Logout, daemon exit, explicit lock, a rekey or an explicit password change
also wipe it. The hint is never logged or written anywhere else. No other password is
changed, and a planted token is never adopted unless the owner types it.

### Never times out

The daemon never locks a collection by itself. There is no idle lock and no
screen-lock lock. Locking happens only through an explicit Secret Service `Lock`
(top-bar applet, Passwords & Keys, `qindaqt-keyringctl lock`, or a client) or when
the daemon ends at logout. The settings `keyring.lockOnScreenLock` and
`keyring.lockAfterIdleMinutes` are retired from the schema, preferences and UI, and
stored values are ignored. While the keyring is unlocked, Passwords & Keys reveals
and copies without asking for the password again. Delete still confirms, and change
password still needs the current and new passwords. Disclosure in Settings is still
refused while the screen is locked.

### Top-bar indicator

The shell gains a keyring panel applet beside the other status applets. Its icon
shows locked or unlocked. Its popup states the state in a sentence and offers:

- **Lock now**
- **Unlock…**, which declares the reason "You chose Unlock in the top bar" before
  calling Unlock
- **Open Passwords & Keys**

## Consequences

- Fewer, clearer prompts. After the first adopted sign-in, the owner normally never
  sees one; if one appears, it says why.
- An ordinary window can be covered or impersonated by another same-user client.
  The overlay never prevented lookalikes (ADR-0432), so this is not a regression of a
  real guarantee, but keyboard exclusivity is gone.
- Declared reasons are unauthenticated text. A hostile same-user program can lie.
  The dialog says so.
- Automatic merge changes item object paths. Clients must rediscover items by
  attributes, as ADR-0346 already requires. Encrypted backups accumulate under
  `keyring-backups/`, and pruning is manual.
- Retaining the rejected sign-in hint extends its in-memory lifetime from the PAM
  exchange to the first interactive unlock of that session. A hostile same-user
  program can plant a hint and make the unlock dialog show the extra field; it cannot
  change the keyring password without the owner typing the planted text.
- A failed password check never locks an unlocked keyring, and the standard
  `Collection.Delete` refuses the default and the last persistent collection.
- Mixed QMP2/QMP3 daemon and helper pairs reject each other. Deploy them together
  and sign out and in afterwards.

## Revisit when

- A secure-attention path for credential entry exists.
- Per-application or per-agent secret access control is required.
- The owner asks for a timed lock again.
