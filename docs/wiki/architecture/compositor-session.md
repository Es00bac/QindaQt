# Compositor and session integration

The Compositor MVP and Hybrid interaction milestones are **complete**. QindaQt
launches a real KWin Wayland compositor, loads an exact-release native plugin,
owns rootless XWayland, reports output/input state, and commits container model
plus live scene changes atomically. The process-local Hybrid runtime adds live
pointer and native-decoration interaction, member/public state, scene-resident
chrome, lifecycle recovery, context-menu policy, and unload restoration.
Evidence for the two completed milestone boundaries is kept distinct below.

## qindaqt-kwin and the binary ABI

QindaQt runs on **qindaqt-kwin**, its own co-installable fork of KWin
([ADR-0291](../adr/0291-run-on-qindaqt-kwin.md)). The fork keeps KWin's history
and renames everything that reaches the file system, the session bus, a plugin
loader or a QML engine, so a stock KDE Plasma installs beside it and never reads
its files. The source manifest `compositor/upstream/kwin.json` pins one fork
state and the upstream release it descends from:

| Field | Value |
| --- | --- |
| Fork | `qindaqt-kwin` `6.6.6.1`, package `gui-wm/qindaqt-kwin-6.6.6_p1`, hub `qinda:~/git/qindaqt-kwin.git` |
| Fork commit | `55d1f2738723316fae4686468757aef66ce7590b` (tree `c03152f3c6dd86e45f34478740c36470a5e23ebd`) |
| Upstream release/ref | KWin `6.6.6`, `refs/tags/v6.6.6` |
| Upstream tag object | `43cb730ca363b995dfd5f0ceb537e4c37a7bb5ff` |
| Upstream commit | `9bf2235fad10de9048c634e376bf12e56b3023e6` |
| Upstream tree | `88f96f8cde49c51552d82f60fd461b6e8b950685` |
| QindaQt changes | fork commits labelled `qindaqt:`, among them the decoration cutout ([ADR-0277](../adr/0277-theme-choice-and-corner-tab-input.md)) and tablet proximity ([ADR-0287](../adr/0287-pass-tablet-proximity-through-window-decorations.md)); container-wm keeps no patch series |
| CMake | `QindaQtKWin::kwin` and `QindaQtKWinDecoration::KDecoration`, found with version `6.6.6.1 EXACT` |
| Plugin factory ABI/IID | `KWin::PluginFactory`, `org.qindaqt.kwin.PluginFactoryInterface6.6.6.1` |

This is a binary plugin ABI, not a compatibility range. QindaQt must rebuild
and rerun the compositor matrix for every fork release. The manifest records
KWin's Qt minimum as 6.10.0 while QindaQt's baseline is Qt 6.11.

The October 1 development pin includes independently accepted capture-only
authority and deferred scene-source lifetime. Its production build keeps both
test-authorization options off; the separately built native test image is
noninstallable. The source hub and clean working checkout match this pin.
This qualification input does not deliver a new installed fork release; serial,
package, consumer rebuild and complete release gates stay coupled by the
[upgrade procedure](../development/kwin-upgrades.md).

The supported ABI is not a CMake option. Configuration removes the former
cache entry, rejects a conflicting value, verifies the fixed ABI against the
manifest's fork version, and requests `find_package(QindaQtKWin 6.6.6.1 EXACT)`
and `find_package(QindaQtKWinDecoration 6.6.6.1 EXACT)`. With
`QINDAQT_BUILD_KWIN_PLUGIN=ON` (the default), missing exact fork or Qt
DBus/Widgets dependencies are fatal. Only an explicit `OFF` selects a
bridge-only build.

Pin checks are:

```sh
./compositor/tools/verify-kwin-source
./compositor/tools/verify-kwin-source --check-remote
./compositor/tools/verify-kwin-source --verify-archive qindaqt-kwin-6.6.6_p1.tar.gz \
    --checkout ~/work_SPaC3/qindaqt-kwin
```

The verifier also supports `--fetch NEW_DIRECTORY` and `--verify CHECKOUT`; a
checkout must be the pinned fork commit and descend from the upstream commit,
and `--verify-archive` proves the Gentoo source archive holds exactly that tree.

### Names QindaQt uses

container-wm names the fork only through `QindaQt::CompositorNames`
(`src/compositor_names`):

| What | Name |
| --- | --- |
| Program | `qindaqt-kwin` (`--version` prints `kwin 6.6.6.1`) |
| Plugin namespaces | `qindaqt-kwin/plugins` (the compositor plugin), `qindaqt-kwin/decorations` (`org.qindaqt`, the default and fallback decoration) |
| Window switcher | `share/qindaqt-kwin/tabbox/qindaqt`, structure `QindaQtKWin/WindowSwitcher`, QML `org.qindaqt.kwin`, the fork's default layout |
| Config | `$XDG_CONFIG_HOME/qindaqt/kwinrc`, `kwinrulesrc`, `kwinoutputconfig.json`, `kwininputrc`, `kwinxkbrc`; state `$XDG_STATE_HOME/qindaqt/kwinstaterc` |
| D-Bus | `org.qindaqt.KWin` at `/org/qindaqt/KWin` (`.VirtualDesktopManager`, `.InputDevice*`, `.NightLight`, …) |
| Native privileged identities | ScreenShot2, EIS, TabletModeManager and VirtualKeyboard use only `org.qindaqt.KWin*` interfaces and `/org/qindaqt/KWin` paths; the KDE service alias and legacy Scripting exports are removed ([ADR-0340](../adr/0340-use-native-privileged-compositor-identities.md)) |
| Privileged clients | `X-QindaQt-KWin-DBus-Restricted-Interfaces`, `X-QindaQt-KWin-Wayland-Interfaces`; KDE keys do not grant access |

Both privileged-client fields use XDG desktop-entry list decoding from the
selected service's desktop-file path, including trailing delimiters and escaped
separators. The private locker and capture launchers share that decoder with
desktop-ID, executable and process-based interface lookup. Generic KService
`QStringList` conversion does not parse custom desktop-entry string lists.

The fork's compiled-in defaults are QindaQt's: the `org.qindaqt` decoration,
the `qindaqt` switcher, electric-border maximize and tiling off, CommandAll3
"Nothing" and the Theming v2 blur strengths. The production fork does not discover Plasma Activities, libplasma, Breeze, or
Aurorae. Its Activities API capability is fixed false while activity-neutral
workspace and output scopes remain available. QindaQt-owned outline, notifications, and effect frames use QtQuick and
QindaQt styling. The Plasma-backed output locator, bundled thumbnail-grid
switcher, overview, window-view, desktop-change OSD, tile editor, and
private-effect UI are not built or installed. The consumer-provided QindaQt
switcher remains the single production layout; the compositor no longer ships
a fallback switcher. The separate Plasma Wayland-protocol package supplies protocol
code-generation/client code and is not libplasma ([ADR-0311](../adr/0311-remove-plasma-runtime-from-qindaqt-compositor.md)).

On every start `qindaqt-wm` first
imports the user's KDE files (`kwinrc`, `kwinrulesrc`, `kwinoutputconfig.json`,
`kcminputrc`, `kxkbrc`, `kwinstaterc`) into the fork's names once — only while
the qindaqt-kwin file is absent, never writing KDE's — then seeds the remaining
installation-dependent keys. Follow the [KWin upgrade
procedure](../development/kwin-upgrades.md) for any fork release; the
[release procedure](../development/releases.md) requires a fresh native build
and sequential build-tree plus staged-install plugin boots.

### M1 staged qualification (2026-09-29)

The recovered fork candidate is built from the pinned hub commit. The source
verifier checks upstream ancestry and its `git archive` tree before packaging.
The fork stages 468 files; the collision checker compares them with 1,059 stock
KWin, kwin-x11 and kdecoration paths and finds zero shared paths or stock identity
paths. Installed KWin and kdecoration inventories come directly from `qlist`;
kwin-x11 uses the checked-in 6.6.6 manifest because it is not installed.

`qindaqt/tools/smoke-test` now fails on missing native endpoints, compatibility
carve-outs, wrong fork version or stock config creation.
`qindaqt/tools/check-coinstall-runtime` additionally starts installed stock KWin
and the staged fork concurrently on distinct private buses and HOME directories.
The stock sandbox disables the legacy installed consumer plugin; the staged fork
plugins occupy their own namespace. A relocated launcher with the staged consumer
plugin and decoration qualifies the output/input inventory, hotplug, container
page operations, rollback, native decoration and rootless XWayland path.

These checks make no system installation or session switch. The root termination
helper tests signal disposable unprivileged children only; real root-owned-window
authorization and user interaction await the native polkit agent and final
delivery. Physical DRM, input devices and laptop hardware remain release gates.
Remaining Plasma service compatibility names are later session boundaries;
staged M1 qualification does not certify their removal. The compositor
presentation-library removal is tracked separately by [ADR-0311](../adr/0311-remove-plasma-runtime-from-qindaqt-compositor.md).

## `qindaqt-wm` launcher

`qindaqt-wm` validates options, establishes QindaQt session markers and plugin
search paths, imports KDE KWin settings once, builds an argument vector, and
replaces itself with `qindaqt-kwin`, QindaQt's compositor (ADR-0291).

| QindaQt backend | KWin invocation | Qualified evidence |
| --- | --- | --- |
| DRM/KMS, default or `--drm` | `--drm` | Command construction; physical GPU/KMS remains a release gate |
| Nested Wayland, `--windowed` | `--wayland-display $WAYLAND_DISPLAY` | Weston 15 headless parent socket and mapped Qt clients |
| Virtual, `--virtual` | `--virtual` | Wayland, rootless XWayland, compositor plugin, output/input inventories, and container workflows |

The launcher accepts one to sixteen outputs, dimensions from 320x200 through
32768x32768, scales from 0.5 through 4.0, and a sanitized child socket name.
Rootless XWayland is on by default and can be disabled with `--no-xwayland`.
A `--session` process controls compositor lifetime. Production-shell builds
default it to `qindaqt-session`, which starts the notification host and shell,
provisions their private presentation token through separate one-shot inherited
descriptors, and keeps the token only in supervisor memory. When the installed
sibling `qindaqt-network-secret-agent` exists, the supervisor also starts it as
a readiness-independent child; every unexpected exit is followed by a paced
restart (1 s doubling to 30 s, no limit; [ADR-0445](../adr/0445-recover-every-session-component-without-ending-the-session.md))
without affecting either essential child. The same treatment starts the
installed sibling `qindaqt-desktop-controls` — the
[desktop controls](desktop-controls.md) media-key, screenshot, polkit-agent,
and idle display-off helper — and `qindaqt-polkit-agent`, the session's own polkit
authentication agent ([ADR-0290](../adr/0290-native-polkit-agent-and-single-agent-rule.md)),
with no other agent as fallback (overridable with `--polkit-agent`,
suppressed entirely with `--no-polkit-agent` — every staged private and
nested run must pass the suppression so the supervisor never resolves a
host binary); both
start after the shell, and their absence is skipped without any session
impact.
After the first shell starts, the
supervisor also starts an installed sibling `qindaqt-welcome --first-launch` as
an optional parent-death-bound child. Welcome decides locally whether it should
show, exits successfully when a person has opted out, and is never restarted;
its failure cannot end the session. The supervisor also consumes [XDG autostart entries](session-autostart.md)
once per login after the essential shell and named optional desktop children
start. Settings and the session share eligibility; surviving direct children
stop at logout. Shell replacement does not launch them twice.
The notification host is
session-resident. An unexpected shell exit schedules a replacement with a
fresh descriptor containing the same token, the same direct KWin PID, and the
same profile/theme arguments. Retry delays use paced exponential backoff from
one second to a 30-second cap, and reset only after a 30-second stable shell
run. Failed launches and repeated shell exits keep the host and compositor
session alive while retries continue. A shell that is alive but hung is treated
as a crash: the supervisor starts it with a private datagram descriptor
(`--liveness-fd`, `--liveness-interval-ms`) that the shell pings from its GUI
thread every 10 s, and silence for 45 s (180 s before the first ping) sends
SIGABRT, then SIGKILL after 15 s, and the replacement starts as above
(`--no-shell-liveness` turns the check off for a debugger session). The lock is
unaffected: the compositor owns it and a replacement shell starts with lock
state Unknown. A host exit is recovered the same way,
independently of the shell, with the same token (ADR-0445). Only an explicit
stop or logout, or supervisor and compositor death, ends the complete session.
This contract is recorded in
[ADR-0103](../adr/0103-paced-shell-recovery.md) and
[ADR-0445](../adr/0445-recover-every-session-component-without-ending-the-session.md). Because
KWin directly launches this supervisor, it arms a kernel parent-death signal,
race-checks and validates the direct parent PID, and passes the value to the
shell with the presentation descriptor. Host and shell also die with their
supervisor, preventing PID-reuse trust after KWin exits. The shell uses that
non-secret PID only to authenticate the unique D-Bus owner that publishes
compositor and KScreenLocker state; a replacement must authenticate that path
again and receives no inherited privacy state. Locker *preferences* — resume
lock and the unlock grace period — are configured through the Power route's
screen-lock adapter, not here
([ADR-0132](../adr/0132-finish-session-locking.md)). An
explicit `--session` still overrides the default for isolated test probes and
alternate session compositions; bridge-only builds retain an empty default.

The optional native keyring uses a separate retained session bus connection.
Its supervisor collaborator watches `org.qindaqt.Keyring1` for replacement and
renews `AttachSessionWithDisplay` against each current same-UID unique owner,
with at most thirty asynchronous attempts per owner. The replacement daemon
revalidates the selected ordinary display and starts its screen/idle observers;
confirmed lock policy remains unchanged and fail-closed until those observers
are available. Logout never sends Shutdown to an unadmitted replacement.
See [native keyring lifecycle](keyring-daemon.md) and
[ADR-0348](../adr/0348-reattach-keyring-after-owner-replacement.md). This source
contract applies when the repaired supervisor starts; it does not retrofit a
supervisor already running from an older executable.

The supervisor owns `org.qindaqt.Session1` at `/org/qindaqt/Session1` on the
session bus. `CanLogout()` and `Logout()` resolve the caller's bus credential
PID on every invocation and admit only the currently supervised shell PID; a
retired or unrelated process receives the fixed Unauthorized error. Accepted
logout replies before shutdown, then stops Welcome when it is still open,
followed by shell, notification host, the optional secret agent, and the
optional desktop-controls and polkit-agent children, and exits
successfully. KWin's
`--exit-with-session` coupling then ends the compositor. The exact wire and
error contract is [Session1 version 1](../reference/session1-v1.md), and the
client/platform split is recorded in
[ADR-0070](../adr/0070-confine-session-actions-behind-authenticated-boundaries.md).

`--test-scenario` is an explicit development marker, not implicit trust from
the environment. The launcher clears inherited test/development markers and
sets them only for a validated scenario path. It applies common width, height,
scale, and output count through KWin's virtual/windowed command line. It does
not replay scenario names, primary selection, independent positions, refresh
rates, transforms, or event sequences; the runner reports those as not applied
and rejects configurations the common-argument backend cannot represent.

## Plugin discovery and installation

Default file associations are packaged independently of compositor startup in
`share/applications/qindaqt-mimeapps.list`. `XDG_CURRENT_DESKTOP=QindaQt`
selects this fallback through the standard MIME applications lookup; startup
does not copy file handlers into the user's `mimeapps.list`. Existing user and
administrator choices keep precedence. See [Default
applications](../apps/default-applications.md) and
[ADR-0218](../adr/0218-use-qindatk-and-poppler-for-the-viewer.md).

The canonical build artifact is
`<build>/plugins/qindaqt-kwin/plugins/qindaqt_compositor.so`. Build-tree tests pass
`<build>/plugins` explicitly. Installed discovery uses the same
`KDE_INSTALL_PLUGINDIR` that owns the plugin rule; no build directory is
compiled into the launcher.

For a relative KDE layout, the launcher reconstructs the install prefix from
its executable directory, so staged and relocated installs keep launcher and
plugin aligned. Absolute KDE plugin paths use the configured absolute fallback.
A staged-install test starts the installed launcher without `--plugin-root`,
then requires the installed plugin's live service and exact ABI. It also
requires the `org.qindaqt` decoration artifact at the fork's exported
relative decoration namespace (`qindaqt-kwin/decorations`) and verifies that a fresh isolated `qindaqt/kwinrc` selects
it. The launcher seeds that selection only when the key is absent, preserving
an explicit user choice.

The same first-run boundary installs the `qindaqt` KWin
`KWin/WindowSwitcher` package and selects it through `TabBox/LayoutName` only
when no layout was chosen. KWin retains focus, activation, and native model
ownership; the package presents each row using its caption, icon, minimized
state, and current index. Because Hybrid publishes one unskipped active-page
representative per container, a group appears once under that representative's
native caption. An explicit third-party switcher remains unchanged.
This host-owned presentation boundary is recorded in
[ADR-0089](../adr/0089-present-task-switching-through-kwins-native-model.md).

QindaQt also seeds absent `Windows/ElectricBorderTiling` and
`Windows/ElectricBorderMaximize` values to false. This removes KWin's second
interpretation of an ordinary edge or corner title drag; `Meta+Shift` remains
the explicit QindaQt docking gesture. The seed neither changes configured
`ElectricBorders` actions nor overwrites an explicit choice for either native
edge behavior.

Beyond those one-time seeds, `qindaqt-session` hosts the live
`windowManagement.*` bridge ([ADR-0209](../adr/0209-bridge-window-management-settings-into-kwinrc.md)).
A purpose-scoped Settings1 client over the five keys decodes every confirmed
snapshot as a whole, writes the result into the user's `qindaqt/kwinrc` with KConfig
(`[Windows] FocusPolicy`, `BorderSnapZone` and `WindowSnapZone` for KWin's own
knobs; a `[QindaQt]` group carrying `DockingModifier`, `CloseContainerPolicy`
and `SessionRestore`), and asks `org.qindaqt.KWin.reconfigure` for the exact
current compositor owner. It reads the owned values back and reports an
acknowledged apply only after the KWin call succeeds and the values still
match. The session publishes this state through
[`org.qindaqt.WindowManagement1`](../adr/0254-separate-window-settings-from-session-apply-truth.md),
so Settings can distinguish a saved preference from a failed, pending, or
applied session effect. Settings retries never write Settings1 again. A lost
Settings1 or KWin owner revokes stale acknowledgements, and a replacement KWin
owner must acknowledge a new reconfigure even when `qindaqt/kwinrc` already matches.
After convergence, ordinary changes keep the debounced write/reconfigure
behavior. The compositor plugin re-reads the `[QindaQt]` group on KWin's
`configChanged` and rebinds the docking chord and close policy without a
restart. `SessionRestore` is carried but not yet consumed.

## Compositor-MVP runtime layers

The KWin plugin provides:

- a registry of normal non-internal windows keyed by KWin's internal UUID;
- ordered logical output inventory with stable transform names, exact scale,
  numeric mHz refresh, and change invalidation;
- an independently admitted, bounded shell-visibility publisher that atomically
  snapshots exact logical outputs, normal/dialog/utility user windows, current
  workspace/activity, Hybrid whole-group maximize state, and a per-service
  epoch behind one coalesced Compositor1 invalidation;
- a separately authenticated shell-only action object whose bus credential PID
  must equal the sole committed `dock` layer-surface owner, counting only
  clients that run the installed shell executable (ADR-0453), with exact
  visibility-generation fencing and Hybrid-policy routing;
- sanitized input-device capabilities and a non-consuming lifecycle-safe
  `InputEventSpy` with no key text/native scan codes/serials or public event
  stream;
- an atomic `DockWindows` entry point plus a revisioned seven-operation
  container protocol;
- active-page-aware layout planning, minimized inactive pages, acknowledged
  versus committed target geometry, and exact prior-frame restoration;
- automatic singleton unwrapping and close reconciliation; and
- orderly release of every group before KWin dynamically unloads the plugin.

The bridge applies operations to a candidate model, prepares the live scene,
and publishes one revision only after commit. Its staged-split API admits a
one-leaf model only inside one synchronous call and removes it after prepare or
commit rejection. Focused failure tests prove the bridge model and staging
registry remain unchanged when an adapter rejects. The KWin transaction
preflights `QPointer` lifetimes, stages restore state, reverses already-applied
frame/minimized requests when finalization fails, then updates ownership and
committed target frames together. A deliberately injected mid-KWin-commit
failure is not part of the current live harness, so it is not claimed as live
failure evidence.

For Wayland clients, `geometry` is the currently acknowledged frame and
`targetGeometry` is QindaQt's committed planned frame for a member. A minimized
inactive client can defer configure acknowledgement until activation; exposing
both values avoids pretending asynchronous state is synchronous.

## Process-local Hybrid runtime

`KWinHybridSession` owns a second, session-wide topology used by production
input. It composes narrowly scoped collaborators for semantic command
translation, recursive constraints and restore state, KWin scene transactions,
direct group placement, immutable chrome planning, one scene image per
container, a pure ordinary-chrome pointer router, whole-group context adoption,
member focus policy, transient following, dock preview, exact-modifier input
filtering, and global keyboard entry actions. It shares only the managed-window
registry with the older D-Bus bridge; the two topology models are not
interchangeable.
[ADR-0004](../adr/0004-process-local-hybrid-topology.md) records why this
authority stays inside the compositor process.

The topology coordinator stages one globally valid multi-container candidate.
The KWin transaction captures full independent state, constraint-solves every
page, applies members and focus, atomically finalizes ownership plus planned
frames, and only then publishes restore/layout maps and the topology revision.
Commit failure reverses applied members and focus. Tree-preserving group move,
resize, maximize, and restore use a separate rollback-safe reflow transaction
and do not invent a topology revision.

Shared chrome uses global logical coordinates and a copied committed layout.
Production creates no chrome `QWidget`, `QWindow`, internal window, mask, or
focusable/input surface. `ChromeRenderer` produces one transparent ARGB image
per group, and KWin owns it as an `ImageItem` parented to the group's topmost
active-page member `WindowItem`. That member supplies the real stack slot, so a
later unrelated window covers the item and associated dialogs remain above the
complete member block. Missing or stale anchors hide chrome rather than leaving
a detached plan visible. This choice is recorded in
[ADR-0005](../adr/0005-scene-resident-hybrid-chrome.md).

Ordinary interaction is resolved and consumed by
`HybridChromePointerRouter` inside KWin, with hover sent back to the scene
renderer. Its live-stack exposure gate blocks input wherever any eligible real
window above the member anchor covers the point; internal windows, popups, and
transients cannot cause click-through. The filter runs at Decoration order,
after KWin's Popup filter and before native KDecoration, so the press that
dismisses a popup does not also mutate Hybrid. Member-title and client regions
pass through to KDecoration/client input. The separate dock-preview widget is
input-transparent and sets `outputOnly` on its backing `QWindow` before map so
it cannot occlude its own target. Production selects the Qinda macOS style: left
close/minimize/maximize-or-restore traffic lights reveal `x`, `_`, and `[]`
glyphs on cluster hover, and tabs are placed visually right to left without
changing logical page order. Details live in [Hybrid chrome](hybrid-chrome.md).

Ordinary shared controls, tabs, dividers, outer-title movement, and outer-edge
resize need no modifier. A plain member-title drag remains KWin's native move;
its interactive-move start atomically detaches that member and the native move
continues to the drop with restored independent size. Exact
`Meta+Shift+Left` provides the compositor docking grab for independent and
grouped titles. Fourteen autoloading actions cover member and complete-page
docking, group move/resize, split adjustment, page activation/reorder, and
group close/minimize/maximize/restore policy plus the active-group native-title
toggle. Interactive arrows update from one
stable baseline, while `Enter` commits and `Escape` cancels. The filter consumes
events only while it owns a grab; unrelated input and the older independently
non-consuming input spy pass through.

Tabs carry page identity rather than only a representative member. Runtime
commands move or detach a complete page/tree, regroup it with an independent
tab target, or extract one member into a new page. A tab-to-edge request is
rejected until a typed subtree-as-split operation exists.

Member maximize/fullscreen focus mode, focus-safe minimize/close/native detach,
and dialog/transient following are active KWin policies. Popups, dialogs, and
all transients are excluded from topology even if KWin reports a normal type.
The transient adapter follows stable owner-relative geometry plus output,
desktops, and activities but never raises on its own; group stacking alone keeps
transients above the contiguous member block without moving the group above an
unrelated active window. Opaque all-KWin UUID focus tokens preserve focused
dialogs across scene commit and rollback.

Stack and activation changes plus registry output-inventory changes coalesce one
chrome republish. Scene items rank by their topmost active-page member and
resample committed geometry and live output scale. Separately, a member change
to output, workspaces, activities, Keep Above, or Keep Below queues one canonical
source per container. The rollback-safe scene transaction maps the complete
outer frame between output placement areas when needed, re-solves every page,
and applies the final context to every member without changing their independent
restore snapshots. The group-chrome right-click menu exposes the same layer,
pin/workspace, activity, and Move to Output operations from the outer title,
page tabs, and grouped native member titles by mutating one live representative
and using that queued whole-group path. Failed adoption restores
every member and focus, then releases the group if it cannot remain coherent.
Scene commands also preserve an untouched active, non-minimized independent
window across add/forget, group replan, and multi-group release.

KWin compositor reinitialization is a scene-resource transition, not a topology
transition. Direct `aboutToToggleCompositing` and `aboutToDestroy` handlers
invalidate input targets and clear every chrome image, stack anchor, and
accessibility root before KWin destroys client `WindowItem` objects. Chrome
synchronization remains suspended until `compositingToggled(true)`, after the
replacement client items exist, then rebuilds from the unchanged topology and
committed layouts. `sceneCreated` is deliberately too early for republishing.

Plugin teardown disconnects queued lifecycle synchronization, destroys the
shortcut/filter, cancels preview and placement, restores temporary member focus,
and releases process-local groups while scene state and transient following are
live. It then clears shared chrome, destroys Hybrid collaborators, releases
legacy bridge groups, and finally unregisters D-Bus. A failure to release one
Hybrid group does not stop attempts for the remaining containers.

## Control security mode

The service uses the ordinary user session bus and has no caller
authentication. Production therefore advertises `controlMode: "read-only"`.
`DockWindows`, `Submit`, `ReleaseContainer`, `InjectTestInput`,
`AddVirtualOutputForTest`, `RemoveVirtualOutputForTest`, and
`ReinitializeCompositingForTest` reject with `control-disabled` before request
parsing, runtime inspection, or mutation. The development-only
`DevelopmentShellSurfaces` inventory likewise rejects before inspecting KWin
state; it is not one of the production-readable snapshots. Only the isolated
explicit scenario path enables the
`development-test` mutation mode. Production Hybrid gestures call typed
process-local policy instead of enabling D-Bus mutation.

The production task list and launcher use the distinct
`org.qindaqt.CompositorShell1` object described by
[ADR-0061](../adr/0061-authenticate-shell-window-actions-by-panel-owner.md).
Its controller receives credential, panel-owner, registry, rate/clock, and
executor collaborators explicitly. A request is admitted only while all
committed `dock` layer roles have one Wayland-client PID and the session-bus
daemon reports that exact PID for the caller's unique name. Authority vanishes
when the panels unbind or conflicting owners overlap. Ownership notifications compare the
effective optional PID on commits and role/client teardown: repaints from an
unchanged owner do not invalidate task or active-window snapshots. Request
admission still scans live committed roles rather than trusting the notification
cache. One client teardown subscription and role-scoped surface disconnection
keep panel recreation from accumulating callbacks. The private
`compositor.kwin-shell-window-actions` regression paints 80 panel frames, checks
zero identity/task invalidations, and exercises conflicting-client teardown and
last-panel destruction/recreation. Before that PID join the
controller reads only constant-time raw field lengths; unauthenticated and
unbound replies are fixed, compact, and echo no caller field. After
authentication it rate-admits, enforces the 64/128/20-character
window/epoch/revision entry limits, parses the retained visibility generation,
resolves the live UUID, and routes Hybrid members back through process-local
group policy. It never enables or shares admission state with the
unauthenticated `Compositor1` mutators.

The corresponding shell client is exact-owner and one-in-flight. It never
retries an uncertain mutation, so compositor-owner replacement, timeout, and
transport loss require inventory reconciliation before another user intent.
Owner replacement publishes the new binding and settles the old request as
uncertain without sending it again; a late old-owner reply is ignored.
This PID join blocks an unrelated local bus process, but deliberately does not
claim protection from a compromised production shell or a same-user process
able to impersonate its committed layer-surface role.

That same authenticated object projects a revisioned active-window identity
snapshot for Global Menu; [ADR-0063](../adr/0063-project-authenticated-active-window-identity.md)
defines the boundary. The projection is sampled on KWin's compositor thread
and carries the active UUID, credentials-derived Wayland PID or XRes-derived
XWayland PID, exact X11 AppMenu window id when one exists, and a valid paired
KDE appmenu service/object-path announcement. Every missing fact is explicit
absence. The identity lineage shares the visibility/action epoch and carries
the exact action revision sampled with it; visibility-generation changes also
refresh identity. Reads authenticate before touching KWin state, and change
hints are targeted only to the exact shell peer that successfully read the
snapshot. The unauthenticated `Compositor1` remains unchanged.

The endpoint exports its scriptable identity signal for descriptor/live-object
introspection parity but does not emit it through Qt's broadcast path; the
authenticated unicast is assembled explicitly. The publisher and client codec
both apply the public action-generation validity rule, so a malformed epoch is
typed unavailability rather than a usable identity fence.

These compositor facts are proof inputs, not registrar authority. A local
process can still lodge bogus `RegisterWindow` claims, and an announced service
name does not prove who owns it. Global Menu must join the numeric id or
Wayland address to this snapshot, bind the provider to an exact bus owner,
compare bus-daemon credentials with the compositor PID around a stable focus
revision, and reject any mismatch. The proof does not protect a compromised
application from exporting a hostile menu for its own window.

Development test sessions construct one combined keyboard/pointer
`KWin::InputDevice` and register it with KWin input redirection. The versioned,
bounded `InjectTestInput` method emits only the documented absolute pointer,
left button, and small fixed keyboard allowlist through the ordinary input
chain. The allowed keyboard names include `volume-up` and `print` for the
installed daily-controls row, and `left-control`/`w` for the workspace reopen
row. Lowercase letters `a`-`z` and digits `0`-`9` are also accepted so
scripted recordings can press shortcuts such as Meta+Shift+D; the wire names
are a table in `developmentinputprotocol.cpp` and the evdev codes live in
`kwindevelopmentinputinjector.cpp`. Shutdown releases held state before
removing the device. Production
does not construct the injector, and its gate-before-parse reply is identical
for malformed and oversized input. This is a deterministic nested-session seam,
never a public automation API or physical-device claim.

The notification live workflow also joins the filtered compositor-owned
`DevelopmentShellSurfaces` view with a separately PID-authenticated, read-only
shell snapshot. The compositor allowlist contains QindaQt's two notification
scopes plus the production `dock` scope needed by whole-desktop qualification;
the Notification Live consumer still selects only its two exact roles. The
shell view contains bounded presentation/window/focus state and no mutation
methods. Both are admitted only inside the same explicit private development
session. The shell fails its development startup if it cannot match
Compositor1 to the supervisor-provisioned KWin PID and live development
capabilities. [ADR-0020](../adr/0020-authenticate-private-live-evidence.md)
records the original notification boundary, and
[ADR-0026](../adr/0026-contain-virtual-desktop-qualification.md) adds the bounded
`dock` consumer.

Output observation is owned by one GUI-thread inventory collaborator. It
samples KWin's semantic output order and complete stable field set, validates
the whole projection against the shared shell-visibility bounds, and advances
one decimal-string generation only when that canonical projection changes.
`Outputs` returns the retained generation. Shell visibility copies outputs from
that same immutable generation and carries its `outputGeneration`, so the two
surfaces never race independent live Workspace samples. Invalid transitional
samples retain the prior complete projection and emit no false generation.

Virtual output mutation has a stricter construction gate than the other test
methods because KWin's public `OutputBackend` ABI has no capability query. The
launcher clears inherited backend proof and sets it only for an explicit
scenario using the exact virtual backend. Only then does the plugin construct
the adapter or advertise the two typed methods. Requests validate bounded ASCII
names, logical dimensions, scale, owned count, total count, and both KWin's
requested and `Virtual-`-prefixed name forms before creation. Ownership is the
requested name mapped to KWin's exact returned `QPointer`, never connector-name
discovery. D-Bus is unpublished before teardown removes only those live owned
outputs synchronously. A non-virtual development session gets the same
pre-parse `control-disabled` response as production.

That same development gate exposes the no-input
`ReinitializeCompositingForTest` method. It queues
`KWin::Compositor::reinitialize()` for the next event-loop turn so the D-Bus
reply can return before synchronous scene teardown begins, then replies
`status: "scheduled"`; a missing compositor/reinitializer instead returns
`compositor-reinitialize-unavailable`. The nested workflow separately observes
the compositor's inactive-to-active transition and requires the same live
Hybrid revision/container with one visible anchored scene item afterward.
Admission alone is not restart evidence, and production never enables this
test seam.

Internal lifecycle cleanup uses a non-scriptable release path and is not
blocked by the external gate. On KWin `UnloadPlugin`, the plugin copies all
published legacy container IDs, disconnects queued close reconciliation,
releases each group while scene collaborators are alive, and only then
unregisters D-Bus. Process-local Hybrid groups follow the earlier shutdown
ordering described above.

`Capabilities` also carries an optional `hybrid` diagnostic object with runtime
readiness, input-filter installation, all-shortcut registration, a decimal
string session topology revision, container count, reconciled/visible/anchored
scene-chrome counts, persistent context-quarantine count, verified group-stack
publication count, and the current stack failure diagnostic. These are live
coherence values: failed raises revoke their affected publication, and a
successful complete synchronization clears the failure string. `Containers`
publishes each process-local group at that actual revision with
`authority: "hybrid-process"`; `Snapshot` returns its schema-1 model. These are
read-only observations, not a public mutation authority. The exact fields and
authority distinction are in the
[Compositor1 reference](../reference/compositor-control-v1.md).

## Qualified integration matrix

The Debug and Release presets each pass the complete 40-test suite. Focused
live coverage includes:

- mapped `QBackingStore` Wayland windows and reachable rootless XWayland;
- Weston 15 headless as the parent of `qindaqt-wm --windowed`;
- virtual 1920x1080, 1920x1200, 2560x1440, 1920x1080 at 1.25 scale, and two
  common 1920x1080 outputs;
- exact KWin ABI, installed-plugin discovery, method/signal descriptor parity,
  active non-consuming input observer, output generation/projection parity,
  and production read-only mutation rejection;
- three clients through dock revision 1, page creation revision 2, page
  activation/reactivation revisions 3–4, third-member detach/restore revision
  5, singleton unwrap/restore revision 6, then redock and explicit release;
  and
- four clients in two containers dynamically unloaded through KWin's
  `/Plugins.UnloadPlugin`, followed by independent `/KWin.getWindowInfo`
  verification of every exact frame/minimized state and a client retitle/resize
  usability check.

The main plugin workflow and unload workflow each pass ten consecutive final
stress repetitions. Scenario parsing explicitly rejects heterogeneous common
modes/scales, transforms, and fractional dimensions that cannot produce
integral logical extents.

## Completed Hybrid qualification

Focused tests cover the complete semantic command set, including complete-page
move/detach/regroup and one-member page extraction; atomic candidate publication;
recursive constraints and restore state; exact modifier and keyboard parity;
Qinda macOS painting; the ordinary compositor router; scene-image lifetime and
anchor exposure; scene/chrome agreement; stack/activation/output
synchronization; whole-group context adoption and its outer-title menu; member
focus mode; transient admission/following; lifecycle focus preservation;
compositor scene teardown/rebuild; KWin rollback; group placement and close
policy; deterministic development input; and release-all continuation. The
KDecoration factory loads in a focused test; staged
installation verifies its artifact and first-run default. Qualification results
for this expanded set are tracked separately below.

The live pointer workflow drives exact `Meta+Shift+Left` through KWin's normal
input chain, creates one process-local split, observes one shared owner and valid
divider geometry, and reads the actual nonzero Hybrid revision and schema-1
snapshot. While the group is still live, the workflow proves compositor
reinitialization restores the unchanged Hybrid revision/container with one
visible anchored scene item, a covering ordinary window blocks shared input,
the popup-dismiss press does not fall through, and a focused normal-type
transient stays outside topology. A plain native KDecoration member-title drag
then detaches at KWin's interactive-move start. The dragged member preserves its
independent size and follows the pointer to the drop, while the sibling returns
to its exact original current and target frames and every owner clears. The
moved member is intentionally not required to return to its original position.
The host uinput device was not admitted by the virtual seat, so the workflow
records that failure and uses the development-only KWin input device; it does
not claim physical input coverage.

A separate four-client workflow creates the same Hybrid-owned group, verifies
three live mapped decorations are `QindaDecoration` instances, unloads the
plugin through KWin, and requires the plugin, service, and Hybrid authority to
disappear. KWin must then report exact original frames and non-minimized state,
and all clients must remain exposed while one is retitled and resized. Offscreen
tests prove dock-preview/chrome rendering; the live workflow functionally
exercises compositor and native-decoration input but is not a screenshot
baseline.

The explicit focused and live selectors define the Hybrid boundary; the shared
registry total also contains later-milestone Shell tests. Final Debug/Release,
focused Hybrid, bridge-only, applied virtual-display, production read-only,
live menu/unload, sanitizer/stress, documentation/source, and independent-audit
results are recorded in the
[testing harness](../development/testing-harness.md). Together they complete
Hybrid interaction.

## Post-Hybrid milestone boundaries

Hybrid interaction is complete. The following remain explicit later-milestone
boundaries:

- persisted topology/session restore and live mixed-output DPI migration remain
  later compositor, Platform, or Release work rather than claims of this slice;
- shell panels/docks, global menu, notifications, applet rendering, and direct
  customization belong to **Shell and customization**;
- heterogeneous topology application, display mutation, rotation/hotplug
  behavior, and platform device policy belong to **Platform services** — with
  one exception: lid-close and power-button *preference policy* is now
  configurable through the PowerDevil lid adapter and the Power Settings
  section ([ADR-0132](../adr/0132-finish-session-locking.md)); hardware event
  execution still belongs to PowerDevil and platform qualification; and
- physical DRM/GPU/input/tablet coverage, suspend/resume, performance/memory,
  packaging, migration, recovery, and upgrades belong to
  **Release qualification**.

These are explicit next boundaries, not unreported Compositor MVP failures.
The complete behavioral contract remains in
[Window containers](window-containers.md), and test details are maintained in
the [development harness](../development/testing-harness.md).

## Activation environment at session entry

The outer `qindaqt-wm` entry establishes the process graph before KWin starts.
An inherited `DBUS_SESSION_BUS_ADDRESS` is preserved. When none exists, the
launcher replaces itself with `dbus-run-session --` and its exact original
arguments, then the inner launcher starts KWin. KWin, the compositor plugin,
its direct-child supervisor, shell, Settings, task-list producer/consumer, and
activated platform services therefore observe one broker. This ordering is a
functional prerequisite for output inventory, pointer devices, layout
adoption, task facts, and shortcuts, not merely an activation optimization.
The supervisor also owns Plasma 6's separate `kglobalacceld` process on that
broker. See
[ADR-0158](../adr/0158-bootstrap-one-session-bus-before-the-compositor.md).

Before a physical desktop supervisor starts shell consumers, it updates the D-Bus broker and
systemd user manager with KWin’s current desktop connection variables. This
prevents independently activated services from inheriting a retired Wayland
socket. The broker is updated over the session bus; the manager call is routed
through sd-bus to the manager's private control endpoint whenever that socket
exists (it is not a message bus and never answers Hello, so a QtDBus
connection to it deadlocks), and through `org.freedesktop.systemd1` on the
session bus only when a manager actually owns that name — on a private
dbus-run-session bus the name is unowned and calling it activates a second,
failing user manager, which is exactly the production failure this routing
repaired. Calls are bounded and failure is diagnostic rather than fatal. See
[ADR-0082](../adr/0082-publish-session-activation-environment.md). The private-bus
`qindaqt.session-activation-environment` gate verifies the current socket and
limited variable set without touching the host manager, and a second lane
drives an sd-bus `SetEnvironment` against a fake manager on an explicit
bus endpoint.

Republishing the environment only changes what *future* activations receive.
A systemd user service that is already resident from a prior desktop and
either opens its own direct Wayland connection — today `qindaqt-clipboard-host`
and `qindaqt-display-service` — or independently caches desktop-scoped
environment or routing state at its own startup — today the
`xdg-desktop-portal` frontend, which selects and caches which backend it routes
to — keeps that stale connection or routing until the process itself restarts.
The retired Plasma portal backend is no longer listed (ADR-0379).

Audio1 is a narrow package-upgrade exception to that session-state rule: an
install can replace its executable while the systemd user manager keeps the
old process resident, and that process may expose incompatible D-Bus
structures to newly installed Settings clients. The session supervisor also
restarts `qindaqt-audio-service` at login and waits up to two seconds for the
old unique bus owner to disappear before it starts shell consumers. If the old
owner remains or its state cannot be read, it logs a warning and continues so
an audio-service failure cannot block desktop availability; in that bounded
failure case Settings may still encounter the old owner. The retirement is
proven when the systemd manager can stop the active Audio1 process. On
QindaQt's private session bus, ADR-0170 documents that a Type=dbus unit may
time out while D-Bus activation leaves an unmanaged process; this wait reports
that case but cannot guarantee its retirement.

In a physical desktop, immediately after publishing the environment and before any desktop consumer
starts, the supervisor calls `refreshResidentServices` with the fixed,
reviewed unit list from `residentServiceRefreshUnits()`, in order (Audio1,
clipboard host, Display1, then the portal frontend). For each unit it asks the
user manager for the `MainPID` (routed through sd-bus exactly like the
`SetEnvironment` publication above) and reads that process's `/proc` start
time and executable link. Since
[ADR-0379](../adr/0379-make-session-liveness-event-driven-and-self-healing.md)
it requests `RestartUnit` only when the instance is stale: it started before
the witnessed compositor (this login) or its executable was replaced. A unit
started during this login keeps running — restarting `xdg-desktop-portal`
3.5 s after it started had killed the screen-capture broker — and a unit with
no running process is left to D-Bus activation, which starts it with the
published environment. Unreadable facts never cause a restart; each decision is
logged ("Kept resident session unit … started in this login"). Each restart
request enqueues a job; it does not itself wait for the restart to finish. The
Audio1-specific owner wait closes the stale-package race before consumer
startup. Each D-Bus call is bounded and best-effort; a missing unit or
transport failure is logged and does not stop the session. See
[ADR-0094](../adr/0094-refresh-resident-wayland-session-services.md).

Right after that refresh the supervisor retires any D-Bus-activated Settings1,
Power1 or QindaQt portal owner whose executable an update has replaced
(`retireReplacedActivationOwners`); an up-to-date owner is left alone and the
next ordinary client activation addresses the installed binary (ADR-0094,
2026-09-28 amendment and [ADR-0360](../adr/0360-retire-replaced-power-owner-at-session-entry.md)).
Power additionally requires the exact compiled installed executable path and
deleted marker. The same-user process lifetime is held by a pidfd, with
matching user/starttime/executable observations across acquisition and current
unique-owner/PID/identity rechecks immediately before signal. Failed queries
grant no signal; there is no bare PID signal fallback. Private scope never
signals. Unretired owners time out within the bounded wait and startup continues.
This does not add Power to unconditional unit refresh or mutate its preferences.

The shell child starts before Session1 registration. Its Power client may
request activation then; native lock runtime's Power client starts after
Session1-backed composition. Replaced-owner retirement does not claim stricter
post-Session1 activation ordering or new multi-session arbitration.
Before that refresh it also probes PipeWire with one bounded client round trip
and restarts the PipeWire stack only when the daemon does not answer.

The private-bus `qindaqt.session-resident-service-refresh` gate covers both the
mechanism (against a fake user manager, including one unit failing to restart
without stopping the request for the rest), the stale/fresh/stopped/missing
selection against real processes started around a login marker, and the fixed
production list; a second lane drives sd-bus `GetUnit`, `MainPID` and
`RestartUnit` calls against a fake manager on an explicit bus endpoint.

### Private desktop isolation

A private broker does not isolate the native systemd user manager. Virtual
showcase runs previously reached `$XDG_RUNTIME_DIR/systemd/private`, overwrote
the physical session's activation variables, and restarted its portal services.
That invalidated Gabbee's live dictation shortcut session even when the test
itself had a separate D-Bus broker.

The session supervisor now derives activation scope from its already
lifetime-witnessed direct parent. Only an executable named `qindaqt-kwin` (a
stock `kwin_wayland` never, ADR-0291) with
an explicit `--drm` option before its child payload can publish activation state
or refresh shared resident services. Virtual, windowed, X11, Wayland-display,
unknown, unreadable, and conflicting backend evidence all remain private.
When capability-bearing KWin hides `/proc/PID/exe`, both its bounded `comm`
name and the basename of `argv[0]` must instead equal `qindaqt-kwin`; a readable
conflicting executable is never overridden. This is an accidental-interference
guard, not a security boundary against same-user code.
Private scope is also the helper API default, and skips **both** broker
`UpdateActivationEnvironment` and manager `SetEnvironment`/`RestartUnit` calls.
This protects a nested process even if it inherits the physical desktop's bus.

A physical DRM login keeps the native sd-bus fallback on a bootstrapped private
production bus; the bus pathname does not decide desktop ownership. Private
harnesses must seed their own broker environment when testing D-Bus activation.
The explicit fake-manager socket parameter remains a hermetic test seam; it is
not exposed as a session command-line or environment override. The focused
activation-policy, activation-environment, and resident-service-refresh gates
cover backend classification, absence of shared broker/manager writes, physical
native routing, and the explicit fake endpoint.

[ADR-0276](../adr/0276-isolate-private-desktops-from-host-activation.md) records this isolation decision.

## Native lock authority migration

The fork server and native client/service boundaries are defined by
[Native session locking](native-session-lock.md) and
[ADR-0294](../adr/0294-native-session-lock-authority.md). Candidate server proof
does not replace released greeter/PAM/session-service readiness.

### Supervisor lock assembly recovery

`NativeLockComposition` selects the supervisor's own Session1 connection (the
unique name proves the process) and attaches to the compositor through the
public [ordinary attachment](compositor-attachment.md). Its attachment
admission reads Session1 ownership cached from a watcher and makes no bus call.
Under [ADR-0379](../adr/0379-make-session-liveness-event-driven-and-self-healing.md)
every attachment change refreshes the native lock monitor and idle
observation, re-evaluates logind sleep admission and, in native-exclusive power
mode, resumes the native power composition after re-attachment. When the first
assembly fails in the default power mode, `qindaqt-session` logs why and
retries it from 1 s doubling to 30 s instead of running the whole login without
a lock. The keyring and portal session lifetimes keep their bounded 30-attempt
admission batches, but every owner and UID lookup in them is asynchronous. See
[session resilience](session-resilience.md).

## Current accepted fork delivery receipt

The current source manifest and immutable Gentoo fork `6.6.6_p1-r7` pin
`d3d54af3d844507748f352ee540389624f6eae07`, tree
`9b4d0a5f4466eca24a1c1906570f50dd5043be59`, retaining exact plugin ABI
`6.6.6.1`. The object and tree were checked against qinda's bare fork hub;
the historical source pins above remain decision history. This delivery is the
2026-10-16 stability round. Permission checks never walk network, FUSE or
autofs mounts ([ADR-0387](../adr/0387-resolve-privileged-desktop-entries-by-basename-and-local-paths.md)).
Display power follows bus owner changes instead of polling. The locker and the
capture broker are relaunched with backoff
([ADR-0386](../adr/0386-supervise-compositor-owned-locker-and-capture-broker.md)), and
children keep their inherited core limit
([ADR-0385](../adr/0385-keep-the-compositor-non-dumpable-without-lowering-session-core-limits.md)).
It descends from the `6.6.6_p1-r6` pin `24d0c6a6`, which fixed native
desktop-entry permission-list decoding. It does not qualify physical lock
authentication or the native-exclusive power receipt barrier.
