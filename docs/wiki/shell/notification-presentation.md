# Notification presentation

QindaQt's production shell now presents authenticated notifications in a
bounded popup stack and an active/recent notification center. This page owns
the shell behavior and its current limitations. Submission, resident service
policy, and the private transport are documented in
[Notification service](../architecture/notifications-service.md); the exact
wire contract is in
[Notification presentation protocol 1](../reference/notification-presentation-v1.md).

## Runtime path

The production path is:

1. `qindaqt-session` generates one presentation token and sends independent
   copies to the host and shell through inherited one-shot descriptors. It
   also supplies the shell with the kernel-reported PID of its direct KWin
   parent. The supervisor retains the token only in memory so one replacement
   shell may receive a fresh descriptor and the same authenticated PID.
2. The host publishes snapshots through its private, token-bound D-Bus object.
3. The owner-bound asynchronous shell client authenticates and accepts only a
   coherent owner, epoch, and monotonic revision lineage.
4. A shell-private observer joins the public ordinary display attachment to
   authenticated native compositor lock receipts. The actual compositor owner,
   daemon-resolved PID and kernel socket peer must match the supervisor-provisioned
   PID, and the selected Session1 owner remains pinned. Only conclusive `Unlocked`
   opens privacy. The native ScreenSaver facades may have the separate supervisor
   owner. Unknown, missing receipts and revoked/replaced owners keep disclosure
   closed. Production privacy borrows a read-only live-admission callback rather
   than authorizing from the last signal alone. Each retained list model checks
   that public policy before disclosing role data, rows or C++ entries; center,
   operations and error reads also deny before queued invalidation. Normal denial
   signals clear storage without resetting a model inside a read. The observer
   outlives the policy, which outlives every borrowed presentation model. These
   public source interfaces require a consumer rebuild; existing signal-only
   constructors remain supported. See [ADR-0320](../adr/0320-native-notification-lock-observation.md).
5. `NotificationPresentationController` projects that snapshot into separate
   active, popup, and recent list models using injected per-application,
   interruption, and higher-priority privacy policies.
6. The shell window controller maps popup and center QML as nonexclusive
   LayerShellQt overlay surfaces. Privacy changes directly reconcile their mapping;
   normal denial also publishes popup retirement from retained storage rather
   than the guarded model's already-empty row count.

The client, model, and surfaces are constructed only when the shell receives a
valid inherited descriptor. A standalone shell or host does not silently open
the private presentation path. The shell links the public client and model; it
never links the notification-service implementation.

After successful session startup, shell exits leave the notification host
resident. Replacements are paced from one second up to a 30-second delay;
30 seconds of stable operation resets that delay. The host releases the dead
presenter's binding, and every replacement authenticates and reloads settings
normally. Repeated shell crashes or replacement-launch failures preserve the
session. Explicit stop and notification-host failure still end it. See
[ADR-0103](../adr/0103-paced-shell-recovery.md).

Live qualification adds no production automation API. In an explicitly marked
private nested session, the shell may publish the read-only
`org.qindaqt.ShellDevelopment1` `Snapshot()` method. Before registering it, the
shell requires the compositor service to resolve to its supervisor-provisioned
KWin PID and live Compositor1 capabilities to advertise the development-test
gate. The snapshot contains bounded production controller/window state, named
natural focus chains, and counters sampled after relevant QML bindings settle;
it exposes no command, QML object mutation, notification contents, token, or
configuration write. The driver separately authenticates the evidence
service's bus PID as the expected shell PID and joins it with compositor-owned
layer-surface evidence. Production sessions do not register the endpoint. See
[ADR-0020](../adr/0020-authenticate-private-live-evidence.md) and the
[testing harness](../development/testing-harness.md).

## Model behavior and bounds

The first accepted snapshot for an owner/epoch becomes a baseline. Its entries
appear in Active, but are not replayed as new popups. New or replaced entries
after the baseline enter the popup model in urgency-descending, newest-first
order. Popup deadlines use a monotonic clock and default to four seconds for
low urgency, six seconds for normal urgency, and ten seconds for critical
urgency.

At most eight popup entries are retained and at most three are visible. Opening
the center clears the current popup stack. Updates received while the center is
open update Active directly and are not replayed after the center closes.

When an observed active item disappears, a non-transient copy is prepended to
Recent. Recent is in memory, capped at 100 entries, and excludes transient
notifications. It survives a host reconnect only while the same shell process
continues. It is lost on the supervisor's bounded shell restart; the
replacement baselines the host's current Active snapshot without replaying it
as popup or Recent and can miss removals that occur while no presenter is
bound. **Clear history** changes only this local model; it does not close active
notifications or modify application state.

## Do Not Disturb

Do Not Disturb is a persisted Settings1 preference projected into the existing
popup policy. The shell enables interruption suppression before its first
exact-owner settings baseline, then applies the confirmed
`services.doNotDisturb` Boolean. Service/owner/bus loss retains the last
confirmed value. Enabling it immediately filters low/normal urgency; critical
urgency (`2`) explicitly bypasses the filter and unknown urgency fails closed.
The bridge owns a purpose-scoped Settings1 client requesting only
`services.doNotDisturb`. Settings1 rejects a whole subscription containing an
unknown key, so this isolation is required: unrelated optional applet keys
must not make quieting unavailable. Under a fresh profile the schema default
is available with `enabled=false`, a confirmed baseline, and an empty status;
missing user overrides do not mean missing settings.

The Active model continues to reflect the authenticated host snapshot, and
disappearing non-transient items still enter Recent. The policy never dismisses,
closes, or removes a notification from the host. Disabling Do Not Disturb does
not replay entries received or filtered while it was active because the
controller preserves its prior-snapshot baseline. Only a later new or replaced
entry is reconsidered. Consequently, a replacement promoted to critical may
appear while Do Not Disturb is on, while one demoted from critical is removed
from the popup projection immediately.

The notification center's tab-focusable quick control submits the same
optimistic Settings1 transaction as the ordinary
`qindaqt-settings --page notifications` page. Both expose loading, saving,
conflict, and unavailable/last-confirmed states; conflict requires explicit
retry and uncertain writes are never replayed. A fixed **Notification
settings…** action opens the ordinary application. Presentation DND is
read-only to QML, and the capability-empty applet receives only a read-only
indicator. The separate lock-state privacy gate below cannot be weakened by
this preference. Application exceptions and inhibition remain future work;
scheduling is answered by the quiet-hours window below. See
[ADR-0012](../adr/0012-persist-notification-quieting-through-settings1.md).

Notification center, popup, and card actions use the active theme's surface,
border, text, muted, and accent pairs directly. Checked controls use accent
with accent text; disabled controls return to raised surface with muted text.
This keeps header glyphs and action labels readable without inheriting a host
Qt Quick Controls palette that may belong to the opposite color scheme.

Owner or transport loss overrides a pending Saving/Conflict projection and
shows Unavailable/Retry while retaining the last confirmed policy value. A
conflict action reappears only after a fresh baseline proves the original
choice still differs. Confirmed validation, persistence, or revision-exhaustion
failures stay visible on both the settings page and shell center after the
automatic refresh; a new user write explicitly dismisses that diagnostic.

## Per-application mute and sound

The Notifications route discovers desktop applications through the public
ApplicationCatalog scanner and shows each canonical desktop-entry ID with its
display name. It includes hidden entries and keeps saved rules for removed apps
visible as removable “Not installed” rows. Producer-supplied `desktopEntry` is
only a best-effort preference match; it is not authenticated sender identity
and does not change service admission or application ownership.

One schema-defined Settings1 value, `services.notificationPolicies`, is the
authoritative persisted contract. It is a JSON object keyed by canonical
desktop IDs without `.desktop`, with at most 256 rules. Each stored rule has
exactly two Boolean fields, `muted` and `soundEnabled`; a rule with both values
false is omitted, so `{}` preserves current behavior. Settings and the shell use the same strict
codec. Invalid values do not partially apply. The shell bridge changes the
presenter only from a ready, exact-owner Settings1 snapshot and retains the
last confirmed map during loss or uncertainty.

Mute suppresses that app's popup, including critical popups, and its alert
sound. It does not dismiss the host notification or remove it from Active or
Recent. Do Not Disturb remains a separate interruption policy: it suppresses
low and normal popups while critical urgency bypasses it. Lock privacy remains
the higher-priority boundary and suppresses all content and sound, including
critical alerts. These policies never rewrite one another.

Sound is a per-app opt-in and defaults off. For each newly arriving notification
with sound enabled, the presenter requests the platform alert only if both app
mute and interruption admission allow its popup and lock privacy is open. Thus
ordinary alerts stay silent under DND, while a permitted critical alert may
request sound. Baseline snapshots, replacements, or entries already present
when a rule changes never replay sound. The current shell adapter calls Qt's
platform beep facility; this setting does not select a sound theme or promise
physical audibility. No standard notification wire or host policy changed.
See [ADR-0255](../adr/0255-persist-per-application-notification-policies-through-settings1.md).

## Quiet hours

Quiet hours are a second, independent reason for the popup policy to admit
only critical urgency. They are three additive Settings1 keys —
`services.doNotDisturbSchedule` (Boolean, default `false`),
`services.doNotDisturbStartMinutes` (integer, `0..1439`, default `1320`, that
is 22:00) and `services.doNotDisturbEndMinutes` (integer, `0..1439`, default
`420`, that is 07:00) — and a pure predicate over a minute-of-day clock.

**Nothing schedules anything, and nothing writes `services.doNotDisturb` on
the user's behalf.** There is no timer, no unit and no wake-up: the window is
evaluated when a notification arrives, so there is no drift to correct and no
edge to miss across a suspend or a shell restart. The user's own Do Not
Disturb switch keeps meaning exactly what they set it to; `allowsPopup`
admits everything only when neither Do Not Disturb nor the window is in
force, and otherwise admits only critical urgency (`2`) — the same rule Do
Not Disturb already had, reached by either of two reasons.

A window whose start is greater than its end wraps midnight: 22:00 to 07:00
is quiet from ten at night until seven the next morning. A window whose ends
are **equal is empty, not all day** — a user who has not chosen two distinct
times has not asked for silence, and the Notifications page says so in words
rather than quieting the machine.

The shell's `NotificationQuietingSettingsBridge` carries the three keys from
its purpose-scoped Settings1 client into the policy alongside
`services.doNotDisturb`; the client requests those four keys and nothing
else, for the same reason the Do Not Disturb section gives. A snapshot that
is absent, or whose schedule keys are unreadable, leaves the previously
applied window in force rather than guessing a new one.

On the Notifications route, the schedule switch and the two 24-hour time
fields publish only what the settings service last confirmed. The fields
commit on Enter or focus loss, never per keystroke, so a half-typed hour
cannot become the time the machine quiets; a time the model refuses — the
input mask admits `99:99`, which is not a time — puts the field straight back
to the time that is really set. See
[ADR-0212](../adr/0212-quiet-hours-are-a-window-the-service-owns.md).

## Lock-state privacy

Notification presentation starts denied and remains denied while lock state is
`Unknown`, `Locking`, or `Locked`. The monitor watches
`org.qindaqt.Compositor`, `org.freedesktop.ScreenSaver`, and
`org.kde.screensaver` before querying their owners. All three must resolve to
one exact unique name, and the bus daemon must report the supervisor-provisioned
KWin PID for that owner. Lock signals are then subscribed on the exact owner
before `GetActive` is called. Initial unlock needs two serial-fenced false
replies; owner churn, `AboutToLock`, `ActiveChanged(true)`, a timeout, malformed
state, or transport failure returns to a private state. A trusted
`ActiveChanged(false)` permits presentation again.

Denial immediately closes the center; clears Active, popup, Recent, busy, and
error projections; stops timers; and rejects dismiss or action requests before
the client transport. Critical urgency does not bypass this policy. The panel
entry becomes unavailable, mapped notification windows hide, and `Meta+N`
becomes a no-op without rewriting the user's shortcut. An operation already in
flight may settle inside the authenticated client, but its outcome is never
projected across the private interval.

After unlock, the current authoritative host snapshot becomes a fresh
baseline. Existing items may return to Active, but items received or removed
while private are not replayed as popup or Recent entries, and prior Recent
history stays cleared. A missing or late lock object leaves panels operational
while notification content remains private. The design and trust separation
are recorded in
[ADR-0011](../adr/0011-gate-notifications-on-authenticated-lock-state.md).

## Cards and operations

Cards render application name, summary, and body as plain text. Markup is not
interpreted. The current identity is an application-name initial; image paths,
inline images, and icon files are not loaded. Critical urgency receives a
distinct border, and the card exposes alert metadata and tab-focusable Qt
Quick Controls.

Two primary actions fit directly on a card. Additional protocol-valid actions
remain available through a bounded-width **More** menu, and long labels are
elided visually while retaining their accessible names. **Dismiss** remains
reachable regardless of whether an application supplied actions. Popup close
only hides that local popup; Dismiss and application actions go through the
authenticated client and host.

Action invocation currently supplies an empty activation token. The action may
run, but focus transfer is not promised, and the host still advertises only the
`body` freedesktop capability.

Only one dismiss or action request may be outstanding. While it is outstanding,
the card controls are disabled and both notification surfaces may show a plain-
text **Working…** status. Starting an operation pauses popup expiry. The popup is
removed only after a valid success reply; a rejection retains the card, renews
its complete urgency-specific display interval, and leaves its controls
available for retry.

The client accepts an operation result only when its exact fields and ID match,
`revisionBefore` is no older than the snapshot that initiated the request, and
`revisionAfter` does not regress. Dismissal and non-resident actions must advance
the revision. A resident action may legitimately preserve it because the
notification remains active. Timeout, malformed reply, and ordinary remote
failure reject the operation and trigger an authoritative snapshot fetch. If a
snapshot request is already in flight, the client marks it dirty and fetches
again afterward so a reply predating the operation cannot become the final
state. An authorization failure instead discards the binding and re-registers.

An owner change publishes the new unavailable/authenticating lineage before it
rejects the old-owner operation. Replies from the former owner or operation
token are ignored. Presented remote errors are trimmed, replace NUL or malformed
UTF-16 with safe replacement characters, and are capped at 512 UTF-16 code units
including a truncation ellipsis. They render as plain text and clear after eight
seconds or the next successful operation.

## Surfaces and entry points

The notification-center panel entry remains the established compact bell/moon
glyph with its full accessible toggle name and Do Not Disturb state. On the
Luna taskbar ([ADR-0124](../adr/0124-add-qindaqt-bliss-luna-option-set.md))
the entry shows the icon theme's white `notifications` glyph instead, while Do
Not Disturb keeps a white crescent. The
icon-first applet pass does not change notification policy, popup/center
content, focus behavior, or interruption authority.

Both windows currently use the compositor's semantic-primary output, top-right
anchors, overlay layer, a 16-logical-pixel top/right margin, zero exclusive
zone, on-demand keyboard interactivity, and separate `notification-popup` and
`notification-center` scopes. Popup stacks always disable activate-on-show so
an incoming notification cannot steal focus. The center alone requests
activate-on-show when mapped. KWin applies the top margin below any earlier
exclusive top shell surface, so the final global Y coordinate can exceed 16
while retaining the requested margin. Preferred sizes are
400 logical pixels wide for popups and 440 by 640 for the center. Popup height
is a 38-logical-pixel header plus at most three 146-logical-pixel cards. The
runtime keeps the 38-pixel header-only surface mapped while an operation is
busy or rejected even when no popup card remains. A pure planner clamps both to
the output's logical geometry, including a
1920x1080 mode exposed by Qt as 960x540 at 200% scaling, and rejects geometry
too small to retain usable controls. Popups retain a 240-logical-pixel minimum
usable width. The center requires 384 logical pixels so its Do Not Disturb,
History, and Close header controls remain usable; a compact 400x300 output
therefore produces a clamped 384x284 center.

The semantic-primary route is not taken from Qt's Wayland-local
`primaryScreen()`. A focused runtime adapter subscribes to the exact owner of
the public `Compositor1.Outputs` projection, invalidates before rereading, and
retains only a strictly decoded immutable frame. Reconciliation accepts its
first semantic output only when the `outputGeneration` and complete output-ID
set match both the accepted `ShellVisibilitySnapshot` and the current Qt
inventory. A live transfer therefore destroys/recreates popup and center roles
on the new exact-name `QScreen`. An unchanged semantic primary reuses the
existing windows when no invalidation-withdrawal turn intervenes; if the
authoritative reread completes later, fail-closed clearing may briefly recreate
the pair before the same coherent route returns. Owner loss,
removal/replacement races, generation mismatch, or a missing exact Qt screen
clears both windows until a coherent frame returns. Panel and dock
reconciliation keeps its independent safe-visible policy.

The popup **History** button opens the center while a popup is visible. A
dedicated notification-center applet now appears exactly once in each of the
eleven stock profiles. Its manifest requests no capabilities; the production
renderer receives only a shell-owned facade that requests a center toggle and
mirrors open state plus read-only Do Not Disturb and privacy state. Notification
records, dismiss/action operations, policy mutation, and the presentation
controller remain outside the applet boundary. A custom profile
may remove or omit this entry. If the shell starts without the supervisor's
authenticated presentation descriptor, the facade is absent. If lock state is
not conclusively unlocked, the facade exists but the button remains disabled.

Once the authenticated presentation client has started, the shell also owns a
stable `qindaqt_toggle_notification_center` action with default `Meta+N` and
registers it through KF6 GlobalAccel using autoloading semantics. This entry
path does not depend on the selected profile and preserves a user's remapped or
disabled binding. KGlobalAccel setter acceptance and an observable active
binding are tracked separately: acceptance is not proof that the service is
active, while an empty binding may be intentional disablement, a conflict, or
service absence and is not forcibly reclaimed. The boundary is recorded in
[ADR-0009](../adr/0009-use-kglobalaccel-for-shell-shortcuts.md).

The center seeds its close button as the initial focus target only after the
window becomes active and no item already owns focus. A window-scoped Escape
shortcut closes it without changing the global binding. The installed nested
qualification drives default, disabled, and remapped KGlobalAccel bindings
through KWin's development keyboard device, requires the center to be active,
and verifies each focus item after every forward and reverse Tab transition.
It runs the complete chain only while every required control—including Clear
history and an action-bearing card—is enabled. This is compositor keyboard
evidence, not physical input, screen-reader, or general assistive-technology
qualification.

## Text size

Popup and center text follow the QST-1 type ramp, and the popup and center
surface sizes, the card height and its buttons are authored at the default
10 pt and multiplied by the shell text growth factor
(`NotificationSurfaceLayoutPlanner::plan(..., textGrowth)`,
[ADR-0458](../adr/0458-make-shell-text-and-geometry-follow-the-font-preference.md)),
so a larger font setting grows the cards instead of clipping them. The factor
is applied before the output clamp: a card never exceeds its output.

Every shell QML file that reads the `Tokens.` singleton must import
`QindaQt.Tokens`; Qt Quick Test only logs the resulting `ReferenceError`, so
`qindaqt.shell-qml-singleton-imports` scans the shell QML for it and
`tst_notificationcenterapplet.qml` asserts the center button's implicit size.

## Qualification boundary

Pure model tests cover baseline-without-replay, new and replacement popups,
urgency ordering, monotonic expiry, center suppression, popup/history bounds,
transient exclusion, serialized operations, success-only removal, rejection
retention and renewal, bounded error lifetime, immediate Do Not Disturb
filtering, the critical bypass, urgency-changing replacements, Active/Recent
retention, no replay on disable, service-owner/epoch rebaseline, and rejection
of an in-flight operation after its popup becomes suppressed. Privacy tests add
default denial, complete projection/timer clearing, critical suppression,
transport-free operation rejection, in-flight outcome suppression, and
unlock baselining without popup/history replay. Focused policy tests cover
default-off interruption state, default-denied privacy state, change
notification, and their distinct authority boundaries. Client
tests cover resident equal-revision success, advancing-operation validation,
timeout/malformed/remote-error recovery, owner replacement, and stale replies.
Pure surface-
layout tests cover 1080p, WUXGA, 1440p, 200% logical geometry, compact clamping,
the zero-popup 38-pixel status plan, the center's 384-pixel minimum usable
width and compact 400x300 result, and minimum usable geometry. Offscreen QML
tests instantiate cards, popup and center surfaces, exercise active and popup
delegates, verify literal plain-text body and operation-error rendering, disable
controls while busy, and keep overflow plus Dismiss inside the card.

The notification-center entry tests use an injected registrar to prove the
facade's center-toggle/open-state and read-only Do Not Disturb boundary, stable
action identity and `Meta+N` default, dispatch, setter-request status, and
active-binding state changes without touching the developer's shortcut
registry. A second offscreen QML
test proves the applet's disabled fallback, locked-state unavailability,
accessibility label changes, narrow toggle call, read-only policy indicators,
and compiled-entry-point dispatch without compositor or pointer input.
Notification-shell readiness and interactive rows also require fresh-profile
quieting to be `ready`, toggleable, baseline-confirmed, off, and free of status
or error text before they accept the shell. The
`qindaqt.notification-output-selector` row proves semantic-primary transfer,
unchanged-primary reselection, output replacement/removal, missing authority,
generation and ID mismatches, strict wire decoding, and a mutation-sensitive
control in which stale Qt primary `WL-0` must not override authoritative
`WL-1`. `qindaqt.notification-output-authority-qt` runs against a private
`dbus-daemon` and proves `OutputsChanged` withdraws the cached route before the
replacement reply, exact-owner loss clears it, and a different owner may
publish a fresh generation. Neither row opens a display or compositor. The
notification-surface
offscreen tests prove the Settings1-backed accessible quick control, honest
state/retry projection, fixed settings route, natural bidirectional focus
traversal with every required control enabled, Qt Accessible role/name
assertions,
compact busy/error geometry, window-scoped Escape route, and focusable initial
target without activating a real surface. Separate app QML tests prove
the switch role/name/description/checked state and loading/saving/conflict/loss
routes. Catalog, resolver, and profile tests prove the applet's empty capability
request and exactly one instance in every stock profile.

Pure lock-monitor tests exercise mismatched and malformed owners, PID mismatch,
stale generations and serials, startup races, lock transitions, double-inactive
confirmation, bounded service-object retry, and fail-closed stop/restart. A
private `dbus-daemon` fixture exports the KDE and freedesktop interfaces
separately on `/ScreenSaver` and verifies exact-owner signal delivery and the
real asynchronous Qt transport. Supervisor/parser tests cover the inseparable
token/PID argument bundle, resident-host continuity across one replacement
shell, exhausted-budget teardown, and replacement-start failure. None locks
the developer's desktop.

The installed live workflow is selected with:

```sh
ctest --test-dir build/dev \
  -R '^shell\.notification-live\.(1080p|wuxga|1440p|scale-125|scale-150)$' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^shell\.notification-live\.race-10x$' --output-on-failure
```

Every row stages the compositor, supervisor, resident notification host,
Settings1 service/application, production shell, and KWin plugin before
starting a fresh private D-Bus and virtual Wayland session. The runner refuses
an inherited display or session bus. It binds Compositor1, KGlobalAccel, and
both KScreenLocker names to the exact nested KWin PID, and independently binds
the notification host, Settings1, and shell evidence names to the externally
observed child PIDs. Input enters only through the compositor's production-
gated development keyboard device; it never calls host uinput, the active seat,
or a desktop automation tool. Each shell snapshot repeats the authenticated
shell PID. Before either deliberate Settings1 or shell termination, the driver
immediately re-resolves the bus owner PID, requires the same disposable POSIX
session, and checks the signal result.

The 1080p, WUXGA, and 1440p rows require exact compositor-owned popup/center
role, output, committed geometry, center activation, popup inactivity, and
complete keyboard focus evidence. Separate 125% and 150% rows require the live
output inventory to match the applied fractional scale and integral logical
extent; they are never merged with the 100% resolution claims. The race row
repeats the complete 1080p lifecycle ten times on ten fresh buses/sessions.

The production flow proves normal popup visibility, DND suppression with
Active/Recent retention, critical bypass, and no replay on disable. Its DND
Settings1 transaction—not a fabricated notification-host failure—provides the
visible Saving, confirmed-rejection, uncertain-loss, and last-confirmed outage
cases. Notification action/dismiss busy and error observations remain available
to the read-only evidence view but are not claimed as an injected rejection
scenario. Settings1 and shell are then restarted independently: the same host
PID survives, the shell PID changes, each new owner reauthenticates, DND is
freshly confirmed, and no uncertain write or active host baseline replays.
Before terminating the first shell, the Settings1 recovery phase leaves one
normal record Active in the resident host while DND suppresses its popup. One
private helper retains the exact notification-sender connection across both
restart probes; its PID is authenticated before use. The replacement must
baseline exactly that record as Active=1, Popup=0, Recent=0; the probe then asks
that same owner to close its exact ID through the standard host path and clears
the resulting Recent row through the keyboard-focused production control. A
short-lived or different sender is intentionally insufficient because the
production service enforces owner-only closure.

The lock phase calls the actual nested KScreenLocker names and requires both
them and Compositor1 to share KWin's exact bus owner and PID. While locked, a
resident critical notification and `Meta+N` remain fully private. Unlock is
driven only as activity through the nested compositor device. Because
KScreenLocker 6.6.5 makes D-Bus `Lock()` immediate, the harness disables
password authentication only in its path-checked, read-back temporary
`XDG_CONFIG_HOME`; it neither reads nor types a host password. After the
monitor's double-inactive baseline, the resident item returns only to Active
with no popup or Recent replay. These tests do not lock the developer's
desktop. Once authenticated, `Lock()` and `GetActive()` are sent to KWin's
unique owner rather than resolving the well-known locker name again.

Per-app opt-in sound requests Qt's default platform beep for newly arriving
notifications admitted by mute, Do Not Disturb, quiet hours, and lock privacy.
The Settings1 quiet-hours window filters low and normal notifications at
arrival; it has no timer and never changes the separate manual Do Not Disturb
setting.

The following remain unqualified or unimplemented:

- screenshot-based visual baselines and full accessibility-tree/screen-reader
  behavior;
- seat-/active-window-based multi-output placement and per-output histories;
  semantic-primary transfer is implemented, while the S3 dual-output live
  rerun remains the compositor-level acceptance gate;
- selectable sound themes, external notification inhibition, timer-driven
  changes to manual Do Not Disturb, safe image/icon loading, and physical
  audibility qualification;
- persistent notification history and live session-bus activation interaction;
- physical-seat and real-desktop lock interaction, multi-seat/session switching,
  alternative-locker support, suspend/resume qualification, and a separately
  authenticated, data-minimized lock-screen presenter;
- activation-token acquisition, portal routing, inline reply, and vendor
  extensions.

These limits are deliberate status statements, not final product behavior.
