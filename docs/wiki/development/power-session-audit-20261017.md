# Power, battery, screensaver and session-settings audit — October 17, 2026

## Result and scope

The laptop has responsive power and lock services, but the settings do not
consistently describe the policy executing on the machine. Lid/button and
source-profile settings still target absent PowerDevil; native idle policy is
disabled; screensaver inhibition is unsupported. Two lock failure paths need
priority attention. The existing repeated early wake problem remains unresolved.
Battery telemetry itself supplies no evidence of a faulty battery.

This is an audit, not a release or a policy cutover. All findings below remain
open. Inspection used source, read-only service/configuration/journal queries,
and an isolated fake-transport lock probe. No sleep, hibernate, lock, greeter
restart, system configuration write or credential entry was requested. No
additional agents or model workers were used.

The source baseline is `24b89b00e75dc19c482954729edaa31c88126a45`.
The physical laptop runs Desktop `0.1.0_pre20261002-r32`, compositor
`6.6.6_p1-r7`, `qindaqt-power-defaults-1`, systemd `261.2`, and SDDM
`0.21.0_p20250502-r2`. The r32 package inherits the authenticated r31 base;
the audited power, sleep, lock, screensaver and login source paths have no
changes between its `37988eb8f` base and this audit baseline. Source references
below use baseline line numbers. Configuration observations are specific to
this laptop and this boot.

## Effective policy and saved preferences

| Area | Current effective state | Saved preference or user-facing setting |
| --- | --- | --- |
| Lid on battery | logind: `suspend-then-hibernate` | Settings lid adapter requires PowerDevil, which has no bus owner or process; native `power.lid.*.action` values are `none` and dormant |
| Lid on AC / docked | logind: `suspend` / `ignore` | Same unavailable legacy adapter; no current-owner logind policy projection |
| Power button | logind: short press `suspend`, long press `poweroff` | Legacy PowerDevil controls unavailable |
| Delayed hibernation | systemd: `HibernateDelaySec=90min`, `HibernateOnACPower=no` | No effective sleep-mode preference shown in Settings |
| Sleep capabilities | Sleep1 reports suspend, hibernate, hybrid sleep and suspend-then-hibernate available; login1 agrees for hibernation | Settings and the shell session menu expose Suspend only |
| Critical battery | UPower: low 20%, critical 5%, action 2%; effective action `HybridSleep` | Dormant native preference: `suspend`, 30-second countdown |
| Power profiles | Active profile was `power-saver`; manual Power1 profile control remains available | Native AC/battery/low-battery choices: performance/balanced/power-saver; automatic-switching UI requires PowerDevil |
| Automatic lock | Enabled, 3600-second idle timeout plus 5-second grace | Shared Settings1 `lock.*` preferences are consumed by native lock runtime |
| Sleep protection | Native pre-sleep lock is unconditional; logind delay limit is 5 seconds | `lock.onResume=false`; UI promises waking will not lock |
| Screensaver | `qinda-patrol`, 30-minute timer in desktop controls; native lock has a fixed compiled scene for it | Separate saver and automatic-lock schedules; the unused schema key `power.idle.screensaverMinutes` was removed on 2026-11-23 |
| Dim / display-off / idle sleep | Native-exclusive power composition is not started; no ScreenPower1 owner; Power1 idle-inhibitor capabilities and active scopes are both zero | Dim and display-off disabled for every source; idle suspend action `none`. Display-off edits can still save |
| Login screen | SDDM Wayland greeter, merged theme `qinda-prism`, autologin disabled | System-wide SDDM drop-in; changes apply at the next greeter start |

Both system and user failed-unit lists were empty. Power1, Settings1, Sleep1,
Lock1, Session1 and the standard ScreenSaver name had live owners. Service
presence and capability replies do not prove successful physical sleep,
hibernation, password authentication or the next login-screen journey.

## Priority findings

### A1 — High: early wakes defeat the intended closed-lid sleep policy

The current boot journal contains 65 `Performing sleep operation 'suspend'`
entries, each followed by a return from `suspend-then-hibernate`. The measured
start-to-return intervals are 5.75–7.61 seconds, median 6.56 seconds. There are
zero actual hibernate-operation entries. These are the earlier incident, not
actions performed for this audit. The kernel offers only `[s2idle]`, not deep
sleep. A 90-minute delay is not a working fallback for these repeatedly
interrupted attempts.

The wake source is still unidentified. Do not attribute it to the GPU, USB,
networking or the compositor without wake evidence. The
[post-reboot audit](reboot-service-audit-20261017.md) records the same incident.
The earlier stability findings also record flat-battery forced shutdowns.

**Repair direction:** diagnose the actual wake source, then make the policy
handle repeated unsuccessful sleep attempts explicitly. Consider hibernation
as a bounded fallback once resume configuration and image creation are ready;
do not merely reissue suspend indefinitely or reset the fallback budget on
every wake. Hibernate support is advertised and a resume device is configured,
but physical image creation/resume was not tested. At inspection the 16 GiB
swap partition already held approximately 8.3 GiB; this warrants an actual
capacity/readiness check, not an assumption that hibernation is impossible.

### A2 — High: a rejected automatic lock stays disarmed for the idle cycle

`src/session/native_lock_runtime/src/native_lock_runtime.cpp:20` clears
`m_requestPending` when admission completes, but does not clear the automatic
cycle latch on rejection. `graceExpired()` sets that latch from the local
request-dispatch result at line 124, before the asynchronous compositor result
is known. `nativeStateChanged()` at line 182 skips another idle acquisition
while the latch is set.

An isolated probe against the installed static libraries confirms the
consequence: enable automatic locking with zero grace, enter idle, queue one
request, inject `RequestResult::Rejected`, and reconfirm the authoritative
unlocked state. Another idle notification still leaves the session unlocked
with one request. Sending activity and entering idle again produces request
two. A settings refresh can also reset the latch. No real session was locked.

**Repair direction:** distinguish queued, admitted and protected automatic
attempts. A known rejection must recover after current-owner state/capability
recovery with bounded backoff. An uncertain result requires authoritative
readback before any retry; preserve the no-blind-replay contract. Keep an
already protected lock from being reacquired merely because it later unlocks.
Add a focused rejection/recovery regression test.

### A3 — High: external sleep can outrun lock protection

`src/session/native_lock_runtime/src/native_lock_runtime.cpp:154` allows
15 seconds for protection. `src/session/native_sleep/src/sleep_coordinator.cpp:89`
responds to external `PrepareForSleep` by requesting that protection and
releasing its delay inhibitor only after the protected presentation is
confirmed. Live logind `InhibitDelayMaxUSec` is 5,000,000: after five seconds the
platform can ignore the delay and proceed.

Thus logind-owned lid/button sleep or a UPower emergency action can outrun a
slow or failed lock. This is a confirmed deadline/ownership exposure, not an
observation that this laptop actually resumed unlocked. The explicit Sleep1
path at coordinator line 65 correctly requires protection before sending the
sleep request and must retain that property.

**Repair direction:** route managed hardware and policy actions through the
same pre-dispatch protected Sleep1 handoff. Model the actual platform deadline,
monitor protection latency/failure, and state the remaining best-effort limit
for independently forced external sleep. Increasing one timeout alone cannot
turn a delay inhibitor into a hard lock gate.

### A4 — High: lid, button and automatic profile controls have no active owner

`src/apps/settings/power/power_route_composition.cpp:45` still constructs the
PowerDevil lid/button and profile adapters. The lid adapter admits editing only
when `org.kde.Solid.PowerManagement` has an owner
(`src/session/powerdevil_lid/src/powerdevil_lid_adapter.cpp:177`); the profile
adapter uses the same legacy service and `powerdevilrc`. That service is absent
in the current desktop, while logind owns the hardware policy listed above.
The UI disables these controls; it is not currently writing native Settings1
lid preferences through this adapter.

**Repair direction:** replace these legacy Settings ports with a public native
policy boundary and show the current effective owner, AC/battery/docked action,
and fallback. Preserve manual profile selection through Power1. Native admission
must transfer hardware ownership only after its settings and protected sleep
handoff are ready, with a defined fallback when the native owner disappears.
Installing another desktop's policy daemon would preserve the split.

### A5 — High: saved display-off settings can be presented as effective without an executor

`QINDAQT_NATIVE_POWER_EXCLUSIVE` defaults off
(`src/services/power_service/CMakeLists.txt:110`). The installed service starts
with `--upstream=production` and no native policy flags. The supervisor creates
its native dim/display-off/idle-sleep composition only when explicitly enabled
(`src/session_supervisor/src/native_lock_composition.cpp:204`). Native automatic
locking is separate and remains active.

However, `src/apps/settings/power/source_idle_display_settings.cpp:93` computes
`effectiveEnabled` from confirmed stored enable/seconds values alone. Model
availability at line 159 requires Settings1, not a running executor. A user can
save a display-off policy that this installed composition will not execute.
Current saved display-off settings are disabled, so this audit does not claim
that an already requested timeout failed.

**Repair direction:** distinguish saved intent from effective runtime policy.
Require an owner/epoch-bound consumer receipt before claiming a stage is active;
show an explanation when native policy is disabled. Complete a coordinated
cutover rather than enabling all flags without resolving A6 and A8.

### A6 — Medium: screensaver preview and portal idle inhibition are unavailable

`src/services/native_lock_service/src/lock_objects.cpp:180` unconditionally
returns Unsupported for standard ScreenSaver `Inhibit`; `UnInhibit` is also a
stub. The Settings preview requires that exact call and refuses startup if it
fails (`src/apps/settings/screensaver/screensaver_idle_lock_inhibitor.cpp:80`).
Preview is therefore unwired under the current native endpoint. Merely enabling
Power1 native-exclusive mode does not implement this facade.

The portal's Power1 idle-inhibition adapter also requires all three consumed
scopes (`src/services/portal/src/idle_inhibition.cpp:24`); the live service
advertises zero. Power1 deliberately refuses incomplete consumer registration
(`src/services/power_service/src/power_idle_consumer_registration.cpp:23`).
This leaves applications using these interfaces without the requested idle
lease. It does not establish that every video player fails to inhibit idle:
Wayland compositor idle inhibitors are a separate path, and native idle
observation uses ordinary inhibitor-aware ext-idle notifications.

**Repair direction:** connect the standard facade, preview and portal to
owner-bound, lifetime-bound Power1 leases whose actual consumers are running.
Keep manual lock and explicit sleep separate from automatic-idle inhibition.
Include saver startup in the relevant lease semantics, and verify application
exit, bus-owner loss and preview cancellation release leases.

### A7 — Medium: the resume-lock switch promises behavior the sleep gate overrides

The switch says “Lock after waking from sleep”; its disabled description says
waking will not lock (`src/apps/settings/power/qml/PowerScreenLockSection.qml:120`).
The saved value is false. Both explicit sleep and external prepare-for-sleep
unconditionally call `Runtime::requestSuspend`, which obtains a lock before
sleep. The resume preference is consulted only for an additional resume-time
request, not for that pre-sleep protection.

**Repair direction:** preserve secure pre-sleep locking and make the UI name
and explanation reflect it. If an independently configurable sleep-lock policy
is intended, define that policy across explicit sleep, lid/button actions,
external sleep and resume before exposing a promise that bypasses the current
gate. Do not "repair" the wording by weakening the existing lock fence.

### A8 — High at native cutover: critical-battery ownership is not exclusive

UPower currently owns the effective `HybridSleep` action at 2%; the native
critical policy is off. There is no evidence of two current dispatchers.
But the native policy begins its separate countdown at the same UPower
`WarningLevel::Action` event
(`src/services/power_service/src/critical_battery_policy.cpp:125`). Its
exclusive-authority check excludes PowerDevil only
(`src/services/power_service/src/adapters/native_profile_authority.cpp:28`);
it does not transfer or coordinate UPower's emergency action. Enabling the
native flag can therefore leave UPower acting independently of the native
countdown and cancellation. Its saved `suspend` choice also depends on RAM
power on a laptop with the demonstrated wake loop.

**Repair direction:** establish one emergency-action owner and a documented
UPower safety fallback with distinct timing/trigger semantics. Use current
hibernate/readiness evidence, battery discharge rate and remaining energy to
select an action and its fallback. Show thresholds, owner, action and failure
status together. A native countdown cancellation must never falsely imply that
UPower's separate emergency action was canceled.

### A9 — Medium: sleep preferences and capabilities are stranded

All four Sleep1 mode queries succeed, and Sleep1 supports typed dispatch for
those modes; SessionActionsClient also exposes hibernate. Settings offers only Suspend
(`src/apps/settings/power/qml/PowerSessionSection.qml:67`), as does the shell
session menu. The saved `power.sleep.<source>.mode` keys are imported by
`src/services/power_policy/src/powerdevil_import.cpp:196`, but have no runtime
consumer. `power.idle.screensaverMinutes` was another schema-only key; the actual saver
reads `power.screensaverMinutes`. The stranded key was removed from schema v2
on 2026-11-23; stored copies are dropped by the service's
`DropInvalidValues` user-document load, and no consumer, profile default, or
documentation referenced it.

**Repair direction:** offer capability-based explicit sleep choices, wire a
preferred mode to the actual action path, and distinguish manual mode from lid
and idle policy. Migrate/remove unused keys so contradictory values cannot be
mistaken for effective configuration. Support/readiness and successful physical
resume are different facts and should have separate status.

### A10 — Medium: native screensaver/lock presentation retains a legacy mirror

The settings model still writes `kscreenlockerrc` wallpaper-plugin state
(`src/apps/settings/screensaver/screensaver_settings_model.cpp:403` and
`lock_screen_saver_store.cpp:40`). The native greeter instead reads the scoped
Settings1 saver preference directly. Its `saver_presentation.cpp:10` selects
only fixed compiled Patrol/Reef scenes; the catalog advertises exactly those
two as lock-capable. The allowlist itself is coherent and should remain.

Consequently legacy previous-wallpaper restoration does not configure the
native lock background, and a legacy mirror error can report failure for a
native presentation that uses another source. Native `none` and `blank` both
select no scene over the fixed dark background. Blank is intentionally a
lock-only presentation, not an unlocked timed display-off action. The standalone
saver also owns a separate KIdleTime schedule from lock and native idle stages
(`src/session/desktop_controls/production/screensaver_launcher.cpp:79`).

**Repair direction:** use a native presentation-capability contract and make
legacy mirroring conditional on an actual legacy locker. Clearly distinguish
no saver, dark lock background and turning the display off. Present saver,
lock, dim/off and sleep timing together, with explicit ordering and independent
enable switches. Preserve the native greeter's always usable password field
and authenticated unlock boundary ([lock greeter lifecycle](../architecture/lock-greeter.md));
optional presentation changes must not reintroduce an inert or hidden prompt.

### A11 — Medium: SDDM Numeric lock saves a setting ignored by this Wayland backend

The login route offers `[General] Numlock` without checking the greeter backend
(`src/apps/settings/login_screen/login_screen_settings_model.cpp:104`).
The installed Gentoo ebuild pins upstream SDDM commit
`4fe234bd475ccb2a1e5aa194bec5c3aad08cebe6`; its listed local patches do not
implement a Wayland keyboard backend. The laptop uses `DisplayServer=wayland`.
At that exact upstream revision, keyboard initialization disables the Wayland
backend and startup only applies Numlock when the keyboard backend is enabled.
The route can therefore save/read back a key that this greeter ignores.
See the pinned [Wayland backend](https://github.com/sddm/sddm/blob/4fe234bd475ccb2a1e5aa194bec5c3aad08cebe6/src/greeter/waylandkeyboardbackend.cpp#L86)
and [startup gate](https://github.com/sddm/sddm/blob/4fe234bd475ccb2a1e5aa194bec5c3aad08cebe6/src/greeter/GreeterApp.cpp#L230).

**Repair direction:** expose the backend limitation or support it through the
login compositor's verified keyboard configuration. Keep SDDM's root-owned
configuration separate from a user's lock settings. The theme/autologin helper
has the right boundary: a fixed five-key target, validation repeated after
privilege elevation, atomic drop-in writes, merged readback and later-file
shadow detection. No defect was found in that boundary by this inspection;
no privileged write or next-greeter rendering was exercised.

## Integration proposal

Use one effective policy model, with small existing owners rather than a new
central service that absorbs authentication, presentation and device policy.
Settings1 stores intent; Power1 reports source/battery/profile truth and admitted
policy; the supervisor coordinates idle stages and protected Sleep1 handoff;
logind performs system power transitions; the compositor owns display/input
protection and PAM remains the unlock authority. UPower emergency ownership
must be explicit. SDDM remains a system-scoped login boundary.

1. **Restore protection and sleep reliability first.** Fix A2's rejection
   recovery and A3's external deadline contract. Diagnose A1's wake source and
   qualify a finite fallback from repeated short wakes. Preserve existing
   protected-state and owner/generation fences.
2. **Complete native ownership as one coherent cutover.** Replace PowerDevil
   settings adapters; project effective logind/native fallback policy; connect
   idle consumer receipts and standard/portal leases; resolve UPower emergency
   ownership before enabling its native competitor. Do not turn every
   native-exclusive flag on as a shortcut.
3. **Present one understandable settings journey.** Use a combined Energy and
   Session page with AC/battery/low-battery policy, a timeline for saver → lock
   → display-off → sleep, supported manual sleep modes, inhibitor reasons and
   saved-versus-effective status. Keep bounded models for each responsibility.
   A timer that locks after display-off must still have a documented protection
   rule; changing sources must recompute the effective plan without replaying
   uncertain actions.
4. **Connect presentation without joining authentication scopes.** Share a
   sanitized appearance preference for palette, wallpaper, cursor, clock and
   scaling where supported. Native lock and login preview must state their
   different capabilities; applying a login appearance requires the existing
   privileged, system-wide helper. Keep external QML/commands outside the lock
   allowlist and keep login/session credentials out of Settings.

Battery inventory reports 97% charge, 46.1 Wh full capacity against 47 Wh
design (98.1% reported health), and normal fully charged state. This hardware
exposes no `charge_control_*` sysfs attributes, so a charge-limit slider should
not be invented without a supported vendor interface. Better integration here
means showing health, active power source/profile, emergency policy, actual
sleep capabilities and outstanding blockers in one place.

## Evidence and remaining verification

Read-only checks included current package versions, system/user failed units,
bus owners, scoped Settings1 power/lock snapshots, Lock1 state, all four Sleep1
capability queries, Power1 idle-inhibitor capabilities, logind delay/policy,
UPower critical action and battery properties, kernel sleep/resume/swap state,
SDDM merged configuration and the current boot's sleep journal. Raw unrelated
settings, credentials and private journal contents were not copied into this
report.

The isolated probe uses a copy of
`tests/session/native_lock_runtime/tst_native_lock_runtime.cpp` under ignored
`build/audit-lock-failure-probe/`, the existing fake Settings/idle/request/lock
transports and installed r32 static libraries. The audit-only case injects a
known Rejected completion, reconfirms unlocked state, refreshes idle, observes
one request, then proves activity rearms a second. The full copied fixture plus
that case passes **13 QtTest rows: 11 behavior cases plus init/cleanup, zero
failures**, exit 0. This is a successful reproduction of defective behavior,
not a passing regression fix. No production or tracked test source changed.
The portable reproduction diff is retained at
`ops/team/specs/2026-10-17-power-session-audit/automatic-lock-rejection-probe.patch`;
it adds an observation of current behavior, not the expected behavior after a fix.
The audit diff passes `git apply --check` against this baseline.

Documentation gates: `mkdocs build --strict --site-dir build/power-session-audit-site`
and `python3 tools/validate-docs` both exit 0; 574 Markdown documents and
navigation validate. `git diff --check` is clean.

Physical sleep/resume/hibernate, critical-battery discharge, lid/button events,
password unlock, preview startup and next-login rendering remain unexercised.
The source-confirmed wiring defects above do not depend on physical tests to
be identified. A later repair should add focused fault-injection tests, then
the owning nested compositor scenarios from the
[testing harness](testing-harness.md); disruptive laptop transitions are a
separate, scheduled verification step.

## Candidate repair checkpoint (not installed)

The `fix/desktop-harmony-20261017` candidate now includes automatic-lock recovery
with fresh protection readback; shared caller-owned idle leases and the standard
ScreenSaver facade; manifest-driven native/unlocked saver presentation and
confirmed primitive options; required aggregate telemetry off rendering;
independent full-width/BeOS chrome geometry; and truthful Wayland SDDM Num Lock
capability. The native greeter reads Settings1 directly, so production Settings
no longer mirrors an irrelevant legacy wallpaper file.

Power composition now declares real consumers asynchronously and retains lid
ownership/pending work during normal sleep preparation. Native Critical-level
countdown and UPower Action-level emergency fallback are separate stages.
Preferred sleep mode consumption, all explicit modes, and accurate resume-lock
wording are in the next candidate slice. These source changes do not close the
installed findings: the native cutover/UI/default migration, external lock
delay budget, short-wake handling, deployment and physical resume gates remain
open. Tests, exact commits and bounded caveats belong in the final handoff.

The candidate external sleep path now reads the authenticated root-owner
`InhibitDelayMaxUSec` and uses a bounded protection deadline inside it, retaining
the FD on expiry and refusing release by late protection. This corrects the
15-second-versus-5-second assumption; it cannot veto external privileged sleep
after logind's own delay. Focused fault and owner-budget fixtures are pending
for this new code. Installed behavior is still the audit baseline.

The candidate Power route now edits native per-source modes, lid rules, idle
sleep/dim/lock-before-off, source-profile automation and critical countdown
preferences through confirmed Settings1 readback. Custom lid and automatic
profile switches default off to preserve the actual logind/manual behavior
when activating imported preferences. Preferred lid Sleep uses Sleep1. Saved
display-off rules no longer imply a running executor without Power1's current
complete consumer receipt. The power button remains system managed; no native
button-control implementation or physical cutover is claimed. These additions
are awaiting the current focused build.

## Installed source boundary, 2026-10-19

Desktop r33/source011a523b7 is now installed on the laptop through signed
Portage binaries. It contains the source repairs described above, the native
source-rule editor, independent title geometry, theme workbench and shared
saver host. The separately owned Neon preview is an optional data package.
Focused source and installed-route evidence is recorded in the desktop-harmony
delivery handoff. Earlier statements about the unmodified r32 installation
describe the audit baseline.

The active compositor/session was not restarted while the owner slept, so
installed code and running-session adoption remain distinct. Native-power
exclusivity is still OFF. Logind retains default lid/button ownership; saved
native rules and the UI do not manufacture a consumer receipt. Physical
sleep/resume, short-wake behavior, authentication, critical-battery discharge
and the native cutover remain open. This installation does not close those
findings.

## Installed source boundary, 2026-11-24

Desktop r64 is installed on both `qinda` and `qinda-top`: source `735d1af25`,
package branch `f2f480150`, overlay `dccebc9`, signed binary build 1. It carries
the A9 stranded-key removal (`power.idle.screensaverMinutes`) and the Settings
selector truth fixes for the screensaver, power, login-screen,
default-applications and input routes.

The resident `qindaqt-settings-service` was restarted on both hosts; the live
service now returns UnknownKey for the removed key and Applied for the
`power.screensaver` pair. Installed-app route probes for all five edited routes
produced construction witnesses on both hosts. Compositor and decoration
plugins adopt at the next login; no logout was forced. Physical sleep, lock,
display-off and the next-login journey remain unexercised.

Delivery evidence: `ops/team/messages/screensaver-settings/20261124-installed.md`.
