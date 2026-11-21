# Audio service

## October 29 stability repair

The installed r42/r43 desktop packages still contain the earlier Audio1 worker
and client. Their source pins omit the October 21 rack/refusal, meter-lineage
and coordinator-revision repairs below. Source integration alone does not
establish installed repair. Both hosts' services were running without recorded
Audio1 or shell coredumps at this investigation's start.

The virtual-strip recovery resumes the preserved October 21 implementation.
A bound raw sink proxy removed by PipeWire queues recovery outside protocol
dispatch; it is retired before the declaration recreates exactly one sink.
Repeated destruction is spaced by two seconds. A never-bound refused creation
does not retry on graph events, and core teardown cancels pending recovery.
The private-graph regression destroys the sink twice and checks a new serial,
unchanged epoch, one endpoint and a rebound console strip each time.

Internal meter streams are excluded by the current meter streams' bound node
IDs, never by a name prefix. On the installed laptop nine meters occupied the
application stream list, hiding real applications behind the applet's eight-row
limit. Public devices and external streams retain their existing visibility.

Metering, recording and VBAN share a private, allocation-free F32 stereo buffer
view. It validates planes and chunk pointers, honors the modulo offset and
wrapped region, bounds size by mapped capacity and keeps whole stereo frames.
VBAN playback bounds its full-width requested frame count before narrowing.
Recording and VBAN ring overflow retains complete stereo frames, so a dropped
half-frame cannot swap the channels of later audio.
These fix source-confirmed out-of-bounds/null-dereference hazards; no recorded
Audio1 crash was attributed to such a buffer.

The [display writer](display-writer.md#asynchronous-and-owner-fencing) also had
a blocking Wayland notifier inside Settings. A Settings core confirmed the
blocked GUI thread; this can freeze the Audio page independently of Audio1.

## 2026-10-21 rack refusal heap growth

The installed service's anonymous heap grew about 310 kB each time an
ordinary client playback stream appeared and disappeared, with no new
mappings, descriptors or threads. In a private PipeWire graph the growth
needed one condition: a strip rack (ADR-0179) that PipeWire refuses.

Two defects combined. `processingModuleArguments` linked every rack block
as `<block>:Output -> <block>:Input`, but PipeWire's builtin biquads name
their ports `In`/`Out`; only the LADSPA plugins use `Input`/`Output`. Every
strip rack with the equalizer on was refused (`parse_link: unknown input
port eq_low:Input`), so that strip silently stayed unprocessed. The worker
then retried the refused load on every rebuild, and rebuild runs on each
graph event: about three times per client stream for each racked strip.
PipeWire 1.6.8's filter-graph leaks the nodes it has already loaded when it
refuses a graph (`spa/plugins/filter-graph/filter-graph.c` `impl_init`
returns after a `load_graph` failure without `graph_free`), 48–110 kB per
attempt depending on the blocks enabled.

The rack now links each block by its own ports. A refused strip or bus rack
is remembered with its exact arguments (`ModuleRefusals`) and attempted
again only when its declaration changes, when it is withdrawn and declared
again (its device came back), or when the core is replaced. A plugin
installed while the service runs is therefore picked up on the next rack
change or reconnect, not on the next graph event.

Evidence: `qindaqt.audio-wireplumber-rack-churn` runs the real backend and
coordinator against a private graph and churns 40 measured `pw-cat` clients
after 10 warm-up ones. On the old worker both rows grew 624–638 kB per
stream; with the fix, 22–404 B per stream over ten runs, under an 8 kB
bound. One row proves an equalizer rack now loads; the other forces a
refusal with an empty `LADSPA_PATH` and proves it is attempted once.
`qindaqt.audio-module-refusals` pins the retry policy and
`qindaqt.audio-processing` pins the port names. The upstream filter-graph leak
itself remains in PipeWire; one refused declaration now costs it once. The same
churn method then measured the loopback paths, with PipeWire's loopback module
removed from the backend's module path. Refused legacy sends and virtual-bus
loopbacks grew nothing measurable (under 0.5 kB per stream) and logged nothing,
but were retried on every rebuild; an incoming VBAN stream whose UDP port was
busy, or whose route loopback was refused, was retried and logged on every
graph event, about four warnings per client stream. Sends, virtual-bus
loopbacks and VBAN streams now keep the same once-per-declaration memory, and
every refused rack, send or bus loopback is logged once (`Audio1: PipeWire
refused ...`). A VBAN stream that failed to start is tried again when it is
re-enabled or retargeted, or with the next core.
`qindaqt.audio-wireplumber-refusal-churn` proves both: one warning per refused
declaration over 35 client streams (formerly 107 and 194), and exactly one more
after a re-enable. This private-graph evidence does not qualify physical
devices. The live console that showed the leak racks `strip.virtual.1` with
only the equalizer on, its low shelf at about +15 dB; that rack now loads, so
after install the boost is heard for the first time.

## 2026-09-19 endpoint lifetime diagnosis

At base `01e919f6`, send and rack modules register a PipeWire destroy listener
through `watchModule`, but virtual-bus endpoint modules do not. If PipeWire
destroys a bus loopback, `m_endpointModules` retains its dead pointer: later
rebuilds treat the bus as already requested, and shutdown attempts to destroy
the stale pointer again. Endpoint modules need the same exact-pointer destroy
bookkeeping as send and rack modules; their teardown must take the map before
callbacks can erase entries. This source diagnosis precedes the correction
and does not claim a reproduced live-service crash.

The candidate registers virtual-bus loopbacks with the existing destroy
listener and takes the endpoint module map before teardown. A callback removes
an entry only when its stored pointer is the module being destroyed, so a late
destruction cannot remove a replacement with the same name. Raw lingering-sink
proxy recovery remains outside this module-lifetime correction.

The coordinated production build compiled this correction successfully.
The focused Settings Audio model/page checks passed; they do not exercise
PipeWire destroying a virtual-bus module or qualify physical audio hardware.

Audio1 is QindaQt's typed, restart-aware control and observation boundary for
the running PipeWire graph. The session supervisor restarts its user unit at
each desktop session start and waits for a previous Audio1 bus owner to retire.
This handles package upgrades when the systemd user manager persists across
logout and would otherwise retain a process running an older D-Bus ABI. The
wait is bounded; if the prior owner remains, the session logs the failure and
continues so an audio lifecycle fault cannot block the desktop. The unit keeps
its existing D-Bus activation boundary on QindaQt's private session bus
(ADR-0170). The D-Bus-activated `qindaqt-audio-service` owns
`org.qindaqt.Audio1`; upstream WirePlumber remains the policy manager. A
second copy that finds the name held by a live owner reports
`NameAlreadyOwned` and exits 0 so `Restart=on-failure` settles; the owner is
read from the bus because Qt reports RequestName's EXISTS reply without a
D-Bus error (row `qindaqt.audio-service-name-ownership`). Audio1
does not replace WirePlumber policy or install PipeWire configuration.
Its VBAN worker does capture, transport, and receive user-enabled stereo audio
through the graph as described below.

The packaged user unit permits 128 tasks. The live console graph needed 32
threads on qinda-top; the former 16-task limit stalled Audio1 and PipeWire
clients, including System Settings and speech playback.

The exact wire contract is in the [Audio1 reference](../reference/audio1-v2.md).
The Qt/GLib ownership decision is recorded in
[ADR-0014](../adr/0014-confine-wireplumber-to-glib-worker.md); the audio graph
direction is recorded in
[ADR-0123](../adr/0123-voicemeeter-class-audio-graph-on-pipewire.md).

## Console gain repair qualification

The October 8 full source audit found that the legacy worker omitted saved
strip/bus faders and sent linear send amplitudes to a cubic mixer. Configured
operation success confirms console state, not measured DSP. The gain,
actual producer/object admission and scoped loopback load are described in
[ADR-0361](../adr/0361-guard-owned-send-gain-and-producer-lifetime.md).

The production worker now has a guarded send path through the private
`ConsoleSendReconciler`. It resolves each configured strip and bus to their
current source/output or processing endpoints, then creates one initially
muted loopback per matrix cell. The worker's actual connected client ID and
daemon-global serial, fresh module token, both stream roles, serials and local
proxy identities admit a send. Only its pinned playback node receives the
independent strip × send × bus amplitudes, stereo balance and the inverse
cubic mixer conversion. Refused setters retire the module. Retargeting quiets
the old admitted node and waits for deferred module destruction before loading
the replacement, so a deferred unload cannot double a cell.

`QINDAQT_AUDIO_ADMITTED_SENDS` defaults OFF. Release tooling may enable it only
after qualifying exact `=media-video/pipewire-1.6.8-r1::qindaqt` and pinning its
canonical Core/module paths and SHA256 bytes. The running guard checks that
Portage package revision/repository, WirePlumber0.5.15/PipeWire1.6.8, the actual
mapped Core image, the pre-entry module directory and the actual loaded module
mapping. Missing or changed proof refuses the new route. The default build
retains the legacy separate-client route; this source slice installs nothing
and enables no borrowed-Core code on the unchanged host dependency.

Short owning fixtures exercise the actual policy collaborator's gain,
admission, setter refusal, replacement and teardown paths without opening a
graph. A separate fresh private D-Bus Audio1 server/client round trip moves
three injected application streams into their independent virtual strips,
pins two outputs, reads back faders/sends and feeds the declared routes into
that collaborator. Native, Android and Windows application labels are
synthetic test data. They do not qualify those runtimes, actual loopback Props,
PCM, physical devices or a gain-enabled installed session.

Pin operations preserve their admission epoch/revision before synchronous
console publication. The newer snapshot is the observed lineage, so an applied
`SetBusTarget` or `SetStripSource` does not return its own changed revision as
the initiating revision and become `malformed-result` at the public client.
Clients retain the exact initiating-revision fence for handle targets; a
subsequent pin uses the previous operation's confirmed snapshot readback.

The new opt-in private experiment has separate process, graph/lifetime and
synthetic PCM collaborators. It tests actual Props and captured frames, not
only module arguments. The native experiment has not been executed; its
dependency/lifetime and PCM qualification remain separate from the short
graph-free policy and private-bus fixtures.
Ordinary graph validation and normalized device/app controls are unchanged.
The exact package-image diagnostic has a configure-pinned Portage/gpkg receipt,
pre-exec loader environment and actual Core/module mapping proof; missing or
changed proof prevents private startup/load. The required production image
guard and borrowed-Core worker are still not enabled. The source-only recipe
has old/fixed ASan and normal test/release variants, and retains raw failure
logs, package payload comparison and actual lifecycle/PCM gates. The first
actual old ASan cohort failed during compiler sanity initialization; no module
lifetime control ran. Its source-only recipe repair removes the preload
sandbox only in private ASan modes and separates protected admitted inputs
from Portage's independent writable cache. Strict artifact/image admission,
normal signing and production gain status remain unchanged. The repaired
exacte704 helpers passed31 controls/six AST checks. A later original ASan cohort
completed configure/compile and returned51 upstream observations:45OK,
5LeakSanitizer FAIL and1context TIMEOUT, with no image or module control.
Its bounded RCA preserves source-accounting explanations as inference.
A source-only old-specific policy now permits a separately reviewed/granted
diagnostic image after complete failed-suite evidence, with explicit opt-in
and schema2 diagnosticOnly/upstreamTests=failed. Default and all fixed/normal
failed-suite behavior still refuse. Complete raw registry/results/phase/
cleanup/final-input proof and actual post-ENV_UNSET private bus values are
required. The existing failed lab lacks that session-address proof and is not
admitted or resumed. Only the admitted original install/package uses noauto;
no test rerun, .tested fabrication, suppression or production gain is enabled.
The final85 pure controls/21 AST parses passed. The separate Qt-only strict
receipt fixture compiled the test and three actual parsers against Qt Core/Test
and passed 36 checks, with no failure, skip or blacklisting. Its complete-suite
records are synthetic validation data, not actual package/upstream evidence.
Native image/ASan/lifecycle/PCM gates remain uncompiled/unexecuted. See
`tests/services/audio_service/console_gain_experiment/README.md`
and ADR0361 for the exact bounded acceptance matrix.

The declaration packet carries separate stripGainDb and
busGainDb from ConsoleModel through the coordinator, preserving gainDb as the
matrix send value. Its unchanged-operation regression requires strip/bus
faders to republish a backend route; typed rows retain independent stages,
mute/solo/pan and the existing persistence schema. The guarded worker consumes
those fields; the default legacy route still does not apply the new stages.

The implementation is decomposed by responsibility: console_document.cpp
owns the unchanged document codec, audio_console_binding.cpp owns unchanged
default/pin binding policy, and wireplumber_worker_core.cpp owns Core/component
load and teardown. Thread/task lifecycle remains in wireplumber_worker.cpp.
The edited production files remain below the 500-nonblank-line review boundary.
A tiny reconnect callback adapter replaces its former translation-unit-local
task wrapper; actual stop/reconnect gates remain required.
Public console sinks/sources must remain available when only exact owned
internal send streams are excluded. Production integration, public-operation
old/fixed regressions, two-output/bus-processing PCM and installed SDK gates
remain required; physical audio and full console parity are separate.

The prospective package dispatcher has an optional borrowed cooperative
cancellation boundary in its owning process runner and constructor-visible
recipe composition. Signal handlers only latch requests; owned acquisition,
reservation checks, cleanup/reaping and first/secondary-error preservation
remain inside the runner. Separate attempted-build and final-evidence budgets
cover final pin/index/result-write work. An on-disk snapshot cannot claim final
success; post-write terminal evidence and the manager's held successful process
settlement are both required. The pure injected controls launch no fixture
child/send no OS signal and do not qualify package, Core, lifecycle or DSP
behavior. See the owning repository file
`tests/services/audio_service/console_gain_experiment/README.md`
for the lifetime/deadline/publication contract. Original c10 source rejection
and actual failed 51 remain preserved; production gain enablement remains a
separately qualified release boundary.

## Module shape

| Module | Responsibility | Boundary |
| --- | --- | --- |
| `audio_protocol` | Typed values, fixed D-Bus marshalling, limits, and fail-closed validation | Qt Core/DBus only; no transport or platform handles |
| `audio_client` | Exact-owner discovery, snapshot fetching, invalidation coalescing, timeout recovery, and serialized public operations | Depends only on the protocol and Qt Core/DBus |
| `audio_service` | Backend abstraction, operation coordination, resident object/name ownership, process entry point, and WirePlumber adapter | Qt main thread publishes D-Bus; confined GLib worker owns every WirePlumber/GObject handle |

The service object never owns graph policy. The coordinator validates public
requests against its current immutable snapshot before dispatching to the
backend. The production adapter then resolves the same serial in the current
WirePlumber object manager and synchronizes the core after an accepted action.
These two checks prevent a disappeared or replaced object from being mutated
through an earlier snapshot.

## Manual peer audio boundary

Audio1 schema 12 adds typed stream-definition upsert/delete and a
`ManageVbanStreams` capability; [Audio1 schema 12](../reference/audio1-v12.md)
defines the public fields. `VbanStore` owns the atomic JSON document, the
coordinator owns enabled state and publication, and the GLib worker alone owns
UDP threads and PipeWire stream/loopback lifetime. Settings sees bounded
bus/output choices through the public snapshot and sends typed operations; it
never edits the file or graph directly.

An incoming definition grants one exact source IPv4, UDP port, and physical
speaker. The receiver checks the datagram's actual source before decoding.
The worker sends received audio through a dedicated exact-target loopback
with fallback disabled, separate from console mixer routes. A disappeared
speaker withdraws the path. Backend-observed connected links on the selected capture or speaker path
drive `active`. The coordinator gives each continuous backend declaration a
nonzero activation token and accepts link evidence only for that exact
declaration. Retargeting, disabling, or re-enabling mints a new token, so
a delayed report from an old route cannot make a new route active. Network
delivery and acoustic output are not observed.
[ADR-0246](../adr/0246-configure-manual-audio-peers-through-audio1.md)
records the decision and [Audio VBAN streams](../reference/audio-vban-streams.md)
gives the manual setup steps.

## Per-device latency offsets

Schema 13 ([Audio1 schema 13](../reference/audio1-v13.md),
[ADR-0288](../adr/0288-per-device-latency-offsets-and-a-compact-audio-page.md))
publishes each device node's PipeWire `latencyOffsetNsec` and lets a client
set it. Three collaborators split the work:

| Collaborator | Responsibility |
| --- | --- |
| `LatencyStore` | Atomic, bounded `node.name → offset` document owned by Audio1 |
| Coordinator (`audio_latency_operations.cpp`) | Admits `SetLatencyOffset` against the retained snapshot, remembers the value, declares the whole map (`applyLatencyOffsets`) at start and on change |
| Graph worker (`wireplumber_worker_latency.cpp`, `latency_policy`) | Reads `Props`/`PropInfo`, writes declared offsets to present device nodes, reconciles resets |

The worker caches node `Props` (`PARAM_PROPS`) and enumerates each device
node's `PropInfo` once per serial to learn its settable range. It writes a
declared offset only when that range admits it, never resends while its last
write is unechoed, answers a device that resets the value (a Bluetooth route
re-emits its own offset on connect) with at most three writes per declaration,
and never writes a device with nothing declared. A device's `params-changed`
rebuilds the snapshot only when its offset changed. The offset is reported
latency: players and latency-compensating PipeWire modules follow it; plain
console loopbacks do not delay audio because of it.

## Authority and handle lineage

Every public handle is `(epoch, object.serial)`. `object.serial` is PipeWire's
stable object serial, not a transient bound object ID. Bound IDs are used only
inside one GLib worker turn when calling a WirePlumber API.

The service starts with a nonzero random epoch. Within one resident service
owner it strictly increases that epoch when the PipeWire connection is replaced
or the observed `wireplumber.daemon` client serial disappears or changes. All
handles from an earlier epoch are stale.
Pending operations cross that boundary as `Uncertain`; neither the resident
coordinator nor the public client replays them. A D-Bus unique-owner change is
an independent client authority change: the client discards its snapshot,
marks an in-flight mutation uncertain, and fetches from the new exact owner.

Snapshot revisions are monotonic within an epoch. A `Changed(epoch, revision)`
signal carries no graph data and only prompts a fetch. The client subscribes to
the current unique owner rather than the well-known name, rejects late replies,
coalesces invalidations while a fetch is active, and rejects older epochs,
regressing revisions, equal-revision content contradictions, and malformed
snapshots before publication. Meter readings are not part of that content: the
service folds `Levels` into the snapshot it serves without a new revision, so a
same-revision refetch whose only difference is `Strip.level`/`Bus.level` is a
duplicate (ADR-0174's 2026-10-21 addendum). The coordinator owns the public
revision: a console change publishes as a revision of its own that no backend
snapshot carries, so backend values are fenced against the last accepted
backend revision instead, and a graph change after a console change still
publishes, as the next public revision. Until 2026-10-21 the fence compared the
backend's revision with the public one and silently dropped the backend's next
snapshots after every fader move. Public mutation results are always queued
until after the request ID returns; stop cancels undelivered results except for
one queued `client-stopped` uncertainty for a still-dispatched mutation, and
object destruction safely drops that queued delivery. An accepted new epoch
immediately makes any dispatched mutation uncertain; a delayed old-epoch result
cannot restore success and is never replayed.

## WirePlumber integration

One dedicated standard thread creates and owns a private `GMainContext`,
`GMainLoop`, `WpCore`, object manager, plugins, metadata objects, proxies, and
all other GObject references. Qt never receives those pointers. Only bounded
`Snapshot` and `BackendOperationOutcome` value copies cross to the Qt thread by
queued invocation; requests cross in the other direction as copied typed
values. Every adapter run has a fresh generation carried by both value types.
Generations are opaque equality tokens; they are never ordered numerically.
Stop invalidates that generation before joining the worker, and both the adapter
and coordinator drop queued values from stopped or superseded runs. Reusing the
backend advances the public service epoch before the new run can publish.

Core API component loads begin only after PipeWire accepts the private core.
Every component load and operation sync owns a cancellable tracked by the GLib
worker. Stop cancels all such work and keeps the context alive until every
completion callback releases its state, so thread join is both a callback and
resource barrier rather than merely a loop exit.

PipeWire disconnect cleanup is deferred out of the GObject signal turn through
an explicitly owned idle source. That source carries the worker-run token and
cleanup destroys it synchronously; stop therefore cannot leave a latch or stale
reset callback that suppresses or mutates the next run's disconnect handling.

The adapter loads WirePlumber 0.5's public default-nodes and mixer API modules.
It observes nodes, links, clients, and default metadata. It uses:

- `default-nodes-api` for current defaults and configured-default changes;
- `mixer-api` for normalized volume, per-channel volumes, and mute
  reads/writes — channel maps come from the node's `audio.position`, never
  from the mixer dictionary, which can lag the negotiated layout;
- default metadata `target.object` with type `Spa:Id` and a target
  `object.serial` to move an application stream; and
- the `adapter` factory with `support.null-audio-sink` for managed virtual
  devices, and `wp_global_proxy_request_destroy` bounded by the
  `qindaqt.virtual.` node-name prefix for their removal.

Capabilities are explicit. A missing plugin or metadata object degrades or
removes the corresponding capability; the service does not emulate it with
`wpctl`, parse command output, or claim success without the public API. Graph
records are sorted by serial and bounded before crossing the thread or process
boundary. If graph truncation would leave a stream target outside the retained
device set, the target becomes unknown and the snapshot is degraded.

## Availability and operations

Audio1 keeps lifecycle and domain truth typed locally; it does not introduce a
generic property map, Platform1 base class, or shared SDK availability type.
Two accepted service clients must establish common availability fields before
such a shared type is considered.

`SetDefault`, `SetVolume`, `SetMute`, `MoveStream`, `SetChannelVolumes`,
`CreateVirtualDevice`, and `RemoveVirtualDevice` return a typed result. The
service rejects unavailable state, stale/missing handles, incompatible move
targets, channel-count mismatches against the retained layout, non-managed
removal targets, nonfinite or out-of-range volume, unsupported capability,
malformed enum values, and excess concurrency. A timeout, service-owner
replacement, WirePlumber replacement, or PipeWire disconnect makes a dispatched
operation uncertain because completion cannot be proven. Callers must refetch
and show that uncertainty; they must not retry automatically.

Backend operation outcomes are untrusted platform values. The coordinator
accepts only known status values, bounded stable reason-code tokens, safe
bounded diagnostics, and valid lineage. Any malformed field replaces the whole
outcome with the protocol-valid `Failed/backend-malformed` classification; raw
adapter text never reaches D-Bus.

## Activation and hardening

The build installs the executable, D-Bus activation descriptor, introspection
XML, and a systemd user unit. The user unit is D-Bus named, starts after the
normal PipeWire/WirePlumber user services, limits tasks and address families,
uses a private temporary directory/device view, and enables the available
filesystem, kernel, namespace, personality, privilege, and syscall hardening.
It does not start, reconfigure, or supervise upstream audio services.
The executable binds `org.freedesktop.DBus.Local.Disconnected` on the exact
constructing session connection to process exit. It never reconnects stale
in-memory graph/epoch state to a replacement bus; a replacement daemon must
activate a fresh process and epoch.

Diagnostics are short, control-character-sanitized, and contain no raw
properties, paths, process environments, stream data, or secrets. Stable
reason codes are the programmatic error surface.

The unit sets `TimeoutStartSec=20` (systemd's `Type=dbus` default is 90s).
On a session running its own private bus (`SessionBusBootstrap`,
[ADR-0170](../adr/0170-survive-a-private-session-bus-for-dbus-units.md)),
the systemd user manager never observes this unit acquiring `BusName=`, so
every start on such a session waits out the full timeout before D-Bus
activation replaces it with an unmanaged process; 20s bounds that noisy wait
without removing the underlying `Type=dbus`/private-bus mismatch, which is
ADR-0170's decision, not this unit's alone. `main.cpp` maps
`ServiceStartStatus::NameAlreadyOwned` (a live sibling process already owns
`org.qindaqt.Audio1`) to exit 0 with a journal line, distinct from every
other non-`Started` status, which stays a hard failure (exit 1): a live
sibling is not this process's failure, and letting `Restart=on-failure`
retry a start that can only fail the same way again would loop until
`StartLimitBurst` for no reason. **The same `NameAlreadyOwned`-as-failure
gap and the missing `TimeoutStartSec` exist today in `qindaqt-power-service`,
`qindaqt-display-service` (its `main.cpp` is
`src/services/display_runtime/app/main.cpp`), `qindaqt-bluetooth-service`,
`qindaqt-network-service`, and `qindaqt-clipboard-host`** — confirmed by
reading each `main.cpp` and `.service.in`, not fixed here: those modules
have no lease in this wave's audio lane, and fixing five services' start
paths across four other modules is a separate, appropriately-scoped slice.

## Consumer boundary

This slice exports typed C++ protocol and client libraries only. The
[Audio settings route](../apps/audio-settings.md) owns the stable route ID
`audio` and projects the full typed device/stream model through the public
client into a closed Settings Center route; it is implemented and covered by
offscreen model, page, boundary, and Settings Center tests. Physical audio
hardware and nested session interaction remain unqualified. A future shell
applet receives only a narrow default-output facade plus `openAudioSettings()`;
it receives no raw snapshot, handle, graph, D-Bus object, service client, or
provider authority. The shell applet UI is not implemented here.

## Qualification boundary

Focused protocol tests cover exact signatures, round trips, aggregate counts,
ordering, lineage, malformed enums/text/levels, and oversized arrays. Fake
backend/client tests cover model publication, operation validation, stale
handles, exact owner/revision handling, invalidation/refetch, timeout,
replacement, equal-lineage contradictions, queued exactly-once completion,
stopped/superseded backend generations, malformed backend outcomes, and no
replay. A 250-cycle production-backend test against an unreachable private
runtime bounds file-descriptor growth while exercising immediate start/stop and
callback cancellation. A separate scheduler regression forces a disconnect
reset idle to be pending when the higher-priority stop task runs, repeats the
stop/restart/loss sequence twice against private PipeWire processes, and proves
each second loss advances epoch and publishes. Private `dbus-daemon` tests cover
successive owners and executable activation/lifecycle.

The production adapter test launches disposable PipeWire and WirePlumber
processes against a private runtime directory and an invalid private D-Bus
address, creates only null sink/source fixtures, observes graph updates, changes
default/volume/mute, moves a synthetic playback stream, restarts WirePlumber,
and rejects the old handle. It also covers the version 2 slice: a six-position
fixture publishes its channel map and per-channel volumes, `SetChannelVolumes`
changes per-channel levels, `CreateVirtualDevice` publishes a managed virtual
sink with virtual provenance, and `RemoveVirtualDevice` destroys it while
refusing non-managed nodes. It never contacts the user's session bus or host
audio graph.

That evidence does not qualify USB, HDMI, Bluetooth, jack sensing, multichannel
semantics on physical hardware, a physical microphone or speaker,
suspend/resume, hotplug churn, realtime scheduling, memory/CPU budgets, or
either future UI. Those remain hardware and integrated-session gates.

## Consumer-triggered recovery

The Qt client requests D-Bus activation when it starts and after owner loss,
with at most one activation request in flight and a one-second retry interval.
Activation resolves an exact unique owner before any snapshot request; controls
are never replayed. Private activation tests start only the public client, so
they cover a genuinely cold installed service instead of pre-starting it.

## Meter lease and snapshot retry backoff

`Levels` is the one high-rate signal on the session bus: twenty frames a second,
decoded and queued for every subscriber ([ADR-0174](../adr/0174-meters-are-a-stream-not-a-snapshot.md)).
Before the lease every client (the shell, a Settings window parked on another
page, the OBS bridge) installed its match rule when it started and received
every frame whether or not a meter was on screen
([ADR-0394](../adr/0394-lease-the-audio-meter-stream-and-back-off-snapshot-retries.md)).

- **Lease.** `AudioClient::retainLevels()` and `releaseLevels()` are a counted
  lease; `LevelsLease` is the RAII form (movable, not copyable, and the client
  must outlive it). The first lease sets the transport's standing want
  (`AudioTransport::setLevelsSubscribed(true)`), which `QtAudioTransport` applies
  to the current owner by installing the `Levels` match rule, and re-applies to
  every later owner and across `stop()`/`start()`. The last release removes the
  rule, clears every retained reading and emits an empty `levelsChanged` batch,
  the same "metering stopped" signal an upstream stop gives, and a frame already
  queued is dropped on arrival. `Changed` stays subscribed regardless. A release
  with no lease held is ignored.
- **Holders.** A meter holds a lease only while it is visible in a window that
  can show it: the QML meters of the [Settings console](../apps/audio-settings.md)
  and the [tray popup](../shell/audio-applet.md) through their owning model or
  controller, and the OBS console dock through the bridge
  ([OBS bridge](obs-bridge.md)). Read denial grants the shell controller no lease.
- **Retry backoff.** A refused, lost or contradicted snapshot is retried after
  200 ms, doubling to a ceiling of 10 s (`RetryBackoff`, deterministic, no
  jitter). Any coherent snapshot, a new owner or `stop()` resets it. The OBS
  client used to retry every 200 ms for the life of the OBS process.
- **Why the service keeps metering.** Audio1 cannot see the match rules of its
  subscribers, so it cannot know that nobody listens. Stopping its meter tap on
  a guess would silence other clients, and acquiring meters explicitly is a
  public contract change (`AcquireMeters`/`ReleaseMeters`, named under
  ADR-0174's "Revisit when"). That is not made here: until it is, the service
  still produces the frames and the daemon discards them for lack of a
  matching subscriber, which is the cost the lease cannot remove.

Rows: `qindaqt.audio-client-levels` (lease counting, reapplication across owners
and restarts, the idle batch, stale-frame drop, the backoff schedule and its
reset, driven through the retry timer without sleeping),
`qindaqt.audio-qt-transport` (match rule installed and removed on a private
bus), plus the lease rows of the Settings console page, the shell applet
controller and the OBS dock.

## Installed public client header closure

The AudioProtocol production FILE_SET includes audio_console.h, an existing
public dependency of audio_types.h and the console-related service headers.
Installed clients consume that same protocol API; a complete source include
tree cannot substitute for package header delivery.

The owning qindaqt.audio-installed-sdk-closure gate builds the production
AudioProtocol and AudioClient targets in an isolated fixture and stages their
actual CMake FILE_SET installation. A separately configured C++20 consumer
links the staged targets and constructs an inactive AudioClient without
opening a bus or PipeWire connection. It receives no production source include
path. Named poison headers after the stage prevent a missing dependency from
being rescued by a host installation; deleting audio_console.h must fail the
consumer build, and restoring it must rebuild and run successfully. The gate
uses plain cmake --build, preserving the harness's native job policy.

This package/SDK closure evidence does not establish live Audio1 backend
readiness, hardware controls or installed-session behavior. Those remain
separate service and actual delivery gates.


## Read-only graph diagnosis

The manual owning target qindaqt_audio_graph_observer requires an explicit
--observe argument and is never a CTest. It loads only the public mixer and
default-nodes API modules, reads an object manager, then calls the production
graph mapper and strict snapshot validator. It never constructs the backend
or worker, realises console state, captures audio, creates nodes, changes
defaults/levels, or writes metadata. Its client-local mixer scale matches the
service. A bounded settle window provides one observation, not graph stability.

Output includes fixed validator tokens, counts and indexed field-shape
summaries; it omits names, paths, media text and raw properties. Per-row checks
clear default/target references only in disposable diagnostic copies, so the
full snapshot validation remains the authority for graph-wide failures.
Missing API/core readiness is an error, not an empty healthy graph. Run it
only with the operator's selected runtime and a process timeout; it does not
select or start an upstream service. A manual observer does not qualify any
physical control operation.


## Channel projection and rejection diagnostics

The private wireplumber_volume collaborator owns mixer dictionary decoding
and projection. Numeric dictionary keys retain their channel positions,
including missing indices. The negotiated node map bounds the resulting
vector. A larger mixer vector contradicts the node layout, so channel values
become unknown (an empty vector) while aggregate controls remain available.
Publishing only a prefix would incorrectly authorize a partial channel write,
because mixer-api retains unspecified channels. Missing positions within a
non-contradictory map use the aggregate only when that aggregate is known. If a required position
and aggregate are both unknown, the published channel vector is empty.
The mapper never invents zero gain or compacts a later reading into an earlier
channel. Empty maps can retain a complete indexed mixer vector. Aggregate
known/mute/control flags keep their existing meaning.

Both device and stream projections obey the unchanged strict protocol
validator. A malformed backend snapshot still withdraws the entire graph and
makes pending actions uncertain. Its diagnostic now contains only the fixed
validator rejection token prefixed by Backend snapshot rejected; rejected
device names, media text and backend diagnostics are never copied.

The direct owning fixture invokes the production dictionary decoder and
projection, then the strict validator and real coordinator with a fake
backend. Device and stream rows cover contraction, expansion, unknown and
sparse indexed readings, unordered dictionaries and absent maps. The private
PipeWire runtime and latency fixtures validate every observed snapshot, not
only row presence. These gates do not establish physical-device usability.


The later root old-ASan diagnostic also completed51 rows (45OK/5FAIL/1TIMEOUT)
but refused both-private-bus admission: the saved EAPI environment still unset
the session address. Portage ENV_UNSET is incremental, so omitting a positive
name from the task override did not remove its profile entry. The bounded
source repair explicitly negates only both locally constructed bus names,
checks read-only effective Portage expansion before phases, and checks the
three saved EAPI values before/after the test without sourcing shell code.
Every actual Meson row remains subject to the existing strict address gate.
Neither failed lab is resumed or admitted by this source change.
