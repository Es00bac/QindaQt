# Compositor control protocol 1.1

`org.qindaqt.Compositor1` is QindaQt's experimental compositor inventory and
development-transaction boundary. Its complete method and signal surface is
declared in `compositor/dbus/org.qindaqt.Compositor1.xml`; a parity test keeps
that descriptor, deployment metadata, and the live capability set aligned.

## Address, encoding, and control mode

| Property | Value |
| --- | --- |
| Bus name | `org.qindaqt.Compositor` |
| Object path | `/org/qindaqt/Compositor` |
| Interface | `org.qindaqt.Compositor1` |
| Protocol | Major 1, minor 1 |
| Payload | UTF-8 JSON carried in D-Bus byte arrays (`ay`) |
| Revisions | Unsigned decimal JSON strings, never JSON numbers |

The plugin registers on the current user session bus. There is no caller
authentication. Consequently, production sessions advertise
`controlMode: "read-only"` and reject every external mutator with
`control-disabled`. The launcher enables `controlMode: "development-test"`
only when an explicitly supplied test scenario also creates the private
development-control marker. Inherited markers are cleared first.

This deployment gate is not an authorization mechanism. Production hybrid
interaction executes as process-local compositor policy and does not enable the
public mutation methods.

The process-local Hybrid topology and this protocol's per-container bridge are
separate authorities. Compositor1 remains a compatibility, diagnostic, and
isolated-development surface; it is not the transport used by pointer or
keyboard docking.

## Runtime methods

| Method | Input | Current result |
| --- | --- | --- |
| `Capabilities` | None | Protocol, KWin ABI, methods, events, operations, limits, control mode, and optional Hybrid diagnostics |
| `Windows` | None | Full inventory only for development/test sessions and the shell panel owner; any other D-Bus caller gets only the focused window as `{applicationId, active}` ([ADR-0452](../adr/0452-restrict-the-compositor-window-inventory-to-the-shell.md)). Schema-2 normal-window inventory plus the current shell-action epoch/revision fence, UUID, title, application ID, current/requested frames, minimized/active/task/switcher state, absolute stack index, container owner, server-decoration flag, and live decoration class |
| `Outputs` | None | One generation of ordered outputs with stable identity, logical geometry, mode, priority, and display metadata |
| `InputCapabilities` | None | Schema-1 sanitized device inventory and observer properties |
| `ShellVisibilitySnapshot` | None | One revisioned, atomic output/window/scope generation for shell panel visibility policy |
| `DevelopmentShellSurfaces` | None | Development-only compositor-owned allowlisted notification/dock layer-surface evidence, or a production pre-inspection rejection |
| `Containers` | None | Observable bridge and process-local Hybrid container IDs, actual decimal-string revisions, and explicit authority |
| `DockWindows` | Two window IDs, orientation, position, ratio | Atomically creates and tiles one bridge-owned two-member container at revision 1 |
| `ReleaseContainer` | Container ID | Restores and terminates one bridge-owned container |
| `Snapshot` | Container ID | Current schema-versioned bridge or Hybrid snapshot, authority, and revision, or rejection |
| `Submit` | Request JSON byte array | Bridge transaction committed, rejected, or conflict reply JSON |
| `InjectTestInput` | Schema-1 event-batch JSON byte array | Development-only normal-chain injection, or a production pre-parse rejection |
| `AddVirtualOutputForTest` | Name, logical width/height, scale | Virtual-backend-only bounded test output creation, or a pre-parse rejection |
| `RemoveVirtualOutputForTest` | Name | Removes only a virtual output created by this plugin instance, or rejects |
| `ReinitializeCompositingForTest` | None | Development-only queued KWin scene reinitialization, or a production pre-runtime rejection |

`DockWindows` currently accepts two live, distinct, independently owned
windows. Orientation is `horizontal` or `vertical`; position is `first` or
`second`; ratio is finite and strictly between zero and one. It creates a
single-leaf model only as synchronous unpublished staging, submits the split,
and unregisters staging on every failure. A successful reply has
`status: "docked"`, revision `"1"`, the generated IDs, and the complete
snapshot. No external call can observe or retain a singleton container.

`InputCapabilities` never exports key text, native scan codes, serials, pointer
addresses, or an input-event stream. Runtime device IDs last only for the
adapter lifetime. `observerActive` reports spy installation and
`consumesEvents` is always false; the KWin spy API observes before filters and
cannot implement docking consumption. Those fields describe only the inventory
spy. They do not describe the separate process-local Hybrid input filter, which
consumes events only after it acquires an exact QindaQt gesture grab.

Output transforms use these protocol strings: `normal`, `rotate-90`,
`rotate-180`, `rotate-270`, `flip-x`, `flip-x-90`, `flip-x-180`, and
`flip-x-270`. `refreshRateMilliHz` is a JSON integer.

`Outputs` returns `status`, schema version 1, decimal-string
`outputGeneration`, and an `outputs` array. Each entry retains the 1.0 fields
`name`, `geometry`, `scale`, `refreshRateMilliHz`, `transform`, and `internal`,
and 1.1 additively supplies `uuid`, unconstrained unsigned 32-bit `priority`,
`physicalSizeMm`, `manufacturer`, and `model`. `0x0` physical size means KWin
does not know it; it is not a measurement. 1.2 additively supplies `modeSize`
(current mode, untransformed pixels), `modes` (at most 128 advertised
`{width, height, refreshRateMilliHz, preferred}` entries, unique by size and
refresh, always including the current mode), and `replicationSource` (the
connector name of the output this one mirrors, or empty). A mirror reports its
source's geometry and a KWin-fitted scale, so only `modeSize` names its real
mode. A `replicationSource` naming itself or a connector outside the sample
rejects the whole sample
([ADR-0274](../adr/0274-display1-reads-mirroring-and-modes-from-the-compositor-inventory.md)). Ordering is KWin's semantic
`Workspace::outputOrder`, including its stable order for equal priorities.
Names must be unique and nonempty; nonempty UUIDs must also be unique.
Output names share the shell wire's 512-UTF-16-unit identifier bound. UUID and
manufacturer text are at most 128 UTF-8 bytes, model text at most 256, and
physical dimensions are non-negative and at most 10,000 mm per axis. Control,
format, embedded-null, and malformed-surrogate text rejects the whole sample.

The first accepted projection has generation `"1"`. One generation advances
only when the complete canonical ordered projection changes, never once per
KWin signal. Malformed, ambiguous, empty, or over-limit candidates are rejected
atomically and retain the previous response and generation. The inventory uses
the shell visibility wire bounds of 64 outputs and scale `(0, 16]` so its
projection cannot exceed what `ShellVisibilitySnapshot` represents.

`Windows` schema 2 adds `epoch`, decimal-string `revision`, and
`generationAvailable`. These name the currently retained
`ShellVisibilitySnapshot` generation and are the fence supplied with a shell
action targeting a UUID from that read. The two inventories are not one atomic
payload: a caller rereads after invalidation, and the action endpoint both
compares the generation and resolves the live UUID again before dispatch.

For each window, `geometry` is KWin's current acknowledged frame.
`targetGeometry` is QindaQt's committed planned frame for a container member,
or KWin's most recent requested bounding frame for an independent window. They
may differ while a Wayland configure is pending, particularly for an inactive
minimized page whose client resumes only when that page activates. Planned
frames update atomically with ownership and are removed on detach, release,
close, or rollback; neither field is silently substituted for the other.
`serverDecorated` reports whether KWin attached a server decoration, and
`decorationClass` is the live decoration instance's Qt meta-object class (empty
when no server decoration exists). These fields distinguish a mapped
`QindaDecoration` from artifact discovery or `qindaqt/kwinrc` selection alone.
`fullscreen` reports KWin's current Window::isFullScreen() state and is
invalidated with the rest of the window inventory when that state changes.
`active`, `skipTaskbar`, and `skipSwitcher` expose KWin's current presentation
policy. `stackIndex` is the window's absolute zero-based index in
`Workspace::stackingOrder()`, ordered bottom to top, or `-1` if a managed
window is momentarily absent from that list. Window activation, stacking,
captions, and either skip flag invalidate `Windows` through `WindowsChanged()`,
which is rate-limited (see Runtime signals).

## Shell visibility snapshot

`ShellVisibilitySnapshot` is a separate read-only inventory for panel hiding.
It samples user windows, workspace, and activity against one immutable accepted
`Outputs` generation; clients must not combine the independent `Windows` read
with it. A successful payload has this schema:

```json
{
  "status": "ok",
  "schemaVersion": 1,
  "epoch": "3d975df8-3ee6-4cc5-bf64-3d46cab972d0",
  "revision": "7",
  "outputGeneration": "12",
  "scope": {"workspaceId": "workspace-1", "activityId": "activity-1"},
  "outputs": [
    {"id": "DP-1", "geometry": {"x": 0, "y": 0, "width": 1920, "height": 1080}, "scale": 1.0}
  ],
  "windows": [
    {
      "id": "6bbdbb45-18d7-4f32-a850-0ca467706f62",
      "outputId": "DP-1",
      "frameGeometry": {"x": 40, "y": 60, "width": 900, "height": 700},
      "workspaceIds": ["workspace-1"],
      "onAllWorkspaces": false,
      "activityIds": [],
      "active": true,
      "maximized": false,
      "fullscreen": false,
      "minimized": false,
      "hidden": false
    }
  ]
}
```

Output IDs are KWin stable output names. Window IDs are KWin internal UUIDs,
workspace IDs are stable virtual-desktop IDs, and an empty `activityIds` array
means all activities. `onAllWorkspaces: true` requires an empty `workspaceIds`
array. When Activities is unavailable, `scope.activityId` is the canonical
KWin null UUID `00000000-0000-0000-0000-000000000000`, never empty, and
every window's `activityIds` remains empty. Workspace scope and memberships
continue to use their ordinary IDs. Hybrid context commands that request an
activity mutation return an explicit unavailable error; they never rely on
KWin's no-op setter as a successful fallback. See
[ADR-0309](../adr/0309-build-qindaqt-without-plasma-activities.md).

Output geometry is KWin's exact integral desktop-logical geometry, matching the
Qt screen boundary. Fractional window frames are conservatively aligned
outward (floor origin, ceil far edge), so a subpixel overlap cannot disappear.
Schema 1 is bounded to 4 MiB, 64 outputs, 4,096 windows, 256 workspace or
activity memberships per window, 512 UTF-16 code units per identifier, and
output scales in `(0, 16]`. A non-finite, overflowing, malformed, duplicate,
over-limit, or internally inconsistent admitted value rejects the complete
candidate; the compositor retains the prior valid generation and emits no
invalidation. Transient window conditions degrade only their window instead
([ADR-0384](../adr/0384-degrade-the-visibility-snapshot-per-window-and-rescue-stranded-windows.md)):
a window outside its assigned output, or naming an output the generation lacks,
is published on the output its frame overlaps most; a window overlapping no
output, or one KWin momentarily cannot describe, is omitted until it is back;
and a window active while minimized or hidden is published with
`active: false`. Every published generation is therefore valid for the strict
consumer.

Visibility admission deliberately differs from Hybrid topology admission.
Ordinary managed normal, dialog, and utility windows participate, including
eligible transients. Desktop, dock/layer-shell, splash, tooltip, menu, popup,
internal, deleted, and unmanaged surfaces do not. `hidden` combines KWin's
ordinary hidden state and Show Desktop hiding; `minimized` remains separate.
`maximized` means both native axes or QindaQt whole-container maximize, not
quick-tiled or partially maximized. Current publishers also include optional
boolean `fullscreen`, sampled from KWin's independent fullscreen state. It is
an additive schema-1 field: older clients ignore it, and current clients
accept an older publisher that omits it. A present non-boolean value rejects
the snapshot. See [ADR-0239](../adr/0239-publish-fullscreen-in-shell-visibility.md).

The first valid generation has revision `"1"`; zero is never a successful
revision. Revision advances exactly once when canonical state changes and is
unchanged for reordered/equivalent input. `epoch` is a fresh UUID for each
plugin/service instance. Clients bind `(unique D-Bus owner, epoch, revision)`
and reject replies from an older owner or epoch, because revision restarts with
the compositor. Before any valid generation, the method returns
`status: "unavailable"`, schema 1, the current epoch, revision `"0"`, and a
stable failure object; that reply is not policy input.

`ShellVisibilityChanged()` is a coalesced no-argument invalidation hint.
Clients mark their cache dirty and reread the complete snapshot; they never
reconstruct state from signal order.

The production shell binds the invalidation and method call to the current
unique D-Bus owner rather than the replaceable well-known name. It accepts only
one coherent `(owner, epoch, revision)` lineage, uses fixed-leading debounce
with one in-flight read, and switches to all-visible panel policy on service
loss, unavailable/malformed data, timeout, revision regression/collision, or
exact Qt-output mismatch. Forward gaps are accepted because every payload is a
complete generation and invalidations may coalesce. Recovery requires a later
complete valid generation; no partial inventory is retained as policy input.

## Authenticated production shell actions

Production window mutation is a separate interface, not a `Compositor1`
capability:

| Property | Value |
| --- | --- |
| Bus name | `org.qindaqt.Compositor` |
| Object path | `/org/qindaqt/CompositorShell` |
| Interface | `org.qindaqt.CompositorShell1` |
| Descriptor | `compositor/dbus/org.qindaqt.CompositorShell1.xml` |

`ActivateWindow`, `MinimizeWindow`, `UnminimizeWindow`, `CloseWindow`, and
`RaiseWindow` each take `(windowId, epoch, revision)` as D-Bus strings and
return compact UTF-8 JSON in `ay`. The UUID must come from `Windows`; the epoch
and canonical nonzero decimal revision must be the displayed source's action
generation: `ShellVisibilitySnapshot` (also exposed by `Windows` schema 2) for
general clients, or the atomic `TaskListSnapshot` fence for Task List intents.
Entry lengths are at most 64 UTF-16 code units for `windowId`, 128 for `epoch`,
and 20 for `revision`. Authenticated, bounded requests receive replies that echo
the request and use exactly `admitted`, `stale`, `unknown-window`,
`unauthorized`, or `control-disabled`.

At entry the controller reads only the three constant-time string lengths. It
then authenticates the call from its D-Bus message before scanning, parsing,
normalizing, or reflecting any field. The bus daemon's
`GetConnectionCredentials` PID for the caller's unique name must equal the sole
positive Wayland-client PID owning all currently committed layer-shell surfaces
with exact scope `dock`. Missing panels, conflicting panel owners, invalid
credentials, or dispatch-policy failure deny the request with a fixed compact
reply that omits `windowId`, `epoch`, and `revision`. A successful PID join is
rate-admitted, the recorded entry limits are enforced, and only then are the
revision, generation, and UUID interpreted. An oversized authenticated request
also receives a fixed echo-free `request-fields-too-large` rejection. Any local
process can reach the session bus, but bus access or a matching UID alone grants
nothing. This does not protect a compromised shell or a process that can
successfully impersonate the shell's committed dock client; the complete threat
model is [ADR-0061](../adr/0061-authenticate-shell-window-actions-by-panel-owner.md).

Independent targets use KWin's normal activate/minimize/restore/raise/request-
close paths. A UUID currently owned by Hybrid instead enters its existing
active-page, whole-group minimize, close-confirmation, and verified stacking
policy; no method mutates one member around that policy. Admission is bounded
to 32 calls per unique caller per one-second rate window. The server does not
queue or replay calls.

The public `shell_window_actions_client` binds the well-known name to its exact
unique owner, serializes to one request in flight, and matches action, UUID,
owner, epoch, and revision on reply. Timeout, owner change, transport failure,
or malformed/mismatched reply is an uncertain outcome and is never retried. An
owner change withdraws availability for the old owner before completion, and a
late reply from that unique owner cannot settle or replay the request against
its replacement.
Task-list and launcher composition must retain the generation displayed with
each intent and may update UI only from a later reconciled compositor snapshot.
None of this changes `Compositor1`: its unauthenticated production mutators
remain `control-disabled`.

### Active-window identity snapshot

The same authenticated object exposes `ActiveWindowIdentity() -> ay` and the
no-argument `ActiveWindowIdentityChanged` signal. Authentication happens before
the producer reads active-window state. After a successful read, KWin sends the
invalidation only to that exact shell unique owner; no focus or process fact is
broadcast. Panel-owner loss triggers one final directed invalidation and revokes
the binding. The shell client rereads over the same exact-owner transport and
withdraws its prior value while the read is pending.

The signal is a scriptable Qt meta-object member and is exported alongside the
scriptable methods, so live `org.freedesktop.DBus.Introspectable` output matches
the immutable descriptor. The endpoint deliberately never emits that Qt signal:
normal Qt D-Bus signal export would broadcast it. It instead sends the same
declared wire member as a targeted message to the authenticated owner. The
private-KWin contract row compares the live method/signal sets with the checked-
in XML; parsing the XML alone is not parity evidence.

An available schema-1 response is a complete compact JSON object:

```json
{
  "status": "ok",
  "schemaVersion": 1,
  "epoch": "compositor-service-epoch",
  "revision": "17",
  "actionRevision": "42",
  "activeWindow": {
    "windowId": "72bfa847-6e42-48d7-9303-334e6c6a8bd3",
    "processId": "8241",
    "appMenuWindowId": 4194309,
    "appMenuServiceName": "org.example.Editor",
    "appMenuObjectPath": "/org/example/Editor/Menu"
  }
}
```

`revision` is the identity/focus generation and strictly advances whenever the
published active UUID, identity facts, appmenu announcement, or associated
window-action fence changes. `epoch` is the same service epoch used by
`Windows`; `(epoch, actionRevision)` is the exact visibility/action generation
sampled with the facts. Consumers accept forward revision gaps but reject epoch
changes without reset, revision regression, and changed bytes at an equal
revision. Both compositor publication and shell decoding apply
`ShellWindowGeneration::isValid()` to the `(epoch, actionRevision)` fence;
whitespace-padded, empty, oversized, zero-revision, or otherwise invalid action
generations make identity unavailable rather than current truth.

`activeWindow` is `null` when no admitted ordinary window is active. Admission
is the shell-visibility rule, so `null` also covers KWin holding activation on
a fully transparent window such as xwaylandvideobridge's
([ADR-0442](../adr/0442-leave-fully-transparent-windows-out-of-shell-visibility.md)).
Otherwise `windowId` is its KWin UUID. `processId` is a positive decimal string or
`null`: native Wayland uses the client connection's kernel credentials, while
XWayland uses KWin's XRes `LOCAL_CLIENT_PID` result for the X client id.
`appMenuWindowId` is that exact nonzero X11 client window id for XWayland and is
`null` for native Wayland; the KDE Wayland appmenu protocol identifies its menu
by the paired service/path instead of inventing a registrar number. The service
and object path are both strings or both `null`, reflecting a valid pair
already announced through the KDE appmenu protocol or the corresponding
`_KDE_NET_WM_APPMENU_SERVICE_NAME` and
`_KDE_NET_WM_APPMENU_OBJECT_PATH` properties. The only compatibility projection
is Sloom Studio's packaged native-Wayland exporter: if no KDE address exists
and KWin identifies the focused app as Sloom Studio, it projects
`org.signalloom.PanelMenu` with `/org/signalloom/menus/active`. A normal or
partial KDE announcement blocks that fallback, and the shell separately proves
the endpoint's current unique owner has the active window PID. No value is
inferred from the AppMenu registrar.

Before the first valid publication or after a sampling defect, `status` is
`unavailable` with retained `epoch`/`revision` and a typed `failure`; no facts
are usable. An unauthenticated caller receives a fixed compact `unauthorized`
object with no epoch, revisions, UUID, PID, menu id, or appmenu address. Field
and payload limits are enforced before publication or acceptance. The complete
trust decision and registrar limitation are [ADR-0063](../adr/0063-project-authenticated-active-window-identity.md).

### Atomic task-list snapshot

`CompositorShell1` also exposes `TaskListSnapshot() -> ay` and the no-argument
`TaskListSnapshotChanged` invalidation. This is the production Task List's only
fact source. It does not combine the independent `Compositor1.Windows`,
`Outputs`, `ShellVisibilitySnapshot`, or `Containers` inventories.

The panel-owner PID join runs before the producer samples any KWin object. An
unauthenticated caller receives one fixed compact `unauthorized` schema-1
object containing only `status`, `schemaVersion`, and a fixed failure; it has no
epoch, revision, counts, UUIDs, titles, scope, or lineage. Once a caller has
successfully read, KWin targets invalidations only to that exact unique owner.
The declared scriptable Qt signal exists for descriptor/introspection parity
but is never normally broadcast. A panel-owner edge revokes a caller that no
longer authenticates before any further hint is sent.

A successful payload is one complete immutable generation:

```json
{
  "status": "ok",
  "schemaVersion": 1,
  "epoch": "compositor-service-epoch",
  "revision": "23",
  "actionRevision": "42",
  "outputs": [{"id": "DP-1"}],
  "workspaces": [{"id": "workspace-1"}],
  "containers": [
    {"id": "group-1", "revision": "9", "authority": "hybrid-process"}
  ],
  "windows": [
    {
      "id": "72bfa847-6e42-48d7-9303-334e6c6a8bd3",
      "applicationId": "org.qindaqt.TextEditor",
      "applicationName": "Text Editor",
      "title": "Notes",
      "role": "container-primary",
      "windowType": "normal",
      "ownerRole": "application",
      "active": true,
      "minimized": false,
      "maximized": false,
      "fullscreen": false,
      "demandsAttention": false,
      "outputId": "DP-1",
      "workspaceIds": ["workspace-1"],
      "onAllWorkspaces": false,
      "containerId": "group-1"
    }
  ]
}
```

Every managed topology-admitted normal window appears exactly once. IDs are
KWin internal UUIDs. Application ID is the desktop-file identity, falling back
to resource class; application name is the bounded live resource-class label,
falling back to that ID. `role` is exactly `standalone`, `container-primary`,
or `container-member`; `windowType` is exactly `normal` or `non-normal`
(dialogs, utility, splash, and other non-normal managed toplevels are
published with their real type); `ownerRole` is exactly `application` or
`bound-shell` (a window owned by the authenticated panel-owning shell client,
such as its popups). Consumers must reject payloads missing either key. The
shell's task list excludes every `non-normal` and every `bound-shell` window
(see [Task list source model](../shell/task-list.md)). A standalone has an empty
`containerId`. Each container has exactly one primary and at least one member,
and its lineage authority is `control-bridge` or `hybrid-process`.

Output IDs and workspace IDs must occur in the same payload's referenced
inventories. `onAllWorkspaces: true` requires an empty `workspaceIds`; false
requires at least one known workspace. At most one window is active and an
active window cannot be minimized. Maximize reflects native two-axis or whole-
container maximize. Demand-attention and fullscreen are independent current
KWin state.

The payload is limited to 4 MiB, 4,096 windows, 2,048 containers, 64 outputs,
64 workspaces, 64 workspace references per window, and 512 UTF-16 units for
each text field. Empty required fields, control/format/null characters,
malformed surrogate pairs, duplicates, unknown references, incomplete
container membership, invalid flags, or an over-limit collection rejects the
whole candidate. The previous accepted generation remains current; there is no
selective pruning.

The task-fact epoch is the compositor service epoch. `revision` is positive and
advances once only when the canonical complete task generation changes.
`(epoch, actionRevision)` is the shell-action generation sampled during the
same synchronous pass. Before the first coherent sample or after a dependency
failure the response is `unavailable` with retained epoch/revision and a typed
failure. The shell binds `(unique owner, epoch, revision, bytes)`, accepts
forward gaps, rejects epoch changes without an owner reset, regressions, and
changed bytes at an equal revision, and re-degrades on unavailable/malformed
data. `TaskListSnapshotChanged` is coalesced; clients reread rather than derive
facts from signal order. See
[ADR-0073](../adr/0073-publish-atomic-authenticated-task-facts.md).

The producer samples at most once per 250 ms with a trailing flush, and only
when a source changed; the hint is sent only when the published bytes changed,
so it too arrives at most four times a second. `TaskListSnapshot` answers from
the cached, already encoded generation and never re-samples KWin. The caller's
PID is looked up once per unique bus name (500 ms timeout) and cached until
`NameOwnerChanged` reports that connection gone. The action generation is the
last *published* `ShellVisibilitySnapshot` revision, so a rejected visibility
sample no longer makes the facts unavailable or every action stale. See
[ADR-0383](../adr/0383-coalesce-compositor-change-signals-and-repaint-titles-in-the-title-band.md)
and
[ADR-0384](../adr/0384-degrade-the-visibility-snapshot-per-window-and-rescue-stranded-windows.md).

## Development qualification-surface evidence

`DevelopmentShellSurfaces` is a read-only qualification seam, not a supported
desktop or automation API. It is absent from the shell's production behavior
and returns `control-disabled` before inspecting KWin state unless the launcher
has admitted an explicit isolated development scenario. The compositor filters
the result to QindaQt's exact `notification-popup`, `notification-center`, and
production `dock` qualification scopes; it never inventories unrelated user
surfaces. Notification Live consumes only its two notification roles, while the
contained whole-desktop row consumes only `dock`.

Each returned record pairs a live KWin window with its exported, committed
layer-shell protocol object by their shared Wayland surface. The plugin never
depends on KWin's unexported internal layer-window class. It reports the client PID, scope,
committed/mapped/active/focus-acceptance state, layer, anchors, margins,
exclusive zone, desired size, KWin frame geometry, and current plus desired
output names. A live driver must reject duplicate notification roles. Every
consumed dock record must carry a canonical positive decimal-string PID equal
to the separately authenticated current production-shell PID; a missing,
malformed, foreign, or stale replacement identity fails the whole-desktop row.
The center must be active when its keyboard traversal is sampled; the popup
must remain inactive so an incoming notification cannot steal focus.

The production shell's complementary `org.qindaqt.ShellDevelopment1` snapshot
is described in [Notification presentation](../shell/notification-presentation.md).
Its schema-1 document also carries a required `tokens` object: `ready: true`,
QST revision `1`, a canonical positive generation string, the non-empty source
theme ID, and the concrete lowercase `backgroundBase` color. Desktop boot
readiness rejects a missing, malformed, zero-generation, or unready value, so
visual capture cannot conceal an unpublished shell token facade.
The same document carries required `taskList` evidence with exact fields
`phase`, `generation`, and `windowCount`. Contained boot accepts only phase
`ready`, a canonical positive generation, and an integer count of at least one;
missing, additional, zero, empty, or mistyped values fail readiness before
capture.
Both halves are admitted only on a private bus after the shell authenticates
the exact compositor PID and verifies `controlMode: "development-test"` plus
enabled mutations. [ADR-0020](../adr/0020-authenticate-private-live-evidence.md)
retains the exact two-role Notification Live boundary;
[ADR-0026](../adr/0026-contain-virtual-desktop-qualification.md) adds only the
production-dock qualification consumer.

## Development input seam

`Capabilities.developmentInput` always describes the fixed input schema with
`enabled`, `available`, `schemaVersion`, `maxEvents`,
`maxLogicalCoordinateMagnitude`, `maxRelativeDeltaMagnitude`,
`maxAxisDeltaMagnitude`, `deviceId`, and `eventTypes`. Only an explicit isolated development scenario can make `enabled`
true. That session constructs the `qindaqt-development-input` keyboard/pointer
device and adds it to KWin's normal input redirection; events pass through the
same observer, consuming filter, and Hybrid controller as admitted seat input.

The input request contains exactly `schemaVersion` and a nonempty `events`
array. It is limited to 256 KiB and 64 events. Each event must have exactly one
of these shapes:

```json
{"type":"pointer-absolute","x":640.0,"y":350.0}
{"type":"pointer-relative","dx":18.0,"dy":0.0}
{"type":"key","key":"left-meta","pressed":true}
{"type":"key","key":"left-alt","pressed":true}
{"type":"key","key":"left-shift","pressed":true}
{"type":"key","key":"f1","pressed":true}
{"type":"key","key":"f11","pressed":true}
{"type":"key","key":"c","pressed":true}
{"type":"key","key":"n","pressed":true}
{"type":"key","key":"tab","pressed":true}
{"type":"key","key":"escape","pressed":true}
{"type":"key","key":"space","pressed":true}
{"type":"key","key":"up","pressed":true}
{"type":"key","key":"down","pressed":true}
{"type":"key","key":"left","pressed":true}
{"type":"key","key":"right","pressed":true}
{"type":"key","key":"enter","pressed":true}
{"type":"key","key":"v","pressed":true}
{"type":"button","button":"left","pressed":true}
{"type":"pointer-axis","axis":"vertical","delta":-15.0}
```

Absolute coordinates must be finite logical values between -1,000,000 and
1,000,000. Relative deltas must be finite logical values between -10,000 and
10,000. Axis deltas (`vertical` or `horizontal`) must be finite, non-zero
logical values between -1,000 and 1,000; they follow libinput's convention, so
a negative vertical delta turns the wheel away from the user, and one 15-unit
notch is emitted as one 120-unit v120 step from a wheel source, never inverted
(natural scrolling is a seat setting). They exist so the iconified-window rows
([ADR-0203](../adr/0203-an-ordinary-window-rolls-up-to-its-icon.md)) can roll
windows up and down through KWin's ordinary axis pipeline. Relative input exists to qualify KWin's native pointer-lock and
relative-pointer path inside the isolated compositor; it uses the same delta
for accelerated and unaccelerated device values.
The complete key allowlist is left Meta, left Alt, left Shift, F1, F11, C,
N, Tab, Escape, Space, Up, Down, Left, Right, Enter, and V. Left Alt plus Tab
qualifies ordinary window switching when that KWin action is registered. F11
is likewise available to an isolated profile that registers a fullscreen
shortcut, but the allowlist does not install or imply an Alt+F11 binding. A
real native client can always make its own fullscreen request through the
Wayland window protocol; the grouped-fullscreen qualifier uses that client
boundary so it does not depend on a profile shortcut. F1/C/V cover the bounded
shell and client probe paths that need those real keyboard events. The
notification live-session rows need the remaining non-text keys to exercise
the production global shortcut, focus traversal, activation, dismissal, and
lock-screen user-activity paths without host input; the arrow keys additionally
drive the Hybrid keyboard-geometry modes and the exact-modifier docking
preview.
No other key, button, pointer shape, text, delay, or device selector is accepted.
Success returns `status: "injected"`, the event count, and the fixed device ID.
Held keys and buttons are released before the device is removed.

In production, the injector object does not exist and `InjectTestInput` returns
`control-disabled` before inspecting payload size, JSON syntax, or schema. The
method therefore discloses no parse oracle and is not a production automation
surface.

## Development virtual-output seam

The typed output methods exist in the D-Bus descriptor for compatibility but
are advertised in `Capabilities.methods` with a `developmentOutput` bounds
object only when all three construction facts hold: the launcher supplied an
explicit test scenario, enabled development control, and selected its exact
KWin virtual backend. The launcher clears inherited backend proof first. This
marker is construction metadata in a private test workflow, not caller
authentication.

Names are 1–128 ASCII bytes, begin with an alphanumeric byte, and thereafter
use only alphanumerics, `-`, `_`, or `.`. Width and height are logical extents:
width is 320–16,384, height is 200–16,384, and scale is finite in `[1, 3]`.
The virtual backend derives the pixel mode from logical size times scale. At
most eight plugin-owned outputs and 32 total backend outputs are admitted.
Creation rejects both the requested name and KWin's `Virtual-<requested>`
connector spelling if either is already present.

The adapter records the requested name to the exact borrowed output pointer
returned synchronously by KWin. Removal never searches by connector name and
cannot remove a pre-existing output. Backend failure retains ownership and the
previous public inventory generation. Plugin teardown unpublishes D-Bus, then
synchronously removes only still-live owned pointers. In production and every
non-virtual development session, valid and malformed calls both return the
same `control-disabled` response before string/number validation or backend
inspection.

## Development compositor-restart seam

`ReinitializeCompositingForTest` exists solely to qualify scene-resource
lifetime in an isolated scenario session. It takes no arguments. When
`controlMode` is `development-test` and the KWin compositor callback is
available, it schedules `KWin::Compositor::reinitialize()` for the next
event-loop turn and returns:

```json
{"status":"scheduled"}
```

Scheduling after the method returns prevents the blocking D-Bus reply from
racing the synchronous scene teardown it requested. If the development
callback is unavailable, the reply is `status: "rejected"` with failure code
`compositor-reinitialize-unavailable`. The caller must observe KWin's complete
inactive-to-active transition and then verify the restored scene state;
`scheduled` proves admission only.

Production checks the control gate before consulting compositor state and
returns `control-disabled`. It therefore exposes neither an availability oracle
nor a remotely callable scene restart. Like `InjectTestInput`, this is a
deterministic nested-test seam, not a supported automation API.

## Hybrid diagnostics

When the process-local runtime is constructed, `Capabilities` includes a
`hybrid` object:

| Field | Encoding | Meaning |
| --- | --- | --- |
| `ready` | JSON boolean | Runtime initialization succeeded and shutdown has not begun |
| `inputFilterInstalled` | JSON boolean | The consuming KWin filter is installed; it does not mean a grab is active |
| `shortcutRegistered` | JSON boolean | KGlobalAccel accepted all 13 Hybrid semantic actions in this session |
| `topologyRevision` | Unsigned decimal JSON string | Session-wide process-local revision, including lifecycle commands |
| `containerCount` | JSON integer | Number of process-local Hybrid containers |
| `chromeOverlayCount` | JSON integer | Number of reconciled per-container chrome records; the legacy field name does not imply a native overlay window or prove scene attachment |
| `visibleChromeOverlayCount` | JSON integer | Reconciled chrome records whose scene presentation is currently visible; this alone does not prove a live stacking anchor |
| `anchoredChromeSceneItemCount` | JSON integer | Reconciled scene items attached to a live member `WindowItem`, whether visible or intentionally hidden |
| `visibleAnchoredChromeSceneItemCount` | JSON integer | Published items that are visible and attached to a live member `WindowItem` |
| `quarantinedContainerCount` | JSON integer | Containers whose chrome and input are persistently suppressed after context adoption and release both failed; ordinary reconciliation cannot clear this state |
| `publishedGroupStackingCount` | JSON integer | Containers with a currently verified contiguous active-member stack block and scene anchor; a failed synchronization or raise removes the affected publication before hiding chrome |
| `lastGroupStackingFailure` | JSON string | Most recent group-stack synchronization or raise failure since the last successful complete stack synchronization; empty after a successful synchronization |
| `iconifiedWindowCount` | JSON integer | Independent windows currently rolled up to their icon chips ([ADR-0203](../adr/0203-an-ordinary-window-rolls-up-to-its-icon.md)) |
| `visibleIconChipCount` | JSON integer | Chips whose scene item is visible and attached to a live `WindowItem` (a minimized iconified window shows none) |
| `iconifiedWindows` | JSON array | One object per iconified window: `windowId`, `chipFrame` and `restoreFrame` (`x`, `y`, `width`, `height` in global logical pixels), and `chipVisible` |
| `titleReveal` | JSON object | The auto-hidden maximized title bar currently dropped over its content ([ADR-0463](../adr/0463-auto-hide-maximized-title-bars.md)). `kind` is `"window"`, `"container"` or empty when nothing is presented; then `id` (the window or container), `progress` (0 to 1), the bar's `x`, `y`, `width`, `height` in global logical pixels, and `sceneItemVisible`. A window bar also reports `titleHeight`, `imageWidth`, `imageHeight` and `paintedInkFraction`, the share of sampled pixels in the bar's rows the decoration painted non-transparent |

This object is an operational snapshot taken synchronously with
`Capabilities`; it emits no dedicated change signal and does not expose
constraints or restore-state values. Counts describe live publication state,
not cumulative telemetry. Its global revision is the same revision reported
for every currently published Hybrid container.

Every `Containers` entry contains `id`, `revision`, and `authority`. The older
per-container transaction bridge reports `authority: "control-bridge"` and its
own container revision. Process-local groups report
`authority: "hybrid-process"` and the actual session topology revision, never a
fabricated zero, plus three naming and state fields
([ADR-0163](../adr/0163-generated-container-names-for-the-rolled-up-badge.md)):

| Field | Meaning |
| --- | --- |
| `name` | The user's rename override. Empty when the container has never been renamed. |
| `displayName` | The container's title as every surface paints it: the override, else the default "Container" ([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md)). Never empty. |
| `shaded` | Whether the container is currently rolled up. |

`displayName` is a pure read; the generated `Container N` numbering it once
reported was retired by ADR-0281.
These fields exist so a live session can be asked whether a rename actually
took effect, which was previously unobservable from outside the compositor. `Snapshot` routes by authority and returns `status: "ok"`, the
protocol, container ID, matching revision and authority, and the schema-1 model
under `snapshot`. These reads do not make `Submit`, `DockWindows`, or
`ReleaseContainer` Hybrid mutators.

## Runtime signals

- `ContainerCommitted(ay eventJson)` follows one successful D-Bus-bridge
  transaction; process-local Hybrid commits do not emit it;
- `WindowsChanged()` covers manageable-window membership, captions, frames,
  minimized/active/task/switcher state, stacking order, and ownership. It is
  broadcast at most once per 250 ms with a trailing flush after the last
  change ([ADR-0383](../adr/0383-coalesce-compositor-change-signals-and-repaint-titles-in-the-title-band.md));
  a change after a quiet period is still announced at the end of its event-loop
  turn;
- `OutputsChanged()` follows one newly accepted output inventory generation;
- `InputCapabilitiesChanged()` follows input-device inventory/lifecycle
  changes; and
- `ShellVisibilityChanged()` coalesces relevant output, admitted-window,
  workspace, activity, and Hybrid group-maximize changes.

All five signals are declared in XML and advertised by
`Capabilities.events`. Inventory signals are invalidation hints: clients read
the corresponding snapshot again rather than reconstructing state from signal
order.

## Submit transaction

A request has this shape:

```json
{
  "protocol": {"major": 1, "minor": 1},
  "transactionId": "caller-unique-id",
  "containerId": "container-id",
  "expectedRevision": "1",
  "operations": [{"type": "activate-page", "pageId": "page-id"}]
}
```

`transactionId`, `containerId`, and `operations` must be non-empty.
`expectedRevision` is a decimal string so every `quint64` remains exact. Major
versions must match; a caller minor newer than 1 is rejected. Unknown operation
fields are rejected rather than ignored.

| Operation | Required fields |
| --- | --- |
| `add-page` | `pageId`, `leafNodeId`, `windowId` |
| `activate-page` | `pageId` |
| `move-page` | `pageId`, non-negative integer `destinationIndex` |
| `split-window` | `targetWindowId`, `newWindowId`, `newLeafNodeId`, `splitNodeId`, `orientation`, finite `ratio`, `position` |
| `set-split-ratio` | `splitNodeId`, numeric `ratio` |
| `swap-windows` | `firstWindowId`, `secondWindowId` |
| `detach-window` | `windowId` |

The request limits advertised by `Capabilities.limits` are 256 KiB of JSON,
128 operations, and 256 characters for every identifier. The core
[window-container invariants](../architecture/window-containers.md) supply the
final structural and ratio validation.

## Commit and failure semantics

Operations apply to a candidate copy. An invalid operation reports its
zero-based `operationIndex`; no scene transition is prepared. A stale revision
returns `status: "conflict"`, code `revision-conflict`, and the current
revision. Unsupported protocol, malformed/oversized input, unknown containers,
exhausted revisions, nested transactions, and scene preparation or commit
failures return `status: "rejected"` with a stable code and message.

The scene adapter preflights live KWin objects, stages geometry, minimized
state, restore frames, and ownership, and reverses applied state if commit or
finalization fails. Only then does the bridge replace the model, increment its
revision once, and emit one event. Removing a member that would leave a
singleton also detaches the survivor in that same transaction. The committed
empty snapshot is the terminal event and the bridge immediately removes the
container.

The production public API does not mutate outputs, workspaces, focus,
maximize/fullscreen state, decorations, pointer/keyboard grabs, or compositor
scene lifetime. The isolated development methods are the explicit exceptions
for bounded input injection and queued compositor reinitialization. The
process-local Hybrid runtime owns a subset of group policies without expanding
Compositor1; output configuration remains a Platform-services boundary. See
[Compositor and session integration](../architecture/compositor-session.md)
for exact runtime evidence and remaining limits.

Wayland pointer locking, relative motion, and pointer confinement remain owned
by the embedded KWin Wayland server's native pointer-constraints interfaces.
QindaQt does not proxy or reimplement those protocols; qualification of a game
client belongs in the nested Wayland client matrix and must observe KWin's
native lock/unlock and confinement lifecycle.
