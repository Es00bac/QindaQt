# QindaQt Settings — Power route

The [October 17 runtime audit](../development/power-session-audit-20261017.md)
records the installed laptop baseline and candidate repairs. The isolated
harmony branch replaces the route's inactive legacy policy adapters with the
native rule editor below; package activation and physical sleep remain gates.

`qindaqt-settings --page power` is the first-party power-supply, profile, and
brightness and session-control surface. The route model receives an injected
`PowerClient`, a purpose-built `SessionActionsClient`, and an external-display
brightness model over the public Display client; a narrow process-lifetime QML
composition owns those clients and their injected Qt bus connections. The same
composition separately owns the Settings1-native lock preference model
([ADR-0308](../adr/0308-native-lock-preferences-and-atomic-import.md)) and the
per-source display-off model described below.
UPower, power-profiles-daemon, login1, ScreenSaver, sysfs, the resident Power
and Display services, KWin output management, and the supervisor never cross
into the Power model or page.

The wire values and bounds are fixed by the [Power1 reference](../reference/power1-v1.md),
and the platform authority remains owned by the
[Power architecture](../architecture/power-service.md).

## Truth shown by the route

The route presents only validated, bounded public snapshot copies:

| Group | Public truth | Interaction |
| --- | --- | --- |
| Power supplies | AC-adapter presence plus up to eight batteries or UPS devices, with state, exact percentage (text plus a charge bar) or coarse level, upstream time estimate, and textual warning severity | Read-only inventory |
| Power profiles | Active profile and at most four supported profiles | Select a different profile only when the exact snapshot admits it |
| Profile holds | Profile, bounded application name, and reason for each public hold | Read-only; daemon cookies and release authority are not exposed |
| Internal brightness | Normalized 0–10000 position, exact observed raw value/maximum, and the reason a panel is not adjustable | Keyboard- and pointer-operable slider for the panel the shared Power1 target rule admits ([ADR-0148](../adr/0148-admit-internal-panel-brightness-through-power1.md)), including a panel whose kernel attribute is root-owned and is therefore written through the seat session ([ADR-0186](../adr/0186-write-internal-brightness-through-logind.md)); ambiguous, lower-preference, and unavailable panels show a disabled slider or no value, with visible text |
| External display brightness | Normalized 0–10000 level Display1 publishes for each enabled external output, joined to the exact topology revision, and the reason an output is not adjustable | Keyboard- and pointer-operable slider for each output Display1 admits ([ADR-0150](../adr/0150-admit-immediate-external-output-brightness-through-display1.md)); outputs without KWin brightness control or a reported level, mirrored outputs, and ambiguously identified outputs stay listed with visible text and never dispatch; internal panels stay with Power1 and disabled outputs are not listed |
| Keyboard brightness | Normalized 0–10000 position and exact raw value/maximum | Keyboard- and pointer-operable slider when Power1 admits mutation |
| Screen lock | Saved automatic-idle-lock preference and timeout, resume-lock preference, and unlock grace | Enable/disable idle locking; adjust the retained one-to-240-minute timeout only while it is enabled; toggle lock-after-wake and choose the stored grace delay |
| Lid presence | Validated Power1 `SourceTruth` lid-presence fact under the shared admission predicate | Read-only visibility input: the lid rows of the power policy section render only when admitted truth says a lid exists |
| Sleep and lid rules | Confirmed Settings1 `power.sleep.*.mode`, `power.lid.*` and source selection from Power1 | Choose all four sleep modes per source. A separate custom-lid switch defaults off, preserving system ownership; enabled rules choose ordinary and docked actions. Lid controls require admitted lid presence. The power button remains system managed |
| Display power | Confirmed Settings1 enabled state and bounded seconds for AC, battery and low battery, with the current Power1 source indicated | Edit each source independently; choose a timeout while that source is enabled; never dispatch DPMS or change screen-lock policy |
| Session | Typed availability for Lock, Log out, preferred Sleep, four explicit sleep modes, Restart and Shut down | Preferred Sleep uses the current source; explicit choices retain their meaning. Log out, Restart and Shut down require confirmation |

Every state and warning has visible text; meaning is not carried by color
alone. Unknown values are labeled unknown instead of manufacturing a number or
estimate. A battery or UPS whose exact percentage is known also shows a
QindaTK `Tk.Meter` charge bar bound to the projection's numeric `percentage`
role; when `percentageKnown` is false (coarse level only, and always for the AC
adapter) no bar is drawn at all, never an empty one. The bar uses the neutral
accent, because high charge is good, and changes colour only when Power itself
raises a warning: the desktop's warning hue (`Tokens.status.warning.background`)
at `warningSeverity` Low (3) and its danger hue (`Tokens.danger.default`) at
Critical or Action (4 and above). The warning label beside it always states
the warning in words. Each supply row's two columns take equal shares of the
row, so every bar starts at the same x whatever the supply's name or state
line. The supplies section instantiates the `QindaQtTheme` bridge so the bar
follows the session theme. The route shows loading, ready, degraded, stale, unavailable, queued,
pending, convergence-wait, failed, and uncertain states separately.

## Screen-lock preference boundary

The Screen lock section reads its confirmed lock.* values from a purpose-
scoped Settings1 client and writes individual keys through that same owner and
revision-bound path ([ADR-0308](../adr/0308-native-lock-preferences-and-atomic-import.md)).
It shows automatic locking, timeout, lock on resume and the cancellable idle
grace. Timeout and grace changes are reported saved only after a current
Settings1 snapshot reads back the committed value. If Settings1 is unavailable,
editing stays disabled and no fallback is presented as user truth. The session
runtime uses the confirmed timeout for native idle observation. Grace delays
only automatic idle acquisition and never bypasses the Protected lock state;
manual locking does not use idle grace or idle inhibitors. The confirmed resume
preference controls an additional resume-time request. The protected sleep
handoff locks before sleep regardless of that preference. The switch now says
“Request a lock after resume” and its visible description explains the
unconditional pre-sleep protection.

## Native source-rule editor

SourcePowerSettings borrows the public PowerClient and a dedicated
purpose-scoped SettingsClient. It owns that client's sole ConfirmedValueWriter.
Every mutation waits for a newer matching owner/epoch/revision readback; loss,
uncertainty and refusals never replay. Unknown values disable editing instead
of becoming defaults. QML never imports platform or service implementations.
The legacy abstract ports remain compatibility APIs but production constructs
neither PowerDevil adapter.

Each AC/battery/low-battery card edits the preferred sleep mode, ordinary and
docked lid actions, idle sleep action/seconds, dim enable/seconds and
lock-before-display-off. Native lid rules require the explicit per-source
`power.lid.<source>.nativeEnabled` switch, default false, so imported `none`
actions cannot silently disable logind's effective lid policy during cutover.
The Sleep lid action uses preferred Sleep1, including suspend-then-hibernate.
The system handles the lid while that switch is off; the power button remains
system managed and has no fake native setting.

Native composition supplies no legacy lid-policy port. The compatibility
lid/button component is loaded only when that port exists and the native
editor is absent; merely hiding it still evaluated null bindings in the
installed r33 Power page. A full-page native/null-port regression protects
this boundary and the legacy page retains its keyboard controls.

`power.profile.enabled`, default false, independently enables source-profile
holds. Disabled automation preserves the manual base profile even if imported
AC/performance preferences exist. None and the legacy balanced preference
leave the manual profile alone; only performance and power-saver are valid
upstream automatic holds. The critical section edits the native cancellable
Critical-stage action/countdown; UPower's later emergency action still applies.

The status distinguishes saved rules from Power1's current complete native
idle-consumer receipt. A ready idle receipt is not proof of a particular
hardware lid FD, a completed sleep, or a physical resume. Unknown source
selects no policy. Native activation and installed qualification remain in the
audit; this candidate editor alone does not establish cutover.

## Screen saver boundary

The Screensaver section moved to its own
[Screen saver route](screensaver-settings.md)
([ADR-0226](../adr/0226-configure-the-screen-saver.md)): saver choice, idle
delay, and preview live there now, discovered from the installed saver
packages rather than listed here. The Screen lock section above stays on this
route and shares its model and store with the Screen saver route's Locking
section, so both pages read and write the same Settings1 `lock.*` truth.

## Display-power preference boundary

The Display power section reads and writes the six purpose-scoped Settings1
`power.idle.<ac|battery|lowBattery>.displayOffEnabled` and
`displayOffSeconds` keys. Timeouts range from 0 to 14400 seconds, retaining
sub-minute choices. Each source has its own enable switch and timeout; the
current validated Power1 snapshot marks the active source. Low, Critical and
Action warning levels select low-battery preferences. Unknown Power1 source
leaves the active profile unknown instead of inventing AC or battery truth.

The route shows only confirmed current-owner Settings1 values and disables
editing on authority loss. One per-key write is pending at a time; an Applied
reply waits for fresh matching same-owner/epoch readback at or above the
committed revision. Refusal, mismatch, missing readback or owner replacement
shows an error or uncertainty without replay. Refresh requests readback only.
When native-exclusive power is admitted, the native
[idle display stage](../architecture/idle-policy.md) consumes those preferences
in the session supervisor through an admitted ordinary compositor FD. The
installed r32 laptop leaves that composition disabled. The candidate model distinguishes saved enable/timeout values from a current
complete Power1 idle-consumer receipt and withdraws ready status when it is
lost. It does not promise that an idle timeout has fired or bypassed an
inhibitor. Settings does not dispatch
DPMS or share the automatic-lock timer.

The old `power.idleDisplayOffMinutes` key and legacy model remain compatibility
APIs. A stored v1 value migrates to all three source profiles; an absent value
stays absent so schema defaults apply. The native route edits per-source keys.
Native dim, lock-before-display-off, idle suspend and complete inhibition
remain separate delivery outcomes.

## Exact admission and operation lifetime

One predicate supplies both each displayed availability flag and final
dispatch admission. It requires a retained validated snapshot, a nonempty exact
client owner, a client state of `Ready` or `Degraded`, nonzero epoch/revision,
`Ready` or `Degraded` snapshot availability, the relevant capability, a
current supported profile, a keyboard handle with `canSet` truth or an internal
panel the shared ADR-0148 target rule admits, and no conflicting debounce,
operation, or convergence fence. The route calls the same pure rule as the
service and client, so it never offers a panel the service would refuse. A failed refresh may
retain bounded display rows, but stale client state disables every domain
control and refuses requests until authoritative truth returns.

Profile selection dispatches once. Keyboard and internal-display slider
gestures enter a 120 ms single-shot debounce; further changes for that same exact row replace the
queued normalized value. A burst therefore sends at most one raw request.
Dispatch re-resolves the row against the unchanged owner, epoch, and revision,
converts the final normalized value with the public integer brightness math,
and submits the exact raw value. Returning a gesture to the admitted normalized
value cancels its queued predecessor; a distinct normalized position that
rounds to the current raw value is also a no-op. A different target or profile
remains fenced while a debounce is queued.

A panel whose `/sys/class/backlight/<device>/brightness` is root-owned — the
normal case on a laptop — is still a live slider: Power1 delegates the write to
the user's seat session
([ADR-0186](../adr/0186-write-internal-brightness-through-logind.md)) and the
route sees no difference. The route only ever shows brightness as unavailable
when Power1 says so, and the two reasons it can now give are that no seat
session could be resolved (`logind-unavailable`, presented as "Brightness
cannot be changed without a seat session") and that no writer is composed at
all (`backlight-read-only`, presented as "Brightness is read-only on this
computer").

Every submitted operation pins request ID, kind, owner, epoch, revision, target,
and expected result. Success never edits presented truth optimistically. The
route waits for a matching authoritative snapshot at or beyond the result's
observed revision and keeps controls fenced for at most five seconds. An
internal-panel result already carries the service's re-read observation. If
the matching snapshot reports a different value, the wait ends at once: the
observed level is shown with visible text, and nothing is replayed. Owner or
epoch replacement, malformed or mismatched completion, timeout, and uncertain
outcomes clear the local fence with visible no-replay feedback. The public
client performs its own bounded transport timeout and resnapshot.

## External display brightness

The composition also constructs one public Display client over its own Qt
transport. It injects an `ExternalDisplayBrightnessModel` into the Power model
as the opaque `externalBrightness` object, the same way it injects the
session-actions and lid-policy objects. The model reads only the client's
validated snapshot and the brightness rows the client has joined to that
snapshot's exact epoch and topology revision
([Display client](../architecture/display-client.md)). It lists each enabled,
non-internal output in snapshot order under a route-local `external-N` row ID.
Internal panels remain the Power1 rows above.

One admission predicate supplies each row's `available` flag and final
dispatch. It requires:

- a `Ready` client with an exact owner and published brightness rows;
- no live display-arrangement transaction;
- an output with KWin brightness control and a reported level that is
  neither mirrored nor ambiguously identified;
- no conflicting debounce, operation, or convergence fence.

Gestures use the same 120 ms debounce and no-op rules as the Power rows, pinned
to owner, service epoch, and brightness revision. Dispatch re-resolves the row
to the same stable output ID and sends one exact `SetOutputBrightness` request.
A brightness republication during the debounce refuses the queued gesture, and
loss of the joined rows cancels it.

Display1 replies only after it observes the change. A success therefore waits
only until joined rows at or beyond the result's observed revision arrive; a
different observed level ends that wait at once with visible text. Busy,
refused, uncertain, malformed or mismatched results, owner loss, and the
five-second convergence timeout clear the fence with visible text and are
never replayed. This fence is independent of the Power1 operation fence
because each service serializes its own mutations.

## Session-action boundary

Power1 version 1 remains free of session actions. `PowerRouteComposition`
constructs the public session-actions client and injects it as an opaque
presentation object; the Power model owns no session invokable. QML consumes
only typed availability, pending, feedback, and five request methods. The
allow-list gate admits that public header only in the named composition and
rejects private Power services/adapters, direct login1/ScreenSaver identifiers,
UPower, sysfs, sibling application internals, and direct D-Bus from QML/model
code. The independent poison rows prove those escapes are rejected.

Session1 deliberately authenticates only the supervised shell PID. A separate
Settings process therefore presents Log out as unavailable; it does not proxy
or weaken that authentication. Lock and login1-backed actions retain their own
standard-service availability.

## Responsive interaction and accessibility

The same vertically scrollable content serves wide and compact Settings hosts.
Page Up/Page Down and Ctrl+Home/Ctrl+End move the viewport, and focus changes
reveal the active control. Supply, hold, and brightness cards expose list-item
names and descriptions. A charge bar exposes a progress-bar role named
"<supply> charge bar, N percent". Profile buttons expose radio-button role and checked
state. Brightness sliders expose slider role, target name, normalized value,
and exact raw value in both visible and accessible descriptions; a panel that
cannot be adjusted says read-only in its description. Brightness repeaters
iterate row identities rather than row values. Republishing therefore keeps
each slider: keyboard focus returns to a slider re-enabled after its fence, and
a pointer drag continues while rows update.

The page computes its host-entry target from current admission truth: the
automatic screen-lock toggle when enabled, then the first enabled profile
action, then the first enabled internal-display, external-display, or keyboard
slider, then Retry,
then the route surface. Closing Settings remains a single window-level action;
the page does not duplicate it. A disabled internal slider or fenced domain
action is never nominated. Escape returns focus to the active Power PageTab in
both layouts, and Ctrl+8 selects the appended eighth route. Tab from that
PageTab lands on the automatic screen-lock toggle first, since the Screen lock
section now precedes Power profiles on the page.

## Composition and package boundary

The closed Settings registry maps only canonical `power` to the compiled Power
component. Unknown and path-like values still exit before QML or Power
composition. `PowerRouteComposition` is an engine singleton so responsive host
reconstruction does not duplicate the public client or request domain.

The `SettingsAppearanceRuntime` component installs the shared Power page module
and the executable's relative Power import path. The small public-client
composition backend is linked once into the process; keeping presentation in
the shared module makes the installed route a real runtime dependency. The dedicated relocation test
withholds that installed module while the developer tree remains present and
requires root construction to fail, then restores the module and proves the
relocated route remains resident with both host buses poisoned.

## Verification and non-claims

Focused selection:

```sh
env -u DBUS_SESSION_BUS_ADDRESS \
  DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
  ctest --test-dir build/dev --output-on-failure --no-tests=error \
  -R '^qindaqt\.settings-power-'
```

The screensaver rows moved with the section
([ADR-0226](../adr/0226-configure-the-screen-saver.md)):
`qindaqt.settings-screensaver-model`,
`qindaqt.settings-screensaver-lock-screen-saver-store`,
`qindaqt.settings-screensaver-preview`, and
`qindaqt.settings-screensaver-page` live under the Screen saver route's own
suite and are enumerated on its page.

The model row covers bounded inventory, labels, raw values, holds, shared
profile admission, exact lineage, retained-stale presentation/admission
closure, convergence, retry-status recovery, owner replacement, and opaque
session-client injection without model authority. The slider row proves burst coalescing, normalized-to-raw
conversion, normalized and raw-equivalent no-ops, invalid/stale rejection, and
no dispatch after authority change. The internal-brightness row
(`qindaqt.settings-power-internal-brightness`) covers:

- one exact raw request for the admitted panel, with other brightness targets
  fenced meanwhile;
- convergence on observed readback, including a different settled value;
- no control and no request for read-only, ambiguous, lower-preference,
  degraded, capability-absent, and unavailable-service panels;
- no replay after an uncertain result or owner loss;
- no send after the lineage changes.

The external-display row (`qindaqt.settings-power-external-brightness`) drives
the real public Display client over a fake Display1 transport. It covers:

- one row per enabled external output, with the internal panel and the
  disabled output omitted and an output without brightness control listed
  read-only;
- a queued burst coalesced into one exact request pinned to epoch, brightness
  revision, and stable output ID, with the other monitor fenced meanwhile;
- the delayed reply converging on the observed republication, and an
  authoritative different-value republication ending the wait with visible
  text;
- no-op cancellation, a stale gesture refused after a brightness
  republication, and a queued gesture cancelled when a topology replacement
  moves its row;
- no control and no request for mirrored, ambiguously identified, unreported,
  arrangement-in-progress, and degraded-client rows;
- busy, refused, uncertain, and owner-loss outcomes, none replayed.

The screen-lock model row covers INI
round-trip preserving unrelated keys, merge-latest saves that keep external
edits to the untouched key in both directions, retry that re-runs a failed
load/save before any live configure is requested or claimed, saved-versus-live
failure truth, and clamped one-to-240-minute timeout bounds.
The warning-fatal supply-meter row (`qindaqt.settings-power-supply-meter`)
loads the supplies section alone and proves the bar is bound to `percentage`,
absent for an unknown charge and for the adapter, accent at no warning, warning
and danger colours only at severities 3 and 4+, accessibly named, and at one
shared x and width across rows with different names and state lines; the model
row proves the `percentage`/`percentageKnown` projection roles for known and
unknown charge.
The warning-fatal page row renders wide and compact software scenes, verifies
Power and session action wiring, destructive confirmation, accessible
roles/descriptions, the internal slider's disabled truth plus keyboard, fence,
and pointer-drag continuity through republication, the external slider's
admitted value, read-only reason, keyboard dispatch, fence, and failure text,
and an always-admitted focus target. Boundary/poison and installed-route rows
prove the source and relocated package boundaries; the poisons include a
Display service import and a Display transport outside the composition root.
Settings Center tests additionally
cover eighth-route order, Ctrl+8, PageTab semantics, Escape/Tab entry, and
exclusive wide/compact loaders.

No row contacts a host session/system bus, UPower, power-profiles-daemon,
login1, ScreenSaver, sysfs, Wayland, or hardware. Screen-lock rows use
temporary `kscreenlockerrc` copies and a fake live-configure client. This
slice does not claim live host action success, live screen-locker preference
adoption, physical internal-display or external-monitor mutation, KWin
brightness capability on any particular monitor, hold acquisition/release,
charge thresholds, persistence beyond the bounded screen-lock preference
file, live AT-SPI, physical brightness keys, or nested-session visuals.

## Recovery presentation

Opening Power activates its installed service through the public client. The
page omits epoch/revision counters and uses power-mode and brightness language
in place of protocol terms. Internal display brightness shows its percentage,
a slider for the admitted panel, and an explanation for any panel that Power1
will not adjust. External display brightness lists each enabled external
output with its percentage and a slider where Display1 admits a change, or the
reason it does not. Keyboard brightness retains its supported control.
