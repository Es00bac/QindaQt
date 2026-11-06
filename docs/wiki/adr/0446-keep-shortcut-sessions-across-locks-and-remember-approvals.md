# ADR-0446: Keep GlobalShortcuts sessions across locks and remember approved sets

- **Status:** Proposed (source candidate `fix/dictation-shortcuts-20261105`; installed qualification pending)
- **Date:** 2026-11-05
- **Owners:** Platform workgroup (native portal)
- **Supersedes:** The lock-loss clause of [ADR-0334](0334-native-shortcut-authority-and-consumers.md) ("Close, caller/frontend/authority/display/lock loss revoke bindings"); extends [ADR-0339](0339-use-frontend-permission-store-for-settings-revocation.md) with a third table
- **Superseded by:** None

## Context

The owner reported two dictation faults on both desktops: the hotkeys "stop
working sometimes", and the shortcut dialog asks at every login whether the
same key bindings are all right.

Journals and the watchdog's incident reports give one chain for the first
fault. qinda logged `native lock receipt says locked` at 00:09:58 on
2026-11-03. Fifteen seconds later the Gabbee watchdog found Gabbee's shortcut
session gone, restarted Gabbee, and the new `CreateSession` was refused. The
frontend logged `Failed to close session implementation ... No such object
path` for the new session, the watchdog reported `recovery failed; automatic
recovery paused`, and the hotkeys stayed dead for the rest of the login.
qinda-top showed the same chain after a lid-close suspend on October 28 and
at 02:03 on November 5. Every failed dictation recovery that either host
reported between October 21 and November 5 has the same incident signature:
the provider and both portals were present, only the shortcut session was
missing, and the repair then failed. In the three cases whose journals were
still available, the logged failure is "Dictation shortcut session is not
ready".

In code, `ProcessAccessConsent` emits `authorityLost()` whenever the native
lock state leaves Unlocked: on every lock, on every lock-state change
re-query (which publishes Unknown first), and on query timeouts.
`ProcessShortcuts` forwarded that signal as its own `authorityLost()`, and
`GlobalShortcutsAdaptor` answers that signal by closing every shortcut session
and unregistering its keys. Gabbee is not told in a way it acts on. A provider
restarted while the screen is still locked is refused a session because
`CreateSession` required the unlocked admission. A failed request also closed
sessions that were already bound, so a lock that came while the editor was
open, or an unanswered editor, dropped working shortcuts.

The second fault has a simpler cause: approvals were never stored. The
native component is derived from the session path, which contains the
caller's unique bus name, so each new connection was a stranger.
`ListShortcuts` returned nothing, and every `BindShortcuts` opened the editor:
at each login, after each watchdog restart, and after each re-bind.

## Decision

**Lock is dispatch admission, not session lifetime.** A lock, a lock-state
probe blip, or a misbehaving Access helper does three things: it fails an
open shortcut editor, it suppresses presses, and it refuses a new editor. It
never ends a session. A session ends on explicit Close, caller loss, frontend
replacement, loss of the session display binding (`PortalSessionBinding::invalidated`)
or replacement of the native Shortcuts1 authority. A failed or retired request
closes only a session that never bound.

`ShortcutUi` distinguishes two admissions. `admitted()` (the display is live
and the session is unlocked) gates the editor and press delivery.
`sessionLive()` (the display is live, in any lock state) gates `CreateSession`
and binding a remembered set, because neither shows anything.

**Approvals persist per application and exact shortcut set** in the frontend's
existing PermissionStore:

| Item | Contract |
| --- | --- |
| Table | `qindaqt-global-shortcuts` |
| Identity | `app:<app id>` for a sandboxed or registered app; `token:<session_handle_token>` for a host app with an empty id |
| Row id | UUID version 5 of the identity in the fixed namespace `7fe08118-3be9-4a8b-9981-b6cfe4d770ae` |
| Permissions | Exactly `{<app id>: ["yes"]}` (the same singleton shape as frontend session persistence) |
| Data | Variant string holding JSON `{"version":1,"identity":…,"shortcuts":[{"id","description","preferred","chosen"}]}`; keys are Qt portable text, and an empty `chosen` value means unassigned |

A `BindShortcuts` call reads the row asynchronously, with a 2-second limit. If
the offered set matches the remembered one (same ids, descriptions and
preferred triggers, in any order), the backend registers the remembered
choices, answers success, and shows nothing. In every other case it opens the
editor, with unchanged rows prefilled from the remembered choices. When the
user approves, the backend writes the row. It writes a new row only while the
table holds fewer than 64 rows, and it replaces an existing row in place. A
store failure counts as "not remembered" and is never treated as a grant.

**Settings > Portal permissions** lists these rows under the family "Global
shortcuts". It shows the remembered action names as plain text and revokes a
row with the existing recheck-then-Delete flow. After a revocation, the app's
next bind asks again. The active session is not ended.

## Consequences

- A user who has approved a set is not asked again at the next login, after a
  provider restart, or after a backend restart. Changing the trigger inside
  Gabbee changes the set, so the editor opens once.
- Dictation keeps working through lock, unlock, suspend and resume without
  watchdog help. Presses are still never delivered while the session is
  locked.
- A provider restarted behind the lock screen gets its remembered shortcuts
  back without a prompt. An app with no remembered set is refused while the
  screen is locked, because no editor may appear on the lock screen.
- Host apps are identified by the token they choose. This is the trust model
  KDE uses for component names: unsandboxed same-UID apps are not isolated
  from each other, and the only thing such an app can claim is another host
  app's identical, already-approved set. A host app that randomizes its token
  is asked on every run. Its rows count toward the 64-row bound until the
  user revokes them.
- Gabbee's watchdog still detects real session loss, such as a frontend or
  backend restart. It is no longer needed after a lock.
- Gates: `qindaqt.portal-shortcuts-approval` covers the pure codec and the
  set rule. `qindaqt.portal-shortcuts-lifetime` and
  `qindaqt.portal-shortcuts-remembered` run the real adaptor, request
  registry and session lifetimes against fake authority, store and editor
  objects on a private bus with no service directories.
  `qindaqt.settings-portal-permissions-store` and `-page` cover listing and
  revocation. Installed lock, suspend and re-login qualification remains a
  manager gate.

## Revisit when

- Upstream xdg-desktop-portal persists GlobalShortcuts approvals itself, or
  host apps routinely register stable app IDs (`org.freedesktop.host.portal.Registry`).
  Identity should then prefer that ID over the token.
- Settings needs per-shortcut editing, which requires a writable path to the
  bound keys rather than revoke-and-ask.
