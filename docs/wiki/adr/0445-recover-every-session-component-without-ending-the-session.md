# ADR-0445: Recover every session component without ending the session

- **Status:** Accepted
- **Date:** 2026-11-05
- **Owners:** Session supervision and resident services
- **Supersedes:** The one-restart budget for optional session children in [ADR-0100](0100-own-desktop-essentials-in-a-session-process.md) and the reliance on it in [ADR-0290](0290-native-polkit-agent-and-single-agent-rule.md); the rule in [ADR-0019](0019-restart-the-production-shell-once.md) and [ADR-0103](0103-paced-shell-recovery.md) that notification-host exit ends the session
- **Superseded by:** None
- **Related:** [ADR-0379](0379-make-session-liveness-event-driven-and-self-healing.md), [Session resilience](../architecture/session-resilience.md)

## Context

The owner's requirement is a daily-driven desktop that restores itself after a
crash or a hang instead of continuing to run wrongly. An audit of every
session component on both machines found three places where a recoverable
failure became permanent. A follow-up review of the same incidents added two
more (items 4 and 5).

1. **Session children got one restart per login.** `OptionalSessionChild`
   restarted a child once, immediately, and never again. On 2026-10-31 at
   11:35:45 the polkit agent crashed with SIGSEGV on the laptop (core dump
   present), was restarted, and crashed again 21 s later on the next
   authentication request; the budget was spent, `polkitd` showed no agent, and
   `pkexec` returned "Not authorized" for the rest of the login. The same budget
   governed media keys, the screenshot helper, tray icons, the removable-media
   watcher, NightLight, the shortcut daemon, the input method and the NetworkManager
   secret agent. The crash history of `qindaqt-xembed-tray-proxy` on qinda (140
   core dumps between 2026-10-02 and 2026-10-22, a burst of dozens in the 90
   minutes from 15:34 on 2026-10-22) shows the other side: a restart policy
   without pacing must not be able to spin either.
2. **Every resident service unit could be parked in `failed` for good and none
   could detect a hang.** The nine session units and QindaLink used systemd's
   defaults (`systemctl --user show` on the laptop: `StartLimitBurst=5`,
   `StartLimitIntervalSec=10s`, `WatchdogUSec=0`). `RestartSec=1s` reaches
   six starts in six seconds, after which the unit stays `failed
   (start-limit-hit)` until something starts it by hand; the Secret Service unit
   allowed only three starts in thirty seconds. On 2026-11-02 at 16:49 a
   memory-exhaustion episode on qinda killed Audio1, Clipboard1, Display1,
   Settings1, NightLight, the portal and more with `oom-kill`; they came back
   because `Restart=on-failure` covers `oom-kill`, but five such kills inside
   ten seconds would have parked any of them. A service whose main thread hangs (a deadlock,
   a blocking backend call) is alive to systemd, so `Restart=on-failure` never
   fired for it.
3. **A notification-host crash ended the whole compositor session.**
   ADR-0019 and ADR-0103 kept the host resident across shell crashes but made
   host exit fatal, because restarting the host discarded active notification
   records and briefly vacated `org.freedesktop.Notifications`. Losing a few
   notification records is a far smaller harm than losing every open
   application, and the host holds nothing else that cannot be rebuilt.
4. **A lost session bus left the resident services stopped.** At 02:09:46 on
   2026-10-22 the OOM killer killed the laptop's session `dbus-daemon`. The
   resident services answered the bus's local `Disconnected` signal by leaving
   their event loop with `quit()`, which ends the process with status 0, and
   systemd counts status 0 as a normal finish: `Restart=on-failure` did nothing. Clipboard1, Network1 and
   Bluetooth1 stayed stopped until an external maintenance script started them
   about twenty seconds later; Power1 and Settings1 returned only because a client
   asked D-Bus to activate them. The notification host and desktop controls, which
   live on the session bus alone, had no handler at all and would have stayed
   alive on the dead connection.
5. **A hung shell was never replaced.** The shell is the one supervised process
   whose hang is visible to the person and invisible to everything watching it:
   the panel, dock and notifications stop, the process is alive, and the
   supervisor's only trigger is the process ending. The 2026-10-22 shell crash
   in libdbus (30 s after the bus loss above) was replaced by ADR-0103; a stall
   would not have been.

Items from the 2026-10-16 audit that were open at that date are closed on
`main`: the lock and sleep wiring re-attaches after a slow or lost reply
([ADR-0379](0379-make-session-liveness-event-driven-and-self-healing.md)), the
compositor fork relaunches the capture broker and the native locker without a
limit, and the fork no longer sets `RLIMIT_CORE` to 0 (the laptop's live
session processes show `unlimited`).

## Decision

1. **Session children restart without limit, paced.** `OptionalSessionChild`
   replaces an unexpectedly ended child after 1, 2, 4, 8, 16 and then 30 seconds
   (the shell's schedule from ADR-0103, built on `QindaQt::RecoveryBackoff`). A
   child that stays up for 30 seconds is healthy: the next failure waits one
   second again and `restartCount()` returns to zero. A restart whose program is
   missing or cannot be launched is one more failed attempt, so an installed
   update that replaces the binary does not end supervision. A stop, including a
   logout during a pending delay, cancels the restart. The initial start still
   declines an absent helper silently, and a program must be a regular executable
   file: an empty helper option used to resolve to the application directory,
   which carries the execute bit, so a restartable child would have exec'd a
   directory and failed on every attempt. A child that exits 0 before it has run
   for the stable period is declining to run (NightLight yields to the instance
   that owns its bus name), so it is retried twice and then left alone for that
   session; a crash, a signal or a non-zero status always restarts. This covers desktop
   controls, the polkit agent, the removable-media watcher, NightLight,
   PowerDevil, the shortcut daemon, the input method, the XEmbed tray proxy and,
   moved onto the same class, the network secret agent. The pacing is a field of
   `SessionProcessOptions` so tests can shorten it.
   The Secret Service child keeps an explicit bound of one restart: its daemon is
   also started by D-Bus activation and by the PAM unit, and a second instance that
   loses the name exits immediately, so an unbounded loop would only respawn a
   doomed process. A crashed daemon returns through activation and
   `KeyringSessionLifetime` re-attaches to the new owner.
2. **The notification host and the shell recover independently.** An unexpected
   host exit schedules a paced replacement on the same schedule, started with a new
   one-shot descriptor that carries the same in-memory session token. The shell
   keeps running; `NotificationPresentationClient` already re-authenticates when
   the service owner changes, so the token never leaves supervisor memory and the
   replacement still authenticates normally. A shell replacement no longer waits
   for a healthy host. `isRunning()` therefore means "the session is alive", and
   only `requestLogout()`, supervisor death or compositor death end it.
   `finishSession()` and the abnormal-end path are removed.
3. **Resident service units cannot be parked and are watched.** Every resident
   `Type=dbus` unit (Audio1, Display1, Clipboard1, Network1, Bluetooth1,
   Power1, Settings1, NightLight and the portal backend) sets
   `StartLimitIntervalSec=0` and `RestartSteps=5`, `RestartMaxDelaySec=30s`, so a
   crash loop is paced from 1 s to 30 s and never abandoned, and sets
   `WatchdogSec=60s`, `NotifyAccess=main`. The program calls
   `SystemdWatchdog::engage()` from `QindaQt::ServiceWatchdog`, which pings
   `WATCHDOG=1` to `$NOTIFY_SOCKET` from a timer on its main event loop at one
   third of the deadline. A blocked main thread stops the pings; systemd then
   kills the service with SIGABRT (leaving a core) and `Restart=on-failure`
   starts it again. The pings never come from a helper thread. QindaLink and the
   Secret Service unit get the restart policy but no watchdog yet. The on-demand
   Bluetooth radio helper, the manually started tray-proxy unit and the PAM
   keyring unit stay outside the policy, each for a recorded reason. The test
   `qindaqt.unit-recovery-policy` pins all of it, checks that a unit with
   `WatchdogSec=` has a program that engages the watchdog (otherwise systemd would
   kill a healthy service every minute), and fails when a new unit is added
   without being classified. Two negative fixtures keep the rules strict by
   failing on the previous units.
4. **A lost session bus ends a service with a failure status.**
   `QindaQt::ServiceWatchdog::exitOnBusLoss()` connects the bus's local
   `Disconnected` signal and ends the event loop with `BusLostExitStatus`, 75
   (`EX_TEMPFAIL`, the status Network1 already uses to ask for a restart). The
   nine resident services, QindaLink, the XEmbed tray proxy, the NetworkManager
   secret agent, the notification host and desktop controls use it. The nine
   services and QindaLink restart through decision 3 and the other four through
   decision 1 (the host with the same token), paced, so each returns when the bus
   does. The helper keeps the one rule that matters in one place, and its exit
   action is injectable so a unit test needs no process.
   `qindaqt.unit-recovery-policy` requires the helper in each of those mains and
   rejects the old `Disconnected` to `quit()` connection in every service
   `main.cpp`; a negative fixture keeps that rule strict. The process-level test
   starts the real Settings1 binary on a private `dbus-daemon`, kills the daemon
   and requires status 75; the previous code exited 0. The polkit agent and the
   removable-media watcher are not covered yet: both do their work over the system
   bus (polkitd, UDisks) and use the session bus for appearance, notifications and
   the device export, so a lost session bus degrades them without stopping the
   work they exist for.
5. **A shell that stops running its event loop is aborted and replaced.**
   `qindaqt-session` starts the shell with a private datagram socketpair
   (`--liveness-fd`, `--liveness-interval-ms`) beside the one-shot token pipe. The
   shell's `main()` engages the same `SystemdWatchdog` on that descriptor, so a
   timer on the GUI thread writes `WATCHDOG=1` every 10 s and the pings stop when
   that thread stops: a deadlock, an endless QML loop or a blocked call. The
   supervisor's `ShellLiveness` (counting down with `ShellLivenessMonitor`) waits
   up to 180 s for the first ping (the QML load at login, or a loaded host, is
   slow, not hung) and 45 s after each one. Silence sends SIGABRT, so a core
   records where the thread was stuck, and SIGKILL if the process is still there
   15 s later. Signals go only to the shell the supervisor is running at that
   moment, never to a process id that outlived its verdict. The exit then takes the
   ordinary path of ADR-0103: the paced restart with the same one-shot token and
   compositor id, and the same 30 s stable-run reset. The first three hangs in a
   row leave a core; later ones are SIGKILLed so a persistent hang cannot fill the
   disk (a stable run resets the count). The supervisor drains the channel once
   more when the deadline fires, so a stall of the supervisor's own loop is never
   blamed on the shell. `qindaqt-session --no-shell-liveness` turns the check off
   for a debugger session.

   *Why a socket and not a D-Bus ping.* QtDBus answers
   `org.freedesktop.DBus.Peer.Ping` (and `GetMachineId`) on its own connection
   thread: a service whose main thread is blocked still replies (checked with a
   blocked probe service on a private bus), so a reply would prove the
   connection and not the event loop. A timer on the event loop that
   writes to a descriptor the supervisor owns needs no bus, no name and no
   authentication, and it cannot be forged by another process: only the shell
   inherits the descriptor, and the shell marks it close-on-exec so applications
   it starts never hold it.

   *Why the lock needs no special case.* The lock screen belongs to the
   compositor's native locker, which fences the shell while the session is
   locked ([native session locking](../architecture/native-session-lock.md));
   the shell is ordinary desktop chrome. A shell that crashes while the screen is
   locked is already an expected, designed event (ADR-0103), and a replacement
   starts with lock state Unknown, so it shows no notification content until the
   authenticated lock-state monitor binds again
   ([ADR-0011](0011-gate-notifications-on-authenticated-lock-state.md)). Aborting a hung shell
   while locked therefore exposes nothing and removes nothing the lock relies on,
   so the check stays on; skipping it would only leave the desktop without chrome
   after unlock.

## Consequences

- A second, tenth or hundredth crash of a session helper is recovered; the cost of
  a persistent crash loop is one short-lived process every 30 s.
- A registration conflict of the polkit agent (exit 2, another agent holds the
  slot) now retries on the same schedule instead of stopping after one retry: at
  worst one short-lived process every 30 s, and the agent takes over when the
  other one leaves. [ADR-0290](0290-native-polkit-agent-and-single-agent-rule.md)
  keeps its single-agent rule.
- A crashed notification host loses its in-memory records and the freedesktop
  name for the length of the first delay (1 s); applications that notify in that
  interval get a D-Bus error. Previously every application was lost.
- A hung resident service is killed after at most 60 s and restarted. A legitimate
  main-thread stall longer than 60 s would also be killed; none is known, and the
  core dump shows where it blocked.
- Units depend on systemd 254 or newer for `RestartSteps=` (both hosts run 261);
  older managers ignore the lines and keep a constant delay.
- A service restarted after bus loss starts against whatever the bus is then: a
  replaced daemon, or none yet. A start that cannot connect ends non-zero and is
  retried on the same schedule (at worst one short-lived process every 30 s).
- Measured with the real `qindaqt-shell` on a private headless compositor and bus
  (qinda, 2026-11-05, 200 ms interval): the first ping arrived 6 s after the
  process started, after the QML load, and one followed every interval; none
  arrived while the process was `SIGSTOP`ped and they resumed after `SIGCONT`.
  The 180 s startup wait is therefore a margin of thirty times on an idle host,
  not a tuned value.
- A shell that is merely slow for 45 s (a swapping host, a process stopped by a
  debugger) is aborted and replaced; the 180 s startup wait and the opt-out are
  the mitigations. The check proves that the GUI thread runs its event loop, not
  that the interface paints: a live loop with a stuck scene graph or a lost
  compositor connection is not detected.
- Not covered, deliberately: a **compositor** crash ends every Wayland client by
  design, and relaunching it without the greeter would restore a session that
  was locked when it crashed (it needs a persisted lock marker); a crash or hang
  of **`qindaqt-session`** itself ends the compositor session because KWin runs it
  with `--exit-with-session` (a relaunch belongs in the compositor fork); and
  loss of the **session bus daemon** still leaves `qindaqt-session`'s own
  connection dead (Session1, the lock and sleep assembly), because Qt never
  reopens it and exiting would end every application. The services, QindaLink,
  the tray proxy and the secret agent now recover from that loss;
  [Session resilience](../architecture/session-resilience.md) lists each gap
  with its reason and the follow-up it would take.

## Revisit when

Revisit if a watchdog or shell-liveness false positive is observed (the first
place to look is the journal line `shell N stopped answering` and the core it
left), if the compositor fork can relaunch the session process or persist the
lock marker, if `qindaqt-session` can rebuild its bus collaborators on a new
connection, or if a supervised child needs a different pacing than the shell's.
