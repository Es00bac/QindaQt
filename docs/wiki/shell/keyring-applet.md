# Keyring applet

`src/shell/keyring_applet` owns the panel Keyring applet,
`qindaqt.applets.keyring`: a padlock beside the clipboard and notification
chips that says, at a glance, whether the owner's keyring is locked, and lets
the owner lock it, unlock it, or open Passwords & Keys. The decision is the
"Top-bar indicator" section of
[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md).
The daemon it watches is described in [Native keyring daemon](../architecture/keyring-daemon.md);
the Settings page it opens is [Passwords & Keys](../apps/keyring-settings.md).

The applet speaks only the **standard Secret Service** on the session bus
(`org.freedesktop.secrets`) plus one native call, `org.qindaqt.Keyring1.DeclareReason`.
It never reads, creates, deletes or reveals a secret, never asks for a
password, and has no text-entry control: Unlock hands the owner to the
keyring's own unlock window.

Current maturity: **built-in composition with deterministic fake-service
evidence** (a fake Secret Service on a private `dbus-daemon`, plus offscreen
keyboard-driven QML). No live check against the owner's running keyring
daemon has been recorded; see Non-claims.

## Modules

| Part | Path | Responsibility |
| --- | --- | --- |
| Pure values | `include/qindaqt/shell/keyring_applet/keyring_applet_{types,presentation}.h`, `src/keyring_applet_presentation.cpp` | Project a `KeyringStatus` (service present, answered, has a default collection, locked) into one of five states and their text, glyph and tint role. Qt Core only. |
| Client seam | `include/qindaqt/shell/keyring_applet/keyring_client.h` | The narrow `KeyringClient` interface: `status()`, `refresh()`, `lockAll()`, `unlockDefault(reason)`, `statusChanged`, `actionFinished(action, outcome)`. No D-Bus types. |
| Runtime controller | `src/keyring_applet_controller.{h,cpp}` | Borrow a `KeyringClient`, apply the `keyring.read` / `keyring.control` grants and an in-flight flag, publish bounded QML values, forward Lock now, Unlock… and Open Passwords & Keys. |
| QML | `qml/KeyringApplet.qml` | Compiled `QindaQt.Shell.KeyringApplet 1.0` on the shared [controls](controls.md) and [panel popup](panel-popup-placement.md). |
| Secret Service adapter | `src/secret_service_{wire,status_reader,operation,keyring_client}.{h,cpp}` | The only D-Bus code: reads and tracks the state, runs one Lock or Unlock request. Static library `QindaQt::ShellKeyringAppletSecretService`, linked only by shell composition and its own test. |
| Composition | `src/shell/runtime/keyringappletcomposition.{h,cpp}` | Evaluate the audited manifest, registry and policy once; own the adapter client (none on a denied `keyring.read`); wire Open Passwords & Keys to the Settings route launcher. |

Dependencies point one way: QML → controller → `KeyringClient` ← adapter. The
runtime target links neither QtDBus nor the adapter, and
`qindaqt.keyring-applet-boundary` enforces it.

## States

| State | When | Tooltip | Glyph, tint |
| --- | --- | --- | --- |
| Unavailable | `org.freedesktop.secrets` has no owner, or `keyring.read` is denied | "Keyring service unavailable" | closed padlock, `muted` |
| Unknown | the service is present but a read failed or has not answered | "Keyring status unknown" | closed padlock, `muted` |
| No keyring | the service answers and `ReadAlias("default")` is `/` | "No keyring yet" | open padlock, `muted` |
| Locked | default collection `Locked == true` | "Keyring locked" | closed padlock, `warning` |
| Unlocked | default collection `Locked == false` | "Keyring unlocked" | open padlock, `success` |

The glyphs are `object-locked-symbolic` and `object-unlocked-symbolic`, added to
the QindaQt icon theme through the catalog
(`tools/qinda_icon_catalog_categories_status.py`, status group) and regenerated
with `tools/generate_qinda_icon_theme.py`. Tint roles come from the closed
`muted | warning | success` vocabulary and are mapped to QindaTK tokens in QML;
there is never a literal colour. The presentation reads its guards in order
(service, answered, default collection) so a stale `locked` bit can never make
an unreachable keyring look unlocked.

## Popup

One sentence of state, then the actions:

- Locked: "Your keyring is locked. Apps that need saved passwords will ask you
  to unlock it." Buttons: **Unlock…** and **Open Passwords & Keys**.
- Unlocked: "Your keyring is unlocked. It stays unlocked until you lock it."
  Buttons: **Lock now** and **Open Passwords & Keys**.
- Any other state: its own sentence, a **Lock now** button that is present but
  disabled, and **Open Passwords & Keys**, which only launches Settings and
  stays available.

While a request is in flight the action buttons are disabled and a line says
the applet is waiting for the keyring; a failed or timed-out request shows
"Could not lock/unlock your keyring." A dismissed unlock window is the owner's
choice and shows nothing. Opening the popup re-reads the state, so a missed
signal cannot leave a stale padlock in front of the owner. **Open Passwords &
Keys** calls `SettingsRouteLauncher::openRoute("passwords-keys")`, the route id
of the page titled "Passwords & Keys"
(`src/apps/settings_center/settings_route_registry.cpp`).

## Reading the state

`SecretServiceStatusReader` performs, all asynchronously with a 5 s timeout
per call:

1. `org.freedesktop.DBus.NameHasOwner("org.freedesktop.secrets")`. No owner is
   the neutral Unavailable state.
2. `Service.ReadAlias("default")`: the default collection path, or `/`.
3. `Properties.Get(Collection, "Locked")` on that path.

It re-reads when the service emits `CollectionChanged`, `CollectionCreated` or
`CollectionDeleted`, when a **collection**-path `PropertiesChanged` arrives
(item-level churn is ignored, because unlocking a large keyring emits one per
item), and on any owner change of the service name. Reads are debounced (40 ms)
and generation-stamped: a burst becomes a bounded number of reads, and a reply
from a superseded read is dropped. An owner change retires the previous
owner's answer immediately, before the re-read.

**Observing never starts the service.** The probe is `NameHasOwner`, and every
later call sets the D-Bus "no auto start" flag, so a keyring that is stopped
(or stops between the probe and the call) is reported as Unavailable rather
than relaunched. `qindaqt.keyring-applet-secret-service` proves this with a
private bus whose activation file touches a marker, and then proves the marker
mechanism works with a positive control.

## Actions

- **Lock now:** `Service.Collections` then `Service.Lock([all collection
  paths])`, on the shell's session-bus connection. A returned prompt, which the
  daemon does not normally issue for Lock, is run like an unlock prompt.
- **Unlock…:** on a connection opened only for this request,
  `org.qindaqt.Keyring1.DeclareReason("You chose Unlock in the top bar.")`
  (any failure is ignored: the unlock proceeds and the prompt simply says no
  reason was given), then `ReadAlias("default")`, then `Unlock([default])`. If a
  prompt path comes back, the client subscribes to `Prompt.Completed` **before**
  calling `Prompt("")`, then waits asynchronously. `Completed(dismissed=true)`
  is reported as Dismissed. After five minutes without an answer the prompt is
  dismissed and the request reports TimedOut.

The reason is a fixed constant in the controller; no QML or user text can reach
it, because the daemon shows it as the requester's own words (ADR-0467,
"Declared reasons"). Nothing blocks the GUI thread: every call is an
asynchronous call with a timeout, and at most one request runs at a time (a
second request is refused with Failed).

AGENT-NOTE: the unlock runs on its **own** bus connection, closed afterwards,
not on the shell's long-lived one. The daemon binds a declared reason to the
declaring connection, matches it against the requester's process ancestry, and
removes it only on disconnect (ADR-0467). The shell is an ancestor of every
application it launches, so a reason left on the shell's connection would be
attached to every later keyring prompt raised by those applications and say
"You chose Unlock in the top bar" for requests the owner never made. A
connection per unlock bounds the declaration to the unlock it explains.

## Capabilities and policy

The manifest `data/applets/keyring.json` requests two new schema-v1 tokens,
`keyring.read` (the default collection's lock state) and `keyring.control`
(Lock and the unlock prompt flow; effective only with read). Neither token
authorizes a secret, and the shipped policy denies both to third-party
packages, so only the audited built-in can use them
([manifest schema](../reference/applet-manifest-schema-v1.md)). A denied read
constructs no client at all: the controller presents permanently as
Unavailable and the bus is never touched.

## Default placement

Every stock profile that has a clipboard chip places a `keyring` applet in the
same zone **immediately before** it (`zone: "end"`), so the lock sits with the
clipboard and notification chips in the status area: QindaQt, Menu and Dock,
GNOME, Windows, BeOS, Unity, XFCE, NeXT, Win 3.1, Minimal, Kinetica Press,
Neon Confluence (both), Qind Qompany and Urushi Atelier. `qinda-bliss` ships no
utility chips (ADR-0124) and gets none. `qindaqt.applet-runtime-resolution`
asserts exactly one resolved keyring per stock profile except Bliss, placed
directly before the clipboard.

AGENT-NOTE: profiles are the project's only mechanism for adding an applet to a
panel. A user's saved layout is a user-store copy that deliberately shadows the
installed one ([Layout profiles](layout-profiles.md)), and upgrades never
rewrite it, so an owner who customized a layout adds the Keyring applet through
the customization editor (or restores the stock layout). Earlier applets
(`.before-voice-…`, `.before-firewall-…` in the owner's store) were added to
the owner's own copies by a one-off, backed-up edit; this change does not touch
any user store.

## Focused verification

| Row | Covers |
| --- | --- |
| `qindaqt.keyring-applet-presentation` | all five states and their exact text, glyph and tint, guard ordering against stale bits, all 16 status combinations, token stability |
| `qindaqt.keyring-applet-controller` | fake client: every locked / unlocked / unavailable transition, Lock now and Unlock… calling exactly the right method (and Unlock the fixed reason), denied control and denied read, a null client, busy blocking a second action, synchronous completion, failed / timed-out / dismissed outcomes, refresh, the Settings seam |
| `qindaqt.keyring-applet-offscreen` | compiled QML under `QT_FATAL_WARNINGS`: accessible chip, glyph resolved through the icon provider, unlocked and locked popups by keyboard, popup open re-reads, Open Passwords & Keys, failure text, no-control view |
| `qindaqt.keyring-applet-secret-service` | adapter against a fake Secret Service on a private bus: no activation, state read and every change signal, owner change, Lock on all paths, Unlock call order and connection identity, connection closed afterwards, missing `DeclareReason`, prompt completion without blocking, dismissal, timeout with `Dismiss`, no default collection, single in-flight request |
| `qindaqt.keyring-applet-boundary` | no D-Bus, process or text-entry reach outside the adapter, no secret-bearing call named anywhere, the typed client calls, no argument on `unlock()` |
| `qindaqt.applet-manifest`, `qindaqt.applet-catalog`, `qindaqt.applet-runtime-resolution` | count guards, `keyring.*` tokens, registry, stock-profile placement |
| `qindaqt.shell-panel-access-threading`, `qindaqt.shell-icon-coverage` | `keyringAppletAccess` declared and forwarded; the glyphs ship |

## Non-claims

- No live check against the owner's running keyring daemon or a real
  `qindaqt-shell` panel is recorded. `DeclareReason` is being added to the
  daemon concurrently; until it ships, Unlock works and the prompt says no
  reason was given.
- The applet does not make the keyring never time out; that is the daemon's
  policy ([ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)).
- The service owner is trusted as the session's own: a same-UID process that
  claims `org.freedesktop.secrets` could mislead the padlock, as it could mislead
  any Secret Service client. The applet only ever sends the fixed unlock reason.
- No user-store layout is migrated.
