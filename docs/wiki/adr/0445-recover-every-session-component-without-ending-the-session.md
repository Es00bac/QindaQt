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
failure became permanent.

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
- Not covered, deliberately: a **compositor** crash ends every Wayland client by
  design, and relaunching it without the greeter would restore a session that
  was locked when it crashed (it needs a persisted lock marker); a crash or hang
  of **`qindaqt-session`** itself ends the compositor session because KWin runs it
  with `--exit-with-session` (a relaunch belongs in the compositor fork); loss of
  the **session bus daemon** leaves `qindaqt-session`'s own connection dead,
  as on 2026-10-22 when the daemon was OOM-killed; and a **hung shell** is not
  detected. [Session resilience](../architecture/session-resilience.md) lists
  each with its reason and the follow-up it would take.

## Revisit when

Revisit if a watchdog false positive is observed, if the compositor fork can
relaunch the session process or persist the lock marker, or if a supervised child
needs a different pacing than the shell's.
