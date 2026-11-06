# Session resilience and bus discipline

[ADR-0379](../adr/0379-make-session-liveness-event-driven-and-self-healing.md)
makes every session-side attachment, subscription and startup wait in the
lock, sleep and session-supervision path event-driven and self-healing.
[ADR-0445](../adr/0445-recover-every-session-component-without-ending-the-session.md)
extends the contract from connections to processes: every supervised process
is restarted without limit and the resident services are watched for hangs.
This page is the map of that contract: who detects loss, how each part
recovers, which timers remain, what each process does after a crash or a hang,
and what is deliberately not recovered.

## Why

On 2026-10-15 the owner's session lost its screen lock for the rest of the day.
The shared [compositor attachment](compositor-attachment.md) polled the bus
daemon every 100 ms and treated one slow reply as permanent loss; nothing
re-attached, native lock state stayed Unknown and the logind sleep transport
revoked itself every 250 ms, dropping its PrepareForSleep subscription and
delay inhibitor. A 10-second sample of the live session bus on 2026-10-16
counted:

| Source | Calls or signals in 10 s |
| --- | --- |
| `Sleep1.Changed` (qindaqt-session) | 80 signals |
| qindaqt-shell `GetNameOwner` (session actions) | 400 |
| qindaqt-keyring (100 ms attachment poll, 250 ms name poll) | 544 daemon calls |
| qindaqt-session | 240 daemon calls |

With this contract an idle session sends none of these: no timer polls the
daemon, and `Sleep1.Changed` fires only when `canSuspend()` changes.

## Rules

1. **Events, not polls.** Loss is learned from `NameOwnerChanged`
   (QDBusServiceWatcher), the kernel (PIDFD readability, socket hang-up) or the
   bus's local `Disconnected` signal. Getters read cached state and the kernel;
   they never call the bus daemon.
2. **Slow is not lost.** A failed or timed-out reply is retried with the shared
   bounded schedule (`QindaQt::RecoveryBackoff`: 0.25 s doubling to 30 s),
   never treated as permanent loss. A validation mismatch (wrong UID, foreign
   session) is refused until the peer changes.
3. **Re-attach on return.** Genuine loss publishes Unavailable/Unknown at once
   and recovers automatically when a valid peer appears, without a new login.
4. **Explicit bounds.** Every daemon call names its own timeout. No component
   changes a connection's shared interface timeout, which other components in
   the same process rely on.
5. **Real changes only.** Change signals are emitted when the published value
   changes, and clients coalesce bursts.

## Components

| Component | Detects loss by | Recovers by |
| --- | --- | --- |
| [`CompositorAttachment`](compositor-attachment.md) (session, keyring, portal, clipboard, shell) | PIDFD and probe-socket notifiers; compositor-name watcher; session-owner watcher; admission re-check when the session owner gives up a name | Asynchronous full re-proof of the retained selection with backoff; `attached()` again |
| [`NativeLockStateMonitor`](native-session-lock.md#native-readonly-observation) | Failed, timed-out or refused probe/query | Unknown, then bounded re-probe/re-query; `refresh()` re-probes at once |
| Supervisor lock assembly (`NativeLockComposition`) | Attachment `revoked()`/`attached()` | Refreshes monitor and idle observation, re-evaluates sleep admission, resumes native power; a failed first assembly retries from 1 s doubling to 30 s |
| [`LogindSleepTransport`](native-session-lock.md#selected-logind-lifecycle-and-manual-sleep) | logind owner watcher; reply errors | Rebinds a new owner; retries binding and delay inhibitor with backoff; admission changes release or re-acquire the delay |
| `SleepCoordinator` / Sleep1 | Lock state, delay and manual-request changes | Emits `availabilityChanged`/`Sleep1.Changed` only on a `canSuspend()` flip |
| Shell `SessionActionsClient` | Service watchers | Cached owners; one running refresh plus one follow-up per burst; absent ScreenPower1 never queried |
| Keyring daemon authority | `org.freedesktop.secrets` watcher; local `Disconnected` | Exits so systemd/D-Bus activation restarts it |
| Keyring and portal session lifetimes | Keyring1/Portal1 watchers | Asynchronous owner/UID lookups and attach; at most 30 attempts per owner |
| [Login resident refresh](compositor-session.md) | Unit MainPID, `/proc` start time and executable link | Restarts only instances that predate this login or run a replaced executable |
| [Display1 startup](display-service.md) | Missing session socket; delay inhibitor errors | Waits for the published `WAYLAND_DISPLAY`; retries Inhibit; tolerates back-to-back suspends |
| [NightLight startup](night-light.md) | Name registration failure | Logs the real error and retries from 1 s |

Settings1 and NightLight run in their own systemd user units
(`qindaqt-settings-service.service`, `qindaqt-night-light-service.service`),
named by `SystemdService=` in their activation files, so an OOM kill in
`dbus.service`'s cgroup cannot take them, or the bus, down together.

## Process recovery by component

Evidence for the audit is the live journals, `coredumpctl` and
`systemctl --user show` of both hosts on 2026-11-05; see the ADR for the
incidents. "Restart" always means the paced schedule 1, 2, 4, 8, 16, then 30
seconds, started over by a run of 30 seconds (60 s for the compositor fork's
broker).

| Component | Supervised by | After a crash | After a hang | Clients |
| --- | --- | --- | --- | --- |
| `qindaqt-kwin` (compositor) | sddm, through `qindaqt-wm` | The session ends: every Wayland client loses its display and sddm shows the greeter. The compositor is non-dumpable by design, so no core is written. | Not detected | Shell and applications start again at the next login |
| `qindaqt-session` | KWin (`--exit-with-session`) | The compositor exits and takes the session with it | Not detected | Same |
| `qindaqt-shell` | `qindaqt-session` | Restart, no limit ([ADR-0103](../adr/0103-paced-shell-recovery.md)) | Not detected | Service clients are rebuilt by the new process |
| `qindaqt-notification-host` | `qindaqt-session` | Restart, no limit, with the same in-memory token; shell and applications keep running (ADR-0445) | Not detected | `NotificationPresentationClient` re-authenticates when the owner changes |
| Desktop controls, polkit agent, removable-media watcher, NightLight, XEmbed tray proxy, PowerDevil, KGlobalAccel, input method, network secret agent | `qindaqt-session` (`OptionalSessionChild`) | Restart, no limit (ADR-0445); a missing program is retried, not forgotten | Not detected | Each registers itself again on start: polkitd, NetworkManager's agent manager, the tray selection, `org.kde.kglobalaccel` |
| Audio1, Display1, Clipboard1, Network1, Bluetooth1, Power1, Settings1, NightLight service | systemd user manager | `Restart=on-failure`, 1 s growing to 30 s, never parked by the start limit | `WatchdogSec=60s`: no ping from the main loop, SIGABRT (a core), restart | Every client transport watches the service name and re-syncs when an owner returns; Audio1, Power1 and Network1 clients also ask for activation each second while the owner is absent |
| `xdg-desktop-portal-qindaqt` | systemd and D-Bus activation | Same unit policy. It also exits cleanly when the selected session owner leaves, by design, and the next session activates it | Same watchdog | `PortalSessionLifetime` re-attaches to each new owner (thirty attempts per owner) |
| `qindaqt-portal-capture-backend` | the compositor fork (r7) | Relaunched without limit, 2 s growing to 60 s, reset after 10 s healthy | n/a | The capture watcher in `PortalSessionLifetime` |
| `qindaqt-keyring` | PAM system unit (`Restart=no`, by design), the user unit (restart policy above), a session child (one bounded restart) and D-Bus activation | The Secret Service returns locked through activation; the session re-attaches to the new owner ([ADR-0348](../adr/0348-reattach-keyring-after-owner-replacement.md)) and the person unlocks through the native prompt | n/a | The keyring gateway watches `org.freedesktop.secrets` |
| `gabbee-service` (`org.qindaqt.Voice1`) | Gabbee's own units and `gabbee-voice-watchdog.timer` (separate repository, not changed here) | Gabbee's policy | The watchdog timer probes every 30 s | `VoiceClient` watches the name |
| Session bus daemon (`dbus.service`) | systemd user manager | `OOMPolicy=continue` keeps an OOM kill of a child from stopping the bus. If the daemon itself is killed, socket activation starts a new one and the activated services return, but see below | n/a | Clients reconnect only if they were written to |

### What is deliberately not recovered

1. **A compositor crash.** Wayland clients cannot survive their display, so
   applications are lost either way. Relaunching the compositor straight from
   `qindaqt-wm` would skip the greeter, and a session that was locked when the
   compositor crashed would come back unlocked. It needs a persisted lock marker
   that the new compositor honors before it shows anything; until then the
   greeter (and its password) is the safe recovery.
2. **A crash or hang of `qindaqt-session`.** KWin runs it with
   `--exit-with-session` and exits when it ends, which also kills its children
   through their parent-death signals. Relaunching it is a change to the
   compositor fork (`ApplicationWayland::startSession` exits with the session
   process). The second run would have to skip autostart and the welcome guide,
   and every place in the compositor plugin that treats the session process as
   an authority has to be reviewed against a new process id.
3. **Loss of the session bus daemon.** On 2026-10-22 at 02:09 the OOM killer
   killed the laptop's `dbus-daemon`. The activated services returned within
   twenty seconds and the supervisor replaced the shell (which had crashed in
   libdbus), but `qindaqt-session` keeps `QDBusConnection::sessionBus()`, which
   Qt never reopens: Session1, the lock and sleep assembly and the
   window-management bridge stay inert for the rest of the login. The fix is to
   rebuild those collaborators on a new connection or to exit and be relaunched
   (item 2); neither is built.
4. **A hung shell.** Nothing pings it. A cheap probe needs the shell to answer
   from its GUI thread, which is a shell change.

## Remaining timers

The acceptance audit for ADR-0379 found no sub-second timer in these modules
that drives a synchronous bus call. The timers that remain:

| Timer | Period | Why it is safe |
| --- | --- | --- |
| `RecoveryBackoff` users (attachment, monitor, logind, Display1 inhibitor) | Single shot, 0.25 s to 30 s, armed only after a failure | Asynchronous calls; an idle session arms none |
| Keyring and portal session lifetime ticks | 100 ms while an owner is unadmitted | Asynchronous lookups; at most 30 attempts per owner; stopped on success; re-armed only by an owner change |
| Native lock assembly retry (`qindaqt-session`) | 1 s to 30 s after a failed first assembly | Blocking queries are bounded and never more often than once a second |
| NightLight registration retry | 1 s to 4 s, at most five tries | Startup only; inside the unit's 20 s start timeout |
| Display1 Wayland wait | 0.25 s to 2 s, at most ten tries | Asynchronous manager query; startup only |
| Session-actions refresh debounce | 0 ms single shot | Coalesces a burst; the refresh is asynchronous |
| Native power readiness | 25 ms inside a 6 s startup loop | Reads cached readiness only; native-exclusive startup only |
| `ScopedDisplayPower` renewal | 10 s | Asynchronous; native-exclusive only |
| NightLight frame refresh | 60 s | Sends schedule frames; makes no calls |
| Request deadlines (lock request 1.5 s, state receipt 1.5 s, manual sleep 17 s, suspend 15 s, session actions 3 s/20 s, display-power and NightLight receipts, display writer transactions) | Single shot | Timeouts only |
| Legacy ScreenSaver lock-state retry (`SessionLockStateMonitor`) | A fixed, bounded list of single shots | Only while the service object is not yet registered; asynchronous `GetActive` |
| Window-management reconfigure debounce | 200 ms single shot | Event-driven; asynchronous reconfigure |
| Screensaver launcher kill/relaunch | 2 s / 1 s | Child-process supervision, no bus calls |
| Optional-child and notification-host restart (`RecoveryBackoff`) and the 30 s stable-run timers | Single shot, 1 s to 30 s, armed only after an exit | Process supervision, no bus calls; an idle session arms none |
| `SystemdWatchdog` heartbeat (resident services) | One third of `WatchdogSec` (20 s) | Sends one datagram to `$NOTIFY_SOCKET`, never touches the bus; absent unless systemd set `WATCHDOG_USEC` |

## ScreenPower1

`org.qindaqt.ScreenPower1` exists only when `qindaqt-session` runs with
`--native-power exclusive` (`QINDAQT_NATIVE_POWER_EXCLUSIVE=ON`): the
[native power composition](power-service.md) registers it. The installed
`qindaqt-desktop` r29 build sets the option `OFF`, so the session never
registers it and the shell's lid screen-off action is unavailable. That is a
packaging decision, not a defect in `src/session/display_power`. In exclusive
mode the composition now resumes after the attachment re-attaches instead of
staying stopped, and the shell no longer queries ScreenPower1 while it is
absent.

## Tests

| Gate | Covers |
| --- | --- |
| `qindaqt.recovery-backoff` | Schedule growth, cap, reset and re-entrant rescheduling on manual timers |
| `qindaqt.compositor-attachment`, `qindaqt.compositor-attachment-recovery` | Getters stay live and non-blocking through a frozen daemon; genuine loss detaches and the returning owner re-attaches; failed and stalled re-proofs retry with growing delay; expected-peer and session-owner retirement; admission withdrawal published when the session owner gives up a name; kernel death published without polling |
| `qindaqt.native-lock-monitor`, `qindaqt.native-lock-qt-transport` | Every failure retries with backoff; refused admission re-probes; `refresh()` leaves Unknown at once |
| `qindaqt.session-native-lock-recovery` | The real supervisor assembly answers `ScreenSaver.GetActive` through a frozen bus and after genuine compositor loss, and manual lock works again, without a new login |
| `qindaqt.logind_sleep_transport`, `qindaqt.sleep_coordinator`, `qindaqt.sleep_modes` | logind restart rebinds; transient binding and Inhibit errors retry; admission events; `Sleep1.Changed` equals real changes and stays silent while idle |
| `qindaqt.session-actions-client`, `qindaqt.session-actions-bus-discipline` | A burst of 40 `Sleep1.Changed` produces at most two refreshes and no `GetNameOwner`, `NameHasOwner` or `CanScreenOff` calls |
| `keyring_secret_service` | No daemon calls from an idle keyring; bus loss still exits 1 |
| `qindaqt.session-resident-service-refresh` | Stale, fresh, stopped and missing units; only the stale one restarts |
| `qindaqt.display-runtime-wayland-display-wait`, `qindaqt.display-runtime-session-safety-recovery` | Bounded wait for the published display; back-to-back suspend and Inhibit retry |
| `qindaqt.night-light-schedule-service` | The real registration error is reported and a retry succeeds |
| `qindaqt.session-optional-child` | Delays 1, 2, 4, 8, 16, 30, 30, 30, 30 s over nine real exits; a stable run resets the pacing and the count; stop cancels a pending restart; a vanished program is retried until it returns; a bounded policy ends; a missing program is declined |
| `qindaqt.session-notification-host-recovery` | A killed host is replaced while the shell and session keep running; the replacement receives the same token (digest equal across three starts); six crashes in a row; pacing resets after a stable run; stop during the delay does not respawn; an unlaunchable host is retried until it can start; the shell restarts while the host is down |
| `qindaqt.session-supervisor`, `qindaqt.session-*-lifetime` | Secret agent, desktop controls and polkit agent keep restarting; a new session starts the pacing over; logout, not a host crash, stops the tray proxy, shortcut daemon and removable-media watcher |
| `qindaqt.service-watchdog` | The `sd_watchdog_enabled` contract (socket, deadline, `WATCHDOG_PID`), the exact `WATCHDOG=1` datagram to a filesystem socket, a blocked event loop stops the pings, an unreachable manager is counted and retried |
| `qindaqt.unit-recovery-policy` (and two `-rejects-` rows) | Every session unit has `StartLimitIntervalSec=0`, a bounded backoff, and a watchdog whose program engages it; a new unit must be classified; the previous units are rejected |

See also [compositor session](compositor-session.md),
[native session locking](native-session-lock.md) and
[module boundaries](module-boundaries.md).
