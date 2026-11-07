# Power and brightness architecture

This page defines the accepted architecture for QindaQt power state, session
power actions, idle reporting, and brightness. Its current maturity is
**EXECUTABLE (PB-2 upstream adapters)**: the PB-0 pure values, PB-1 resident
service/client, and production UPower, the standard Power Profiles provider,
logind-session,
logind-action, and injected-sysfs adapters are implemented with focused
private-bus evidence. A production shell Power applet consumes the public
client boundary. Settings adjusts the selected internal panel through the
additive Power1 `SetInternalBrightness` operation. Idle,
keyboard-backlight integration, the KWin backlight provider, and PB-3
session-action presentation remain pending.

The durable choices are split across
[ADR-0023](../adr/0023-split-power-authority-across-service-and-shell.md),
[ADR-0024](../adr/0024-route-brightness-through-power1.md), and
[ADR-0025](../adr/0025-arbitrate-session-bound-power1-activation.md). The
production adapter boundary and the refined direct-sysfs primitive are in
[ADR-0060](../adr/0060-confine-production-power-upstreams.md). The public
internal-panel operation and its shared target rule are in
[ADR-0148](../adr/0148-admit-internal-panel-brightness-through-power1.md).

PB-0 fixed bounded values, hostile-input validation, canonical byte codecs,
fixed QtDBus structures, and deterministic pure battery aggregation in
[`power_protocol`](../reference/power1-v1.md). PB-1 added the resident
`org.qindaqt.Power1` service and asynchronous client. PB-2 replaces its
unavailable test collaborators only when the composition root explicitly
selects production; the wire contract is unchanged.

## Authority map

| Concern | Truth authority | QindaQt owner |
| --- | --- | --- |
| Batteries, AC/UPS state, estimates | UPower | `Power1` collaborator and typed snapshot |
| Power profiles and holds | the standard Power Profiles D-Bus provider (`power-profiles-daemon` or Gentoo `tuned[ppd]`) | `Power1` collaborator |
| Manual suspend and system sleep preparation | systemd-logind plus authenticated native protected presentation | Supervisor NativeSleep coordinator; shell uses Sleep1 through SessionActions (ADR-0321) |
| Reboot, power off; later hibernate | systemd-logind | SessionActions reboot/power-off; hibernate has no shell presentation |
| Caller-relative `Can*` authorization | systemd-logind | Shell controller; never cached in `Power1` |
| Power/suspend/hibernate keys | logind `handle-*` inhibitor locks | Shell controller |
| Idle hint | compositor idle protocol plus logind | `Power1` idle collaborator |
| Internal-panel brightness inventory | Kernel backlight sysfs | Injected-root adapter; bounded read and truthful writability |
| Internal-panel brightness requests | Power1 `SetInternalBrightness` (ADR-0148) | Shared target rule, then a deferred sysfs write that publishes readback before the result |
| External brightness changes | Kernel `actual_brightness` | Adapter re-reads observed truth after a write |
| Adaptive brightness | KWin | QindaQt exposes no competing adaptive loop |
| Keyboard backlight | UPower keyboard-backlight interface | `Power1` collaborator |
| External-monitor brightness | KWin brightness control, through Display1 `SetOutputBrightness` ([ADR-0150](../adr/0150-admit-immediate-external-output-brightness-through-display1.md)) | Display D7; unavailable wherever KWin advertises no capability; presented per output by the [Power Settings route](../apps/power-settings.md) through the public Display client; DDC/CI policy remains PB-6 |

`Power1` version 1 reports the privacy-bounded logind inhibitor summary and
owns the bounded idle lease registry. Additive `RegisterIdleConsumers(tu) -> b`
lets only the actual current Session1 unique owner, authenticated to this UID,
declare all three shared consumers in the current Power1 epoch. It accepts
only the complete automatic-lock/display-off/idle-suspend mask or withdrawal;
partial/malformed/stale/foreign registrations reject without changing state.
The composition-only native-exclusive gate defaults off, and confirmed legacy
PowerDevil presence forbids registration. Supervisor replacement, Power1 epoch
change, legacy arrival or native-admission withdrawal clear capabilities and
leases. The public `IdleConsumerRegistrar` fences method callbacks and withdraws
only its original addressed owner/epoch on cancel. A method-reported acceptance
is not policy authority: consumers still use the actual-owner nonce-correlated
inhibitor receipt ([ADR-0316](../adr/0316-power-idle-state-receipt-authority.md)).

The source default keeps native policies off. The explicit coherent
`QINDAQT_NATIVE_POWER_EXCLUSIVE` package option configures native activation and
supervisor composition together. The r5 ON package failed its physical login
receipt barrier; the r6 profile holds the supervisor default OFF under
[ADR-0345](../adr/0345-hold-physical-native-power-cutover-until-receipts-pass.md).
NativePowerComposition now assembles real
lock/dim/display/suspend consumers with scoped display ownership; actual native
output and installed cutover acceptance remain separate manager gates. No
placeholder or caller-provided success can replace a real consumer. See
[Idle policy](idle-policy.md) and
[ADR-0333](../adr/0333-authenticate-shared-idle-consumer-registration.md).

Lock-before-sleep belongs to the authenticated native lock runtime and the
supervisor NativeSleep coordinator (ADR-0321). The later key-action policy must
acquire all three
`handle-power-key`, `handle-suspend-key`, and `handle-hibernate-key` locks as
one transaction: partial acquisition releases every acquired lock and exposes
no key action. Losing any lock unregisters all three actions before retry.

## Process and wire boundary

One bounded, D-Bus-activated `org.qindaqt.Power1` process publishes a fixed,
versioned snapshot. There is no separate `Brightness1` process. Planned public
values include:

- schema version, service epoch, monotonic revision, availability, bounded
  capability and diagnostic values;
- aggregate battery plus at most eight additional power supplies;
- at most four profiles and eight profile holds;
- a sanitized inhibitor summary that never exposes UID or PID;
- bounded keyboard-backlight and internal-backlight device values;
- typed operation results carrying initiating and observed lineage; and
- the exact child Wayland socket, protocol version, and binding epoch used by
  the backlight provider.

Every upstream owner replacement starts a new epoch and invalidates handles.
Timeout or authority loss after dispatch is uncertain: clients resnapshot and
never replay an operation automatically. The process exits on permanent
session-bus loss or Wayland loss and retains no platform handles across a
restart. Version 1 persists no power or brightness state in Settings1.

Planned modules keep values, orchestration, adapters, clients, and pure
composition separate:

| Module | Cohesive responsibility | State |
| --- | --- | --- |
| `power_protocol` | Bounded values, codecs, validation, result lineage, pure battery aggregation | PB-0 accepted candidate |
| `power_service` | Resident ownership, collaborator orchestration, and confined platform adapters | PB-2 production upstreams implemented |
| `power_client` | Exact-owner asynchronous snapshots and operations | PB-1 implemented |
| `power_backlight_provider` | Identity gate, KWin binding, external observation, Wayland teardown | Pending later slice |
| `power_idle` | Compositor-idle observation and logind idle hints | Broader policy pending; the bounded display-off consumer now runs in the session supervisor over the admitted ordinary compositor FD ([native idle display stage](idle-policy.md)); Power1 scope support remains zero until the complete lock/display/suspend stages are consumed |
| [`brightness_model`](brightness-model.md) | Pure display/keyboard brightness composition on injected values | PB-0 candidate |
| [`power_applet`](../shell/power-applet.md) | Shell-private public-client projection, compiled panel interaction, and capability-gated operation dispatch | Production consumer of PB-1; no platform maturity claim |
| [`settings/power`](../apps/power-settings.md) | Public-client-only supply/profile/hold/brightness Settings projection with debounced keyboard, internal-panel, and external-display mutation and no session actions | Installed eighth Settings route; no platform maturity claim |
| [`desktop_controls`](desktop-controls.md) | Session-process brightness media keys over the public sysfs write primitive, notification feedback, and idle display-off enforcement | Focused-evidence slice; no Power1 wire change |

The service coordinator may not own UPower, logind, profile-daemon, or sysfs
transport objects. Dedicated adapters own those resources behind the injected
PB-1 collaborator boundaries; the composition root owns adapter lifetimes.
Power modules do not link Display implementation modules or Wayland. Only the
Power Settings external-display brightness rows consume the public Display
client; the Power service and client modules do not.

The profile adapter consumes the standard Power Profiles D-Bus contract. On
Gentoo, `sys-apps/tuned[ppd]` is an equivalent provider and the desktop ebuild
accepts it without requiring `sys-power/power-profiles-daemon`; QindaQt does
not start or configure either provider.

## PB-1 resident service and client

PB-1 implements the Wayland-free resident slice over the PB-0 protocol:

- `power_service` composes three injected collaborator seams — battery
  (UPower authority: supplies, keyboard backlights, AC truth), profile
  (standard Power Profiles authority: profiles and holds), and session (logind
  authority: lid/dock/sleep truth and sanitized inhibitors). Each seam is a
  generation-fenced Qt interface; real daemon adapters arrive in later slices
  and must not leak raw upstream identity through it.
- The coordinator owns publication and lineage. Every collaborator value is
  untrusted: text is sanitized and every candidate is validated before
  publication. Publication is atomic last-known-good — a malformed domain
  loses only its own content and capability bits while every other accepted
  domain is retained, and a whole candidate that still fails validation
  degrades to an empty validated fallback. Public handles are restamped with
  the published epoch at assembly, so any upstream authority replacement
  (which advances the nonzero-random epoch) invalidates every earlier handle
  and completes dispatched operations as `Uncertain` exactly once.
- Battery-supply and keyboard-backlight identities take precedence over
  profile-hold identities in the shared Power1 handle namespace regardless of
  collaborator fact arrival order. The coordinator retains separately
  sanitized profile truth while a collision suppresses its public projection,
  re-evaluates that truth on each accepted battery identity change or
  authoritative battery unavailability, and restores it when the collision
  clears. Intrinsically malformed or unavailable profile input is not retained
  for this recovery. A collision degrades only the profile domain; valid
  battery and session truth remains published.
- The deterministic PB-1 collaborators remain the explicit `unavailable`
  mode. They publish `Unavailable/upstream-not-integrated` with zero
  capabilities and never open an upstream bus. The installed descriptor and
  user unit explicitly select `production`; the bare executable defaults to
  `unavailable` so an unconfigured invocation is fail-closed.
- `power_client` binds to the exact unique owner, publishes only
  `validateSnapshot`-accepted snapshots, coalesces invalidations, fences
  regressed epochs, equal-revision contradictions, and stale-owner replies,
  serializes mutations with local preflight, applies bounded request
  timeouts, and never replays a timed-out or owner-interrupted mutation —
  those complete exactly once as `Uncertain` and the caller resnapshots.
  Its Qt transport also exposes asynchronous Power1 idle-scope query,
  acquire, and release calls with exact-owner/request-ID completion. PowerClient
  validates scope masks and clears cached state on owner replacement or a
  failed query. NativeLockRuntime consumes the confirmed automatic-lock bit;
  scope support remains zero until the display-off and idle-suspend production
  consumers are composed with it. If a Power1 owner exists while a consumer's
  current-owner scope snapshot is unknown, automatic lock waits for that truth;
  explicit lock remains independent and owner loss revokes leases.
- The package installs the executable, private D-Bus activation descriptor
  paired with a hardened systemd user unit (`Type=dbus`, system-service
  syscall filter, no device or network families), introspection XML, and the
  public protocol/client/service headers.

The exact wire method and signal surface is recorded in the
[Power1 reference](../reference/power1-v1.md).

## PB-2 production upstream adapters

Production composition injects one bus connection, one sysfs root, and one
privileged backlight writer bound to that same bus
([ADR-0186](../adr/0186-write-internal-brightness-through-logind.md)); the
`unavailable` upstream mode composes none of them. UPower
provides the root `OnBattery` property and an atomic enumeration of battery,
UPS, and line-power devices. Line power contributes AC truth only through its
`Online` property. Only battery/UPS devices with `PowerSupply=true` enter the
system-supply inventory, so peripheral batteries cannot affect PB-0
aggregation; `IsPresent` is consulted only for batteries. The adapter accepts
only exact property types and known state/level/warning ordinals; zero time
estimates remain unknown, signed energy rate becomes its absolute magnitude,
and a malformed or disappearing device withdraws the complete battery domain.
Every multi-call refresh is pinned to one resolved unique owner.

A missing UPower owner at startup now triggers the standard
`StartServiceByName` request on the injected bus, so a dormant installed daemon
can provide battery readings after login. Initial owner resolution, activation,
and post-activation resolution are asynchronous with a three-second timeout per
call; a failed or timed-out activation withdraws battery truth as
`upower-unavailable`. Activation acknowledgement is not authority: the adapter
resolves one unique owner before reading, and owner changes or stop/restart
invalidate the superseded refresh and all its pending replies. This read-only
startup path does not replay controls. The private `power-service-upower-startup`
gate exercises dormant production composition, activation failure/timeout,
competing owner arrival, and stopped/restarted/destroyed adapter lifetimes,
without starting or stopping host daemons.

### Refresh coalescing and change suppression

UPower emits `PropertiesChanged` for every `Percentage`, `Energy`,
`EnergyRate`, `TimeToEmpty` and `Voltage` tick of every device, battery or
peripheral. Each refresh costs `GetNameOwner`, a root `GetAll`,
`EnumerateDevices` and a `GetAll` per device, and every published change makes
each `Power1` client refetch, so the adapter and coordinator bound that
traffic in three layers:

1. **Throttle.** `PropertiesChanged`, `DeviceAdded` and `DeviceRemoved` request
   a refresh through a 300 ms leading-edge throttle: the first request starts a
   refresh immediately (so AC plug/unplug and the first refresh after start are
   not delayed), later requests inside the window only mark one trailing
   refresh, and a superseded in-flight cycle is discarded rather than stacked.
   Start, stop and owner changes bypass and reset the throttle.
2. **Adapter equality.** A finished refresh whose `BatteryFacts` or
   `PeripheralFacts` equal the last published value emits nothing. The cached
   value is cleared on start/stop, owner change and any failed refresh, so
   truth re-established after a loss is always published.
3. **Coordinator equality.** `publishAssembled()` and the peripheral publisher
   compare the candidate with the published snapshot ignoring `revision`; an
   equal candidate does not bump the revision or emit `snapshotChanged`,
   `invalidated` or `peripheralsInvalidated`, so no D-Bus `Changed` signal is
   sent. Restart, epoch and stop publications are unaffected.

The `power-service-upower-refresh` gate counts `EnumerateDevices` calls on the
fake service: a burst of 10 device property changes 20 ms apart causes at
most two refresh cycles, identical facts produce zero snapshot or invalidation signals,
a real percentage change publishes exactly once, and an `OnBattery` change is
published well under the throttle window.

Power Profiles prefers the modern
`org.freedesktop.UPower.PowerProfiles` name, path, and interface, then falls
back to `net.hadess.PowerProfiles`. `ActiveProfileHolds` (legacy `Holds`) is
projected without exposing daemon cookies. Hold acquisition uses the standard
three-string `HoldProfile` call and records its unsigned cookie only inside the
adapter for a later `ReleaseProfile(cookie)`.

The logind session adapter atomically combines manager properties with
`ListInhibitors`, discarding UID and PID before publication. `PrepareForSleep`
updates observed truth and resume triggers a fresh read. A separate action
authority queries `CanPowerOff`, `CanReboot`, `CanSuspend`, and
`CanHibernate`; the published admitted set is presentation truth, while every
submitted action re-queries its matching `Can*` from the exact current owner
immediately before dispatch. Only that per-operation `yes` is authoritative.
Action calls always use `interactive=false`, duplicate operation IDs never
redispatch within one run, and owner loss during authorization or execution
completes the operation as uncertain. Restart advances the generation before
operation IDs may be reused; replies from the stopped generation are ignored
before inspecting or mutating current-generation pending state. Power1 v1 has
no session-action wire fields, so PB-3 must compose this boundary in the shell.

The sysfs adapter enumerates only below its injected root. It publishes exact
raw maximum and observed values, preferring `actual_brightness`, and reports
malformed, disappearing, or read-only devices with typed fail-closed truth. A
narrow write primitive is available only for a writable injected
`brightness` file and re-reads observation after the write. No setuid helper,
polkit prompt, fallback path, or host path exists in tests. Power1
`SetInternalBrightness` reaches this primitive only through the production
battery collaborator, after the shared target rule admits the device (see
[Internal-panel brightness](#internal-panel-brightness)). The local
session-process media keys in [desktop controls](desktop-controls.md) remain a
separate consumer.

## Production shell consumer

The production Power applet composes only the public `PowerClient` with the
pure brightness and presentation projections. A shell-private composition owns
the transport, client, and controller lifetime, then injects the controller—not
the transport or service—through the audited built-in host boundary. Its manifest requests
`power.read` and `power.control`; the same runtime policy evaluation that
resolves the applet gates client observation and mutations independently.

The controller accepts only a validated snapshot from the client's exact
current owner. Owner loss/replacement clears prior truth and makes any pending
operation terminal without replay. Profile and keyboard-brightness requests
are bounded, serialized, resolved against the current snapshot, and fenced by
request and generation lineage. The applet does not consume the internal-panel
operation. Compiled offscreen interaction and relocated installed-package tests
prove the renderer/host composition without contacting a user session bus,
power daemon, display server, or hardware.

The packaged process now selects production adapters. The applet receives
their validated public truth and remains capability-gated when any daemon or
device is absent. This is private-fixture evidence, not a claim about a
specific host's battery, profile daemon, logind policy, or backlight access.

## Internal-panel brightness

The implemented inventory adapter reads the configured backlight sysfs root
and owns a direct, permission-gated write primitive as decided by ADR-0060. It
does not inspect DRM, open `/dev/i2c*`, or register a Wayland provider.

[ADR-0148](../adr/0148-admit-internal-panel-brightness-through-power1.md)
exposes that primitive as the Power1 `SetInternalBrightness` operation. One pure
`power_protocol` rule chooses the target. The coordinator, the apply step,
`PowerClient` preflight, and Settings all call it:

- candidates are devices with a usable maximum;
- the kernel type preference firmware over platform over raw selects one tier;
- more than one device in that tier is ambiguous;
- lower tiers are not selected;
- the selected device is admitted only while it is `Ok` with an observed value,
  and it never falls back to another device.

The production battery collaborator applies admitted requests on later
event-loop turns, one at a time, and only while the battery domain is
published. For each request it re-checks the rule, writes, and publishes the
re-read observation before completing. The result's observed revision
therefore carries the kernel's answer.

### Internal-panel brightness requests

The write itself has two paths, and sysfs is always the observation source
([ADR-0186](../adr/0186-write-internal-brightness-through-logind.md)):

- when this process can write `/sys/class/backlight/<device>/brightness`, it
  writes it directly;
- otherwise the write is delegated to the injected `BacklightWriter`. In
  production that is `LogindBacklightWriter`, which calls
  `org.freedesktop.login1.Session.SetBrightness(ssu)` with subsystem
  `backlight`, the sysfs device name, and the raw value, on the user's own seat
  session. On ordinary laptop hardware the attribute is `0644 root:root`, so
  this is the only working path.

`BacklightWriter` is an abstract, transport-free seam. The sysfs source is
fenced by `check_boundary.cmake` from naming a bus, a daemon or a session, so
it knows only that a privileged writer exists and whether it is available.

Admission follows the same rule: a device is `Ok` when the attribute is
writable by this process **or** the writer reports available. A successful
delegated write is followed by the same `actual_brightness` re-read as a direct
write, so an observation is never inferred from a request.

Session resolution accepts `/org/freedesktop/login1/session/auto` only when
that session reports a non-empty `Seat` — `auto` is the *caller's* session, and
an ssh shell or a system-scope unit has no seat. Otherwise the writer selects
this uid's seat session from `Manager.ListSessions`, preferring the active one,
and caches it. A stale-object or no-reply error re-resolves once and retries;
a refusal does not. Each call is capped at 2 s and resolution is budgeted at
3 s, checked before each call, so one resolution is bounded by the budget plus
one call and a logind that stalls every reply cannot block the resident service
for one timeout per examined session; a failed probe is then not repeated for
two seconds, because the sysfs source asks `available()` on every rescan.

A denied write completes `Failed`. Its reason code is `backlight-read-only`
when no writer is composed, `logind-unavailable` when no seat session could be
resolved, and `logind-refused` when logind answered and said no. The first two
also appear as the device diagnostic, so the Settings route can explain the
state instead of showing a dead control.

The rule cannot see connectors. The topology and KWin registration rules below
remain the contract for the later provider slice, which may narrow admission.

Registration is fail-closed. One device is exposed only when both conditions
hold:

1. exactly one eligible backlight remains after the kernel type preference
   `firmware` over `platform` over `raw`; and
2. exactly one connected internal connector exists in KWin 6.6.5's internal
   set: LVDS, eDP, or DSI.

Zero or ambiguous devices/connectors publish typed unavailable reasons and
register nothing. EDID cannot disambiguate KWin's internal-output path and is
not a matching input. In particular, one eDP plus one DSI panel is ambiguous
regardless of enumeration order.

The injected device port has three operations: total discovery, one
lineage-stamped apply, and an owned external-change subscription. Hardware or
firmware changes commit `set_observed_brightness`; they never overwrite the
compositor request. Disappearance closes the subscription and destroys the
registered protocol device.

## Session-bound activation

PB-1 installs the private activation descriptor and systemd user unit paired
to the resident executable. The Wayland-socket environment publication,
arbiter, retry budget, and supervisor-owned activation above remain the PB-2
contract; PB-1 performs no environment write and refuses no socket because it
never opens one.

The existing `qindaqt-session` supervisor owns publication because it is alive
after the child compositor socket exists. For each generation it:

1. proves the sanitized child socket exists under the private runtime root;
2. publishes equal `WAYLAND_DISPLAY` and `QINDAQT_SESSION_WAYLAND_SOCKET`
   values to the D-Bus daemon with
   `org.freedesktop.DBus.UpdateActivationEnvironment(a{ss})` over the session
   bus, and to the systemd user manager with `SetEnvironment(as)` routed
   through sd-bus to the manager's private control endpoint whenever that
   socket exists (the endpoint is not a message bus and never answers Hello,
   so a QtDBus connection to it deadlocks; the session-bus
   `org.freedesktop.systemd1` name is used only when a manager actually owns
   it — on a private dbus-run-session bus the name is unowned and calling it
   activates a second, failing user manager, the exact failure this routing
   repaired in the supervisor's own publication path; see
   [compositor session](compositor-session.md#activation-environment-at-session-entry)
   and `session_supervisor`'s `systemd_manager_port`);
3. awaits both replies; and
4. activates `org.qindaqt.Power1` only after publication succeeds.

The budget is one initial attempt plus at most two retries per generation.
Publication failures consume that same budget and never admit activation.
`Power1` refuses to connect unless both environment values are equal and name
an existing socket inside `XDG_RUNTIME_DIR`; there is no default-socket or host
fallback.

Because one user-level service name and activation environment are shared,
same-user graphical sessions use one deterministic arbiter. The active
graphical session wins; an unresolved tie selects the lowest active-or-online
session ID. Losers publish `unavailable(multi-session-loser)` and perform no
environment write, activation, retry, or `StopUnit`. Only the winner may
replace a foreign binding, preventing reciprocal restart loops.

## Vertical slices

| Slice | Outcome | Gate |
| --- | --- | --- |
| PB-0 | Protocol values, pure aggregation, pure brightness model | None; three reviewable commits |
| PB-1 | Wayland-free service/client, upstream collaborators, activation package | Accepted PB-0 |
| PB-2 | Production upstream adapters; backlight provider, idle, and session-bound activation continue separately | PB-1 plus routed supervisor contract |
| PB-3 | Shell session actions and all-or-nothing key inhibitors | Shell owner and Controls/overlay boundary |
| PB-4 | Display D7 class-B brightness policy and method: Display1 `GetBrightness` and `SetOutputBrightness` ([ADR-0150](../adr/0150-admit-immediate-external-output-brightness-through-display1.md)) | Accepted Display D2 |
| PB-5 | Display-client binding, shortcuts, Power/Brightness Settings routes | PB-2, PB-4, shared app routes |
| PB-6 | Lid override, idle actions, charge thresholds, DDC/CI | Reserved; later ADRs required |

PB-1 verification is focused executable evidence: coordinator
publication/last-known-good/epoch rows, operation validation and exactly-once
completion rows, fake upstream adversarial rows (oversize, out-of-range,
duplicate and cross-domain handles, contradictory lid truth, control
characters, malformed outcomes, stale generations), private-D-Bus residency
(exact introspection signatures, delayed replies, owner replacement, name
theft), executable activation against a private `dbus-daemon` (honest
unavailable truth, constructing-bus-loss exit, fresh epoch on replacement),
an installed package/consumer gate that proves the descriptor and unit
resolve the packaged executable and staged public headers compile a clean
consumer, and a source-policy boundary test that keeps core orchestration
host-free while rejecting Wayland, process/thread, cross-adapter transport,
and sibling-service dependencies.

PB-2 upstream verification adds registered `qindaqt.power-service-*` rows for
UPower enumeration/property changes/device removal/owner replacement and
hostile payloads; modern and legacy Power Profiles plus cookie holds; logind
session truth, inhibitors, sleep observation, actions, owner fencing, and
duplicate operation lineage; bounded sysfs enumeration/write/read-only cases;
`qindaqt.power-service-logind-backlight-writer` for seat-session resolution
(`auto` accepted only with a real seat, `ListSessions` fallback filtered by uid
and seat, active preferred, stale session re-resolved once and retried,
refusal reported without losing the session, failed probe not repeated per
rescan) plus the sysfs rows that admit and delegate a read-only attribute
through an injected writer; and D-Bus activation of the built process against
all fakes on a private daemon. The production activation row is the build-root replacement for the
legacy activation row: it proves descriptor-triggered name activation, exact
unique-owner establishment, descriptor/unit contents, exit when the
constructing bus dies, and a fresh owner, epoch, and process on an independent
replacement bus. Scratch roots are under the assigned build tree. These rows
never use an ambient bus, `/sys/class/backlight`, hardware, polkit, or a desktop
session.

ADR-0148 adds these rows under the same constraints:

- `qindaqt.power-protocol-backlight-selection`: the target rule, including
  ambiguity in every enumeration order;
- `qindaqt.power-service-operations`: coordinator validation and readback
  lineage;
- `qindaqt.power-service-internal-backlight-apply`: over a private UPower fake
  and a fixture root, writes are deferred, ordered, and generation-fenced;
  readback publishes before completion; read-only, unselected, and
  withdrawn-domain requests are refused;
- `qindaqt.power-client`: preflight, owner-loss, and timeout rows with no replay;
- `qindaqt.power-service-production-activation`: an end-to-end
  `SetInternalBrightness` exchange with observed readback; after permissions
  are revoked, the republished read-only panel is refused both by client
  preflight and by the service on a raw bus request.

Deterministic continuation starts with hostile codecs, aggregation and model
properties; private-bus owner/epoch replacement; fake UPower/profile/logind
adapters; all-or-nothing inhibitors; LVDS/eDP/DSI counterexamples; exact
activation API signatures; retry exhaustion; and simultaneous-supervisor
convergence. Physical devices, polkit subjects, suspend/resume, DDC/CI, and
hardware hotkeys remain release evidence.

## Platform defaults while native policy is not exclusive

The [October 17 settings audit](../development/power-session-audit-20261017.md)
compares these configured defaults with the laptop's actual short sleep/wake
cycles and records the remaining settings/ownership gaps. Configured policy
is not evidence of successful suspend or hibernation.

Installed builds keep Power1's native lid, idle and critical policies off, so
logind and UPower act. On the laptop, the `sys-power/qindaqt-power-defaults`
package supplies battery-safe defaults
([ADR-0378](../adr/0378-ship-battery-safe-platform-power-defaults.md)). It is
installed per machine, not through the QindaQt profile set:

- a short power-button press suspends, and a long press powers off;
- a closed lid on battery suspends, then hibernates below 5% battery or after
  90 minutes;
- on AC the laptop stays suspended, and a docked lid is ignored;
- user sessions are not frozen during sleep, so FUSE network locations cannot
  hang suspend.

Settings1 lid choices take effect only when native exclusivity ships. Until then
these drop-ins govern the hardware.

`tools/diagnose-s2idle-wake` runs one timed suspend with kernel PM debugging on,
then reports the wake IRQ, the wakeup sources and GPEs that fired, and amd_pmc
s0i3 residency. Run it only with the owner's consent. It refuses to run until the
loaded `systemd-suspend.service` carries the no-freeze override.

The session bus survives an OOM kill of one helper that shares its cgroup
([ADR-0377](../adr/0377-keep-the-session-bus-alive-through-helper-oom-kills.md)).

## Non-claims

This contract proves production adapter behavior only against injected private
services and fixture files. It does not claim a live host UPower, standard
Power Profiles provider, logind policy, polkit subject, suspend/resume cycle,
physical backlight mutation, idle hint, keyboard backlight, KWin Wayland
provider, external monitor, hardware key, or host-session integration. The
logind action boundary has no Power1 v1 or shell presentation route.
Internal-panel mutation is proven only against fixture roots and a private-bus
fake logind. The installed unit's `ProtectKernelTunables=true` mounts `/sys`
read-only, which is no longer a blocker: observation only reads it, and the
delegated write leaves the unit over `AF_UNIX`, which
`RestrictAddressFamilies` already allows
([ADR-0186](../adr/0186-write-internal-brightness-through-logind.md)). A
physical panel, PowerDevil's concurrent brightness ownership, and connector
topology each require their own executable and hardware evidence.

## Consumer-triggered recovery

The Qt Power client now requests installed-service activation at startup and
after owner loss, with one in-flight activation request and a one-second retry
interval. Exact-owner snapshot resolution follows activation, without replaying
controls. Cold-client activation and daemon replacement are private-bus gates.


## Protected manual and system sleep admission

[ADR-0321](../adr/0321-supervisor-owned-native-sleep-admission.md) moves manual
SessionActions suspend to the supervisor-owned `org.qindaqt.Sleep1` handoff.
The client joins its exact unique owner to Session1, repeats CanSuspend, and
never sends direct logind Suspend. Sleep1 Changed invalidations converge its
async startup availability without polling; unconfirmed dispatched sleep is
reported as Uncertain and never replayed. The coordinator consumes the authenticated
native lock runtime's actual protected receipt before logind dispatch, rechecks
protection after the bounded CanSuspend call, and refuses unknown/incomplete
locking. Reboot/PowerOff retain their existing separate logind admission.

The selected-session login1 adapter validates root-owned logind, explicit
session ID, actual supervisor PID, Id/User UID and object paths, and live
supervisor/ordinary attachment admission. It owns one sleep delay FD. Exact
PrepareForSleep(true) releases that descriptor only after current native
protection; failed protection retains it within logind's finite delay. Resume
rearms the FD and feeds confirmed lock-on-resume. Lock requests native manual
admission, Unlock never authenticates, and LockedHint mirrors only authenticated
Unlocked/protected Locked state. Stop/owner/peer/supervisor loss closes the FD
and fences late replies. Power1 remains read-only for sleep projection and its
supported idle inhibitor scopes remain zero; source-specific idle/lid/button
policy and installed/hardware sleep qualification remain separate gates.

## Exclusive native source-profile holds

The resident executable now optionally composes source-dependent automatic
holds from the public SettingsClient and coordinator. The owned-hold,
current-authority, timeout/no-replay and dormant production cutover contracts
live in [Native power policy](power-policy.md#native-source-profile-runtime)
and [ADR-0330](../adr/0330-gate-native-source-profile-holds.md). Power1 v1 wire
and the supported idle scope mask are unchanged. This bounded PF2 slice does
not retire PowerDevil or implement lid/critical-battery actions.

## Exclusive critical-battery policy

The optional resident critical countdown consumes the public Settings client,
validated warning/source facts, one confined standard notification adapter and
a dedicated public SessionActions client. Its episode/cancellation/uncertainty
and dormant-cutover contract is in [Native critical policy](power-policy.md#native-critical-battery-countdown)
and [ADR-0331](../adr/0331-fence-native-critical-battery-countdowns.md).
SessionActions appends protected Hibernate using current-owner CanHibernate
and Sleep1/Session1 owner equality; PowerOff retains its reviewed separate
noninteractive route. Source-profile policy and Power1 wire/scopes are unchanged.
Lid/full idle policy and final PowerDevil retirement remain separate.

## Optional native lid handling

The default-off lid composition borrows the public Settings and
SessionActions clients and current public Power facts. Its separate authority
owns only the selected active session's authenticated logind handle-lid-switch
FD before arming any close edge; no new Power1 wire or idle scope is exposed.
The exact public process/credential boundary, noninstalled private resident
test convention and focused private executable evidence are in
[Native lid policy](power-policy.md#native-lid-ownership-and-close-edges) and
[ADR-0332](../adr/0332-own-native-lid-handling-before-edge-dispatch.md).
Persistent ScreenOff is now wired to ScreenPower1; full native lid/source/dock matrix, installed cutover and physical qualification remain
separate. Existing profile, critical and protected Hibernate behavior is unchanged.

### Native exclusive power assembly candidate

The supervisor now composes the current-source shared consumers and separate
ScreenPower1 facade. The ownership, episode, Protected, source and activation
contracts live in [Native shared idle policy](idle-policy.md) and
[ADR-0338](../adr/0338-own-scoped-display-power-and-shared-idle-composition.md).
The package option defaults OFF in r6; an ON cutover configures all four native
policy flags and retires only the supervisor-owned PowerDevil child. Focused
strict and private-protocol gates do not constitute installed/native physical
acceptance. The de-Plasma laptop has no installed PowerDevil executable, so
OFF is a login recovery mode rather than a claim of complete power-policy parity.

Exclusive supervisor activation is additionally fenced by authenticated startup
readiness, as specified in [ADR-0338](../adr/0338-own-scoped-display-power-and-shared-idle-composition.md).
Asynchronous transport construction alone does not retire compatible power logic:
missing prerequisites reject the session with owned cleanup and exit2. Installed
cutover/physical behavior still require manager qualification.

## Replaced executable at fresh login

The session supervisor conditionally retires a Power1 owner only when its
same-user held process lifetime and exact installed executable deleted marker
prove package replacement. Healthy owners stay untouched; Power is not added
to unconditional resident-unit restart. Current-owner/PID/user/starttime/raw
executable rechecks precede pidfd signalling; a failed observation grants no
signal. Retirement is bounded and best effort, without brightness, profile
or preference writes. [ADR-0360](../adr/0360-retire-replaced-power-owner-at-session-entry.md)
records the predicate and test boundary.

The packaged descriptor and unit execute the installed resident with production
upstreams. Existing public clients request ordinary D-Bus activation when an
owner is missing. Current supervisor ordering starts the shell before Session1
registration, so its Power applet can request activation before Session1; native
lock runtime starts another Power client after its admitted composition. The
historical PB-2 activation/arbitration contract above is not a claim that this
entry point already enforces all those fences, nor does this narrow replaced
owner repair introduce arbitration or healthy foreign-owner takeover.

## Peripheral battery inventory

[ADR-0365](../adr/0365-publish-peripheral-batteries-through-power1-receipts.md)
adds an independent read-only peripheral domain to the existing Power1 owner.
UPower non-system-supply batteries flow through separate `PeripheralFacts`,
canonical `PeripheralSnapshot` values and the public sibling `PeripheralClient`.
The original supply inventory, eight-supply bound, aggregate and critical
battery policy are unchanged. The Power popup shows device names, exposed
exact/coarse levels, charge state and only reported estimates in a scrollable
surface. Unknown upstream kinds remain visible as Other; omissions and the
independent 64-row truncation bound are visible.

### Battery precision and upstream enum translation

The private UPower decoder translates `BatteryLevel` explicitly using the
[documented Device property](https://upower.freedesktop.org/docs/Device.html):
raw values 0/1/3/4/6/7/8 mean Unknown/None/Low/Critical/Normal/High/Full.
They do not match Power1's compact enum. Raw 2 (Discharging) and 5 (Action)
are warning-only values and cannot be accepted as coarse battery levels.
Supply and peripheral decoding share this conversion. A normal device must
not become full, and valid high/full devices must not disappear.

A percentage is used only when `BatteryLevel` is None (1), or the optional
level property is absent. An explicit Unknown (0) stays unknown even when the
upstream property map includes a placeholder percentage. A known percentage
passes through unchanged; Power1 does not convert a
coarse level into a percentage or independently rescale a controller value.
For DualSense and DualShock 4, Linux's
[`hid-playstation` driver](https://raw.githubusercontent.com/gregkh/linux/v6.18.57/drivers/hid/hid-playstation.c)
converts ten-percent device steps into midpoints (5%, 15%, …, 95%) and handles
full/error states separately. For example, a DualSense report with battery
step 1 and charging code 1 becomes 15% Charging; the reported charge band is
10–19%, not a one-percent measurement. Charging is its own device-reported
state and does not imply that the battery is already full.

The November 2 read-only observation on qinda matched all layers: five
CRC-valid 78-byte Bluetooth reports contained battery step 1 / charging code 1;
kernel sysfs, UPower and an owner/nonce-checked live Power1 peripheral receipt
all reported 15% Charging. This establishes faithful transport of that reading,
not independent battery calibration or a claim about every controller. No
controller writes or desktop service restart were used. The separate coarse-level
mapping repair does not change this numeric reading.

The sibling transport reuses Power1's targeted nonce receipt authority pattern.
It borrows current owner/epoch from the existing public PowerClient; no new
owner watcher, shell UPower connection or native receiver is introduced.
Malformed peripheral data and optional-method absence affect only device rows.

Manager integration preserves all38 owning source/test paths and passes strict Release19targets plus22/22 owning CTest (193Qt, zero failures/skips). Independent source and native evidence reviews accepted the exact candidate. Installed full-shell and real peripheral inventory checks remain separate release gates.
