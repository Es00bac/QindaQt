# QindaQt Settings — Audio route

## October 29 recovery fixes

Device, stream and virtual-device focus registration treats a delegate's
not-yet-created or retiring action as absent. It publishes only real items or
null, including while application streams disappear and return. This prevents
the repeated `Cannot assign [undefined] to QQuickItem*` errors observed on qinda.
The focused stream-routing page test cycles row removal and recreation while
checking the first/last enabled focus targets and rejecting those warnings.

The [display writer](../architecture/display-writer.md#asynchronous-and-owner-fencing)
owns a separate Settings-wide freeze: its blocking Wayland read could stall the
GUI while any page, including Audio, was open. Audio1 can remain running during
that failure. Source fixes and installed package adoption are distinct gates.

## 2026-09-19 source diagnosis

Inspection of base `01e919f6` found the earlier drag repair covers ordinary
device and stream rows but not the mixing console. `AudioConsoleSection`
still gives QVariantLists directly to both card Repeaters, so a console
snapshot replaces the held card. `AudioConsoleFader` also imperatively
assigns `livePosition` after binding it to the published position and never
restores that binding. The console still disables all its controls using
the client's global busy flag.

Every Settings console dispatch returns an AudioClient request id, but none
records it. `handleOperationCompleted` only recognizes device/stream ids,
so failed console changes, including an overlapping request answered Busy,
are silently dropped. The correction must retain the console cards, coalesce
the fader's latest gesture while a request is in flight, resume authoritative
position binding, and track console completions through the existing feedback
path. This diagnosis was recorded before edits. The coordinated production
build and existing `qindaqt.settings-audio-model` and
`qindaqt.settings-audio-page` rows subsequently passed. A held console fader
through live authoritative snapshots and refused console-operation feedback
remain focused session checks; those behaviors are not fully covered by the
existing rows.

The candidate applies that correction to both console card Repeaters and
tracks all console operations, including racks, pins, presets, recording and
VBAN, through the existing error/uncertainty feedback. The console fader keeps
the latest gesture position on a 40 ms dispatch cadence, waits while the
public client has a request outstanding, and discards the pending gesture
when its control becomes unavailable. Its binding resumes when the pointer
and request are free. Tab and accessible increase/decrease actions reach the
same fader. As with the existing count-based device rows, this is a bounded
delegate-lifetime repair; arbitrary same-count replacement of console ids
is not a stable-id item-model guarantee.

`qindaqt-settings --page audio` is the first-party audio settings surface. It
is a modular Settings Center route composed exclusively through the public
Audio1 client boundary. The route observes bounded device and stream truth and
offers only the actions that the current authoritative snapshot admits. The
composition follows [ADR-0048](../adr/0048-settings-center-navigation-and-route-ownership.md);
the Audio1 wire contract is in the [Audio1 reference](../reference/audio1-v2.md)
and the [Audio service architecture](../architecture/audio-service.md) owns the
resident service boundary.

## Audio tabs and manual peers

Changes to inventory or status height leave the viewport at its current
position within the available range. Moving focus to a control in the form
reveals it, and choosing a tab starts that tab at the top.

The outer Audio page has three QindaTK tabs: **Devices** contains physical
and virtual device rows plus application streams; **Mixer** contains the
QindaTK console; **Other computers** contains manual network audio setup.
The route keeps the console instantiated when switching tabs, so ongoing
meters and control state survive navigation. The selected tab supplies the
host's first and last focus targets. At 420×320, the tab strip uses its
compact type scale and the shared form viewport scrolls focused fields into
view; Left/Right switch tabs with keyboard focus on the tab strip.

Other computers projects only physical output nodes and public mixer buses
from the current Audio1 snapshot. The sender form saves a destination host,
UDP port, stream name, and bus. The receiver form requires an exact source
IPv4, physical speaker, port, and stream name. A save leaves the stream
disabled; Enable is a distinct action. Enabled/active readback and errors
come only from Audio1, not from local QML guesses. The page explains
open-LAN UDP and that a local active route is not proof of remote audibility.
The public typed [Audio1 schema-12 contract](../reference/audio1-v12.md),
[stream guide](../reference/audio-vban-streams.md), and
[ADR-0246](../adr/0246-configure-manual-audio-peers-through-audio1.md)
own the cross-process behavior.

### Connect two computers with codes

On the receiving computer, choose a listed local address in **Connect with a
code** and select **Copy this address**. Give that address to the sending
computer. There, save a **Send to a computer** stream with its mixer bus,
the copied destination address, a name, and a port. Then choose that saved send
stream and one of the sending computer's listed local addresses.
If the other computer reaches it through a different network or VPN, enter that
IPv4 address instead. Use **Refresh addresses** after changing networks. Select **Make connection code**, then **Copy code**. A generated code stays available across harmless audio refreshes, but a changed or removed saved send stream or a replaced Audio1 service revokes it; make a new code after either change.

On the second computer, paste the code and select **Review connection**. Check
the sender address, name, and port, choose the exact physical speakers to use,
and acknowledge the trusted-network warning. Select **Save receive
permission**. Wait for the disabled stream to appear, then select **Enable**
on its row. To send audio back, save a send stream on the second computer and
repeat the code flow in the opposite direction. The original manual fields
remain available.

A code is configuration text, not a security key or permission. VBAN audio is
open local-network UDP without encryption or sender authentication; use this
only on a trusted network. The receiver admits one exact sender IPv4 address
and never substitutes another speaker if the selected output disappears.
A local **active** label proves the selected local graph links, not that the
other computer received packets or that speakers played audibly. Both
computers need Audio1 schema 12 for this setup. The Settings-only transfer
format and its validation are recorded in
[ADR-0252](../adr/0252-transfer-manual-stereo-peers-with-connection-code.md).

## Compact Devices tab and latency offsets

[ADR-0362](../adr/0362-present-audio-devices-with-two-lines-and-disclosed-details.md)
supersedes ADR-0288's three-line device presentation while preserving its public
latency mechanism and persistence.

The Devices tab uses QindaTK's small controls (`Tk.Button`, `Tk.Switch`,
`Tk.Slider`, `Tk.NumberField`, `Tk.SectionHeader`) under the page's
`QindaQtTheme` bridge. Common device controls occupy two short lines: name,
state and **Set default**; then the volume slider, **Mute** and **Details**.
**Details** reveals the reported latency offset, **Reset** and **Channels**;
**Channels** opens the individual channel faders. A stream row keeps its name, direction and target on
one line with **Mute**, and its device chooser beside its caption. Section
descriptions stay as accessible descriptions of the section headers. A healthy
service shows only **Ready** beside the heading; the state card appears for
loading, limited, stale and unavailable truth. Existing object and accessible
names are preserved; keyboard traversal includes Details before its expanded
controls. The heading and status live in `AudioStatusHeader.qml`.

Every device whose node reports a latency offset shows it in whole
milliseconds (`AudioLatencyControl.qml`). The field is bounded numeric entry:
the device's settable range from Audio1 schema 13, step 5 ms (Shift ×10), no
free text. A device that reports no offset shows no field or reset at all —
absent, never 0 ms — and a read-only offset is displayed without clamping.
The model (`setDeviceLatencyOffset`) converts to nanoseconds and admits with
the same `latencyOffsetAdmitted` rule the client and service use. It keeps the
dispatched target on screen until a snapshot reports it; rapid edits keep one
queued successor behind an in-flight request; a refusal returns the row to the
device's value; and a device that never reports the value returns to its own
after 3 s with a notice. Reset sends 0 ms, which Audio1 remembers like any
other value ([ADR-0288](../adr/0288-per-device-latency-offsets-and-a-compact-audio-page.md)).

## Truth shown by the route

The Devices tab presents the current public snapshot in three groups:

| Group | Public truth | Interaction |
| --- | --- | --- |
| Output devices | Bounded name/description, default badge, volume, mute | Set default when admitted; volume and mute per device |
| Input devices | Bounded name/description, default badge, volume, mute | Set default when admitted; volume and mute per device |
| Application streams | Application and media name, direction, confirmed target, volume, mute | Choose a live output for playback or input for recording when MoveStream is admitted; volume and mute per stream |

The default output and input names are shown beside the inventory. The route
model retains the exact owner, epoch, and revision for lineage gating and
focused diagnostics; the ordinary page does not render the broker's technical
owner identifier. Empty states distinguish no observed devices or streams from
loading, service unavailability, retained stale truth, and a failed or
uncertain operation. The route never exposes PipeWire object paths,
WirePlumber properties, raw diagnostics, or per-channel level detail; unknown
volumes are labeled as unknown rather than drawn as a handle position.

Audio1 exposes a bounded stream inventory, so per-stream volume, mute, and
device routing are presented from the public protocol surface. Each stream's
device chooser lists only live outputs for playback or live inputs for
recording. The selected name and serial come from the last accepted Audio1
snapshot; a click never optimistically changes the displayed device. A move
is offered only when the snapshot advertises `MoveStream`, that stream has
`canMove`, and an alternative compatible device is present. The route
re-resolves both serials into exact current handles before calling the public
client. A successful operation reply leaves the chooser pending until an
accepted same-owner/epoch snapshot published after dispatch, at or above the
result's observed revision, confirms the selected target. AudioClient starts
the readback fetch before delivering its queued completion, so the route also
accepts a qualifying snapshot that arrived just before that callback. A refusal, missing device, owner replacement, or readback mismatch keeps
the prior authoritative selection and provides feedback. Failures are retained
per application stream and shown beside that stream's chooser; a successful
move on another stream cannot erase them. The page error summarizes multiple
failed moves, while a deliberate retry retires only the retried stream's
previous failure. A wheel over the chooser scrolls the compact
Devices page; route changes require an intentional click or keyboard choice.
The independent volume-wheel controls retain their own detent behavior.

## Owner, lineage, and operation lifecycle

One process-lifetime route model projects one public `AudioClient`:

- Loading has no authoritative inventory and offers only retry.
- Ready inventory is tied to the exact public owner, epoch, and revision.
- A degraded snapshot retains inventory, is labeled limited, and remains
  action-admitted because the public client dispatch preflight admits exactly
  that truth.
- Retained truth after a failed refresh is labeled stale; the client's own
  200 ms recovery refetch continues independently.
- Public-owner loss clears inventory immediately. Replacement truth appears
  only after the new exact owner publishes an accepted snapshot; a late reply
  from a retired owner cannot repopulate or complete the route.

Displayed action availability and dispatch admission are one predicate,
derived from the same public snapshot facts the client's dispatch preflight
consumes: retained snapshot presence, the snapshot's own availability, the
capability bit, and the per-target can-set flags. An enabled control can
therefore never be locally refused, and a disabled one is never dispatched.
Serials presented to QML are re-resolved against the current snapshot before
every dispatch, so a vanished or epoch-replaced target is refused locally
instead of being sent as a stale handle.

Pending state is per target, not a single page-wide flag (mirrors
[ADR-0191](../adr/0191-a-control-survives-reprojection.md) in the shell audio
applet, which named the same bug in the applet's own layer first): while one
row's request is in flight, availability keeps reading true for every row,
including that row's own, and a `pending` field on the row is presentation
only, never a gate. A second *volume* gesture for the same device or
stream replaces one bounded latest target instead of sending a concurrent
write. The model waits for the first write to succeed and for a newer
accepted snapshot received after the successful completion, in the same
owner/epoch and at or above the result's observed revision, before dispatching
that latest target. A refusal, uncertain result, lost target/capability, or owner/epoch
replacement discards it without replay. Other same-target intents remain
fenced while pending ("Another audio change is still in progress."); a
dispatch for a *different* target is accepted, even though the client's own
transport still serializes at the wire (a genuinely overlapping request there
resolves as `OperationStatus::Busy`/"the audio service is busy", surfaced the
same way a real refusal is, never silently dropped and never blocking the
row that dispatched it). An earlier version of this route kept one shared
pending intent and folded the client's own single-operation fence into the
availability predicate above, which disabled every row on the page for the
duration of any one row's request — the exact defect the applet's ADR-0191
diagnosed, here at the model layer instead of the QML Repeater layer.

Retry performs one bounded stop/start rediscovery of the public client; the
public client exposes no on-demand refetch because discovery and invalidation
are automatic. A successful operation reply triggers the client's own
authoritative refetch; the route never optimistically edits inventory.
Timeout, owner or authority replacement, or another uncertain result stays
visible and is never automatically replayed.

`AudioDeviceSection.qml` and `AudioStreamSection.qml` bind their `Repeater`s
by row *count*, not the row list itself (same fix as the applet's
ADR-0191): each delegate reads `root.deviceRows[index] ?? null` (or
`streamRows`) rather than taking the list as `Repeater.model` directly. A
`Repeater` given a `QVariantList` recreates every delegate whenever that list
is reassigned, and the model reassigns it on every reprojection — including
the one a row's own dispatch triggers — which destroys the very `Slider` a
drag is holding. Every field the delegate reads from a possibly-null
`modelData` uses optional chaining (`?.`/`??`); a device disappearing from
the middle of the list shifts indices below it, so a held slider can
momentarily dispatch to the device that took its index — a known limitation
shared with the applet, not fixed here (the real fix is a
`QAbstractListModel`).

## Composition and authority boundary

The closed Settings route registry maps only the canonical `audio` id (sixth
built-in route, Ctrl+6) to the compiled Audio component. Unknown and
path-like startup values exit before the Audio transport or model is
constructed. `qindaqt-settings` owns one public Audio transport, client, and
route model on the session bus for its process lifetime; only the QObject
route projection crosses into QML.

Neither QML nor the route model imports private Audio service headers,
WirePlumber or PipeWire headers, or Qt D-Bus. The resident boundary remains
the sole platform adapter and policy authority.

## Responsive interaction and accessibility

The page uses QST-1 semantic roles through QindaQt.Controls and QindaTK's small
controls. At compact
sizes the same ordered content remains vertically scrollable. Page Up/Page
Down and Ctrl+Home/Ctrl+End move through it, and changing keyboard focus
reveals the focused control. The page nominates the first enabled, admitted
control in traversal order — set-default, volume, mute, then Details and its
expanded latency/channel controls within each row;
output rows before input rows before stream rows — as the Settings host entry
target, recomputed whenever the projection changes. Details only becomes the
host's action target when it reveals an admitted edit; read-only device
details remain reachable through ordinary Tab traversal. A control the
snapshot disabled (for example a default output with `canSetVolume == false`)
is never targeted while another admitted action exists. When no admitted
control exists the page falls back to Retry, then the route surface itself.
Closing Settings remains a single window-level action; the page does not add a
second Close button. Forward and reverse Tab stay within the route and use the
route surface when no admitted domain action is available.

Device and stream rows expose accessible names, descriptions, and current
state. Sliders announce the target and the known percent level; switches
announce the target they mute; the set-default action names the device and
kind it would make default. Stale, degraded, unavailable, pending, and error
notices use truthful visible text rather than color alone. A volume slider
dispatches on every move, pointer drag included — not release-only — and a
pressed slider owns its displayed value (a `Binding { when: !pressed }`, not
a plain reactive property), so a reprojection mid-drag, including the one the
row's own dispatch triggers, cannot pull the handle out from under the
pointer. The slider binds to `volumeDisplayPercent`: the latest admitted
transient target while a write/readback is outstanding, then authoritative
truth. `volumePercent` and the visible percent label always report the service
snapshot. Keyboard, drag, and wheel changes share this same bounded intent
path; completion alone never confirms a write. Wheel adjustment uses one 1%
step per 120 angle units or 40 trackpad pixels;
sub-detent motion accumulates on one row, and multiple detents keep their
magnitude. Zero, horizontal-dominant, modified, disabled, and outward-at-bound
wheel events do not change volume. An enabled control at its bound leaves the
vertical event to the page scroller. A wheel burst replaces one queued
latest target per serial while the first write is in flight. A post-completion
snapshot at or above the result's observed revision confirms each accepted
write before the next leaves the model; external or
refused authoritative truth replaces the local handle. If a successful reply
never produces a newer snapshot, the transient display expires after a bounded
wait instead of parking on an unconfirmed value.

The console's rotary knobs use one-fortieth of their range per detent and
vertical faders use 0.02 of their position. They share the same angle/pixel
accumulation and admission rules. Fader bursts coalesce behind an in-flight
authority request; a knob returns to authoritative truth on an echo or after
a bounded wait if no echo arrives.

## The console grid

The console is built on QindaTK (`import QindaTK as Tk`, with the
`QindaTK.QindaQt` bridge feeding the desktop's QST-1 tokens into the toolkit
theme), per [ADR-0227](../adr/0227-the-audio-console-on-qindatk.md) and in the
shape of the reference console documented in
[the Voicemeeter Potato parity target](../reference/voicemeeter-potato-parity.md).

Every console card — input strip and output bus alike — is 140 px wide and is
built from the same six bands, in the same order, at the same heights:

| Band | Height | Strip | Bus |
| --- | --- | --- | --- |
| Name | 18 px | label, and whether the strip is hardware or virtual | label, and whether the bus is physical or virtual |
| Assignment | 24 px | the capture device the strip follows | the output device the bus drives |
| Control | 62 px | pan dial beside the mono/solo/mute lamps | channel-mode lamps plus mono/mute |
| Routing | 40 px | one send lamp per bus, physical above virtual | (slot kept) |
| Desk | 150 px | meter and fader with its printed dB scale | meter and fader with its printed dB scale |
| Actions | 18 px | `Rack` | `Record`, `Rack` |

**A band that does not apply to a card keeps its slot rather than collapsing.**
A virtual strip has nothing to assign and a virtual bus has no rack or channel
mode, so those controls are emptied in place. This is the rule the whole grid
rests on: before it, a virtual strip hid the device picker a hardware strip
carried and lifted its entire desk band above its neighbours, and buses put
their picker at the bottom while strips put it at the top, so no two cards in
a row showed their faders over the same pixels. A console is read across, and
a ragged grid is a misread level. `qindaqt.settings-audio-console-page`'s
`consoleCardsShareOneGrid` fails if the two files drift apart.

The desk band's fader is driven by position and converted through the model's
gain law — the printed scale ticks, the numbered labels and the readout all
call the model's own `faderPositionForGain` / `gainForFaderPosition`, so the
number, the scale and the slot cannot disagree, and no second dB mapping lives
in QML (ADR-0171). The meter reads the projection's `consoleLevels` channel,
published per strip and bus as `{peakDb, rmsDb, known}` many times a second;
an unknown reading renders as an empty, dimmed meter, never a fabricated one.
Meters are leased ([ADR-0394](../adr/0394-lease-the-audio-meter-stream-and-back-off-snapshot-retries.md)):
the `Levels` stream is subscribed only while a console meter is on screen. Each
`AudioConsoleMeter` holds one lease on `AudioSettingsModel` (`retainMeters()` and
`releaseMeters()`, part of the route's closed invokable surface and dispatching
no operation) while it is visible in a shown, non-minimized window, and gives it
back when it is hidden, when its tab or route leaves, when its window hides or
minimizes, when its owner changes and when it is destroyed; the model gives back
whatever it still holds when it is destroyed. A Settings window on the Devices or
Peers tab, on another route, hidden or minimized therefore receives no meter
frame. `consoleMetersHoldALeaseOnlyWhileVisible` proves the sequence on the
production page: no lease on the default Devices tab, one per meter on the
Console tab, none after leaving the tab, after the route hides and after the
window hides, and none left behind when the page is destroyed.
The fader, the rotary knob and the desk lamp pad are local controls marked
`AGENT-NOTE: belongs in QindaTK` — the toolkit's slider is horizontal-only,
it has no rotary control, and nothing in it has lamp semantics yet.

Cards flow left to right and wrap onto as many rows as the window is wide;
there is deliberately no horizontal scroller anywhere in this surface.

The strip's routing bank prints one lamp per bus with the physical buses in
the row above the virtual ones — the A-row-over-B-row the reference console
prints — and toggling a lamp keeps the send's dialled gain rather than
resetting it. The strip face also carries the pan dial (ADR-0177 balance,
reading L/C/R), which the projection published before the rebuild but no
surface exposed.

## Verification and stopping point

Focused selection:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error --parallel 1 \
  -R '^qindaqt\.settings-audio-(model|model-adversarial|latency|latency-page|page|stream-routing|stream-routing-page|boundary|boundary-poison)$'
```

- the model row proves bounded projection, exact lineage, capability and
  can-set admission, one-shot set-default/volume/mute dispatch for devices
  and streams, and bounded failures;
- the adversarial row proves owner loss and replacement, epoch fencing of
  pending operations and old serials, ignored foreign and late completions,
  retained stale truth, and retry rediscovery without replay;
- the page row proves accessible controls, action wiring including slider
  release and switch toggles, stale/owner-loss fail-closed presentation,
  compact focus reveal, and keyboard cycling — including the negative
  control where a valid snapshot leaves the default output with no admitted
  control and host entry must fall through to the first admitted action
  elsewhere, and safe focus fallback when Retry is visible and hidden; and
- `qindaqt.settings-audio-wheel` sends real offscreen wheel events through
  the production page: angle/pixel and multi-detent accumulation, horizontal
  and zero admission, disabled/bound behavior, page-scroll pass-through,
  console knob/fader dispatch, plus real AudioClient transport-backed device
  and stream pending bursts, pre-success unrelated revision versus post-success
  observed-revision flush, refusal/uncertainty and authority-loss no-replay,
  and authoritative readback restoration; and
- the Settings Center navigation row additionally proves Ctrl+6 selection,
  the Audio route tab's accessible name/role, and Tab entry plus Escape
  return in both the wide (720×520) and compact (440×360) host layouts.
- `qindaqt.settings-audio-latency` proves the schema-13 projection (absent
  stays absent), millisecond-to-nanosecond dispatch, shared admission, the
  held target until readback, one queued successor, and fallback on refusal;
- `qindaqt.settings-audio-latency-page` (with `QT_FATAL_WARNINGS=1`) proves the
  field's SpinBox role and device name, bounded steps and clamped typing,
  Reset, the absent and read-only cases, **Mute → Details → field** Tab order
  with arrow stepping, collapse focus, and the compact row pitch (at most
  64 logical pixels per device row);
- the stream-routing model and offscreen page rows prove direction-matched
  choices, exact-handle dispatch, pending/readback truth, refusal, removal,
  owner replacement, keyboard selection, and compact wheel scrolling;
- the boundary and poison rows reject private service, WirePlumber/PipeWire,
  and Qt D-Bus sources, an invokable outside the closed intent surface, text
  entry, or a private service dependency.

The same selector runs in strict Debug and Release builds. Settings Center's
route and installed-package rows additionally prove canonical `--page audio`
startup, complete relocated construction, withheld-module failure, and hostile
route rejection. Tests use the injected fake transport and never touch the
host session bus, PipeWire, or WirePlumber.

This slice does not claim profile or port selection, sample-rate
configuration, a shell applet (owned separately), physical audio hardware
qualification, or session-runtime integration. Stream routing is live Audio1
graph state rather than a persistent application-device rule.

## Recovery presentation

Opening Audio now activates a cold installed service through the public client.
The footer shows only an active change, without service epoch/revision counters.
Failure text explains refreshing devices rather than exposing raw reason codes.

## Compact device layout

The Audio route keeps names, default selection and volume/mute controls visible
in two compact lines. A device-local **Details** action reveals latency offset
and channel controls when the public snapshot reports them. Opening or closing
details changes presentation only. Known read-only offsets remain inspectable;
unknown offsets never acquire a zero value or an editable field.

Details stays open through an ordinary snapshot update for the same device.
A replacement device at the same list index starts collapsed. Closing Details
also closes its individual channel editor and returns focus to Details.
Collapsed channel editors remain uninstantiated. The clipped viewport,
scrollbar, keyboard paging and focus reveal retain access to expanded rows.
The density fixture requires both output faders and the first input fader to
fit together at 420×320 logical pixels, with usable slider heights and positive
device spacing, and repeats at normal and 2× scale. Keyboard tests exercise
Details, latency edits/reset, channel expansion and collapse without inventing
backend writes; existing page/console/wheel/stream-routing regressions remain.
This is presentation only: backend availability, gain law, routing,
persistence and public Audio1 validation are unchanged. Source-only authoring
does not prove the installed Settings surface or hardware controls.

The focused density fixture measures always-visible, enabled controls and waits
for their minimum laid-out height and positive spacing, so an unpolished
zero-size layout cannot satisfy the compactness assertion.

Device volume sliders keep their compact visual track inside a minimum
22-logical-pixel interaction height. Layout retains larger implicit/theme
Touch targets; this local page floor does not alter the shared toolkit density.

## Complete installed QML module

The Audio module installs every file reported by Qt's
`qt_query_qml_module(QML_FILES/QML_FILES_DEPLOY_PATHS)` at its declared
relative deployment path. Generated `qmldir` entries currently retain the
`qml/` directory. The install rule preserves it and includes all console
inputs; a separate flattened file list cannot describe this module.

The immutable R19 package exposed the predecessor defect: compiled module
construction succeeded, but forced disk loading requested
`qml/AudioDeviceSection.qml`, which was absent. Twelve QML files were
flattened into the module root and eleven console files were omitted.
That package and its first failure remain preserved; this source repair
does not qualify or change that artifact.

The focused `qindaqt.settings-audio-installed-qml` fixture stages the real
Audio install rules and the owning public Tokens/Controls dependencies.
It excludes installed QindaQt and source/build Audio import roots. It checks
all 23 generated declarations against the staged paths and source hashes,
loads each component through compiled and disk paths, refuses a missing
module and each individually withheld disk file, and checks restoration.

Representative construction uses the full Audio page with metadata-only
test rows, not a standalone section forced to fill the window. It mirrors
Settings Center's public token/theme/icon bootstrap
(`ensureTokenFacade`, `ThemeLoader`, and `IconRuntime`) before page creation;
the page's `QindaQtTheme` bridge supplies its QindaTK console theme.
The supplied shipped theme/icon data are presentation fixture inputs;
QML itself must come from the staged module. At normal and 2× scale it captures
the Devices and Mixer tabs and requires visible common faders. Undefined
token assignments or script errors fail positive probes. No Audio1 transport,
host bus, device command or gain/persistence policy participates. The missing-module case is a qmldir presence precheck before an engine
import; the individual disk omissions exercise actual QML loading.

Exact source72bf0c28 has independent source63b274 and private-native9c5feb
acceptance. The original-source/new-test control passes compiled normal/2×
construction, then fails causally on a missing declared fallback path.
The repaired strict owning cohort passes7/7 CTests,28 Qt checks and30
installed-module probes, including23 causal file omissions and disk/compiled
restoration. All23 installed QML inputs (11 console) equal source; full-page
normal/2× Devices/Mixer captures have no undefined-token/script diagnostics.
Manager integration7993df5f independently passes the strict four-target
build, the same7/7 CTests,28/0/0/0 Qt summaries and30 probes. Its27-file
staged module is rehashed:23 QML inputs equal source and original qmldir
is restored with no withheld files. These are metadata-row offscreen
staging results. A new immutable signed package and installed/physical
qualification remain separate gates; R19 is still rejected and uninstalled.
