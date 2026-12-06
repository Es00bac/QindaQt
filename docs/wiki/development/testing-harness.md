# Development and testing harness

## Select a short gate

The scenarios below are a menu of relevant checks, not a per-edit checklist.
First write the product behavior, then compile touched targets and run the
smallest deterministic case that can fail for that change. Routine tests target
30 seconds and stop at 60; split or defer longer scenarios. Do not repeat
full package, nested VM, screenshot matrix, or device suites for unchanged
code. One contained end-to-end journey belongs at the releasable milestone,
with its exact limits and incomplete coverage reported. Existing safety
boundaries for host input, buses, files and devices remain mandatory.

QindaQt development must not modify or replace the developer's active desktop.
`qindaqt-dev-session` launches with isolated XDG config/data/cache/runtime
directories and a private D-Bus session. A failed nested run can therefore be
discarded without damaging the real session.

The common direct-nested runner contract suppresses Qt and GTK portal use and
uses a private D-Bus daemon whose only activation directory belongs to that
disposable run. This prevents a KWin or client request on a test bus from
launching an installed host portal backend. The shared
`create_private_session_bus()` helper in
`tests/session/nested_session_scenario.py` prepares the daemon command and
address; its caller must start and stop that exact process. A portal test opts
in with `isolated_environment(..., allow_portal_activation=True)` and supplies
only its own private frontend/backend services. Production sessions keep their
normal portal behavior.

Process and XDG isolation do **not** isolate Linux `uinput`: a `dotool` device
may be admitted by the host compositor and can move, click, or type on the
active desktop even when the nested KWin seat rejects it. Those two live input
tests are therefore absent from default builds. Registering them requires
`-DQINDAQT_ENABLE_HOST_UINPUT_TESTS=ON`; every invocation additionally requires
the exact `QINDAQT_ALLOW_HOST_UINPUT` acknowledgement shown below. Use only a
dedicated virtual seat or disposable machine. Ordinary local and CI test runs
must leave the option off.

## Standalone dependency contracts

The compositor child-configure checks forward the parent CMake prefix path and
set `KDE_INSTALL_LIBEXECDIR=libexec`, matching the protected capture helper
installation contract. They keep the production helper identity guard enabled.
The standalone remote-input fixture declares its Qt Gui clipboard peer
outside the session-supervisor support condition; native RemoteDesktop tests
remain conditional on that support. These configure checks validate dependency
composition separately from runtime authorization.

Every compile also runs under the header-isolation guard
([ADR-0388](../adr/0388-fail-the-build-when-a-qindaqt-header-resolves-outside-the-tree.md)):
a `<qindaqt/...>` include that its target does not link fails to compile
instead of resolving an installed copy. `qindaqt.header-isolation-guard`
checks that a linked module beats the guard's stub and that an unlinked
include is stopped. To audit a built tree directly, list objects that depend
on installed QindaQt headers; the expected output is empty apart from
`_autogen/timestamp` entries:

```sh
ninja -C build/release -t deps | awk '/^[^ ].*: #deps/ {o=$1} /\/usr\/include\/qindaqt\// {print o, $1}'
```

## First-party material verification

The `qindaqt.apps-native-material-matrix` row renders the real File Manager,
Editor and Terminal fixtures on a private KWin virtual Wayland display. It
observes the compositor's output mode and scale before accepting 1920×1080
at 100% and 150%, 1920×1200 at 100%, and 2560×1440 at 125%. Each row captures
light, dark, high-contrast and compact application views; Terminal also
captures search and profile controls. Editor syntax is checked against both
its canvas and current-line surface. Capture files are fresh for each row.

The runner clears inherited scale overrides and uses disposable XDG state,
a private D-Bus activation directory, and bounded process cleanup that covers
PTY descendants. Artifacts live under the ignored build tree at
`tests/session/app-material-native/`. This proves native client rendering and
fixture input; the separate desktop interactive matrix proves container and
profile behavior. It does not claim physical input or complete assistive
technology qualification.

Compile with
`cmake --build build/dev -- $(portageq envvar MAKEOPTS)`, preserving the
machine's configured Portage job and load limits exactly. For TTY verification,
set `QT_QPA_PLATFORM=offscreen` for the broad suite; native runners select their
own Wayland platform. Use a short, private `TMPDIR` on a filesystem with free
space: Unix display and bus socket paths must fit within 108 bytes. Do not
clear another session's temporary files to make room for tests.

## Image/PDF viewer and common defaults

With the default `QINDAQT_BUILD_VIEWER=ON`, `apps.viewer.renderer` exercises
real Poppler pages, password failures and image readers; `apps.viewer.controller`
covers asynchronous revision fencing and navigation; `apps.viewer.ui` loads
the QindaTK window at 640×480 and 960×680; and `apps.viewer.cli-install`
checks local CLI inputs and a relocated `Viewer` component installation.
These rows use private XDG state, offscreen software rendering and unavailable
host buses. They do not claim native compositor or physical-input coverage.

The text extension registers `apps.viewer.text` (real PDF Unicode, permissions,
password and 262144-unit/4096-page/query/cancel boundaries),
`apps.viewer.text_controller` (single-flight, retired close/open/navigation and
cancel→renderAt/zoom→settle),
and `apps.viewer.text-ui`/`apps.viewer.text-ui-dpi2` (actual Ctrl+F focus,
Return/keypad Enter search both in the query and with Previous/Next/Copy focused,
selection/Ctrl+C clipboard, manual copy, text
Ctrl+Home, explicit keyboard Close, busy/capability behavior, Escape and
compact/normal/2x QindaTK layout). Copy-restricted assets are
self-authored and documented in the owning fixture README. Search parser
allocation/deadline and physical/AT/IME coverage remain separate limits.

`qindaqt.settings-default-apps-*` checks inherited XDG precedence,
supported-scope category writes, mixed per-MIME readback, Added/Removed
Association eligibility, refreshed catalog projection, accessible UI, module
boundaries, the installed Settings route and packaged associations through
`xdg-mime`.
The catalog/scanner rows distinguish valid `NoDisplay` MIME handlers from
`Hidden` deletion markers while preserving ordinary launcher visibility.
`session.sessiondefaults` verifies that login never seeds user MIME preferences.
See [Viewer](../apps/viewer.md) and
[Default applications](../apps/default-applications.md) for exact commands.

Hosted build jobs explicitly set `QINDAQT_BUILD_VIEWER=OFF` in their current
reduced configuration. [QindaTK source](https://github.com/Es00bac/QindaTK) is
publicly available, but those jobs still exclude Viewer. Native development/
package builds keep it enabled with the installed toolkit and Poppler
dependencies. An enabled configure fails if either is missing.

## File Manager browsing comfort

The focused File Manager suite includes an injected production-window input
row (`qindaqt.file-manager-browsing-ui`) at 480×360/light, 1280×800/dark and
1920×1080/high contrast, plus `qindaqt.file-manager-viewport` for scrollbar
thumb drag, keyboard paging/type selection, plain-wheel scrolling and
Ctrl-wheel zoom, `qindaqt.file-manager-views-ui` for the four QindaTK
views (ADR-0270), `qindaqt.file-manager-everyday-ui` for Quick Look,
type-to-select in every view and the Recents place (ADR-0272), and
`qindaqt.file-manager-styles-ui` for the Finder, Explorer and Commander styles
and tabs (ADR-0271). Fixtures remain below private temporary roots and use a
recording file launcher; input is delivered to the test window, never uinput.
The model rows check bounded filename filtering and icon zoom without relisting
or replacing selected file/preview identities. These rows complement native
material captures; they do not qualify file clipboard exchange or remote
filesystem workflows.

## The compositor in nested rows

Since [ADR-0291](../adr/0291-run-on-qindaqt-kwin.md) QindaQt runs on
qindaqt-kwin, its own KWin fork. CMake resolves `QINDAQT_KWIN_WAYLAND` as
`qindaqt-kwin` first and falls back to a stock `kwin_wayland` only for rows
that prove the public layer-shell boundary on a distribution KWin (the CI
production-shell lane); QindaQt's plugin and decoration never load there. A
staged fork runs with `LD_LIBRARY_PATH`, `QT_PLUGIN_PATH`, `QML2_IMPORT_PATH` and
`XDG_DATA_DIRS` pointing into its stage (the fork's `qindaqt/tools/smoke-test`
shows the pattern). Fakes and probes use the fork's D-Bus names
(`org.qindaqt.KWin`, `/org/qindaqt/KWin/...`) and its config files under
`$XDG_CONFIG_HOME/qindaqt/`. Evidence rows dated before 2026-09-28 name the
stock `kwin_wayland` they ran.

## Backend roles

| Backend | Use |
| --- | --- |
| Nested QindaQt/KWin Wayland | Primary interactive development and end-to-end shell/compositor behavior |
| KWin virtual framebuffer | Primary deterministic automation, virtual outputs, and injected input |
| Weston headless/windowed | Reference compositor for shell-client and standard Wayland behavior |
| Xephyr | Targeted legacy X11 client/style checks only; it is not representative of the Wayland desktop |
| Shell preview | Fast profile, theme, and controller development before compositor integration |

The QindaQt nested session owns its rootless XWayland instance when a scenario
needs X11 clients. External compositor mutation methods remain present for
contract testing but return `control-disabled` in normal sessions; only an
explicit isolated scenario plus the launcher's private development marker
enables them. The input observer has no injection or event-export control. A
separate development-only `KWin::InputDevice` injector exists only in those
isolated mutation-enabled sessions and has a bounded event schema; production
rejects its public method before parsing.

The virtual-output mutation seam is narrower again: only an explicit scenario
launched with the exact `virtual` backend receives the private backend marker,
constructs the adapter, and advertises its typed add/remove methods. `wayland`
and every ordinary session omit the capability and pre-parse reject valid and
hostile requests identically. This marker is test construction metadata, not
caller authentication.

Baseline commands are:

```sh
./tools/qindaqt-dev-session --list-scenarios
./tools/qindaqt-dev-session --validate-scenarios
./tools/qindaqt-dev-session --scenario single-1080p --backend preview --dry-run
./tools/qindaqt-dev-session --scenario single-1080p --backend preview --smoke-test --execute
```

The stable backend names are `preview`, `wayland`, `virtual`, `weston`, and
`xephyr`. Planning/dry-run is the safe default; starting backend processes
requires explicit `--execute`. Automation may add `--json` for machine-readable
results. Preview smoke mode validates real profile/theme catalogs inside an
isolated process and exits; it does not substitute for a rendered-frame test.

For the QindaQt backends, `wayland` selects `qindaqt-wm --windowed` and
`virtual` selects `qindaqt-wm --virtual`. The harness passes width, height,
scale, and output count directly. It also passes the selected scenario path,
but the launcher only exports that path as `QINDAQT_TEST_SCENARIO`; no
compositor component currently replays the declared positions, rotations,
per-output scales, or hotplug actions. Catalog validation is therefore not
evidence that those topologies were applied.

The shell preview renders deterministic PNGs with its `--screenshot` option.
`--width` and `--height` specify the **logical window size**, which is also the
layout coordinate space. Capture exports the native physical pixels returned by
[Qt Quick's window grab](https://doc.qt.io/qt-6/qquickwindow.html#grabWindow);
the expected physical size is the logical size multiplied by the window's
[effective device pixel ratio](https://doc.qt.io/qt-6/qquickwindow.html#effectiveDevicePixelRatio),
using Qt's nearest-integer size rounding. Capture never changes the layout or
downsamples the result. For example, a 1280x720 logical window exports 2560x1440
pixels at DPR 2, and 1600x900 at DPR 1.25. A changed logical window size,
unexpected physical grab size, empty image or write failure refuses export.
Both logical CLI geometry and physical native geometry are bounded to 16,384
pixels on either axis and 67,108,864 pixels in total. Invalid or excessive CLI
dimensions are rejected during option parsing. The primary screen DPR is checked
before the visible QML window is instantiated, so excessive scaled geometry
cannot trigger its first backing-store/render allocation. Capture then rechecks
the actual window's effective DPR and size before readback. Invalid/nonfinite
geometry refuses creation/export; no saved image masks a mismatch.

The default software capture environment uses DPR 1 unless explicitly supplied.
The existing resolution/profile matrix decodes 1920x1080, 1920x1200 and
2560x1440 captures. Focused scale rows additionally decode DPR 2 and fractional
DPR captures, including odd logical dimensions; direct capture error rows cover
logical mismatch, readback bounds and failed output writes. Input record/replay, topology
dump, panel geometry inspection, frame timing, and individual shell-service
restart remain required harness capabilities as their components land.

### Native pointer-constraint qualification

The `qindaqt-wayland-pointer-constraints-probe` executable is a private nested
Wayland client qualification for video and game clients. It binds
`zwp_pointer_constraints_v1` and `zwp_relative_pointer_manager_v1`, maps a
shm-backed `xdg_toplevel`, creates a relative-pointer object, then exercises a
one-shot lock followed by a one-shot confinement. The probe prints one
`QINDAQT_POINTER_PROBE=` JSON record with the advertised globals, mapped
surface, lock/confine activation and release events, and the count of relative
motion events. A zero exit status requires both native activation lifecycles,
explicit protocol release requests, and at least one relative-motion event. If
focus withdrawal makes KWin deactivate a constraint first, its `unlocked` or
`unconfined` event is recorded too.

This probe is a client-only qualification. The embedded KWin server owns the
protocol globals and state; QindaQt does not provide a second protocol adapter.
Run it only from the private nested-session lane, with the runner moving its
synthetic pointer onto the mapped probe surface, injecting a second motion
while the lock is active, and withdrawing focus to allow the compositor to
report unlock/unconfine. A host `WAYLAND_DISPLAY`, host pointer, or host input
device is not an acceptable substitute. The target is built with
`qindaqt-wayland-pointer-constraints-probe`; the runtime invocation belongs to
the nested-session owner because only that owner can provide the isolated
synthetic pointer and focus transitions.

The probe initializes its core `wl_pointer` listener with named assignments
after zero-initialization. This keeps callbacks for newer optional protocol
events, such as `wl_pointer.warp` introduced in core protocol version 11, null
until the qualification has an explicit assertion for them; it also keeps the
probe buildable against older generated headers.

Building this target also requires the distribution's `wayland-protocols`
package. The dependency-light Arch CI job installs and records that package so
the generated client bindings are available in both the core and production
shell builds.

### Private desktop-session sandbox fontconfig provisioning

The bwrap sandbox built by `tests/session/desktop_session_sandbox.py`
(`build_bwrap_argv`) starts every nested run from an empty `--tmpfs /` root.
It binds `/etc/machine-id`, `/etc/passwd`, `/etc/group`, and (through
`system_mounts`) `/etc/ld.so.cache`, but never `/etc/fonts`, so fontconfig's
compiled-in `/etc/fonts/fonts.conf` does not exist there and any client that
touches text rendering fails closed with `Cannot load default config file`.

`sandbox_environment()` fixes this by setting `FONTCONFIG_FILE` to
`/opt/qindaqt-source/tests/session/fontconfig/private-runtime/fonts.conf`
(`FONTCONFIG_FILE_PATH` in `desktop_session_sandbox.py`). That path is already
covered by the `tests` `ReadOnlyMount`, which every caller binds read-only at
`/opt/qindaqt-source` — no additional mount, destination, or writable cache
bind is required. The fixture itself is self-contained (it does not
`<include>` any host config), lists `/usr/share/fonts` (already visible
through the sandbox's `system_mounts` `/usr` bind) and the checked-in
`tests/controls/fonts` fixture as its only font directories, and points its
cache at the sandbox's writable per-run XDG cache directory. It is verified
in `test_desktop_session_runtime_boundary_unit.py` both structurally (the env
var names the fixture, and the fixture file exists) and by an actual
`fc-match` parse of the checked-in fixture (with only the in-sandbox source
path rewritten to the real repository path and the cache directory
redirected to a throwaway temp directory) that resolves the vendored
`QindaQt Sans` family. This closes font resolution for the private runtime
only; it makes no claim about any specific shell/Settings rendering defect,
since verifying that requires a recapture inside the actual nested session.

## Continuous integration lanes

The GitHub workflow keeps dependency policy, the portable value layer, and the
production Wayland client boundary in separate jobs:

| Job | Configuration | Evidence |
| --- | --- | --- |
| Repository policy | Ubuntu, no product build | Scenario/tool syntax, source-shape limits, strict wiki build, and links |
| Dependency-light core | Current Arch packages, `QINDAQT_BUILD_KWIN_PLUGIN=OFF`, `QINDAQT_BUILD_PRODUCTION_SHELL=OFF` | The complete registered bridge/value/service/preview suite plus an isolated preview smoke run |
| Production shell | Current Arch packages, KWin plugin `OFF`, production shell `ON` | Both backend-neutral shell-surface tests and the 1080p, WUXGA, and 1440p nested-KWin layer-surface tests |

Both build jobs fail on a missing test selection; neither uses a successful
empty CTest invocation as evidence. The production job installs and records
the resolved KWin, LayerShellQt, Qt Wayland, ECM, and KDecoration package
versions before configuring. Its rolling environment is intentional for the
public layer-shell client compatibility lane.

Both cold Arch builds retain two-way compilation and a 60-minute job ceiling.
The core lane reached 3183 of 4007 build commands before GitHub canceled its
former 30-minute window, while the production lane had independently exceeded
the same former ceiling. The longer bound lets their mandatory test selectors
run; it does not remove or skip any build target or test row.

Arch packages `/usr/bin/kwin_wayland` with the `cap_sys_nice=ep` file
capability. An ordinary GitHub job container intentionally lacks `SYS_NICE` in
its capability bounding set, so Linux rejects that executable before KWin can
start. The disposable production-shell job accepts only that exact packaged
capability (or an already-empty capability set), removes it inside the
container, requires `getcap` to become empty, and smoke-runs
`kwin_wayland --version`. It does not grant the job or runner `SYS_NICE`, and it
does not alter the host installation. The nested virtual/QPainter matrix does
not need realtime scheduling; consequently it is functional layer-shell
evidence, not scheduler-latency or performance evidence. Do not copy this
container-only workaround onto a developer or installed desktop.

## Current Power PB-0 pure proof

The dependency-light Power protocol and aggregation candidate is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.(power-protocol-|power-aggregation-)' \
  --output-on-failure --no-tests=error
```

The protocol rows cover fixed closed values, caps, privacy-preserving D-Bus
signatures, positive charging time-to-full marshalling, canonical round trips,
hostile validation, and atomic decoder failure. The aggregation row covers
absent/single/dual/UPS composition, complete coarse-level and warning
precedence, both signed rate bounds, charging/discharging pass-through-only
estimates, every three-source permutation, exact-full exponent spread, the
eight-source arithmetic bound, and malformed or mixed-lineage input. These are
pure QtTest rows: they connect to no D-Bus,
UPower, logind, profile daemon, Wayland compositor, sysfs path, or hardware.
They are not service, activation, display-provider, or UI evidence.

## Current Power PB-1 resident proof

The Wayland-free resident service/client slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.power-(service-|client|qt-transport|activation|installed-package)' \
  --output-on-failure --no-tests=error
```

The publication rows cover atomic last-known-good assembly, per-domain
degradation with retained sibling domains, battery-over-profile handle
precedence in both collaborator fact arrival orders, recovery when a transient
collision clears through replacement facts or battery unavailability,
non-resurrection of intrinsically malformed profile facts, sanitized hostile
text, honest unavailable/mixed projections, stale-generation fencing, epoch
advance with handle restamping, and restart clearing. The operation rows cover
exactly-once completion, duplicate and late upstream replies, malformed outcome
replacement, busy caps, stop uncertainty, and current observed lineage.
Residency rows run against a private `dbus-daemon` and cover exact
introspection signatures, delayed replies, successive owners, and name-theft
reporting. The activation row launches the real executable through a private
activation descriptor, verifies the honest
`Unavailable/upstream-not-integrated` snapshot, constructing-bus-loss exit,
and fresh epoch/owner on an independent second bus. The installed-package row
stages the public headers, compiles a clean consumer against the built
libraries, and proves the activation descriptor and systemd unit resolve the
packaged executable. A source-policy row rejects host UPower, logind,
Wayland, sysfs, process, thread, and sibling-service dependencies in the
resident and client modules. No test contacts the user's session bus, host
daemons, hardware, or a Wayland compositor; those remain PB-2 and release
gates.

The separate pure brightness candidate is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.brightness-model-' \
  --output-on-failure --no-tests=error
```

Its math, composition, and dependency-policy rows are detailed in the
[pure brightness model contract](../architecture/brightness-model.md).

The production Audio applet slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.audio-applet-' \
  --output-on-failure --no-tests=error
```

Its pure projection rows are joined by a public-client controller with
read/control grant separation and exact-owner replacement cleanup (including a
stale old-owner reply dropped after replacement), a compiled
offscreen keyboard/accessibility row, pure/runtime boundary gates with
independent service-internal/transport/QML/QObject poison negative controls,
and an installed
production-package/source-poison row that also requires the staged KF6,
Controls, and Tokens artifacts to resolve through the relocated shell's and
Controls library's relative RUNPATHs. All rows use an injected fake transport
or a relocated package stage; no row contacts the host session bus, PipeWire,
WirePlumber, display server, or hardware. The exact matrix and non-claims are
detailed in [Audio applet](../shell/audio-applet.md).

The AI agent usage service and production applet slice are selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.agent-usage(-publisher|-applet(-offscreen|-boundary)?)?$' \
  --output-on-failure --no-tests=error
```

Service rows use bounded report files and a fake stdio metadata process. The
publisher row verifies allowlisted output and private atomic report replacement.
Applet rows use an injected source, shipped grant policy, compiled offscreen
QML and collection-boundary checks. Repeat the offscreen row with
`QT_SCALE_FACTOR=2` for compact keyboard and mouse-wheel reachability; retain
private HOME/XDG directories and blocked display/session/system bus endpoints.
Manifest/catalog, stock-profile resolver and icon coverage rows accompany
integration because the applet is added to each of the eleven stock profiles.

The public service install boundary is checked separately by compiling a QtCore
consumer against only staged headers and the staged archive, publishing a
normalized fixture with the staged executable, and refreshing the consumer.
Removing a required staged header must break the consumer build; restoring it
must recover. A deliberately invoked live Codex metadata probe reports only
available metric counts, never payloads or account details. These checks do
not establish provider billing accuracy, physical interaction or installed
desktop adoption. See [AI agent usage applet](../shell/agent-usage-applet.md)
and [Agent usage reports](../reference/agent-usage-reports.md).

The shared production-shell install closure is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.shell-runtime-component-closure$' \
  --output-on-failure --no-tests=error
```

That row independently installs default `QindaQt`, `AudioAppletRuntime`,
`BluetoothAppletRuntime`, `ClipboardAppletRuntime`, `GlobalMenuAppletRuntime`,
`LauncherAppletRuntime`, `PowerAppletRuntime`, `TaskListAppletRuntime`, and
`StatusNotifierAppletRuntime`
into build-local stages. It requires the staged shell to resolve each directly
linked applet backing library and Controls from its own install library
directory and Tokens from Controls' baked sibling RUNPATH, then launches
`--help` on the explicit offscreen platform with ambient loader, display,
Wayland, and session-bus variables
cleared. It contacts no compositor, host bus, service, or hardware.

The production Power applet slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.power-applet-' \
  --output-on-failure --no-tests=error
```

Its pure projection/control/request rows are joined by public-client controller,
compiled offscreen keyboard/accessibility plus Session-button confirmation,
runtime-boundary poison, and
installed production-package/source-poison rows. The installed row requires
the shell's directly linked Controls library and its Tokens dependency to
resolve from the narrow relocated component. No row contacts the host
session bus, system bus, display server, power daemon, or hardware. The exact matrix and
non-claims are detailed in [Power applet](../shell/power-applet.md).

The transport-only session-action boundary is selected with:

```sh
DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
  ctest --test-dir build/dev -R '^qindaqt\.session-actions-' \
  --output-on-failure --no-tests=error
```

Its client row runs under `dbus-run-session` and injects the same private broker
as both logical buses. Fake Session1, ScreenSaver, and login1 owners prove
exact `Can*` gating, unavailable truth, serialized dispatch, owner fencing,
bounded uncertain no-replay completion, and typed results. Boundary and poison
rows prove every login1 symbol remains inside `src/services/session_actions`.
The environment always poisons the host system-bus address.

The Network applet slice ([Network applet](../shell/network-applet.md)) is
selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.(network-applet-|desktop-controls-system-status-network)' \
  --output-on-failure --no-tests=error
```

It runs the pure projection and request rows, the controller over the Settings
route's fake Network1 transport, the compiled QML offscreen under
`QT_FATAL_WARNINGS` with keyboard-only interaction on horizontal and compact
vertical panels, the credential-free source boundary, and the System Status
network lane. It has no installed-package or nested-session row yet.

The production Bluetooth applet slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.bluetooth-applet-' \
  --output-on-failure --no-tests=error
```

Its pure projection/request rows are joined by an exact-owner public-client
controller, compiled offscreen keyboard/accessibility and lease-close proof,
an ordered post-moc controller-surface contract, mutation-sensitive
pure/runtime dependency boundaries, and an installed production-package/source-
poison row. That installed row requires the staged
shell's KF6, Controls, and Tokens dependencies to resolve from their exact
relocated paths. `qindaqt.bluetooth-applet-surface` walks the controller-owned
property, method, and enumerator slices of `staticMetaObject`, compares the
property name/type/readable/writable/resettable/notify/constant/final fields
and method signature/return/type/access/revision fields, plus each enumerator's
name, enum name, scope, flag/scoped state, and key/value list, in order. It
rejects a deliberately expanded test surface and constructs the production
applet through an offscreen `QQmlEngine` to compare controller-specific
QML-visible property and method names with the same literal contract.
Token-pasted macros, public slots, and
cross-header macro aliases therefore cannot evade the compiled gate. The
textual boundary rows retain exact file/header allowlists, forbidden
dependencies or symbols, and manifest/registry/profile/QML/composition presence
contracts, with independent client/service, address, persistence, filesystem,
adjacent-module, and composition-removal poisons. No row contacts the host
session bus, display server, BlueZ, a radio, or pairing authority. The
offscreen row additionally proves that Escape rejects the exact current prompt
before closing the popup. The exact matrix and nonclaims are
detailed in [Bluetooth applet](../shell/bluetooth-applet.md). The installed row
also clears ambient loader paths and requires CMake's runtime dependency
resolver to locate KF6 GlobalAccel at the exact copied path inside the stage.
The B1 qualification used fresh strict GCC 15.3 Debug and Release roots. Each
profile built the production shell plus the focused targets, passed all eight
registered Bluetooth-applet rows, and passed six adjacent public-client,
manifest, catalog, resolver, notification-center applet offscreen, and
shell-runtime-catalog rows. This
is deterministic public-client/offscreen/package evidence only; it adds no
private-bus, compositor, BlueZ, host-radio, or hardware claim.

The production shell token boundary adds
`qindaqt.shell-runtime-token-publication`: with display and bus endpoints
absent and `QT_FATAL_WARNINGS=1`, it runs the production publisher before a
real hosted Task List applet, asserts `Tokens.ready`, the QindaPunk Nightfall
`bg.base`, a Controls label's concrete muted foreground, and atomic republish
to QindaPunk Porcelain. `qindaqt.shell-capture-matrix` now treats every QML
warning as fatal across the complete preview dispatcher and writes temporary
captures only beneath its build executable directory. The nested
`desktop.virtual.notification-shell-readiness-unit` requires the matching
live `ShellDevelopment1.tokens` fact shape and the exact `taskList` object
(`ready`, positive generation, at least one window); boot rows consume that
same validator. Known not-ready task phases and a stable-owner D-Bus `NoReply`
remain pending only inside the outer boot deadline; an unknown phase,
non-canonical generation, boolean count, extra field, or owner instability
fails closed.

`qindaqt.terminal-pty-bridge` includes a real-kernel regression for the gap
between master creation and the child opening its slave. A bridge-held
non-controlling slave guard must keep later prompt bytes readable after an
event-loop turn; the unrepaired Linux EIO path permanently disabled the read
notifier. `qindaqt.terminal-widget-adapter-offscreen` additionally requires
real child output to paint foreground glyph pixels, rather than accepting
searchable but visually blank scrollback.

The Launcher L1 production-adapter slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.launcher-' \
  --output-on-failure --no-tests=error
```

Its adapter and composition rows cover injected-root fixture trees with
canonical containment,
escaping-link and FIFO/non-regular negative controls, capped reads, debounced
watcher refresh with generation fencing, explicit inaccessible-root,
non-traversable-ancestor, and dangling-top-level-link degradation (with only
syscall-confirmed absence remaining normal), Settings1 persistence round trips
and unchanged-authority post-uncertainty convergence against a scripted fake
transport, and seam-based execution with entry-policy action inheritance and
a recording spawner/activator. The production composition row uses a private
bus, derives roots from an explicit environment snapshot, evaluates the audited
launch grant, and injects recording execution seams, so it starts no real
application. The only real children elsewhere in the slice are the inert
`/bin/true` and `/bin/false` fixtures. Fatal-warning-clean compiled offscreen QML covers
QST provisioning, pinned/recent/category/search rendering, persistence failure,
Tab and cross-section traversal, Return/Space activation, Escape, and accessible
enabled/denied/unavailable states. A second fatal-warning-clean row traverses
the production panel dispatcher and preview fallback. A runtime source-boundary
poison gate, a mutation-sensitive documentation/comment contract row, a
relocated `LauncherAppletRuntime` shell/module/import-closure installed-package
proof, and the shared component-closure row finish the slice. No row
contacts the host session bus, display server, real user applications, or
hardware: headless rows construct `QCoreApplication`, inherited display/bus
endpoints are removed from every launcher row, and GUI rows force the offscreen
software backend. The exact
matrix and non-claims are detailed in [Launcher](../shell/launcher.md) and
[ADR-0062](../adr/0062-bound-launcher-execution-behind-injected-seams.md).

The registered Clipboard applet slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.clipboard-applet-' \
  --output-on-failure --no-tests=error
```

Its pure projection, hostile-snapshot and whole-C0-invariant admission
(including the lifetime revision high-water across generation changes and the
valid generation-ceiling purge/restart boundary), complete snapshot-lineage
search fencing, controller fencing, seam, compiled
offscreen keyboard/accessibility/real-pointer, boundary-poison, and staged
installed-package rows run entirely offscreen against the in-process C0 model.
The production additions include
`qindaqt.clipboard-applet-composition-private-bus`, which joins the real public
Clipboard1 client to a fake service on an ephemeral private bus and injects a
fake Settings1 transport with exact user-consent provenance. Four registered
`qindaqt.clipboard-applet-consent-*` negative-control rows independently deny
missing, malformed, inherited-default, and ownerless consent, withhold existing
content before the service purge, and require its generation-advanced empty
snapshot before Disabled can be exposed; the two
`production-panel-*-offscreen` rows instantiate the source dispatcher and
compiled `Popup.Window` host with fatal warnings, host bus/display variables
unset, Tab/Return/Space parity, accessibility state, and Escape closure. The
installed-package row rewrites and inspects every staged Controls/Tokens
backing and optional plugin library plus the consumer for `$ORIGIN`-relative
RUNPATHs, moves the whole staged prefix, and reruns the consumer with
`LD_LIBRARY_PATH` unset. The separate
`qindaqt.clipboard-applet-runtime-installed-package` row source-poisons and
stages the shell-bearing component; `qindaqt.shell-runtime-component-closure`
requires the Clipboard module from every shell component, and
`desktop.virtual.package-contract` validates its DesktopVirtual stage. No row
contacts the host clipboard, ambient session bus, display server, or hardware.
The exact matrix and non-claims are
detailed in [Clipboard applet](../shell/clipboard-applet.md).

It is not evidence for QindaQt's native KWin plugin ABI. QindaQt pins KWin and
Plasma Activities to 6.6.6 exactly, while the Arch/Manjaro rolling repositories
had advanced to KWin 6.7.4 on 2026-08-26. The workflow therefore disables the
binary plugin instead of weakening or bypassing its exact CMake check. A full
default-preset build against the coherent qualified stack in the repository
`README.md` build instructions and the complete compositor selectors below
remain the ABI qualification boundary.

## Current profile-contract proof

The authoritative schema-v1 loader and typed validator are selected in any
complete build with:

```sh
ctest --test-dir build/dev -R '^qindaqt\.profile-' --output-on-failure
```

The same three tests can be configured directly from `tests/profiles` when a
later in-progress module makes the complete tree temporarily unbuildable. They
cover built-in/catalog behavior, strict JSON syntax and field types, exact
integer and range handling, global applet identity, deterministic structured
errors, lossless JSON-native settings values, and exactly one
notification-center instance in each of the eleven stock profiles. The isolated
profile suite passed 3/3 in both Debug and Release for this contract revision.
That evidence qualifies the persistence boundary only; it does not claim live
shell surfaces or profile editing UI.

## Touch rows

Touch ([ADR-0193](../adr/0193-a-finger-is-the-left-button-and-a-held-finger-the-right.md))
is proved at three levels. `compositor.hybrid-chrome-touch-policy` covers
the pure policy (tap, hold, slop, drag, two-finger swipes, non-roll targets,
the primary lifting first, fingers off the chrome while a gesture runs, a
stale sequence, cancel) and `compositor.hybrid-chrome-pointer-router` the
touch hit test that reaches nearby owned targets only and never past the
output clip; `compositor.development-input-protocol`
and `compositor.kwin-development-input-injector` cover the `touch-*`
contacts and their frames; `qindaqt.controls-touch` drives a real touch
device through `TouchContextArea` (a held finger requests the menu once, a
tap and a mouse do not) and flips touch mode to grow a Button to 44 and
back. The nested `compositor.touch-chrome.chrome.gtk-csd.{single-1080p,single-1440p-125}`
rows run the shade harness with fingers (their runner sets
`QINDAQT_DEVELOPMENT_INPUT_TOUCH=1`, which is what makes the development seat
claim touch; pointer rows keep a pointer-only seat): two members are grouped by a real
Meta+Shift drag, then a tap on the inactive tab activates it, a held finger
on the title row opens the group menu (proved by choosing Roll up from it),
two fingers swiping down on the strip unroll, a title drag moves the whole
container, and two fingers swiping up roll it up again, each state captured
from the private compositor's framebuffer. The surfaces that host
`TouchContextArea` keep their own rows (`qindaqt.desktop-surface-offscreen-qml`,
`qindaqt.file-manager-browsing-ui`, the task-list applet rows), which load
the real QML and therefore catch a missing or shadowing import. The laptop's
touch panel itself is checked by the user.

The on-screen keyboard ([ADR-0204](../adr/0204-the-on-screen-keyboard-is-the-compositors-input-method.md))
adds `qindaqt.osk-keyboard-model` (documents, placement, shift, pages, key
emission), the `[Wayland] InputMethod=` seed cases of `session.sessiondefaults`,
and the nested `compositor.touch-osk.osk.gtk-entry.{single-1080p,single-1440p-125}`
rows: the row writes a desktop entry whose Exec is this build's
`qindaqt-osk`, names it through `QINDAQT_OSK_DESKTOP_FILE` so the private
session's qindaqt/kwinrc seeds it, and KWin launches the keyboard on its own
input-method connection. A finger taps a GTK entry (the fixture's `entry`
mode logs the entries' allocations and text), the keyboard becomes visible
(KWin's `org.kde.kwin.VirtualKeyboard` `visible` property plus the
keyboard's evidence file, `QINDAQT_OSK_EVIDENCE_FILE`, which lists the placed
keys the flow aims at), fingers type `q`, a shifted `Q` and a backspace, an
injected hardware key hides the keyboard and still reaches the entry, and
the second entry brings it back, with captures `01-entry-mapped` …
`05-osk-returns`.

Touch edges ([ADR-0205](../adr/0205-touch-edges-and-touch-preferences-belong-to-the-compositor.md))
add `compositor.touch-edge-actions` (mapping, decoding, reservation
bookkeeping), `qindaqt.shell-edge-gesture-subscriber` (the shell's dispatch
table), the nested `compositor.touch-edges.edges.{single-1080p,single-1440p-125}`
rows (dbus-monitor on the private bus records
`EdgeGestureTriggered`; a finger swiped 160 px in from the left, top and
bottom edges is announced with its default action, the right edge and an
interior swipe stay silent), and the Settings rows
`qindaqt.settings-input-touch-model` and `qindaqt.settings-input-touch-section`
over a fake Settings1 transport. The Touchscreen switch has its own nested
row, `compositor.touch-chrome.enabled.gtk-csd.single-1080p`: the runner
starts the real `qindaqt-settings-service` on the private bus (schema from
the source tree, overrides under the private XDG roots), the driver commits
`input.touch.enabled=false` as a Settings1 user transaction and proves the
seat's only touch device stops (Compositor1 `Capabilities` reports the
development input device unavailable and `InjectTestInput` refuses a
finger), then commits `true` and proves it comes back.
## OBS console bridge rows

The OBS bridge ([ADR-0208](../adr/0208-console-buses-are-obs-sources.md))
is selected with `-R '^qindaqt\.obs-bridge-'` and exists only where the
OBS development files let `src/obs` build. `qindaqt.obs-bridge-sync` is pure:
the projection from an Audio1 snapshot to the console's OBS sources (names,
codes, capture rules, unique names) and the sync plan against what OBS
holds. `qindaqt.obs-bridge-libobs` starts libobs headless in-process, with no
frontend and no D-Bus, registers the two source types and drives the sync
through real sources and mixer channels: creation, rename in place, retarget,
removal with the channel freed, and adoption of a source restored from a
scene collection. `qindaqt.obs-bridge-module-load` loads the built
`obs-qindaqt.so` through `obs_open_module` the way OBS does and creates both
types. None of them touches the user's OBS or the live console; the installed
check (OBS lists the buses, a strip meters, a rename follows) is a package
gate on the desktop. `qindaqt.obs-console-dock`
([ADR-0394](../adr/0394-lease-the-audio-meter-stream-and-back-off-snapshot-retries.md))
needs no libobs startup and no bus: it drives the dock's meter lease and its
idle bars over the real audio client on the shared fake transport. On a host where
`obs_startup` cannot run headless (no display or graphics context, as on a build
machine's tty) `qindaqt.obs-bridge-libobs` and `qindaqt.obs-bridge-module-load`
fail at `obs_startup` before reaching any bridge code.

## Current design-token proof

QST-1 derivation and its QML adapter are selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.design-tokens-' --output-on-failure
```

The five tests cover schema-v1 and caller-input boundaries, property-style
metric ranges, deterministic reduced-motion/reduced-transparency/high-contrast/
text-scale transforms, exact opaque values for a loader-valid theme with alpha
in every source color, exact WCAG pair scopes across all six built-in themes,
GUI-thread-only publication, same-value suppression, and an offscreen QML
consumer observing one complete generation. The fifth gate performs a clean
staged install, configures a standalone C++ consumer against only installed
headers/static libraries, and verifies the exact QST-1 map plus representative
Qinda macOS accessibility values. The benchmark records an all-six-theme
derivation sample without an unstable absolute CI timing assertion.

These are value and software-renderer checks. They do not prove visual control
baselines, a Settings Center, Settings1 projection, assistive-technology bridge
behavior, repaint cost, memory residency, a production compositor, or physical
display behavior. Those gates begin with the later controls and application
slices. The exact role/pair contract and measurement policy are in
[QST-1 semantic design tokens](../architecture/design-tokens.md).

## Current reusable-controls proof

The compiled Controls S2 boundary is selected with:

```sh
ctest --test-dir build/dev -R '^qindaqt\.controls-' --output-on-failure
```

The focused behavior test publishes complete QST generations and covers all
public components, direct Qt accessible interfaces, pointer-equivalent keyboard
actions, disabled/busy/error/degraded state, Information/Warning/Error/Success
and Busy announcement transitions, same-status content announcements,
status-before-content event-turn coalescing, required/error FormRow-to-editor
association, full versus partial/hostile theme previews, compact long-text flow, exact RTL
switch/slider geometry, all six built-in themes, and reduced motion and
transparency. The source-policy gate rejects theme identities, palette hex
literals, and forbidden layer/service/framework imports in production QML.

Visual rows are five themes by compact/ordinary/large widths at 100%, plus all
five ordinary-width themes at truthful 125% and 150% device-pixel ratios. The
25 deterministic CTest names each launch the same executable in a fresh process
with one exact, validated QtTest data selector. The wrapper rejects missing or
scale-incompatible rows and requires exactly the requested tagged pass; this
prevents Qt Quick software-render state from crossing window lifetimes as
specified by [ADR-0021](../adr/0021-isolate-controls-visual-rows.md). Each row
waits through a named control's published QST transition duration, then checks
the applied DPR and pixel dimensions before comparing reviewed PNG fixtures.
Glyphs render only from repository-owned font bytes: the fixture registers the
Noto Sans Regular/SemiBold/Bold and Noto Sans Mono Regular files vendored
under `tests/controls/fonts/` (SIL Open Font License 1.1) with
`QFontDatabase::addApplicationFont`, verifies each registration exposes
exactly the expected family, rewrites every theme in the product catalog
(`data/themes/*.json`) with its `fontFamily`/`monoFontFamily` replaced by the
registered families into a runtime pinned-theme directory (all other fields
unchanged), and installs `QFont` substitutions for the original catalog names.
The rewrite is required because `QFont::insertSubstitution` is only consulted
when the requested family is absent from the host: with host Noto installed,
requesting `Noto Sans` resolves the host face regardless of any substitution,
which is exactly how the high-contrast theme bypassed the pin (measured
against Qt 6.11). The vendored name records declare the repository-owned
families `QindaQt Sans` and `QindaQt Sans Mono`, which no host-installed font
can declare, so the fixture cannot collide with or be shadowed by host Noto
however Qt or fontconfig order their matches; a host Noto package update
cannot change the rendered bytes. The loader fixes the C locale and fails
closed when a vendored file is missing, unreadable, renamed, carries invalid
OpenType checksums, or a theme catalog file cannot be read, parsed, or
rewritten. The row environment otherwise keeps the documented host fontconfig
configuration, because an empty configuration re-wraps text and removes the
fallback glyph the baselines contain instead of pinning bytes.

The matrix covers the five schema v1 themes above and, since theme schema v2
([ADR-0206](../adr/0206-theme-schema-v2-surfaces-motion-and-decoration-themes.md)),
two v2 themes with reviewed baselines of their own: `qinda-glass-dark`
(translucent, blurred materials) and `qinda-paper` (opaque), each at the three
widths and the two scales. Their rows prove the controls render from the
additive `material` and per-surface `motion` token groups exactly as from a
v1 theme; the rows are generated the same way and the baselines live under
`tests/controls/baselines/<scale>/`.

Four focused rows guard the pin. `qindaqt.controls-font-pinning` requires the
engine resolving the schema's `Inter` family to resolve to the
repository-owned `QindaQt Sans` family and to serve a name table
byte-identical to the vendored Regular file, requires direct requests for the
registered families to serve the vendored bytes, verifies every pinned theme
copy names only the registered families with every other field unchanged,
and validates every vendored file's sfnt table directory checksums and
`head.checkSumAdjustment` whole-font sum, so a renewal tool that rebuilds a
font without restoring its checksums fails this row instead of shipping a
malformed fixture. The three
`qindaqt.controls-font-fixture-missing`, `-corrupt`, and `-wrongfamily` rows
drive the missing-file, unreadable-file, and wrong-family failure branches of
the fixture loader and require the process to abort with the matching
diagnostic.

Host-font independence is proven by a dedicated canary row,
`qindaqt.controls-visual-no-noto-100-qinda-high-contrast-compact`, which reruns
the theme row that previously bypassed the registered families under the
checked-in
`tests/controls/fontconfig/no-noto/fonts.conf` applied through
`FONTCONFIG_FILE`. That configuration keeps the documented host fonts and
rendering rules but rejects exactly the host families the theme catalog can
name (`Noto Sans`, `Noto Sans Mono`), so a fixture that renders any host Noto
byte drifts against the reviewed baseline and fails. Setting
`FONTCONFIG_FILE=/dev/null` is not a proof of anything: fontconfig cannot
parse it and silently falls back to the standard host configuration, so such
a run passes regardless of a host-font bypass. The canary row also points
`XDG_CACHE_HOME` into the test build tree so fontconfig never writes to the
user's cache. Regenerating baselines with
`QINDAQT_UPDATE_CONTROLS_BASELINES=1` re-renders pixels when the vendored
bytes, themes, QML, or rendering change, and the resulting baseline diff must
be reviewed.
The behavior gate separately proves reduced-motion duration projection. The gallery
includes explicit error, busy, disabled, degraded, checked, and ordinary states
so those appearances are reviewable in every row.
The staged consumer removes its previous build-confined prefix, installs only
the `ControlsQmlModules` component (declared in `tests/controls/CMakeLists`
because the product rules for those two QML modules live in the broader
`SettingsAppearanceRuntime` component), requires the exact 14 Qt-generated QML
deploy paths with no extra QML source, and resolves representative Controls
properties through strict tooling analysis and compiled runtime loading only
from that installed QML root.
Ambient source/build QML paths are absent. A separate no-threshold benchmark reports the median
PSS delta of a token-plus-controls gallery versus a matched bare Qt Quick
process from exact `smaps_rollup` PIDs.

The complete `^qindaqt\.controls-` prefix currently discovers 34 tests: one
behavior test, the 25 visual rows, the no-Noto canary row, font pinning,
three font-fixture fail-closed controls, source policy, staged installed
import, and the PSS measurement. The selector is runnable after a focused
build of exactly these targets:

```sh
cmake --build build/dev --target \
  qindaqt_controls_visual_tests qindaqt_controls_behavior_tests \
  qindaqt_controls_font_pinning_tests qindaqt_controls_font_fixture_negative_tests \
  qindaqt_controls_memory_probe qindaqt_controls_bare_memory_probe \
  qindaqt_controls_qml qindaqt_tokens_qmlplugin qindaqt_controls_qmlplugin \
  -- $(portageq envvar MAKEOPTS)
```

This boundary is software-renderer, package, and process-memory evidence. Live
AT-SPI, compositor focus, physical DPI/GPU output, Settings/AppShell/service
composition, and end-user application workflows remain outside S2. See
[QindaQt.Controls 1.0](../shell/controls.md) for the public contract.

## Current shell and panel-surface proof

Pure panel planning, editor transactions, visibility policy, owner-bound client,
orchestration, and backend-neutral surface reconciliation are selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.(shell-layout|shell-customization|shell-visibility|shell-orchestration|shell-surface)-' \
  --output-on-failure
```

The value modules also have standalone entry points under their corresponding
`tests/shell_*` directories. The two layout tests cover deterministic wildcard
expansion, every edge/alignment, cross-edge collision prevention, work-area
reservation, malformed inventories, checked coordinate boundaries, and the
1080p/WUXGA/1440p mixed-DPI logical matrix. They passed 2/2 in strict Debug and
Release builds and 2/2 under focused UndefinedBehaviorSanitizer
instrumentation.

The customization tests cover panel and applet commands, immutable
manifest-catalog placement decisions, exclusive coordinator lease handoff,
optimistic revisions and exhaustion headroom, all-output failure atomicity,
preview commit/cancel, durable plus provisional undo/redo, read-only editor
status, and side-effect-free command evaluation. Visibility tests cover every
hide mode, scope filtering, wire bounds, producer/consumer round trips,
owner/epoch/revision state, actual surface overlap, and fail-closed batch
validation. Client tests cover debounce, timeout/backoff, stale replies,
service loss, and exact unique-owner read/signal handoff on a private
`dbus-daemon`. Orchestration tests cover output-generation equality, profile
surface bijections, interaction leases, safe-visible planning, and policy-to-
surface translation. Surface tests cover exact anchor/margin/zone planning,
persistent in-place transitions, dismissal liveness, and prior-set retention
across backend failures. These are toolkit-neutral, fake-backend, or isolated
private-D-Bus proofs.

Applet production-resolution policy is selected without opening a window with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.applet-runtime-resolution$' --output-on-failure
```

It proves exact manifest lookup, horizontal/vertical placement rejection,
invalid-edge rejection, compiled implementation registration, typed unresolved
states, grant filtering, and deny-default least authority. The QML cache build
proves the clock and notification-center components are compilable; visual
behavior and interaction require a separately isolated display test and are
not claimed by this unit selector. Manifest and catalog tests additionally
prove that the notification-center package requests no capabilities.

The production Wayland surface matrix is selected with:

```sh
ctest --test-dir build/dev \
  -R '^shell\.production-surface\.(1080p|wuxga|1440p)$' \
  --output-on-failure
```

For a renderer-qualified 1080p row, retain the scenegraph backend trace without
overriding backend or render-loop policy:

```sh
QT_LOGGING_RULES='qt.scenegraph.general=true' \
  ctest --test-dir build/dev -V \
  -R '^shell\.production-surface\.1080p$' --no-tests=error
```

The trace must identify a QRhi backend selected by Qt. A trace that says
`Loading backend software` remains valid layer-protocol evidence but does not
qualify the production renderer.

Each row boots a disposable virtual KWin session without enabling compositor
mutation APIs. A painted ordinary client first maximizes to the complete
output. The production `qindaqt-shell` then loads the schema-valid
`qindaqt-surface-proof` fixture and maps exactly three real layer surfaces: one
background-layer desktop, one top-layer bar, and one top-layer shelf. The
fixture retains QindaQt's qualified top-bar and 52%-width shelf geometry but
sets both hide modes to `never`. This keeps the initial-publication/work-area
proof independent from the live intelligent-hide policy that a maximized
window is expected to trigger. The harness rejects a fixture with another
identity, panel set, or hide mode before starting KWin.

The bounded client protocol parser associates every role with its unique
backing `wl_surface` and explicit common `wl_output`. Layer, anchor,
exclusive-edge/zone, and desired-size setters remain pending until that backing
surface commits. Each compositor configure snapshots the then-committed role
epoch; only a `configure -> acknowledge -> non-null buffer attach -> commit`
chain can establish the active mapped epoch. The probe freezes that exact epoch
while the reduced work area is observable, before shell teardown. Later or
unacknowledged configures and uncommitted setters cannot backfill the proof.

The desktop role must request background layer 0, anchors 15, no exclusive
edge, exclusive zone -1, desired size `(0, 0)`, and the complete configured
output size. Both panel roles must request layer 2 when created. The top role's
committed state must be layer 2, anchors 13, edge/zone 1/30, and desired size
`(0, 30)`; the bottom shelf role must commit layer 2, anchors 6, edge/zone 2/54,
and the profile's exact 52%-width desired size. Both mapped configure sizes are
checked against the live output. The ordinary client must then maximize to the
reduced work area and return to the complete output after shell exit. Qualified
logical sizes are
1920x1080 -> 1920x996 -> 1920x1080, 1920x1200 -> 1920x1116 -> 1920x1200, and
2560x1440 -> 2560x1356 -> 2560x1440.

This proves the real desktop/top/bottom layer roles, work-area causality, and
teardown at three resolutions. The surface row removes the shared nested
helper's `QT_QUICK_BACKEND=software` fixture so Qt selects its production RHI
backend; scenegraph render-loop policy remains owned by the production shell
entry point. `shell.surface-protocol-trace` separately exercises stream
fragmentation, bounded line/chunk/capture rejection, pending-versus-committed
state, multiple configure selection and ordering, null/unmapped attaches, and
object-ID reuse/destroy ambiguity. Relevant malformed or over-bounded input
fails closed. Rendered settings drop targets, live automatic-hide protocol
transitions and animation, partial panels, and heterogeneous multi-output
surface publication remain unclaimed. The production code consumes live
window-state inventory, but this deliberately never-hidden nested matrix is not
evidence for that separate policy and transition boundary.

## Current notification foundation proof

The model and freedesktop adapter are selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.(notifications|notification-(host|presentation))-' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^qindaqt\.notification-(surface-layout|surfaces-offscreen|focus-offscreen)$' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^qindaqt\.notification-center-(entry|applet-offscreen)$' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^qindaqt\.notification-output-(selector|authority-qt)$' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^qindaqt\.(session-lock-|shell-runtime-options|notification-(privacy-policy|presentation-privacy))' \
  --output-on-failure
```

The three model/adapter tests cover bounded submissions and replacement,
lifetime-safe ID allocation, ownership, close, dismiss, expiry and action
policy, immutable revisions, standard identity and signals, protocol errors,
and two independent callers on a private D-Bus. Presentation protocol and
descriptor-channel tests cover token format/comparison, exact schema, restart
epoch, normalized and D-Bus values, bounds, ordering, malformed payload
rejection, exact one-shot records, and descriptor consumption. Four host
tests cover typed startup conflicts/failures, standard and private-object
rollback/release, single-presenter authentication, targeted revision signals,
disconnect handoff, authorized dismiss/action behavior, deterministic deadline
rearm/cancel/early-fire behavior, and the concrete one-shot QTimer.

The pure presentation-client test covers exact-owner authentication, timeout
and bounded retry, invalidation coalescing, late-reply rejection, revision and
epoch policy, operation preflight and serialization, resident action success
without a revision advance, timeout/malformed/remote-failure recovery,
owner-change interruption, stale operation replies, and release. A real
private-D-Bus test runs the Qt client against successive host owners and verifies
resynchronization and action activation-token forwarding.
`qindaqt.session-supervisor` proves the secret is absent from child arguments,
both descriptor consumers start, the notification-host PID remains stable
across repeated shell PID replacements, and replacements use the same
non-secret compositor argument contract. It also proves failed replacement
launches retain the host, stable operation resets retry pacing, stop cancels a
pending retry, and initial second-child startup failure rolls back the first. On a private session bus it additionally proves
unrelated-PID rejection, live shell-PID admission, Session1 logout reply and
shell/host/optional-agent stop order, and the exact XML surface. A disposable
non-secret helper proves the optional network secret agent never blocks
readiness and is restarted after every exit (ADR-0445;
`qindaqt.session-optional-children` holds the optional-child cases, split from
`qindaqt.session-supervisor` for size). A killed
notification host is replaced without ending the session
(`qindaqt.session-notification-host-recovery`), and
`qindaqt.session-optional-child` checks the restart schedule with manual
timers. These tests open no display and inject no input.

Hang and bus-loss recovery ([ADR-0445](../adr/0445-recover-every-session-component-without-ending-the-session.md))
has five short rows. `qindaqt.session-shell-liveness-monitor` drives the
supervisor's liveness countdown with manual timers over a real datagram
socketpair: startup grace, deadline, renewal by each ping, ignored datagrams, a
ping still unread when the deadline fires, and disarm.
`qindaqt.session-shell-liveness-response` drives the reaction (which signal, the
core-dump cap, the SIGKILL escalation, stale verdicts) with manual timers and a
recording signaller, starting no process. `qindaqt.session-shell-liveness`
runs the real supervisor against the token helper acting as the shell, with
millisecond policies and fault injection from the environment
(`QINDAQT_TEST_SHELL_FAULT=hang|silent`, `QINDAQT_TEST_SHELL_FAULT_AFTER_MS`,
`QINDAQT_TEST_SHELL_FAULT_GENERATIONS` for how many launches misbehave,
`QINDAQT_TEST_SHELL_IGNORE_ABRT`, and `QINDAQT_TEST_SHELL_ABRT_MARKER`, a file the
helper appends to when SIGABRT arrives). In fault mode the helper makes itself
non-dumpable, so the deliberate aborts add no core to the host's core store (a zero
core limit alone still pipes a record to `systemd-coredump`); the waits are
multiples of a one-second deadline so a loaded host does not fake a hang. It
asserts the signal sequence, that the replacement receives the same token digest,
and that the host and session are untouched. `qindaqt.service-bus-loss-exit` kills a private `dbus-daemon` under the
shared guard with the exit action injected, and `qindaqt.settings-service-bus-loss-status`
does the same under the real Settings1 binary and requires exit status 75. A
test must not put a consuming read in a `QTRY_*` expression: the macro evaluates
it again after the wait, so use `MSG_PEEK` as `qindaqt.service-watchdog` does.

`session.sessionbusbootstrap` pins the display-manager entry contract: an
existing bus is preserved, while an absent address produces exactly
`dbus-run-session -- <original argv>`. The session optional-child lifetime row
also proves the separate KGlobalAccel daemon starts, receives one bounded
restart, and is gone after stop. Production nested qualification must observe
KWin, Compositor1, shell consumers, and `org.kde.kglobalaccel` on that same
private broker; see
[ADR-0158](../adr/0158-bootstrap-one-session-bus-before-the-compositor.md).

`qindaqt.notification-presentation-model` covers first-snapshot baselining
without popup replay, new/replacement ordering, monotonic expiry, center-open
suppression, popup/history caps, transient exclusion, operation preflight,
success-only popup removal, retention and renewed expiry after rejection,
serialized busy state, eight-second production error lifetime, and injected Do
Not Disturb behavior: immediate low/normal filtering, critical bypass,
urgency-changing replacements, Active/Recent retention, and no replay on
disable, including service-owner/epoch rebaseline and a rejected operation
whose popup becomes suppressed while it is in flight.
`qindaqt.notification-presentation-policy` separately covers its
default-off session lifetime, change signals, exact critical admission, and
fail-closed unknown urgency while enabled.
`qindaqt.notification-privacy-policy` and
`qindaqt.notification-presentation-privacy` cover default denial, read-only
publication, complete model/status/timer clearing, critical suppression,
transport-free operation rejection, in-flight result suppression, and unlock
baselining without popup or history replay.
`qindaqt.session-lock-authentication` and
`qindaqt.session-lock-transitions` deterministically exercise the three-owner
quorum, expected-PID match, stale owner/request fencing, early locking, active
signals, double-inactive confirmation, bounded service-object retry, and
fail-closed stop/restart. `qindaqt.session-lock-qt-transport` runs the real
asynchronous Qt adapter against a private `dbus-daemon`, with separate KDE
`AboutToLock` and freedesktop `ActiveChanged`/`GetActive` interfaces on the same
object. It also kills that isolated daemon after reaching `Unlocked` and proves
immediate transport-loss revocation. `qindaqt.shell-runtime-options` and
`qindaqt.session-supervisor` prove
the token descriptor and compositor PID form one validated launch bundle.
The supervisor fixture also becomes a Linux child subreaper and uses disposable
subprocesses to prove that KWin-parent death terminates the witnessed supervisor
and supervisor death terminates a tokenized child; it never signals a desktop
or compositor process.
`qindaqt.notification-surface-layout` covers preferred sizes at 1080p, WUXGA,
and 1440p; 200% logical geometry; compact clamping; and unusably small output
rejection, including the zero-popup 38-logical-pixel status surface, the
center's 384-logical-pixel minimum usable width, and its 384x284 result on a
compact 400x300 output. Popup minimum usable width remains 240 logical pixels.
`qindaqt.notification-surfaces-offscreen` instantiates the card, popup, active,
and recent-center QML with the software renderer, verifies literal plain-text
body/error rendering and busy control disabling, and keeps overflow actions
plus Dismiss within a 400-pixel card. It also exercises the center's
Settings1-backed accessible Do Not Disturb control without synthesizing input.
At the planner's compact 384x284 result it also proves distinct English header
controls, Qt Quick's natural bidirectional focus traversal, and bounded
busy/error status geometry. Translated and right-to-left header layouts remain
unqualified.

`qindaqt.notification-center-entry` uses an injected shortcut registrar to
cover the shell-private applet facade, stable action identity, default `Meta+N`
sequence, callback dispatch, request-acceptance state, and independently
observable active-binding changes. It never calls KGlobalAccel or mutates the
developer's shortcut registry. `qindaqt.notification-center-applet-offscreen`
uses the software renderer to cover the disabled-without-facade fallback,
accessible open/close labels, the narrow toggle request, read-only Do Not
Disturb state and indicator, and the audited QML entry-point dispatcher.
`qindaqt.notification-output-selector` deterministically joins the ordered
public `Compositor1.Outputs` frame to an exact
`ShellVisibilitySnapshot.outputGeneration` and Qt output-ID set. It covers
semantic-primary transfer, unchanged primary, replacement/removal, missing
authority, generation/ID mismatch, strict wire rejection, and the former stale
`primaryScreen()` mutation. `qindaqt.notification-output-authority-qt` uses a
fresh private `dbus-daemon` to prove exact-owner binding, invalidation-before-
refresh, transfer publication, owner loss, and owner replacement. Both are
display-free; the registered S3 dual-output row remains responsible for the
real KWin/layer-shell transfer proof.
`qindaqt.notification-surfaces-offscreen` also covers the window-scoped Escape
close route and a focusable initial target without activating a real surface.
`qindaqt.notification-focus-offscreen` isolates the enabled natural focus
cycle, including an action-bearing card and nonempty history, and verifies its
inverse traversal plus the Qt Accessible roles/names of every required control.
None of these tests opens a production surface or injects input.

These focused presentation checks do not start a compositor or inject input.
The focused `shell.notification-native-popup` fixture is the native replacement
for the legacy live row's lock/privacy proof. Its test-owned `Session1` connection
selects the actual production compositor through daemon UID/PID and a real
ordinary socket/PIDFD attachment. Both the independent public native monitor and
the unchanged production shell consume current targeted nonce receipts from the
actual fork; the fixture exports no native backend or presentation decision.
The public descriptor launcher provisions the unchanged notification host and
shell without putting their shared access token in argv, environment, or logs.

The native fixture checks a committed, mapped production popup in the compositor
inventory, then releases only its own selected Session1 name. The live shell and
host must remain running while privacy becomes Unknown, all private models clear,
and no notification popup/center remains mapped. A fresh shell/selection maps
another popup before the actual native lock request. Current Locked/Protected
receipts must prove clientless black protection, and critical submissions during
both denials must remain cleared. The runner requires the fixed native locker to
be absent and refuses its presence; it exercises no PAM, authentication, unlock,
or input. Locker-launch refusal is expected and never reported as successful
lock admission. The temporary broker has no activation entries and the system
bus points to a nonexistent private path. Each invocation preserves its fixture,
compositor and production-child logs, including failures.
The launcher explicitly receives `--session ''` and `--no-xwayland`; omitting
the empty session starts its installed default supervisor and optional children.
The runner uses a short disposable transport root, canonical numeric socket
basename and private 077 umask, and stops the compositor before its empty broker.
The retained manifest records the actual fork PID and socket mode/UID. The
qualified 1080p/100% private row passed both behavior cases plus Qt lifecycle
cases (4 passes, zero failures/skips) with one mapped popup before each transition
and zero mapped notification surfaces afterward. This is clientless native
privacy qualification; it supplies no authentication or physical-output claim.

`QINDAQT_NATIVE_POPUP_PRODUCTION_BUILD` optionally selects an immutable compatible
production build for the runner's shell/host/Settings/launcher/plugin artifacts;
it defaults to the active build. `QINDAQT_KWIN_WAYLAND` must select the exact
qualified native fork. This does not qualify physical output protection,
authentication, the historical keyboard/settings/restart matrix, or installed
deployment. Run its focused gate with:

```sh
ctest --test-dir build/native-popup -R '^shell\.notification-native-popup$' \
  --output-on-failure -V
```

The historical live matrix below still contains its legacy KScreenLocker and
shortcut assumptions; those rows do not supply native receipt/privacy proof.
Their separate live counterpart is selected with:

```sh
ctest --test-dir build/dev \
  -R '^shell\.notification-live\.(1080p|wuxga|1440p|scale-125|scale-150)$' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^shell\.notification-live\.race-10x$' --output-on-failure
```

Each live row first installs into a uniquely named child of the active build
tree and verifies the installed launcher, supervisor, notification host,
Settings1 service and application, production shell, and exact KWin plugin
artifact. It then creates a fresh temporary HOME/XDG tree and private
`dbus-run-session`, with `DISPLAY` and `WAYLAND_DISPLAY` absent before starting
the staged launcher. The driver refuses any inherited session bus/display and
never reads or writes host KGlobalAccel state, user configuration, uinput, or
the active seat. `dbus-run-session` and all nested descendants run in one new
session/process group; the outer driver refuses its own PID/group as a cleanup
target and boundedly terminates, kills, and checks disappearance of that exact
group after success, failure, or timeout. All keys enter KWin through the
explicit scenario-gated development input device. The settings-route action
also receives the exact staged settings executable under this private boundary
and starts it as a normal shell child. Production keeps detached application
launching, while the live row can prove that no settings process escaped its
disposable process group.

The shell's only test observation endpoint is the read-only
`org.qindaqt.ShellDevelopment1.Snapshot()` described by
[ADR-0020](../adr/0020-authenticate-private-live-evidence.md). It registers only
after the shell matches Compositor1's bus PID to the supervisor-provisioned
KWin PID and observes live development-test capabilities. The harness matches
the endpoint bus PID to the externally observed production shell PID. On the
one allowed shell restart, the supervisor passes the exact predecessor PID only
inside development mode; the replacement waits boundedly for only that owner's
name release and uses D-Bus `DontQueueService`/`DontAllowReplacement`, so it can
neither queue behind nor evict a competing owner. It joins
that view with Compositor1 `DevelopmentShellSurfaces`, whose production gate
rejects before inspecting KWin state and whose development result is restricted
to the two notification scopes plus the whole-desktop `dock` scope. The
Notification Live driver selects only its two exact roles, rejects duplicates,
and proves the exact mapped output, committed geometry, center activation,
popup inactivity, initial focus, and every named forward/reverse focus
transition.
Each decoded shell snapshot must repeat the externally authenticated shell PID;
a later response from a replacement process is rejected rather than reused.

The primary phase requires private `org.kde.kglobalaccel` ownership by the
exact nested KWin PID, then uses the real KF6 GlobalAccel registry for default
`Meta+N`, intentional disablement, `Meta+Shift+N` remapping, old-binding
non-dispatch, remapped dispatch, and default restoration. It exercises normal
and critical freedesktop notifications, production DND interaction, Active and
Recent retention, no replay, Settings routing, and Escape. Separate phases make
the DND Settings1 transaction visibly Saving, force a confirmed persistence
rejection, terminate the exact stopped private Settings1 PID to prove uncertain
fail-quiet state, prove outage last-confirmed truth, and authenticate a fresh
Settings1 owner. Notification-host action/dismiss busy/error counters are
observation-only; this matrix does not add a mutation seam to manufacture a
host operation rejection. Immediately before stopping Settings1, the probe
re-resolves its bus PID, requires it to match the authenticated PID, requires
its POSIX session ID to match the disposable driver, and checks every signal
result. The outer driver applies the same immediate owner/PID/session check
before terminating the first shell. A stale, recycled, or host-session PID is
therefore a hard failure rather than a signal target.

The lock phase calls the actual nested KScreenLocker object only after
Compositor1 and both locker names resolve to one owner and the exact KWin PID.
All subsequent `Lock()` and `GetActive()` calls address that authenticated
unique owner directly, preventing a well-known-name ownership change between
authentication and use.
KScreenLocker 6.6.5 makes D-Bus `Lock()` immediate, so the harness first writes
its exact `[Daemon] RequirePassword=false` setting inside the fresh temporary
`XDG_CONFIG_HOME`. It validates that the resolved config path remains below the
harness temp root and reads the file back before KWin launches; deletion is
automatic with that root. This never reads or changes the host's locker
configuration and never requests or injects a password. The exact contract is
sourced from KScreenLocker tag `v6.6.5`:
`settings/kscreenlockersettings.kcfg` defines the `kscreenlockerrc` file,
`Daemon` group, and `RequirePassword` key; `interface.cpp` selects immediate
locking for D-Bus callers; and `ksldapp.cpp` handles password-disabled user
activity.
It requires all popup, center, status, operation, and history projections to
clear and remain clear, and a newly submitted critical item remains denied.
The password-disabled private locker consumes the first development-device key
as unlock activity, so this row deliberately does not mislabel a synthetic
locked `Meta+N` as pre-unlock evidence. The item stays resident through the
double-inactive unlock baseline and must return
only to Active, never popup/history replay. Unlock activity still enters only
through KWin's development input device. Finally the harness restarts
Settings1 and shell independently, requires the notification-host PID to remain
stable, requires a replacement shell PID and fresh evidence authentication,
and rejects uncertain-write or notification replay. Before shell termination,
it starts one private helper whose single D-Bus connection seeds and retains
ownership of an ordinary host-resident record while DND is enabled. The helper
PID is authenticated through the private bus before the replacement must report
exactly Active=1, Popup=0, Recent=0. The replacement probe then asks that exact
owner to close the ID through the standard host interface and clears its Recent
projection by keyboard before ending the row. This preserves the production
owner-only close contract across independently launched probes.

The core rows are exact logical 1920x1080, 1920x1200 WUXGA, and 2560x1440 at
100%. Fractional rows are reported separately: the virtual-output scenario
loader writes 125% and 150% into disposable KWin output state and the probe
accepts them only when Compositor1 reports that exact live scale and the exact
integral logical geometry. Unsupported or ignored scale therefore fails; it is
never relabelled as applied evidence. `race-10x` repeats the complete 1080p
lifecycle on ten fresh private runtimes.

The exact candidate integrated as `1b4e284` passed all five installed profile
rows and `race-10x` before independent acceptance. On the conflict-resolved
manager tree, a fresh 1,299-action Debug build, the 11 exact non-nested
Notification/Compositor/session regressions, and a new installed 1080p row all
passed. The manager teardown audit found no matching private process or recent
fixture root. This combined-tree smoke supplements rather than replaces the
independently reviewed five-profile and ten-repetition evidence.

This proves nested compositor keyboard behavior, not physical input, a real
user lock screen, a screen-reader bridge, multi-seat/session switching,
alternative lockers, suspend/resume, physical mixed-output behavior, or visual
screenshot baselines.

## Current Global Menu production-shell proof

The complete G0 model/presentation, G1 transport, and G2 production-shell
composition boundary is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.global-menu-' --output-on-failure --no-tests=error
```

The five G1 rows add a bounded AppMenu registrar on a private
`dbus-run-session`, hostile dbusmenu conversion, an exact-owner asynchronous
client against a fake exporter, complete focused-window composition, and a
source-boundary checker that must reject four planted runtime/platform
poisons. The registrar row covers exact standard lookup/list calls,
cross-caller replacement/unregister refusal, capacity, stale owner-generation
rejection, name collision rollback, and automatic unique-owner retirement.
`qindaqt.global-menu-registrar-retirement` separately exercises last-window,
multi-window, and full-capacity owner loss, checking the removed signal values
and surviving owners without retaining shared registration storage in the
fixture. Build and run this row with AddressSanitizer when changing registry
lifetime handling: it detects the freed-owner reference-count write that caused
the September 19 shell aborts, even when a normal allocator masks the defect.
The dbusmenu rows cover recursive wire marshalling, all standard calls,
properties, invalidation signals, depth/item/text/icon/shortcut bounds, unknown
property tolerance, changed-equal (replayed) revision rejection, owner loss, and
one Event for one accepted activation. Composition proves the applet snapshot
comes from the focused registrar entry only after PID/name authentication and
that loss or focus withdrawal clears authority. The transport-composition row
also proves a native announced service/path is resolved to its exact owner and
withdrawn on loss.

G2 adds `qindaqt.global-menu-runtime-composition-private-bus`, which feeds a
revisioned authenticated identity through the public shell window-actions
client, verifies registrar residency and one activation against a fake
exporter, clears truth on provider loss, and reports `degraded` when another
peer owns the registrar name. The same private-bus row starts a second real
provider process and proves both a compositor-PID mismatch and a regressed
identity revision leave the facade unavailable and empty; an attempted action
produces zero provider `Event` calls in both variants.
`qindaqt.global-menu-runtime-boundary-poison`
requires that composition to borrow the shared client and reject planted
private-compositor/second-transport dependencies.

All six Global Menu QML rows import the compiled
`QindaQt.Shell.GlobalMenu` module under `QT_FATAL_WARNINGS=1`. The submenu row
proves Up/Down/Right/Left traversal, Enter/Space activation exactly once,
Escape and focus-loss closure, the six-level cap, and accessible popup/menu
item state. The production-panel keyboard row hosts the real
`PanelAppletRow`/`BuiltinAppletContent` dispatcher and proves the key-only
Tab → Down → Down → Right → Space route through a required `Popup.Window`.
`qindaqt.global-menu-installed-package` stages only
`GlobalMenuAppletRuntime`, authenticates the shell's relocated module library,
and resolves the installed manifest under source poison. The shared
`qindaqt.shell-runtime-component-closure` row independently includes this
component and the Global Menu library in every shell-carrying component.

Every bus is the fresh broker created by `dbus-run-session`; the hostile
ownership variant's only additional process is the inert test exporter whose
distinct bus-daemon PID is the negative-control input. Offscreen/package rows
contact no inherited display, input, compositor, hardware, or network. These rows qualify
production-shell instantiation, installed QML/manifest wiring, and submenu
behavior, but not a foreign toolkit, real login session, or nested installed
desktop. Those remain contained-session gates. See
[Global application menu](../shell/global-menu.md),
[ADR-0056](../adr/0056-adopt-standard-appmenu-dbusmenu-transports.md), and
[ADR-0063](../adr/0063-project-authenticated-active-window-identity.md).

## Current status-notifier foundation proof

## Current status-notifier proof

The tray foundation and its production D-Bus transports are selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.status-notifier-' \
  --output-on-failure
```

Seven CTest rows run in Debug and Release. The `values`, `registry`, and
`presentation` rows are strictly source and unit level: they cover validated
item/icon/menu/status values with hostile bounds (including canonical unique
bus names, root object path, in-place aggregate pixmap checks), the exact-owner
keyed registry with generation fencing (spoofed owner, stale reply, duplicate
identity, restart, live-owner rebaseline, generation-fenced loss, bounded
owner history, capacity overflow, malformed-replacement degradation, monotonic
watcher epoch fencing with empty/partial/full reconciliation, atomic same-owner
and cross-owner identity handover, conflicting-target rollback in both event
orders, 64-for-64 post-prune replacement in both event orders, generation and
epoch exhaustion, interrupted-first-population identity/capacity replacement,
invalid-completion next-epoch recovery, intent revalidation), watcher loss and
reconnect rebaseline presentation, typed accepted request intents, and a
scripted lifecycle driven through the injected fake transport. Attachment
cases distinguish null-first refusal, different-sink reattach refusal, explicit
detach state clearing, and destructor-triggered detach.

The four transport rows (`watcher`, `item-client`, `monitor`, `icon`) run
against a private session bus: the fixture spawns `dbus-daemon --session` and
every connection targets that address, so no test touches the host bus or
desktop. The watcher row covers registration by bare path and by service name,
unique-name keying, bus-daemon-authenticated owner-loss retirement, protocol
properties/signals, and `NameOwnedElsewhere` truthful degradation. The
item-client row covers live
descriptor fetches, New*-signal refetch coalescing, hostile wire payloads
(oversized pixmaps, malformed structs, bad tooltips, unknown or missing
properties), bounded strings, late-reply generation fencing, and recorded
activation intents. The monitor row covers registry population from a live
watcher, owner-disconnect retirement with bounded owner-slot release,
watcher-restart rebaseline (the fake item re-registers with the replacement
watcher, matching real item behavior), Degraded last-known-good presentation,
and validated intent dispatch with stale-generation and invalid-orientation
refusals. The icon row covers injected-theme-root lookup, ARGB32 decode bounds,
and deterministic fallback. DBusMenu rendering and assistive-technology
behavior remain separate later milestones with their own gates; the rendered
panel tray is proven by the applet's offscreen production-dispatcher row
below.

The registered Status Notifier tray applet slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.status-notifier-applet-' \
  --output-on-failure --no-tests=error
```

Its eleven rows cover the pure applet projection (phases including read-denied
unavailable, the 24-row presentation cap with truthful overflow, descriptor
matching, and depth-capped menu flattening), the controller over a scripted
source seam (capability gates, exactly-once generation-fenced dispatch against
hostile reentrancy, owner-loss fencing, data-URL icon truth, and the
fail-closed degradation acknowledgement action), the real
registry/monitor/watcher adapter composition over a private session bus
(including immediate Degraded notification when a rejected live update —
malformed replacement or capacity overflow — degrades the registry, and
acknowledgement recovery with last-known-good retention), the
compiled QML offscreen/keyboard/accessibility rows under fatal warnings, an
eight-case boundary-poison gate (direct D-Bus wire authority, QProcess,
Wayland/KWin/LayerShell, private headers) extended with the shell-composition
pair and its item-client bypass poison, a staged installed-package row
with the same `$ORIGIN`-relative RUNPATH rewrite, relocation, and reruns as
the clipboard lane, the production-composition private-bus row (real watcher
service plus monitor adapter behind the controller, exactly-one activation,
acknowledgement, owner-loss clearing, and the explicit read-denial negative
control), the production-panel keyboard row through the real source dispatcher
under fatal warnings with host display/bus variables unset (Tab traversal,
Return activation, `Popup.Window` context menu, Escape closure), and the
source-poisoned shell-component runtime-installed row. No row contacts the
host bus, display server, or hardware.
The exact matrix and non-claims are detailed in
[Status notifier tray](../shell/status-tray.md).

## Current shell iconography proof

The confined XDG icon-theme module (`src/shell/icons`, compiled
`QindaQt.Shell.Icons`) is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.shell-icons-' --output-on-failure --no-tests=error
```

Four rows run in Debug and Release. The locator row builds hostile fixture
theme roots under the build directory and proves exact/threshold/scalable
matching, scale-aware directories, inherits chains with cycle guard and depth
cap, hicolor-last ordering including the full-chain-cap boundary,
`-symbolic` preference, deterministic root order, `../` and symlink-escape
refusal, oversized-index refusal, and the bounded index cache. The resolver
row covers desktop-entry id mapping, app-id normalizations, precedence, and
hostile-document/entry refusal over injected application roots. The provider
row runs offscreen under `QT_FATAL_WARNINGS=1` with host display and bus
variables unset: SVG recolor pixel assertions, raster rendering at device
size, placeholder determinism, the LRU bound, over-long-id refusal before
cache access, canonical tuple cache-key sharing, and hostile-id flood rows
asserting bounded cache key bytes and bounded process RSS. The QML row
instantiates the compiled `Icon` element through the real
`IconRuntime::install` seam with a published QST-1 theme.
No row contacts a host bus, display, compositor, network, or hardware. See
[Shell iconography](../shell/iconography.md) and
[ADR-0072](../adr/0072-shell-iconography-confined-xdg-icon-themes.md).

## Current task-list proof

The task list's complete source, producer, and operation boundary is selected
with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.task-list-' --output-on-failure --no-tests=error
```

The rows cover the pure T0 model (values, batch validation, grouping,
intents, scope filtering, presentation), the T1 atomic task-fact decoder
(hostile field sets and types, unknown references, duplicate/oversized/
malformed inventories, exact 4,096/4,097-window bounds, schema/revision/action-
generation validation, and container membership/lineage bounds), the facts
producer's exact-owner lineage (coherent-to-Ready publication, signal-raced
refresh fencing, malformed-reply degradation with retained generation,
degradation/stop `stateChanged` notification, stop availability withdrawal,
non-replying-authority timeout and bounded retry, owner loss/replacement,
late-reply fencing, foreign epochs, revision regression/equal-revision
collisions, and the 4,096-window stress scene), and the operation adapter
(window-level `Unavailable` outcomes with stable adapter codes,
stale-generation and
degraded-source admission rejection, stopped-producer admission fencing,
serialized Busy fencing, Submit/Release/Dock reply mapping, canonical Submit
reply lineage (`protocol`, `transactionId`, `containerId`, `status`, and
`revision`) with forged/recycled/cross-lifetime rejection, exactly-once
Uncertain on timeout/owner change, protocol-fixed Dock revision rejection, and
unsupported-authority pre-rejection).
The Qt transport row runs fake `CompositorShell1` task facts and the legacy
`Compositor1` container-operation surface on a fresh private `dbus-daemon`.
It proves exact-unique-owner binding for reads, directed invalidations, and
mutations, including cold-start known absence, owner loss, and replacement.
`compositor.shell-task-facts` independently proves publication fencing,
bounds/reference rejection with prior-generation retention, constant-size
pre-source unauthorized denial, panel-owner credential changes, the
authorization flag returned with each reply, and that an unchanged sample keeps
the already encoded payload (ADR-0383).

Every transport process is the QtTest executable itself on a private bus; the
rows contact no host session bus, compositor, display, input, hardware, or
network. Production composition and QML presentation are qualified separately
below; no focused row claims a live desktop window inventory. See
[Task list source model](../shell/task-list.md)
and [ADR-0044](../adr/0044-inject-task-list-facts-into-the-shell.md).

The S1 rejection-repair controls additionally require rejection of a
peer-forged `NameOwnerChanged` loss while its target owner remains connected;
the host-unregistered wire signal and idempotent degraded startup; signed
`(int, int)` item actions;
strict known-property wire types; distinct live-owner timeout and immediate
transport-error outcomes; one generation shared by simultaneous and sequential
paths from the same live owner within one watcher epoch; root-path population;
canonical theme-root confinement; and the
512-pixel bound for theme-decoded and fallback images.

`qindaqt.task-list-update-cost` is a measurement harness rather than a
correctness row ([Task list](../shell/task-list.md), "Update cost and revision
fencing"): it prints `QINDAQT_BENCH` lines with thread CPU time and `dataChanged`
per title update on a 16-window strip over the host's real desktop entries and
icon themes, asserting only the deterministic row-model traffic, never a
wall-clock bound. Read its numbers from `ctest -V -R task-list-update-cost`.

The registered task-list applet slice is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.task-list-applet-' --output-on-failure --no-tests=error
```

Its rows cover the pure bounded strip projection (cap, overflow truth,
determinism), the shell-private controller over fake authority/operation seams
(cold-start Loading with the bounded transition to Degraded, capability gates,
stale/foreign lineage refusal, exactly-once pending fences, the two-task dock
dispatch fencing BOTH participants until its single terminal result,
synchronous in-dispatch completion attribution, owner loss), the bridge over
the real T1 adapter with a fake transport (truthful window-level
`Unavailable`, serialized Busy, stale-generation and degraded-source
rejection), fatal-warning-clean offscreen compiled-QML state rows plus
keyboard traversal over the theme-published Tokens/Controls plugin path
(Tab/Backtab, horizontal Left/Right and vertical Up/Down with endpoint stops,
Return/Space/Menu, context-menu dispatch), the production composition on a
private session bus (shared exact-owner client routing for all five actions,
grouped sequencing, generation fences, one terminal outcome, and owner-loss
stale-truth clearing), a horizontal/vertical production dispatcher plus
disabled preview row, a static boundary poison probe with
injected-violation self-tests that also requires the explicit
`QindaQt.Controls`/`QindaQt.Tokens` imports and rejects any applet-owned
palette literal, and a relocated `TaskListAppletRuntime` installed-package
proof whose consumer builds against only staged files (with the staged
Controls/Tokens modules and theme), reruns after the whole stage moves with
`LD_LIBRARY_PATH` unset, and starts the staged shell catalog under hostile
ambient source paths. All focused rows run offscreen or on private fakes; none
contacts a host bus, display, compositor, or hardware.

## Current Settings1 and persistent quieting proof

Settings persistence and its consumers are selected with:

```sh
ctest --test-dir build/dev -R '^qindaqt\.settings-' --output-on-failure
ctest --test-dir build/dev \
  -R '^qindaqt\.(notification-quieting-settings-bridge|notification-quieting-controls-offscreen|notification-(surfaces|focus)-offscreen)$' \
  --output-on-failure
```

Schema/model tests cover the v2 default/type, immutable-v1 loading, explicit
valid v1 migration, corrupt/unsupported rejection, and atomic documents.
Protocol tests cover ordinary and real-QtDBus recursive JSON-native
display-shaped values, shared aggregate byte/node budgets, depth/list/map/key
bounds, canonical `g:"v"` null, signed/unsigned integer edges, exact finite
double bit patterns, malformed Unicode/NUL rejection, direct-transport
pre-marshalling defense, and bounded fixed reply envelopes. Repository/service tests cover
copy-on-write save failure, no-op, conflict, validation, revision exhaustion,
validated QindaQt profile precedence/migration/rejection, hostile opaque
transactions, private-bus name collision, release, and restart. Client tests
cover serialized activation/backoff, synchronous-start recovery, exact
commit/invalidation lineage, exact UnknownKey empty-authority acceptance and
fabricated-map rejection, timeout uncertainty without replay, stale-owner
subscription and pending-reply generation fencing, activation completion
without an owner, repeated-start-failure Retry truth, same-owner epoch and
equal-revision contradiction rejection, same-object stop/start, replacement epoch/rebaseline,
real private-bus nested Object commit, profile fallback after user removal,
persistence/reconstruction with exact null/list/map/numeric metatypes,
oversized persistent-startup rejection, and local daemon loss. Controller tests
cover owner loss while accepted-save/conflict intent is pending and persistent
validation/save/revision-exhaustion diagnostics without replay.
Settings-app/shell QML tests cover failure/Retry/recovery, stable confirmed
diagnostics, structural state, focus, and accessibility semantics.
The bridge proves fail-quiet initialization, retained last-confirmed values,
independent privacy precedence, ordinary-controller reopen, repeated shell
reconstruction with one service, both-side reconstruction from one file, and
no replay.

The service process-lifecycle test creates a real activation directory and two
successive private `dbus-daemon` instances. It records the first activated
service's exact PID, owner, and epoch, terminates that daemon, and requires the
PID to disappear within five seconds. It then activates through the same
descriptor on a replacement daemon, requires a distinct live process/owner/
epoch, and terminates the second daemon with the same no-orphan assertion. An
exact-executable cleanup guard prevents a failed assertion from leaving either
fixture process resident. The same test accepts explicit
`QINDAQT_TEST_SETTINGS_SERVICE_{DATA_ROOT,EXECUTABLE,SCHEMA_DIR}` paths so the
release gate can rerun the identical daemon-loss/reactivation proof through the
installed activation descriptor, binary, and schemas in an isolated prefix.

This evidence uses private D-Bus and offscreen software rendering. It does not
claim a real session bus, live assistive technology, compositor focus,
KGlobalAccel dispatch, or pointer/keyboard automation.

## Current XDG Settings portal appearance proof

The appearance-only backend is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.portal-' --output-on-failure --no-tests=error
```

The pure rows cover exact standard enum/RGB projection, all built-in QST
themes, high-contrast and reduced-transparency inputs, wrong types/tokens,
unknown themes, nonopaque accent failure, bounded catalog loading, and source
precedence. Settings1-source rows prove exact owner/epoch replacement, stale
old-owner replies, withdrawal, and recovery. A real private-bus row checks the
backend v1 introspection, `ReadAll` filters, `Read` errors, `(ddd)` accent
signature, bounded change signals, service-name collision, rollback, and
release.

The process row lets a disposable `dbus-daemon` activate the exact portal and
Settings1 executables, observes both owners and PIDs, proves read-only standard
truth, kills the daemon, requires both processes to exit, and repeats on a
fresh daemon with fresh owners/PIDs. The staged-package row reruns that process
proof through the installed portal executable and themes, validates the D-Bus
descriptor, hardened systemd unit, Settings-only `.portal` declaration, exact
selector, and one installed copy of each runtime artifact, then proves source
and installed-private-header poison rejection.

`qindaqt.portal-frontend-selection` stages only the QindaQt metadata plus the
installed KDE provider declaration, starts the real `xdg-desktop-portal` on a
private `dbus-run-session` bus, and injects a FileChooser-only object at the KDE
backend name. It proves exact Settings `ReadAll`/`Read` projection and live
`SettingChanged`, KDE-first FileChooser routing, Background rejection, and
that another `XDG_CURRENT_DESKTOP` cannot select QindaQt. The auxiliary
Documents and PermissionStore names are reserved by the test process so the
frontend cannot activate host services.

`qindaqt.portal-frontend-toolkit` uses the same private fixture and launches a
Qt 6 Widgets probe with `QT_QPA_PLATFORM=offscreen` and
`QT_QPA_PLATFORMTHEME=xdgdesktopportal`. It requires initial Dark
`QStyleHints::colorScheme()`, a contrasting palette derived and applied by the
probe, then a live Light hint signal and matching derived palette. The row does
not assert automatic replacement of an application's explicit palette.

The staged-package row repeats both frontend rows with the installed selector,
`.portal`, executable, and theme/schema paths. Mutation controls independently
open the default/Background routes, advertise a non-Settings family from
QindaQt, and add duplicate Settings entries; the exact singleton checker must
reject every mutation while accepting the unmodified source and installed
files. Host session-bus variables are removed before every daemon starts.
These rows do not contact or modify the user's portal frontend, host D-Bus
services, or installed packages. They do not qualify GTK/GSettings, Flatpak,
an installed desktop session, or any real non-Settings implementation. See
[XDG Settings portal appearance backend](../architecture/portal-service.md).

## Current Appearance Settings S0 proof

The modular Appearance route and its additive Settings Center composition are
selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.appearance-(values|preview|settings-model|page)$' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^qindaqt\.settings-app-' \
  --output-on-failure
```

Four further `settings-app-` and unit rows cover the process boundary
([ADR-0395](../adr/0395-destroy-the-settings-scene-before-its-models-and-return-from-main.md)):
`qindaqt.settings-launch-arguments` and `qindaqt.settings-qml-teardown` (with a
negative control), `qindaqt.settings-app-help-exits` (the real binary's exit
status and streams for `--help` and usage errors) and
`qindaqt.settings-app-shutdown-loop` (twenty offscreen open/close cycles under a
poisoned heap, serial). An AddressSanitizer tree is the stronger form of the
same rows. Configure a separate tree from the release preset's flags plus
`-DCMAKE_C_FLAGS="-fsanitize=address -fno-omit-frame-pointer -g1"`,
`-DCMAKE_CXX_FLAGS="-fsanitize=address -fno-omit-frame-pointer -g1"`, the same
`-fsanitize=address` for the exe and shared linker flags, and
`-DQINDAQT_ENABLE_STRICT_WARNINGS=OFF` (the sanitizer build trips
`-Werror=maybe-uninitialized` in generated qmlcachegen output otherwise), build
`qindaqt-settings` and the rows' test targets there, and run
`ASAN_OPTIONS=detect_leaks=0 ctest -R 'settings-(app-(help-exits|shutdown-loop)|qml-teardown|launch-arguments)'`
(Qt's own exit-time allocations make leak detection report unrelated noise). The
stability round ran these rows, and the 20-cycle loop on both the offscreen
and a private headless-Weston Wayland platform, clean under that tree.

The four Appearance rows cover strict typed values and enum metatypes, exact
active-v2 defaults/constraints plus v1 migration fallback, all six built-in
QST preview maps, per-key Settings1 sequencing, same-lineage conflict/Revert,
clean and partially dirty external rebase, exact outbound keys, uncertain
no-replay, owner loss, owner/epoch replacement in the reply-to-snapshot gap,
confirmed diagnostics, later-key partial-failure results, and fail-closed
snapshots. The offscreen page row uses ordinary click, toggle, and typed-text
paths, validates action/result/failure-state wiring, and proves accessible
status roles plus full visible forward/reverse traversal at 420×320. The
desktop-identity row is non-vacuous: it checks source and desktop-entry/install
contracts and requires the freshly built executable to embed
`org.qindaqt.Settings` before any window construction.

The Settings application rows close the executable/package boundary. The
route-construction row enumerates all registered routes and launches each
under private session and system bus loss; the active Loader must report a
ready page or its registry-declared unavailable diagnostic before the bounded
timeout. Separate negative rows reject a resident route without that witness
and a diagnostic Loader impersonating an available page. The installed row
stages the explicit `SettingsAppearanceRuntime` component, removes host
display/Wayland/QML/library overrides, and checks the complete registered
route inventory from the relocated prefix. It also proves the installed
`lib/qt6/qml` import root, relative Tokens RUNPATH, complete
Controls/Tokens/Appearance payload, and merged built-in theme search.

This is private fake-transport, sanitized installed-runtime, and offscreen
software-renderer evidence. It
does not prove a live session bus, persisted appearance settings across a
session restart, compositor-applied wallpaper/fonts/scaling, live AT-SPI, or a
nested desktop screenshot. Those integration rows remain later gates.

## Current Customize Settings preset proof

The layout preset page (ADR-0267), its hostile boundary, and the relocated
package are selected with:

```sh
ctest --test-dir build/dev -R '^qindaqt\.settings-customize-' \
  --output-on-failure --no-tests=error
```

The presets row runs the production model over a temporary installed catalog,
a user store that appears on first save, and an injected Settings transport.
It proves built-ins before own presets with their provenance, a switch that
is reported only after confirming readback (and survives a stale snapshot),
refused and unanswered switches reported and never replayed, Save current
layout including a panel edit written after load, every name rule and the
50-preset bound, own-preset rename, duplicate and delete, Modified and
Restore original, deletion of the active preset only after the fallback
switch is confirmed, and the default preset against the Settings1 schema.
The page row runs warning-fatal, renders 720- and 1080-wide software scenes,
and checks the two sections, text badges, each kind's actions, switching by
pointer and keyboard, the name dialog's validation, delete and restore
confirmation, busy and degraded states, and the delay slider. The
window-lifecycle row constructs the page inside the real `Main.qml` in both
responsive hosts and proves closing the window and leaving the route never
prompt. The panel-delay row keeps the delay's confirmed-write contract. The
boundary row scans every C++ and QML file owned by the route. It accepts C++
includes only from Qt/system headers, the route's own directory, or the public
`include/` trees of its named dependencies; all other repository-relative
includes fail. Independent negative controls plant the exact sibling
`src/apps/settings_center/settings_route_registry.h` include and a `../` escape
and require both to be rejected. The same row rejects shell, LayerShellQt,
compositor, and D-Bus dependencies. Only the named composition source may
construct the public Settings1 Qt transport with `QDBusConnection`; adding that
dependency anywhere else fails.

`qindaqt.settings-customize-installed-route` stages the complete explicit
Settings runtime component and runs the common hostile Settings package script.
It additionally requires the relocated Customize QML module, profile catalog,
and applet manifest catalog before exercising all registered route intents.
The selector never starts a session bus, nested compositor, host service, or
input backend. Live shell adoption of a switched preset, live AT-SPI, and
rendered session matrices remain downstream evidence.

## Current Bluetooth Settings route proof

The public-client model, warning-fatal page, hostile boundary, and relocated
package are selected with:

```sh
DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
  ctest --test-dir build/dev -R '^qindaqt\.settings-bluetooth-' \
  --output-on-failure --no-tests=error
```

The seven rows use an injected fake Bluetooth transport or absent private buses
only. The model row proves bounded address-free adapter/device projection,
class/icon/RSSI truth, exact owner/epoch/revision admission, paired-only
connection actions, exact prompt-ID forwarding, serialized pending/convergence fences, one discovery
lease, and release on route departure. The adversarial model row proves that
rejected, failed, uncertain, inexact, owner-lost, and owner-replaced acquisition
cannot leave a wait-for-nothing close fence, and rejects duplicate identifiers,
overlong names, and invalid class/RSSI values. The page row runs with
`QT_FATAL_WARNINGS=1` in 900×700 wide and 420×320 compact software scenes and
checks accessible role/state/name truth, disabled controls, action wiring,
Escape prompt rejection, and the always-enabled host-entry Close target. The allow-list boundary scan and
independent negative controls reject sibling application internals, parent
escapes, private Bluetooth service headers, and pairing authority. The
window-close row uses a stub to isolate successful-release waiting, then uses
the real client/model to prove rejected, uncertain, owner-lost, and owner-
replaced pending acquires release the QML close fence; it also exercises
Bluetooth Escape/Tab entry through the compact Settings host. The installed row
stages the real runtime, requires failure while the installed Bluetooth module
is withheld despite the developer tree, then launches the relocated route after
restoration.

The Settings Center selector adds deterministic registry-derived route
order, canonical startup, Ctrl+7, PageTab accessibility, Escape/Tab
focus, responsive Loader
exclusivity, route-departure lifetime signaling, and the common relocated
package. Neither selector contacts a host bus, BlueZ, or radio. Pairing/trust/
remove behavior, physical Bluetooth qualification, live AT-SPI, and nested
desktop screenshots remain outside this proof.

## Current Power Settings route proof

The public-client model, debounced slider, warning-fatal page, hostile boundary,
and relocated package are selected with:

```sh
env -u DBUS_SESSION_BUS_ADDRESS \
  DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
  ctest --test-dir build/dev -R '^qindaqt\.settings-power-' \
  --output-on-failure --no-tests=error
```

The six rows use an injected fake Power transport, an injected session-action
stub, or absent private buses only.
Model coverage proves bounded supply/profile/hold/brightness projection,
textual state/warning/estimate truth, exact raw values, shared action admission,
retained-stale presentation/admission closure, success convergence, retry-status
recovery, owner replacement, and opaque session-client injection without model
action authority.
Slider coverage proves that a 120 ms burst sends one final raw request, exact
normalized and raw-equivalent values send nothing, invalid or stale targets are
rejected, and authority replacement cancels dispatch. The page row runs with
`QT_FATAL_WARNINGS=1` in wide and compact
software scenes and checks accessible role/name/value descriptions, disabled
internal brightness, Power/session action wiring, destructive confirmation,
and first-focus admission. The allow-list and independent poisons reject
sibling/private service imports, direct D-Bus outside the named composition,
and direct platform-action authority outside `session_actions`. The installed row withholds
the staged Power module while the developer module remains present, then proves
the restored relocated route with both host buses unavailable.

The Settings Center selector adds deterministic registry-derived route
order, Ctrl+8, Power PageTab accessibility, Escape/Tab entry, exclusive
wide/compact Loaders,
canonical construction, and the common relocated package. No selector contacts
UPower, power-profiles-daemon, login1, ScreenSaver, sysfs, Wayland, a host bus,
or hardware. Live session actions, internal-display mutation, live AT-SPI, and
nested desktop screenshots remain outside this proof.

## Current Clipboard Settings route proof

The public-client-only preference/state page, exact-lineage clear action,
hostile content boundary, and relocated package are selected with:

```sh
env -u DBUS_SESSION_BUS_ADDRESS -u DISPLAY -u WAYLAND_DISPLAY \
  DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
  ctest --test-dir build/dev --output-on-failure --no-tests=error \
  -R '^qindaqt\.settings-clipboard-'
```

The six rows use injected fake Settings1 and Clipboard1 transports or absent
private buses only. Preference coverage proves the schema-default-off baseline,
rejects inherited `true` as consent while retaining a direct explicit-opt-in
commit, revokes mutation after a later non-Boolean value, and covers
draft/apply convergence, explicit conflict resolution, authority replacement,
and uncertain-write no replay. Service coverage decodes only enough public
descriptor metadata to count entries, presents capacity/privacy truth, and
proves confirmation plus dispatch are fenced to exact owner, epoch, generation,
and revision. Success waits for authoritative snapshot convergence; failure or
uncertainty cannot replay the clear, and a transport-uncertain result must
notify the Pending → Uncertain QML property transition. That assertion drains
only the client's queued operation completion and requires exactly one model
notification before any fetch timeout, preventing a later state-change signal
from becoming a false positive.

The page row runs with `QT_FATAL_WARNINGS=1` in 900×700 wide and 420×320
compact software scenes. It checks metadata-only disclosure, accessible
roles/state, admitted Close focus, preference wiring, and explicit clear
confirmation. Positive and negative allow-list scans reject sibling/private
imports, path escapes, payload decoding, `QClipboard`/`QMimeData`, per-entry
copy/select/remove/read authority, and D-Bus outside the route composition.
The installed row stages the real runtime and launches `--page clipboard` from
the relocated prefix with host display and bus authority unavailable while the
developer QML tree remains present.

The Settings Center selector additionally proves registry-derived route
order, canonical startup, `Ctrl+9`, PageTab accessibility,
Escape/Tab entry in both layouts,
Loader exclusivity, construction under authority loss, and the common relocated
package. The pre-existing Customize and Bluetooth lifecycle rows construct the
same root in-process and link the static Clipboard module/plugin, preventing an
unresolved unconditional route import from bypassing their behavioral checks.
These rows do not contact a host clipboard, data-control server,
session/system bus, or compositor. They do not claim content presentation,
individual-entry mutation, configurable retention, live Wayland capture, live
AT-SPI, or nested-session screenshots.

## Current Color Settings route proof

The public-boundary model, apply fencing, warning-fatal page, hostile
boundary, and relocated package are selected with:

```sh
DBUS_SESSION_BUS_ADDRESS=unix:path=/nonexistent \
  DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
  ctest --test-dir build/dev -R '^qindaqt\.settings-color-' \
  --output-on-failure --no-tests=error
```

Every Color row pins both D-Bus addresses to nonexistent sockets in its
CTest environment, so the selector cannot silently inherit a live host bus.
The composition treats an unreachable session bus as an expected degraded
state: it logs the Settings1 start failure at info level on the
`qindaqt.settings.color.composition` category and presents unavailable
truth through the model, so the warning-fatal in-process `Main.qml` host
rows (`qindaqt.settings-navigation-layout`,
`qindaqt.settings-navigation-interaction`,
`qindaqt.settings-customize-window-lifecycle`, and
`qindaqt.settings-bluetooth-window-close`) also pin both bus addresses and
stay green with no bus reachable.

The eight rows use injected fake Display1/Settings1 transports and temporary
discovery roots only. The model row proves output/assignment/catalog
projection, exact owner/epoch/revision admission, unusable-document and
stale-retained closure, selection fencing across hotplug, disconnected-record
read-only truth, and the absence of compositor-application invokables. The
apply row proves fenced draft dispatch, no-op refusal, conflict and uncertain
outcomes without replay, in-flight fencing, owner replacement, and the C1
import refresh and typed rejections. The composition row redirects the XDG
data locations to a fresh home and proves the composition provisions the
mode-0700 EUID-owned user import root and that a first import through the
public C1 provider succeeds there. The page row runs with
`QT_FATAL_WARNINGS=1` in 900×700 wide and 420×320 compact software scenes and
checks accessible role/state/name truth, disabled controls, action wiring,
the compositor-application disclosure, and always-admitted host-entry
targets. The navigation-page row drives the real Settings Center host under
`QT_FATAL_WARNINGS=1` in both layouts: Ctrl+0 selection, Color PageTab
accessibility, Escape/Tab entry, and exclusive wide/compact Color Loaders.
The allow-list boundary scan and independent negative controls
reject compositor symbols, system color daemons, private Display service
headers, sibling application internals, and direct D-Bus outside the named
composition root. The installed row stages the real runtime, requires failure
while the installed Color module is withheld despite the developer tree, then
launches the relocated route after restoration.

The Settings Center registry/controller rows verify deterministic
registry-derived route order; construction and installed rows
verify canonical route roots and the relocated package. No selector contacts
a host bus, a host display, a real ICC directory, Wayland,
or hardware. Compositor/display profile application, colord integration,
HDR/WCG runtime behavior, live AT-SPI, and nested desktop screenshots remain
outside this proof.

## Current Settings Center navigation S1 proof

The typed registry/controller, responsive route host, existing route
regressions, and component-only package boundary are selected with:

```sh
ctest --test-dir build/dev --output-on-failure \
  -R '^qindaqt\.settings-(route-registry|navigation-(controller|layout|interaction))$'
ctest --test-dir build/dev --output-on-failure \
  -R '^qindaqt\.settings-app-'
```

The registry, controller, layout, and interaction rows cover bounded
descriptors, invalid component/availability truth, duplicates and capacity,
deterministic route/component projection,
unknown-selection preservation, previous/next/index behavior, 720×520 wide
and 440×360 compact presentation, exactly one active route Loader, real
scene-graph delegates, route switching, PageTabList/PageTab/selected semantics,
Escape/Tab focus paths, fixed shortcuts, and accessible fail-closed notices.
The interaction row also covers Notifications behavior. The application
rows cover multiple hostile CLI intent forms, desktop identity, all 21
registered route roots under private session/system-bus loss with active-Loader
witnesses, one missing-theme poison requiring pre-QML exit 3, and a relocated install
staged with only `SettingsAppearanceRuntime`. The installed row also withholds
its required Appearance QML module while the developer tree remains present,
requires root-construction failure, repeats the poison for Network and Audio,
reinstalls the runtime component, and only then proves all 21 complete
routes from the sanitized stage. A resident fake route with no Loader witness
is rejected independently.

Every route now requires one complete QST-1 generation because navigation is
token-styled. Settings1 route models use independent transports, while Network,
Audio, Bluetooth, Power, Clipboard, and Color use their distinct public service
clients. Focused construction
rows prove unavailable startup surfaces; public client suites remain
authoritative for exact-owner and reply fencing.
This proof is offscreen and package-isolated; it does not claim live AT-SPI,
compositor focus, screen-reader traversal, or the later platform-route matrix.

## Current Audio Settings route proof

The first-party Audio route over the public Audio1 client is selected with:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error --parallel 1 \
  -R '^qindaqt\.settings-audio-(model|model-adversarial|page|boundary|boundary-poison)$'
```

The model row uses only the injected fake audio transport: it proves bounded
device/stream projection with default identity, exact owner/epoch/revision
exposure, capability and per-target admission, one-shot set-default, device
and stream volume/mute dispatch with hostile level/serial refusal, degraded
truth that stays admitted exactly as the client preflight admits it, and
visible never-replayed uncertain outcomes. The adversarial row adds owner
loss and replacement, epoch fencing of a pending operation and retired
serials, ignored foreign and late completions, retained stale truth, and a
retry that rediscovers without replaying. The offscreen page row proves
accessible roles and names, action wiring including slider release and switch
toggles, stale and owner-loss presentation, compact focus reveal, and Tab
cycling in both directions, including the negative control that host entry
targets the first enabled, admitted action when the default output admits
none of its own controls. The Settings Center navigation page row proves the
integrated route end to end: Ctrl+6 selection, `settingsNavButton_audio` and
`settingsCompactTab_audio` accessible PageTab roles, Escape return to the
active route tab, and Tab entry into the page's declared first focus target
in both the 720×520 and 440×360 host layouts, with
`wideSettingsRouteAudioLoader`/`compactSettingsRouteAudioLoader` activation.
Boundary and poison rows fail on private service, WirePlumber,
PipeWire, or Qt D-Bus sources, an invokable outside the closed intent
surface, text entry, a stream-move surface, or a private dependency; the
Settings Center installed-package row additionally withholds the installed
Audio module and requires relocated-root failure before restoring it. No row
contacts the host session bus, PipeWire, or WirePlumber.

## Current Font F0 and F1 proof

The pure F0 boundary, the fontconfig discovery provider, the Settings1
persistence composition, and the pre-`QGuiApplication` session bootstrap are
selected with:

```sh
ctest --test-dir build/dev -R '^qindaqt\.font-' --output-on-failure
```

The F0 rows (`qindaqt.font-catalog`, `qindaqt.font-preferences`,
`qindaqt.font-preferences-codec`, `qindaqt.font-bootstrap`,
`qindaqt.font-preferences-coordinator`) cover the pure catalog, preference
validation, codecs (including exact-typed wholesale rejection of wrong-typed
Settings1 values), derivation, and LKG coordination.
`qindaqt.font-discovery`, `qindaqt.font-discovery-hostile`, and
`qindaqt.font-discovery-bounds` run the real fontconfig provider against
vendored OFL fixtures (`tests/services/font_discovery/fixtures`, provenance in
its README) staged into private temporary directories with an injected
configuration file and cachedir: deterministic family/style/weight/spacing
mapping and ordering under normal and reversed fixture filenames, catalog
integration, malformed/missing configuration, missing injected directories,
injected directories without a configuration file (ill-formed, never ambient
host fontconfig), hostile non-font content, symlink loops and unreadable
files, control-character style rejection, string-length pattern rejection,
deterministic bounded truncation over thousands of directory entries, and the
`productionDefault()` default-configuration contract under a staged
`FONTCONFIG_FILE`. The `/dev/null` poison belongs only to the separate
injected-directory-without-configuration rejection row; it is not evidence for
the production-default request shape. The host default fontconfig configuration
and host font directories are never consulted by any injected row.
`qindaqt.font-settings-bridge` drives the public Settings1 client through a
fake transport: confirmed-snapshot synchronization, hostile-value and
wrong-typed-value LKG retention, write refusal without a baseline,
invalid-draft refusal, the six-key fixed-order commit round trip with fresh
baselines between keys, confirmed-conflict stop without replay,
uncertain-write fencing, malformed post-commit snapshot fencing (the
just-written key becomes `Uncertain`, the sequence ends, and remaining keys
stay `NotAttempted`), and fail-closed transport loss.
`qindaqt.font-settings-bootstrap` covers the pure bootstrap half: guarded
application of valid/invalid preferences to the default font and the
case-insensitive live-catalog family gate.
`qindaqt.font-session-bootstrap` proves the production composition root in
child processes on private `dbus-daemon` buses: the pre-`QGuiApplication`
guarded call applying confirmed preferences served by a fake Settings1
service and by the real `qindaqt-settings-service` (seeded through the real
`CommitUserTransaction` wire), plus fail-closed rows for an unset bus address
(no autolaunch), an absent bus, an absent service, a wrong-typed snapshot, a
malformed envelope, a confirmed family absent from the staged catalog, and a
valid reply whose resolved owner relinquishes Settings1 before reply
acceptance.
`qindaqt.font-application-bootstrap-wiring` is the source-level P1-6 regression
gate: all four first-party composition roots must contain exactly one guarded
helper call before `QGuiApplication`/`QApplication` construction; policy stays
inside the helper. Their installed-metadata rows additionally prove the calls
remain inert when the preference source is absent.
`qindaqt.font-preferences-boundary` and `qindaqt.font-discovery-boundary` are
the poison gates: `font_preferences` is fully transport-free, Qt D-Bus/Gui is
confined to the session bootstrap composition source, and fontconfig to the
discovery provider. The
`qindaqt.font-preferences-installed-consumer` and
`qindaqt.font-discovery-installed-consumer` rows rebuild external CMake
consumers from a staged prefix and execute them offscreen.
The four first-party application selectors (`^qindaqt\.(editor|terminal|file-manager)-`
and the Settings Center rows) exercise the guarded bootstrap call on every
existing CLI/offscreen startup path under an absent settings authority.

This evidence uses private temporary directories, fake transports, private
D-Bus daemons, and offscreen rendering. It does not claim a host session bus,
host font installation changes, or rendered typography baselines.

## Current compositor proof

The focused live checks are:

```sh
ctest --test-dir build/dev \
  -R '^(session\.(nested-wayland-xwayland|parent-wayland\.weston-headless|virtual-output\.|installed-plugin-discovery)|compositor\.(kwin-plugin-nested|kwin-plugin-unload-restores-clients|kwin-shell-window-actions|production-control-read-only))' \
  --output-on-failure
ctest --test-dir build/dev \
  -R '^compositor\.(kwin-plugin-nested|kwin-plugin-unload-restores-clients)$' \
  --repeat until-fail:10 --output-on-failure
```

The milestone boundary passed the complete 40-test suite in both Debug and
Release configurations. The focused commands above isolate its live session
proofs; they do not replace the complete-suite gate.

`compositor.kwin-shell-window-actions` runs serially under a private session
bus, disposable build-root XDG directories, and the cache-pinned release-
matched KWin virtual runtime. One fake shell process maps a committed
`scope=dock` layer
surface while separate native Wayland and XWayland client processes map real
buffered ordinary windows. From the bound shell PID it observes the current Windows/visibility
fence and proves activate, minimize, unminimize, raise-order, and request-close
effects through `CompositorShell1`; a separate bus process using the same valid
UUID/generation must receive `unauthorized`. That wrong-PID process also sends
megabyte-scale window, epoch, and revision fields and requires a compact reply
with no echoed field. The same row compares the projected Wayland PID with its
real child process and requires a typed-null AppMenu window id, then compares
the XWayland XRes PID and exact projected AppMenu id with that child's PID and
native X11 window id. A wrong-PID identity read must be bounded,
`unauthorized`, and contain no identity fact. The row uses no host display,
input, D-Bus session,
hardware, or `tests/session` desktop scenario.

That row also introspects the live `CompositorShell1` object—including the
atomic `TaskListSnapshot` method and directed change signal—and compares its
complete method and signal name sets with the checked-in XML. The native
Wayland client announces one valid KDE AppMenu service/path through KWayland on
the same Qt Wayland connection; the row observes those exact values, then
replaces them with an overlong service, a malformed service, and a malformed
path in separate phases. Each hostile phase must publish typed unavailability,
and each intervening valid announcement must recover with a later identity
revision.

The deterministic companion rows are `compositor.shell-window-actions` for
bound-PID admission, unbound authority, authenticate-before-parse hostile
fields, authenticated entry bounds, echo-free fixed failures, stale-before-
lookup, unknown UUID, Hybrid routing, executor failure, and fixed rate bounds;
`compositor.shell-window-identity` for fake credential/source ordering,
revision and action-generation fencing, typed absence, paired appmenu
announcements, malformed payload rejection, and echo-free authorization;
`compositor.shell-task-facts` for atomic generation advancement, count and
reference bounds, hostile-value rejection with last-good retention,
authenticate-before-source ordering, constant-size unauthorized replies, and
panel-owner changes;
`compositor.dbus-contract` for exact XML parity; and
`qindaqt.shell-window-actions-{client,private-bus}` for exact-owner async
serialization, owner/timeout/malformed uncertainty with no replay, real
private-bus owner replacement plus late-old-reply rejection, a real-bus client
timeout, ordinary transport round trip, directed identity invalidation,
monotonic refresh, invalid-generation rejection, identity-specific late-old-
owner reply rejection, and fail-closed identity withdrawal.

These tests boot beneath disposable XDG trees and private D-Bus sessions. Two
or more `QBackingStore`-backed probe windows commit real Wayland buffers and
repaint resize configures. The base proof verifies the Qt Wayland path and
reachable rootless XWayland. Weston 15's headless backend provides a real
parent Wayland socket for `qindaqt-wm --windowed`.

Build-tree runs always pass `<build>/plugins` explicitly. The separate
`session.installed-plugin-discovery` test stages `cmake --install` beneath the
build tree, starts the staged launcher without a plugin-root override, and
requires the installed KWin module to publish its live service. The same test
requires `org.qindaqt` at qindaqt-kwin's decoration namespace
(`QindaQtKWinDecoration`'s `KDECORATION_PLUGIN_DIR`, `qindaqt-kwin/decorations`) and
checks that a fresh isolated `qindaqt/kwinrc` selects that module. The focused
`session.sessiondefaults` test separately proves that the session leaves the
QindaQt decoration, switcher, edge tile and corner maximize to qindaqt-kwin's
compiled-in defaults (ADR-0291), seeds only installation-dependent keys, and
never overwrites any explicit choice; `session.compositorconfigimport` proves
the one-time import of KDE KWin files into the fork's names. The
`session.window-switcher-package` test validates the KWin package metadata,
native TabBox model roles, selection/activation bindings, and complete QML
with a lint-only description of KWin's process-registered root type.
Configuration tests also reject a
conflicting ABI selection and prove that missing KWin is a hard error while the
plugin option is `ON`; only explicit `OFF` permits a bridge-only build.

The virtual matrix verifies 1920x1080, 1920x1200, 2560x1440, 1920x1080 at
1.25 fractional scale, and two common 1920x1080 outputs. It compares Qt client
logical geometry/integer buffer scale with compositor logical geometry and
exact scale. The runner explicitly reports that names, primary selection,
positions, refresh rates, transformations, and scenario events were not
applied. Heterogeneous common modes/scales, transformations, and non-integral
logical extents fail instead of being misreported as coverage.

The D0 hotplug row starts from the 1920x1080 virtual scenario, records the
current `outputGeneration`, adds one bounded logical-size output, and requires
exactly one later accepted generation after coalescing. It treats
`OutputsChanged` as an invalidation hint, then rereads `Outputs` and
`ShellVisibilitySnapshot` until both carry the same new `outputGeneration` and
output set. Removal must converge the same way. A separate launch without the
exact virtual marker sends both valid and hostile requests and proves identical
`control-disabled` replies with no accepted inventory generation or backend
change. This virtual proof makes no DRM, GPU, connector, monitor, lid, or
physical hotplug claim.

The main plugin workflow discovers three independent windows. It calls atomic
`DockWindows` at revision 1, creates a third-window page at revision 2,
activates and reactivates pages at revisions 3–4, detaches and restores the
third member at revision 5, and detaches the second member to trigger automatic
singleton unwrap/restore at revision 6. It then redocks and explicitly releases
the pair. Every independent window must regain its original frame and
ownership, inactive pages must retain the committed target frame without
expanding the active outer frame, and the final container inventory must be
empty. Invalid ratio and already-owned requests must reject without extra
state. The workflow also proves the live input schema, active non-consuming
observer, exact ABI, and method/event capability parity.

The unload workflow maps four real Wayland clients, groups them into two
containers, and calls KWin's `/Plugins.UnloadPlugin`. Independent
`/KWin.getWindowInfo` queries must then show the exact original frame and
non-minimized state for all four clients; a retitle/resize check proves a
client remains usable after teardown. The main page workflow and this unload
workflow each passed ten consecutive final repetitions.

A separate plugin-loaded launch omits `--test-scenario`. It proves read-only
inventory still works while `DockWindows`, `Submit`, `ReleaseContainer`, and
`InjectTestInput` return `control-disabled` without changing ownership; input
rejection occurs before payload parsing. It also requires
`ReinitializeCompositingForTest` to reject before compositor-state inspection.
Consuming pointer/keyboard docking and richer restoration were intentionally
beyond the Compositor MVP and are qualified separately below. Heterogeneous
topology replay and rotation/hotplug/lid policy belong to Platform services;
DRM/KMS, physical GPU/input devices, and suspend/resume remain Release
qualification gates.

## Compositor change budget and window-model integrity

The 2026-10-16 stability rows
([ADR-0383](../adr/0383-coalesce-compositor-change-signals-and-repaint-titles-in-the-title-band.md),
[ADR-0384](../adr/0384-degrade-the-visibility-snapshot-per-window-and-rescue-stranded-windows.md))
are pure or fake-KWin and run headless:

```sh
ctest --test-dir build/release \
  -R '^(compositor\.(change-rate-limiter|chrome-overlay-raster|shell-credential-cache|title-change-budget|output-rescue|container-lifetime|foreign-identity-resolver|shell-visibility-(snapshot|degradation)|shell-task-facts|hybrid-chrome-plan-builder)|qindaqt\.shell-visibility-wire-roundtrip)$' \
  --output-on-failure
```

- `compositor.change-rate-limiter`: leading edge at the end of the turn,
  trailing flush, per-key independence, pruning, a stepped clock, and a 10 Hz
  title held to 41 deliveries in 10 s.
- `compositor.chrome-overlay-raster`: plan-difference classes; identical plans
  and member titles repaint nothing; tab titles, hover and split-deck glide
  frames repaint only the band; band over body equals a full repaint exactly
  and a single whole-frame paint within one antialiasing step, at scales 1,
  1.25, 1.5 and 2, translucent, split-deck and rolled-up styles. A dropped
  title-row placement (ADR-0464) repaints only the band, paints nothing below
  the row, survives a title change and `clear()`, and returning to `Attached`
  restores the exact attached stack.
- `hybrid-chrome.droppedrow`: the renderer's dropped placement (ADR-0464). A
  split-deck row hangs from a top rail across the gap, both rows flip their
  corners and paint nothing below the row, a focused member changes nothing,
  and a rolled-up strip ignores the placement.
- `compositor.title-change-budget`: one title at 10 Hz for 10 simulated seconds
  through the production components. After: 41 caption deliveries,
  `WindowsChanged`, task-fact samples and `TaskListSnapshotChanged` each, 0
  re-plans, 0 full-frame renders, 0 band renders, 0 bytes uploaded, 1
  credential lookup. Since ADR-0429, numbered or renamed tabs do not follow
  application caption spinners. Its model of the previous wiring: 100 / 100 / 200 / 100,
  100 re-plans and full renders, 1.48 GB, 200 lookups. The numbers are printed
  with `qInfo`.
- `compositor.shell-credential-cache`: one lookup per unique name, no cached
  failures or well-known names, forget on owner loss, bounded eviction.
- `compositor.output-rescue`: the live `2560x1408+1536+32` window on a
  `1536x864` eDP-only session, reachable frames left alone, nearest-output
  choice, and maximize-restore and rolled-strip frames moved off a removed
  output. Model level: no harness probe can map a client onto a virtual output
  before unplugging it.
- `compositor.container-lifetime`: one row per dissolution path (close, native
  title drag, context-menu ungroup, shared-chrome tab drag, keyboard detach,
  keyboard grouping) through the real runtime; each reproduces the stale
  "no valid maximize area" failure and then forgets the container once.
- `compositor.foreign-identity-resolver`: one command-line read per window,
  re-read on a PID or class change, the Steam name delivered later through the
  event loop, late results dropped, and filesystem work on the worker thread.
- `compositor.shell-visibility-degradation` and
  `qindaqt.shell-visibility-wire-roundtrip`: a stranded window is left out, a
  window outside its output or naming a missing one is reassigned, an active
  hidden window is published inactive, a mixed batch reports one degradation
  per cause, structural faults still reject (named, in
  `compositor.shell-visibility-snapshot`), and the degraded batch passes the
  strict shell decoder.

## Completed Hybrid qualification evidence

The focused Hybrid value and adapter suite is selected with:

```sh
ctest --test-dir build/dev \
  -R '^(hybrid\.|hybrid-chrome\.|qindaqt\.(hybrid-|decoration-hover)|compositor\.(hybrid.*|development-input-protocol|container-close-prompt|kwin-(input-adapter|development-input-injector|chrome-manager|chrome-scene-lifecycle|hybrid-(scene|pages|focus|context|task-identity|recovery)|dock-preview|group-context-menu))|session\.sessiondefaults)' \
  -E '^compositor\.hybrid-pointer-' \
  --output-on-failure
```

The focused suites cover:

- every session-topology command, global ownership invariant, singleton
  normalization, lifecycle add/forget, deterministic structural ID, and
  prepare/commit rollback boundary;
- independent-to-group insertion, independent tab grouping,
  member-to-independent regrouping, cross-container member and complete-page
  moves, leaf/split-page detach, whole-page regrouping with an independent
  target, one-member page extraction, same-container page/member reorganization,
  tab activation, intentional tab-to-edge rejection, and split-ratio update;
- recursive minimum/maximum/fixed constraints, deterministic rounding,
  overflow reporting, and schema-v2 round trips of every independent-window
  restore field;
- exact-modifier gesture ownership and drag threshold; silent no-mutation
  ownership of the whole gesture (press, move, Escape, and explicit cancel)
  when the pressed point never resolves a Hybrid target, so KWin's own
  Decoration/WindowAction fallthrough and Shift-drag custom-tile default never
  engage for the exact chord; keyboard docking, explicit detach, complete-group
  movement, active-divider adjustment, complete-group edge/corner resize,
  preview/commit/cancel, cumulative baseline displacement, and pass-through for
  unrelated input;
- Qinda macOS and conventional chrome plans, logical-DPI invariance, left
  traffic lights with cluster-hover glyphs, stable logical/right-to-left visual
  tabs, separated parent-control geometry in narrow and bidirectional layouts,
  typed title-toggle/menu hits, palette-derived control painting, hidden-title
  client pass-through, thresholded natural drags, and grab cancellation;
- scene/chrome plan agreement, scene-image teardown/rebuild, ordinary
  compositor router ownership and native member/client pass-through, hover
  forwarding, anchor-relative exposure and occlusion, popup-before-decoration
  ordering, topmost-member stack ranking, coalesced
  stack/activation/output/window republish, dock-preview geometry, semantic
  chrome-drag translation, accessible parent-control dispatch, and shortcut
  action dispatch including the active-group `Meta+Shift+C` title toggle;
- fake-platform KWin transactions for full-state restore, focus, inactive-page
  minimization, dead members, overflow, cross-container one-step ownership,
  direct reflow, maximize/restore, independent-focus preservation, member
  maximize/fullscreen focus mode, competing-member rollback under re-entrant
  native state signals, outside-focus preservation on fullscreen exit,
  focus-safe minimize/close/native detach, and post-work-area reconciliation
  that repairs a constrained owned member to its stored target while ignoring
  ordinary windows, already-correct peers, whole-container maximize placement,
  minimized groups, and members with active maximize/fullscreen focus
  presentation,
  transient admission/following, atomic output/workspace/activity/layer
  propagation, collapsed task identity, and rollback/recovery of state, focus,
  target frames, and copied committed layout;
- exact native-title baseline restoration across detach, group moves, rejected
  writes, new membership, and shutdown; nonblocking Close All/Ungroup/Cancel
  policy; group-context routing from the outer title, page tabs, and grouped
  native titles with Arrange, Detach active, Ungroup, and whole-group Minimize
  entry actions; the ordinary-window QindaQt menu's capability-dependent
  maximize, shade, workspace, layer-above/layer-below, and close actions with
  deferred dispatch;
  normal-chain development input parsing/injection, compositor scene
  lifecycle, and production pre-parse input rejection; and
- KDecoration factory/metadata loading plus first-run decoration, edge/corner,
  and WindowSwitcher default seeding that preserves every existing user
  choice; and
- QindaQt WindowSwitcher package metadata and warning-free QML validation over
  KWin's native minimized, current-index and activation model. The optional
  process-local projection supplies container names and colored emblems;
  ordinary windows keep native captions and icons (ADR-0429).

The live Hybrid workflows are selected with:

```sh
cmake -S . -B build/host-uinput -G Ninja \
  -DQINDAQT_ENABLE_HOST_UINPUT_TESTS=ON
cmake --build build/host-uinput
QINDAQT_ALLOW_HOST_UINPUT=I_UNDERSTAND_THIS_CAN_CONTROL_THE_HOST_DESKTOP \
ctest --test-dir build/host-uinput \
  -R '^compositor\.hybrid-pointer-(nested|plugin-unload-restores-clients)$' \
  --output-on-failure
QINDAQT_ALLOW_HOST_UINPUT=I_UNDERSTAND_THIS_CAN_CONTROL_THE_HOST_DESKTOP \
ctest --test-dir build/host-uinput \
  -R '^compositor\.hybrid-pointer-(nested|plugin-unload-restores-clients)$' \
  --repeat until-fail:10 --output-on-failure
```

The CMake opt-in controls test registration. The per-invocation acknowledgement
is checked before `dotool` or KWin starts; without it, CTest records the test as
skipped with exit code 77. This double gate also protects an old build directory
whose cache still has the dangerous option enabled.

Both select three painted, independently owned Wayland probe windows; the
unload workflow maps a fourth independent client as well. They require
`Capabilities.hybrid.ready` plus `inputFilterInstalled`. The harness
starts one persistent `dotool` process, attempts to admit its host uinput
keyboard/pointer, and reports the detected devices when successful. In the
qualified KWin virtual environment that seat did not admit host uinput, so the
harness records the concrete failure and uses the isolated
`qindaqt-development-input` device. That device is added through KWin input
redirection, and its absolute-pointer, left-button, and left Meta/Shift events
traverse the ordinary spy/filter/controller chain. The fallback is never
constructed in production and is not physical-device evidence.

`compositor.hybrid-pointer-nested` performs a complete exact
`Meta+Shift+Left` title drag. It requires the process-local topology revision to
advance, the source and target to share one owner, the planned frames to form a
valid split with its divider gap, `Containers` to report the actual nonzero
revision and `hybrid-process` authority, and `Snapshot` to return the matching
schema-1 model. While that group remains owned, the workflow requests a
development-gated compositor reinitialization, observes the inactive-to-active
transition, and requires the same container/revision with one visible anchored
scene item afterward. It moves an unrelated client over shared chrome and
proves the covered point cannot click through, proves the popup-dismiss press is
consumed before Hybrid, keeps a normal-type transient dialog outside topology
with focus preserved, and first verifies transient association does not pull the
group above an unrelated client. A later exposed shared-title press then raises
the group above that client as one contiguous unit.

The workflow then performs a plain left-button drag from the native KDecoration
member title to empty desktop space. Detach must occur at KWin's
interactive-move start; the dragged window keeps its original independent size,
continues to the pointer drop, and matches its target frame there. The sibling
must return to its exact original current and target frames, every
owner/container must clear, and the topology revision must advance again. The
dragged member is not compared to its original position because the native move
intentionally relocates it. This proves native-decoration fall-through and
detach, not a synthetic member-strip route; preview/chrome pixels remain
offscreen-renderer evidence rather than a live screenshot baseline.

`compositor.hybrid-pointer-plugin-unload-restores-clients` creates the same
process-local group and first requires three mapped clients to expose live
server-side `QindaDecoration` instances. It calls KWin's
`/Plugins.UnloadPlugin` while the group is owned, then requires the plugin and
`org.qindaqt.Compositor` service to disappear. Independent KWin queries must
show the exact pre-group frames and non-minimized state; all four clients remain
exposed, and a grouped source must still retitle and resize. No legacy bridge
container is used.

The Hybrid boundary is the focused selector and live-workflow selector above,
plus the already-qualified prior-milestone suite. The shared Debug and Release
registries each passed 93/93; those totals include later-milestone Shell tests,
so the explicit Hybrid selector remains authoritative and passed 48/48 in both
configurations. A fresh strict-warning Debug bridge-only configuration with
`QINDAQT_BUILD_KWIN_PLUGIN=OFF` and `QINDAQT_BUILD_SHELL=OFF` passed 45/45.

The applied virtual subset passed at 1920x1080, 1920x1200 WUXGA, 2560x1440,
fractional 1080p at 125%, and dual common-1080p. Production read-only rejection,
live outer-title menu and queued group-context adoption, scene restart, native
detach, grouped plugin-unload restoration, decoration proof, and continued
client usability passed in Debug and Release.

Focused ASan+UBSan qualification passed all 47 registered Shell-off Hybrid
tests with leak detection and halt-on-error, then passed the QML decoration
test under preloaded ASan+UBSan runtimes after an instrumented Shell/QML-cache
build, for 47+1 exact-selector coverage and zero findings. Both
`compositor.hybrid-pointer-nested` and
`compositor.hybrid-pointer-plugin-unload-restores-clients` passed ten
consecutive Debug repetitions. Strict documentation, link, source-shape,
whitespace, and independent final-audit gates passed. Together these results
complete the Hybrid interaction milestone.

Moving one live group between heterogeneous scales, physical input, DRM/KMS and
GPU vendors, suspend/resume, hotplug/rotation/lid policy, and performance/memory
budgets remain Platform or Release qualification work. Do not substitute the
older D-Bus bridge workflow for the process-local evidence accepted in
[ADR-0004](../adr/0004-process-local-hybrid-topology.md).

## Container roll-up visibility proof

`HybridShadeController` owns only orchestration, so its fake-platform suite
(`compositor.hybrid-shade-controller`) cannot observe the KWin scene. The
`compositor.shade-visibility.*` rows judge the real result. Each row starts
`qindaqt-wm` on KWin's virtual backend with a private D-Bus daemon and
HOME/XDG/runtime roots below `${CMAKE_BINARY_DIR}/sv`, groups real clients with
the development input device (never host uinput), rolls the group up from its
shared row, and writes captured PNGs plus `evidence.json` under
`sv/evidence/<row>/`. The runner fails a row unless the flow completed, every
recorded verdict passed, and the private compositor mapped the build tree's
`qindaqt_compositor.so`. It exits 77 only when a real-client fixture or the
offline network namespace is unavailable, and that coverage is then missing,
not claimed.

The private compositor runs from a byte-identical copy of the compositor binary (`qindaqt-kwin`)
without file capabilities: the host binary carries `cap_sys_nice`, which makes
KWin non-dumpable and its output memfds unreadable. KWin's QPainter swapchain
keeps two buffers, so every capture parks the pointer in the output corner,
forces exactly one repaint with a one-pixel nudge, and keeps the single slot
whose bytes changed; an ambiguous swapchain fails the capture. A ghost verdict
requires zero sampled pixels over the vacated area (only the strip excluded)
to differ from the full-screen backdrop client's colour. An input verdict
requires that backdrop client, not a hidden member, to receive real presses
over every member's former content area.

- `cycles` groups a GTK4 client-side-decorated member with member B of the
  named kind, activates B, and runs three roll-up/unroll cycles. The first
  cycle hands B a real xdg-activation token minted by the focused backdrop
  (GTK presentation, Firefox remote open, or an Electron second instance);
  KWin's `activateWindow()` clears `Window::isHidden()`, and the row requires
  both members to stay hidden, unfocused, ghost-free, and input-transparent.
  Each unroll must restore exact frames, the solid content colour of GTK
  fixtures, and the focus the group held at roll-up.
- `lifecycle` groups three GTK4 client-side-decorated members, rolls them up
  with B anchoring the strip, maps a transient dialog of B, closes B (anchor
  promotion), minimizes the group from its strip, hands A a real activation
  token, and unrolls.

Firefox and Electron fixtures run inside an unprivileged network namespace
that only has loopback, and Firefox additionally uses offline preferences.
The Electron fixture is the installed Claude desktop application, launched
unmodified: it refuses to start with Chromium network-override switches.
`session.shade-visibility-unit` covers the pure helpers (swapchain slot
selection, pixel mismatch with scale and exclusion, PNG encoding, runner
evaluation, dock-gesture planning, and the fixture catalogue).

The final-binary run (plugin sha256 prefix `c7bd5140`) passed all 14 shade
rows in 446 seconds of serial wall time: `compositor.hybrid-shade-controller`
(22 QTest functions), `session.shade-visibility-unit` (19 tests), and every
`compositor.shade-visibility.*` row. The cycles rows recorded 22 of 22 verdicts
for the GTK4 client-side, server-side, borderless, and XWayland client-side
kinds, real Firefox on Wayland and XWayland (both client-decorated), the
client-decorated Claude desktop Electron client, and GTK4 at 1440p@125% and
1080p@150%. xterm and weston-terminal have no scripted activation and recorded
18 of 18. The lifecycle row recorded 14 of 14 and then passed five consecutive
repetitions. No capture over a vacated area mismatched a single sampled pixel.
The same activation flow on the plugin built before the correction reproduced
both defects: 10,602 of 32,565 sampled pixels kept the anchor's stale content,
an admitted activation left the anchor focused and receiving presses while
invisible, and the later unroll never completed.

KWin places new clients nondeterministically, so every dock and activation
gesture is derived from live stacking and frames. A point counts as uncovered
only when no window above it covers it, where coverage includes a 32-pixel
client-side resize border and a container's shared row, while tiled siblings
cover only their exact frames. A dock drags the source onto the target, first
raising whichever window blocks that gesture by clicking its uncovered content.
When KWin maps the source entirely beneath its target, neither is possible, so
the fixture drags the target onto the source instead and records the dock step
as `reversed`. The `Meta+Shift` grab may start anywhere on a window's own
surface, and the flows judge only that both windows share one container. The
fixture never reverses once either window is grouped, because a `Meta+Shift`
drag of a grouped member rearranges it out of its container. The lifecycle flow
also waits for member frames to settle between docks.

The reversed dock was added after an integrated replay of
`cycles.gtk-csd.single-1080p` stopped before any verdict, with A mapped entirely
beneath active B. `session.shade-visibility-unit` replays that geometry. It
failed with the original error before the fallback, and now runs 24 tests. On
the integrated plugin (sha256 prefix `0426c210`), five fresh sessions of that
row each passed 22 of 22 verdicts. KWin mapped the exact former-stop geometry
in three of them, and each of those grouped through the reversed drag. The
lifecycle row then passed 14 of 14, and the XWayland client-side and Electron
cycles rows passed 22 of 22, all through the forward drag. No run mismatched a
ghost sample.

Not covered by these rows, and not claimed:

- Blur and background-contrast effects. The QPainter nested backend cannot
  render them, so a blurred rectangle behind a blur-requesting anchor in an
  OpenGL session is unverified.
- Physical DRM/KMS and OpenGL compositing, virtual-desktop moves, output moves,
  and mixed-DPI outputs of a shaded group.
- A compositor scene restart while shaded; the adapter re-applies the
  treatment after `compositingToggled`, without nested evidence.
- Platform failures during shade or a rejected unroll reflow, which the nested
  session cannot inject; only the fake-platform suite covers them.
- Wheel roll-up (ADR-0131): it shares the shade entry point, but development
  input has no axis events.
- The reversed dock drag with an XWayland or Electron target. In two
  XWayland client-side sessions and two Electron sessions, KWin mapped A above
  member B, so only the forward drag ran. The grab is compositor-owned, but
  dragging such a window onto A is unverified.

See [ADR-0099](../adr/0099-shade-whole-containers-by-hiding-member-content.md)
and [Hybrid container chrome](../architecture/hybrid-chrome.md).

## Auto-hidden title bar proof

Auto-hidden maximized title bars
([ADR-0463](../adr/0463-auto-hide-maximized-title-bars.md)) are proved at
four levels.

- `compositor.title-reveal-policy` (8 functions) drives `TitleRevealPolicy`
  with a scripted clock: the dwell, a crossing that shows nothing, staying on
  the bar, the linger, a press elsewhere, a held press, a changed candidate,
  and a bar whose rectangles move.
- `compositor.hybrid-container-title-autohide` (6 functions) uses the
  placement fixture: a full maximize starts the row above the area, an inset
  maximize does not, changing the option re-fits, and a title drag, a resize
  and a roll-up each bring the row back inside the area.
- `compositor.chrome-title-reveal` (6 functions) runs `KWinChromeManager`
  with a fake overlay: a hidden row is not addressable where its plan lies, a
  dropped row is addressed where it is painted, a partly dropped row by its
  visible rows, and the overlay receives each placement once.
- `qindaqt.maximized-title-options` (4 functions) pins the two keys' own
  scope, strict tokens and the one flag a window's chrome map publishes;
  `qindaqt.settings-schema`, `qindaqt.appearance-values` and
  `qindaqt.appearance-window-decoration-page` cover the schema and the route.

The nested `compositor.title-autohide.{window,container}.*` rows run the
journey in a private virtual session with real GTK clients, the development
input device and a real resident Settings1 on the private bus, so the option
travels the production path. Evidence is written under
`sv/evidence/title-autohide-<flow>-<scenario>/`.

Every verdict that has to hold comes from real input, geometry and
diagnostics, not from pixels:

- a fixture client logs each press in its own surface coordinates. A press
  200 px down the screen lands 200 px down a client that owns the title rows,
  and one bar-height less down a client under a title bar, which says where
  the client's surface starts without a capture;
- a press on a dropped bar reaches no client;
- the dropped bar's own gestures act on the window or container:
  double-click restores, a drag pulls it out of maximize, the wheel rolls it
  up;
- `hybrid.titleReveal` reports the presented bar, its rectangle, whether its
  scene image is visible and, for a window, `paintedInkFraction`.

Pixels are compared as well when the compositor grants a capture. On
qindaqt-kwin it does not: the fork is non-dumpable
([ADR-0385](../adr/0385-keep-the-compositor-non-dumpable-without-lowering-session-core-limits.md)),
which blocks the swapchain read the shade rows use, and its capture authority
refuses `ScreenShot2` in a session without the capture broker. The rows then
record `pixelCaptures: unavailable` and claim no pixel verdict. For the same
reason they cannot read `/proc/<compositor>/maps`; the verdicts are the
plugin load proof, because an installed plugin pair without ADR-0463 ignores
the option. That the bar's pixels reach the screen is therefore still a
live-session check.

## Iconified window proof

`HybridIconifyController`, `HybridIconChipRouter`, and `ChromeIconChip` are
pure, so their focused rows (`compositor.hybrid-iconify-controller`,
`compositor.hybrid-icon-chip-router`, `qindaqt.hybrid-chrome-icon-chip`)
cannot observe the KWin scene. The `compositor.iconify-visibility.*` rows judge
the real result ([ADR-0203](../adr/0203-an-ordinary-window-rolls-up-to-its-icon.md)).
They reuse the shade-visibility session machinery: a private virtual
`qindaqt-wm` from a capability-free `kwin_wayland` copy, a private D-Bus daemon
and HOME/XDG/runtime roots below `${CMAKE_BINARY_DIR}/sv`, the full-screen
backdrop client, development input only, and swapchain-disambiguated captures
written with `evidence.json` under `sv/evidence/<row>/`. Wheel notches are real
`pointer-axis` events through the development device, so the exact
`KWinInteractionFilter` axis path that a physical wheel takes is what rolls the
window up and down. The runner fails a row unless the flow completed, every
verdict passed, and the private compositor mapped the build tree's
`qindaqt_compositor.so`; it exits 77 only without `dbus-daemon`.

- `basic` (1080p and 1440p@125%) maps one GTK4 server-decorated window and
  requires, in order: a wheel away from the user over its title bar hides the
  window, publishes exactly one visible chip anchored at the title bar's
  leading edge, paints chip ink there, leaves the vacated area ghost-free with
  real presses reaching the backdrop, and leaves the window inactive; an
  ordinary drag moves the chip and its restore frame by the same delta with no
  ghost; a wheel toward the user over the chip shows the window under the chip
  at its original size, with its content colour and focus; a real
  xdg-activation token unrolls at the recorded frame; a double-click unrolls;
  `ReinitializeCompositingForTest` keeps the window iconified with one visible,
  ghost-free chip; closing the window while iconified leaves no record, no
  chip, and no ghost.
- `dock` groups two client-decorated windows and requires the chip to be an
  exact-chord dock source: a `Meta+Shift` drag of a chip onto a member's edge
  unrolls the window into the container as a split beside the target, with its
  content painted and no chip left; a drag onto a member tile's centre makes a
  new tab spanning the page; with the backdrop closed, a drag onto the bare
  desktop keeps the window iconified and moves the chip to the drop point; an
  Escape during the chord leaves the chip and the state unchanged.

Not covered by these rows, and not claimed:

- The task-list rolled hint in a live shell; the `iconified` fact is proven by
  the task-facts and task-list rows, not by a nested shell.
- Client-side decorated windows (no title bar to wheel over), physical DRM/KMS
  and OpenGL compositing, blur behind a chip's anchor, mixed-DPI moves of a
  chip between outputs, and the chip's hover label and close glyph at pixel
  level (their geometry and paint are covered offscreen).
- The chip context menu; only the router's request is covered.

## Current Network1 N0 and N1 proof

The Network boundary is qualified serially in fresh strict-warning Debug and
Release trees. The selector includes all unchanged N0 rows and nine N1 rows:

```sh
ctest --test-dir build/dev --output-on-failure --parallel 1 \
  -R '^qindaqt\.network-'
```

N0 continues to cover strict identity/Unicode handling, every public cap,
canonical and hostile codecs, fail-closed credential redaction,
lineage/lease/intent/model transitions, client owner/request fencing, and
uncertain non-replay. Its adversarial row pins exact-owner payload matching,
real A→B→A retirement, maximum-integer lease duration, diagnostic overflow,
quoted credential text, bidi SSID spoofing, `wireValid=false`, and failed-start
rollback. The N0 checker and poison fixtures remain scoped to only protocol,
model, and client and continue to forbid QtDBus, platform timers in pure
modules, NetworkManager, platform-radio, secret-store, and UI dependencies.

N1 adds these rows:

| Row | Evidence |
| --- | --- |
| `qindaqt.network-qt-transport` | exact current unique owner, owner replacement, canonical fixed calls, local secret rejection, broker failure normalization |
| `qindaqt.network-service` | validated atomic publication, malformed fallback, typed admission, queued-dispatch stop fence, timeout/cancel/late-drop, authority replacement |
| `qindaqt.network-residency` | private-bus object/name ownership, exact introspection, synchronous/delayed/stop/timeout replies exactly once, unavailable backend, name theft |
| `qindaqt.network-networkmanager-adapter` | deterministic fact normalization and dispatch, concrete libnm sub-poll loss plus A→B→A owner fencing, definite-failure Idle/immediate-retry lease proof, conservative-cancellation lease proof |
| `qindaqt.network-networkmanager-visible-profile` | isolated fake NetworkManager capture of the exact Open/WPA-PSK/SAE settings map sent by the private libnm `AddAndActivateConnection` path, recursive secret-property absence, agent-owned PSK flags, and zero-call hidden/WEP/enterprise refusal |
| `qindaqt.network-activation` | production binary on private session/system buses, honest unavailable truth, sub-poll upstream-owner retirement, broker-loss exit, replacement owner and greater epoch |
| `qindaqt.network-installed-package` | staged N0+N1 components, external CMake consumer, binary/descriptors, installed activation lifecycle |
| `qindaqt.network-n1-boundary` | dependency/source/package policy for service, transport, and adapter |
| `qindaqt.network-n1-boundary-poison` | rejects service-side libnm, reversed transport dependency, secret getter, public NM handle, `a{sv}` XML, and incomplete package registration |

Private D-Bus instances and injected fake NetworkManager ports are mandatory.
The visible-profile row points the production libnm adapter at a minimal
fake NetworkManager on an isolated private system bus. That fake publishes
only one synthetic Wi-Fi device/access point and captures the exact
`AddAndActivateConnection` argument for assertions; it exposes no host device
or profile. The concrete owner probe and activation fixture likewise point
`DBUS_SYSTEM_BUS_ADDRESS` at isolated private brokers; one owns only the
NetworkManager bus name to exercise libnm owner notification. The production
adapter cannot observe or mutate the host. No
test toggles a host radio, scans a host interface, activates a host profile, or
requests a credential. Service/model/residency rows additionally prove the
fixed visible-network call, capability and lineage admission, typed unsupported
hidden/enterprise results, and exact secret-free selector wire. The result
qualifies the process/software boundary and constructed setting map, not
physical Wi-Fi, Ethernet, radios, credential entry, successful daemon
activation, or distribution policy integration.

## Current network secret-agent proof

The standalone credential process and the Settings presence observer run in
both strict-warning configurations with:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error \
  -R '^(qindaqt\.network-secret-agent-|qindaqt\.settings-network-secret-agent-presence$)'
```

| Row | Evidence |
| --- | --- |
| `qindaqt.network-secret-agent-controller` | foreign/non-interactive/unknown request refusal, exact hint projection, recursive aggregate accounting, maximum/first-excess variant depth, exact 256/257 item bounds for nested lists/maps/hashes/string lists, timeout/cancel, storage choice, malformed UTF-8 and duplicate-field rejection, shared byte/UTF-16 allocation wiping, and a self-proved real Qt diagnostic capture with credential-canary exclusion |
| `qindaqt.network-secret-agent-prompt` | QST/QindaQt.Controls construction, field bounds, accessible checkbox labels/roles/states, Tab/Shift+Tab, show/hide echo state, remember state, Escape, Enter, window-close cancellation, submission, and editor clearing under fatal QML warnings |
| `qindaqt.network-secret-agent-dbus` | private fake AgentManager/Settings owner, Register/Unregister, presence name, exact caller, owner replacement, delayed GetSecrets, CancelGetSecrets, recursively scrubbed Save/Delete storage no-ops, and standard remembered/not-saved flags |
| `qindaqt.network-secret-agent-ip-config` | NetworkManager 1.56 DHCP profile shape plus every admitted Qt D-Bus wire form (`aa{sv}`, `a{sv}`, `aau`, `au`, `aay`, `a(ayuay)`, `a(ayuayu)`, `a{ss}`) over a real private-bus demarshal: bounded rows prompt, 257-item, oversized-key, and oversized-payload rows refuse without a prompt, a two-level wire form is admitted at depth 6 and refused at depth 7, and an unfamiliar signature (`ai`) fails closed |
| `qindaqt.network-secret-agent-lifetime` | the built `qindaqt-network-secret-agent` executable on the private bus: after its only prompt window closes it keeps running without `Unregister`, and a second `GetSecrets` prompts again |
| `qindaqt.network-secret-agent-installed` | independently staged component finds its relocated theme and QML modules without the developer tree |
| `qindaqt.network-secret-agent-boundary` | process confinement, no Network1 reverse dependency, persistence/logging bans |
| `qindaqt.network-secret-agent-boundary-poison` | rejects an injected dependency on the public Network1 protocol |
| `qindaqt.settings-network-secret-agent-presence` | isolated session-bus name-owner transitions only; no system-bus or agent object access |

The D-Bus rows start an abstract-address private broker and inject distinct
connections. They do not contact a host bus, NetworkManager daemon, profile,
radio, keyring, filesystem store, or network. The installed row stops after UI
resource construction. These rows qualify the standard software contract and
bounded prompt, not physical network success, VPN/certificate secrets,
autostart policy, or an agent-owned store.

## Current Audio1 proof

October 29 stability regressions add `qindaqt.audio-buffer` (bounded F32
stereo capture/playback views), `qindaqt.audio-wireplumber-endpoint-recovery`
(twice-destroyed virtual sink, new serial, same epoch, one replacement and
console rebinding) and `qindaqt.audio-wireplumber-meter-visibility` (owned meters
excluded while ordinary playback and a capture client with a meter-like name
remain public). The graph tests use the private churn rig and have 30-second
CTest limits. No physical source is connected.

`qindaqt.settings-audio-stream-routing-page` also checks incomplete focus
registration and repeated row removal/recreation without invalid Item
assignments. `qindaqt.display-writer-wayland-startup` and
`qindaqt.clipboard-wayland-adapter` deliver a quiet read notification to their
actual private-connection notifier; pre-fix binaries hang until a four-second
external cap, while repaired ports must return and remain usable. The existing
Audio client meter-lineage and coordinator tests remain the October 21
stale-snapshot guards; installed r42/r43 omit those repairs.

The focused Audio1 boundary is selected with:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.audio-(protocol|client|client-meter-lineage|qt-transport|activation|service|module-refusals|wireplumber-(runtime|reset-lifecycle|rack-churn|refusal-churn))$' \
  --output-on-failure
```

Protocol tests cover exact fixed signatures, round trips, malformed enums,
lineage, sorting and uniqueness, target compatibility, finite normalized
levels, UTF-8 byte limits, and oversized-array rejection. Fake transport and
backend tests cover snapshot/model changes, operation validation, stale handles,
exact owner/epoch/revision binding, invalidation coalescing, owner replacement,
equal-revision contradiction rejection (meter readings excepted, so a coalesced
same-revision refetch with moved meters stays Ready:
`qindaqt.audio-client-meter-lineage`), queued exactly-once completion for all
public result classes, stopped/superseded backend generations, malformed
backend-outcome normalization, timeouts, uncertain outcomes, and the no-replay
rule. Private session-bus tests
cover delayed operations across successive unique owners plus executable D-Bus
activation. They tear down the constructing daemon, prove that exact activated
PID exits, activate a fresh PID/owner/epoch on a replacement daemon, and repeat
the no-orphan proof. Cleanup revalidates `/proc/<pid>/exe` before bounded
TERM-to-KILL fallback, so a reused PID is never signalled.

`qindaqt.audio-wireplumber-runtime` creates its own `XDG_RUNTIME_DIR`, PipeWire
socket, WirePlumber `policy` profile, state/config roots, and intentionally
unreachable session-bus address. It creates only disposable null sinks/sources,
starts a synthetic playback stream against that private remote, and exercises
real libwireplumber graph discovery, default, normalized volume, mute, stream
target metadata, WirePlumber restart/epoch advance, and stale-handle rejection.
It then races eight submitted operations against consecutive WirePlumber
disconnect/reconnect cycles before backend teardown, covering cancellation and
late-completion lifetime. A separate production-adapter loop repeatedly stops
before draining Qt callbacks for 250 cycles against an unreachable private
runtime, bounds file-descriptor growth, proves no post-stop publication,
restarts without draining an older run, and accepts only the fresh
generation/epoch. It is serial and must fail rather than fall through to the
host graph.

`qindaqt.audio-wireplumber-reset-lifecycle` uses a private worker-only scheduler
probe to pause after the disconnect idle is attached, confirms that explicit
stop has queued its higher-priority cleanup, then releases the signal turn. It
repeats two complete private PipeWire loss/stop/restart/second-loss cycles and
requires every second loss to advance epoch and publish `pipewire-unavailable`,
with bounded file descriptors and exact child reaping. This ordering test must
remain deterministic; an unforced timing loop does not cover the source/latch
ownership contract.

`qindaqt.audio-wireplumber-rack-churn` runs the production backend and
coordinator in the test process against the same private PipeWire and
WirePlumber layout, racks one hardware and one virtual strip, and churns 10
warm-up then 40 measured short `pw-cat` playback clients. It bounds glibc's
in-use heap growth (`mallinfo2`) to 8 kB per stream. One row requires an
equalizer rack's processed sources to exist; the other points the in-process
`LADSPA_PATH` at an empty directory so the rack is refused, and requires the
refusal to cost nothing per graph event. Daemon output goes to files in the
private root: QProcess buffering it in-process was itself 16 kB per stream.
`qindaqt.audio-module-refusals` is the pure retry policy behind it
([Audio service](../architecture/audio-service.md#2026-10-21-rack-refusal-heap-growth)).

`qindaqt.audio-wireplumber-refusal-churn` uses the same private rig
(`support/private_audio_churn`). One row removes the loopback module from the
backend's `PIPEWIRE_MODULE_DIR`, so the default virtual buses, one send and a
VBAN route are refused; the other holds the VBAN stream's UDP port so its
receiver cannot bind. Each refusal must be attempted, and logged, once per
declaration while 35 clients come and go, and a re-enabled stream exactly
once more.

This runtime proof does not use physical microphones, speakers, or input and
does not qualify USB/HDMI/Bluetooth/jack/multichannel behavior, suspend/resume,
hotplug, realtime latency, hardware gain mappings, resource budgets, or Audio
Settings/shell UI. Those are later isolated hardware and integrated-session
gates; a `wpctl`-based test or production fallback is not equivalent evidence.

## AppShell global-menu export proof

The AppShell and first-party consumer transport rows are selected with:

```sh
env -u DISPLAY -u WAYLAND_DISPLAY -u DBUS_SESSION_BUS_ADDRESS \
  DBUS_SYSTEM_BUS_ADDRESS=unix:path=/nonexistent \
  ctest --test-dir build/dev \
  -R '^qindaqt\.(app-shell-|(file-manager|terminal|editor)-global-menu-)' \
  --output-on-failure --no-tests=error
```

`qindaqt.app-shell-menu-export-private-bus` serves the transport-owned complete
dbusmenu v4 object to the real client on `dbus-run-session` and verifies the
three grouped/property methods through introspection. An injected identity publisher
proves exact numeric registration, native-Wayland no-numeric-id announcement,
registrar owner loss/replacement, rejected-close retention, accepted-close
teardown, disabled-action refusal, and exactly-once activation through
`ApplicationCoordinator`.
`qindaqt.app-shell-menu-export-surface-recreation-private-bus` destroys and
recreates a real `QWindow` native surface without destroying the `QWindow` and
requires the old registrar identity to be withdrawn exactly once, the freshly
obtained identity to be published and registered exactly once, the recreated
registration to serve the live tree with a coherent revision, recreation while
no registrar owner exists to stay fail-closed (no publish, no crash) and to
rebind when an owner returns, and the composed
`composeFirstPartyMenuExport` entry — the exact path Terminal, Text Editor, and
File Manager call — to withdraw and re-register through its fixed-id test seam.
`qindaqt.app-shell-menu-export-inflight-registration-private-bus` races the
same lifecycle against a registrar that records `RegisterWindow` immediately
but delays its success reply: destroying the surface in that unanswered window
must send `UnregisterWindow` for the attempted id exactly once, the registrar
must observe that compensation strictly before the recreated surface's
`RegisterWindow`, the delayed reply for the superseded attempt must change
nothing (no state flip, no second compensation, no crash), and stop must
compensate the reply-confirmed id once. Its control row uses a registrar that
refuses every registration with an explicit D-Bus error and requires that
answered refusal to owe no `UnregisterWindow` through destroy, recreate, and
stop without crashing.
`qindaqt.global-menu-dbusmenu-server` separately
proves depth/property filtering, explicit grouped calls, the standard empty-ID
all-items request, one activation, and atomic malformed-snapshot retention. It
runs offscreen with fatal Qt warnings and host display/bus variables removed.
The AppShell source-policy row keeps D-Bus out of the core, confines Qt's
private Wayland hook to its adapter, rejects ambient session-bus lookup, local
lineage minting, and an AppShell-local dbusmenu declaration, and executes a
planted lookup poison control.

`qindaqt.file-manager-global-menu-shell-private-bus` launches the actual File
Manager process against production `GlobalMenuAppletComposition` on the same
private bus. Its test-only identity adapter supplies the child process's exact
PID and window id as the compositor snapshot; the success variant requires the
real menu, one shell-to-AppShell activation, and unavailable/empty shell state
after the provider exits. PID-mismatch and window-ID-mismatch variants each
require unavailable/empty shell state and zero activation while the same real
child remains alive. This is deterministic private-bus evidence, not a host session,
nested compositor, or native Wayland protocol qualification.
`qindaqt.file-manager-global-menu-identity-variants-source-policy` keeps both
hostile variants and their real child-PID boundary registered in the test graph.

The Terminal and Text Editor repeat the same real-process shape through the
shared `composeFirstPartyMenuExport` entry:
`qindaqt.(terminal|editor)-global-menu-shell-private-bus` launches the real
application process (the Terminal under a hermetic `/bin/sh` profile) against
production `GlobalMenuAppletComposition` on one private bus, supplies the
child's exact PID and window id through the test-only identity adapter,
requires the application's real menu tree, exactly one shell activation, and
shell-driven `file.quit` provider exit that clears the applet; its
PID-mismatch and window-ID-mismatch variants require unavailable/empty state
and zero activation while the child stays alive.
`qindaqt.(terminal|editor)-global-menu-registrar-absent-private-bus` proves
the application keeps running quietly with no registrar on the bus and binds
only when the production registrar later appears.
`qindaqt.(terminal|editor)-global-menu-hostile-registrar-private-bus` runs a
hostile registrar owner that answers `RegisterWindow` with a D-Bus error: the
application must stay alive, and it must rebind once the real registrar owns
the name. Each app's `-identity-variants-source-policy` row keeps its hostile
variants registered. These are deterministic private-bus rows, not host
session, nested compositor, or native Wayland protocol qualifications.

## File Manager S1 focused proof

The display-less File Manager selector is:

```sh
env -u DISPLAY -u WAYLAND_DISPLAY -u DBUS_SESSION_BUS_ADDRESS \
  QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software QT_FATAL_WARNINGS=1 \
  ctest --test-dir build/dev -R '^qindaqt\.file-manager-' \
  --output-on-failure --no-tests=error
```

The S0 navigation, local-listing, bounded-launch, CLI, metadata, and relocatable
package rows remain in the selector. S1 adds separate local-mutation, home-Trash,
worker-controller, AppShell action-catalog, production-QML contract, and source-
boundary rows. Disposable fixture trees cover Unicode and control-character
names, overlong rejection, permission denial, existing destinations, stale and
vanished identities (including vanishing during copy), cancellation retention,
nested/root symbolic-link escapes, an in-flight nested-directory swap,
mode/data preservation, Trash metadata and restore round trips, unique payloads,
orphan-payload suffix allocation, restore collision, vanished restore-parent
typing, empty Trash, a deterministic preflight-to-commit racing writer, and a
cross-device refusal through an injected device resolver. Controller fakes
prove execution occurs off the GUI thread and cancellation returns typed state.

The failed-copy preservation rows are qindaqt.file-manager-copy-safety,
qindaqt.file-manager-mutation-output and
qindaqt.file-manager-mutation-output-qml (Proposed
[ADR-0357](../adr/0357-preserve-failed-copy-output-without-cleanup-authority.md)).
The C++ copier rows use actual filesystem helpers/backends and sentinel bytes
for pre-existing file/tree collisions, progress-time replacement and cancellation,
vanished-source postcheck, replaced destination ancestry and successful nested
copy. They preserve the immutable old-source failures separately. Controller
rows verify request-ordered success/failure/unattempted facts and refresh on
partial effects. The QML row loads the actual shared banner components and
asserts literal hostile paths, accessible text and dismissal-only presentation.
Run native rows with private XDG roots and both host bus addresses blocked;
run the QML row offscreen/software at normal and doubled scale. These are
temporary-tree source qualifications, not installed or physical-volume tests.

`qindaqt.file-manager-mutation-ui-offscreen` constructs the production QML
root, action menus, dialogs, and accessible progress/failure/result surfaces
with fatal Qt warnings and no host display or session-bus address.
`qindaqt.file-manager-mutation-ui-actions-offscreen` additionally activates
rename, copy, move, Trash, and restore through the real AppShell/QML dialog seam
against a disposable build-root fixture, preserving 64-bit listing identities
across JavaScript. The boundary
row rejects shell, service, KWin, LayerShell, D-Bus, desktop-launch, and QML
dependencies from `mutation/**` and must also reject its planted poison input.
The installed-runtime row still stages only the FileManager component; its
exact payload now includes AppShell in addition to Tokens and Controls.

Every Trash root and `XDG_DATA_HOME` used by these rows is below the test build
directory or a `QTemporaryDir`. No row touches the user's home/Trash or host
bus/display, launches a handler, mounts a filesystem, or uses the network. The
global-menu row described above connects only to its private bus.
These rows do not qualify per-volume Trash, mounts, search, previews, portals,
nested screenshots, or complete
assistive-technology behavior.

## Terminal S1 focused proof

The display-less terminal slice is selected with:

```sh
ctest --test-dir build/dev -R '^qindaqt\.terminal-' --output-on-failure
```

In addition to the S0 launch, PTY, teardown, appearance, metadata, CLI, and
relocatable-install rows, S1 adds focused profile, session-collection,
Settings1, AppShell, and tab-strip rows. The profile row rejects hostile names,
identifiers, argv, ranges, duplicate identities, malformed JSON, and oversized
lists, then proves canonical round trips, literal argv resolution, and exact
unchanged editor preservation of leading/interior/trailing empty arguments. The
collection row proves the eight-session bound, reordering, per-session close,
close-all, forced destruction, and bounded child-title sanitization. The fake
Settings1 row proves complete typed baselines, fixed-order one-key commits with
a fresh snapshot between writes, conflict abort, fail-closed owner loss, and
uncertain no-replay. It also composes the production window and verifies that
conflict, confirmed rejection, request transport failure, and owner loss each
publish all three per-key results through bounded visible and accessible text;
recovery never replays the uncertain write. The separate
`qindaqt.terminal-process-group` row creates a real session leader and an
HUP/TERM-immune descendant in its process group, requires TERM→KILL and verified
group emptiness before clean completion, and kills any survivor on every test
exit path. The AppShell row validates the fixed action catalog and routes
activation to the local command. `qindaqt.terminal-tabs-offscreen` runs
with `QT_QPA_PLATFORM=offscreen` and `QT_FATAL_WARNINGS=1`; it proves stable
Shift-modified WindowShortcut bindings, selection/movement/close behavior, and
PageTabList/PageTab accessible names and roles.

These rows use injected backends, process monitors, and Settings transports.
They open no PTY child, session bus, display, network, or host desktop. They do
not qualify global-menu export, restored tab inventory, whole-application AT,
nested screenshots, GPU rendering, or physical display/input behavior.

## Terminal S2 search and link proof

The same `^qindaqt\.terminal-` selector adds pure search and link policy rows,
an adapter-boundary poison row, a `QT_FATAL_WARNINGS=1` offscreen UI row, and
production-adapter coverage. Search policy exercises literal/case/regex modes,
no-match truth, pattern/result limits, and rejects a 4 MiB hostile
nested-quantifier fixture before regex execution under a 100 ms local bound.
The fake-adapter UI row covers the non-modal bar, `Ctrl+Shift+F`, F3 in both
directions, complete per-session query/visibility/current-result restoration,
accessible match status without cross-tab announcements, Escape focus routing,
and link traversal/copy/open/context actions, including stale-viewport
activation refusal. The production adapter row starts one deterministic
`/bin/sh` child on the real application-owned PTY bridge, waits for fixed
output, then proves current-match selection, next/previous wrap, backward
position resumption after highlight clearing, case/no-match truth,
hostile-regex refusal, and visible URL/path enumeration before explicitly
reaping that fixture.

Link policy covers trailing punctuation, quotes, balanced/unbalanced
parentheses, overlength, control and Unicode-format characters, punycode, a
Unicode homoglyph hostname, absolute root detection, and registered local and
host `file://` rejection rows.
Recording confirmation and spawner seams require the exact displayed target as
one argv element and prove cancellation and spawn failure without executing a
real `xdg-open`. The boundary poison compiles the public support API while
requiring `<qtermwidget.h>` to remain unavailable. All Widgets rows use the
offscreen platform and the S2 verification invocation removes inherited
`DISPLAY`, `WAYLAND_DISPLAY`, and session-bus variables while pointing the
system-bus address at a nonexistent path. These rows open no host bus, display,
desktop handler, network connection, or input device. They do not qualify
OSC-8 semantics, click activation, GPU rendering, global-menu export,
whole-application AT, nested screenshots, or physical display/input.

## D1 deterministic display model

The focused `qindaqt.display-*` unit rows cover bounded protocol/codecs,
privacy-preserving identity and registry migration, topology geometry and the
accepted fractional rounding table, plus fake-clock/port transaction,
hotplug, rollback and journal recovery. The adversarial transaction row pins
wrong-state preservation, journal gates, total per-sequence attempt bounds,
settle deferral, no-fight recovery, cleanup-only stuck behavior, and observable
terminal reasons. The exact row-to-contract mapping is in
[Display1 version 1](../reference/display1-v1.md#deterministic-acceptance-matrix).

These rows are **deterministic model evidence (`Q-det`)**. They use pure Qt
values and fakes and open no display. They do not prove the pinned KDE output
protocol accepted a configuration, mirror visibility in `wl_output`, service
activation/restart behavior, or physical DRM/GPU/monitor/lid/suspend results.
D0/D2 own nested protocol/service proof; D8 owns isolated hardware proof. A D1
handoff must not upgrade unit success into either claim.

## D2 private Display1 lifecycle proof

The bounded resident/transport rows are selected with:

```sh
ctest --test-dir build/dev --output-on-failure \
  -R '^qindaqt\.display-service-(inventory|resident(-inventory-rejection)?)-private-bus$'
```

Each row launches only its own `dbus-daemon` beneath a disposable temporary
root, removes inherited host session/display addresses from that daemon, and
connects every test participant explicitly to the returned private address.
The inventory row drives successive unique owners, delayed replies, repeated
invalidations, and stop while a read is outstanding. The resident row proves
successful name/object registration, typed unavailable and snapshot replies,
`Changed`, two successive injected short deadlines, the validated active
transaction summary published at `AwaitingConfirmation` and cleared on
confirmation, and complete name/object plus observer teardown. The dedicated
resident-rejection row preserves byte-identical public truth, machine lineage,
and transaction state across regressed, changed-equal, unchanged-new, and
invalid-projection frames from the same owner while the machine is Staged,
Applying, Observing, or AwaitingConfirmation; an explicit unavailable edge in
the same row still withdraws truth. A failed replacement-owner frame separately
proves the old lineage is withdrawn and its availability edge is published.

These tests are serial isolated-runtime evidence. They never launch KWin,
Wayland/XWayland, a GUI, or the installed resident process; touch no host
session bus, display, input, configuration, or hardware; and do not prove a
KWin output-management apply. Nested protocol convergence remains in the
matrix below.

The accepted D2 repair is `241c00b`; current-public-base merge `a5528f8`
preserves that exact compiled surface. Independent exact reviews reported
P0/P1/P2/P3 `0/0/0/0` for both commits. The manager's fresh combined-tree
Debug build completed 68/68 focused steps, and the exact five-row selector
passed 5/5, including both private-D-Bus rows. Post-test checks found no
resident Display1 process, matching private daemon, or disposable fixture
root. Release, ASan+UBSan, staged-package, and linked-consumer evidence remains
attached to the byte-identical repaired candidate as recorded in the D2
handoff.

## D3 private Display1 client proof

The D3 client rows and the two D2 projection/lifecycle regressions are selected
with:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error \
  -R '^qindaqt\.(display-client-(lineage|publication|operations|coordinator|private-bus)|display-service-(model|resident-private-bus))$'
```

The five client rows cover exact-owner activation, validated atomic snapshot
publication, owner/epoch/revision and late-reply fencing, bounded exactly-once
operation completion, server-projected confirmation readiness, timeout and
uncertain cancellation, and a real client/service composition on a disposable
private session bus. The two service rows prevent drift in the transaction
summary the client consumes. Strict Debug and Release current-manager builds
each complete 81/81 targeted actions and pass this selector 7/7.

This is private-bus and deterministic client evidence, not compositor output
mutation evidence. It opens no display and does not qualify the public writer,
durable journal, Settings display UI, nested convergence, physical hardware,
or resource budget.

## D4 bounded public-protocol writer

The D4 writer rows are selected with:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error \
  -R '^qindaqt\.display-writer'
```

Debug and Release compile the exact vendored KDE output-device-v2 and
output-management-v2 client code. The mapper/configuration row mutates
identity, current-mode, scale, transform, primary, priority, and replication
fields. The serialized-port row proves one request, machine/token/request/
owner fencing, hostile synchronous completion, owner and machine-lineage
replacement, timeout, stop, concurrency, and late/duplicate suppression. The
boundary rows pin both XML checksums, build a staged consumer from only the
installed public writer headers, reject a planted private installed header,
and prove the source checker rejects a planted platform include.

These are deterministic, compile-time, and package-boundary facts. They open
no display and make no KWin convergence claim. The production executable also
remains deliberately unwired until durable journal and session/recovery
dependencies are present. A later contained row must start a private nested
KWin, apply through this exact public-protocol adapter, observe callback before
device truth, prove target and rollback convergence, fence hotplug/restart, and
tear down without any inherited host display or configuration path.

## D5 durable Display1 journal

The isolated filesystem and installed-boundary rows are selected with:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error \
  -R '^qindaqt\.display-journal'
```

The filesystem row uses a fresh temporary state root and proves canonical
store/load/replace/clear, exact mode `0600`, absent truth, stale-temp process
interruption, and preservation of the prior committed value when failure occurs
before atomic replacement. Hostile cases include a symlinked root, symlink and
directory final entries, insecure permissions, oversize and malformed bytes,
and a nonregular temporary-name collision. Injected mutation-sensitive rows
force directory-sync failure after successful rename and unlink, assert the
typed `DurabilityUncertain` result plus actual visible new/absent pathname, and
grow the same opened inode to a 1 TiB sparse size between pathname stat and open
so allocation must reject at the 1 MiB cap. A concrete absent-clear sequence
then fails the directory barrier again while the path is already absent and
remains uncertain; only a later successful barrier reports `Durable`. D1 proves
uncertain initial store issues no apply, retains cleanup-only active journal
authority, rejects cancel/re-stage/re-preview replacement, preserves
`Unchanged` clear truth, and requires an exact `Durable` clear after uncertain
unlink before Ready. A composed D1/D5 row drives that authority through the real
store and repeated barrier failures. D4 proves it forwards all three outcomes
unchanged. The package row stages the exact development component, permits only
the public value/store header, and proves a planted private filesystem header
fails the checker.

These tests open no display, session bus, compositor, home directory, or host
configuration path. They prove the persistence adapter and deterministic
startup-load seam, not resident startup recovery or compositor convergence.
The contained D6 matrix must still compose the exact D4 writer and D5 store,
restart during preview, consume the retained journal through D1 `recover`, and
observe safe target/pre-image convergence before enabling production mutation.

## D6 authenticated Display1 process composition

The exact deterministic/private-bus/package D6 rows are selected with:

```sh
ctest --test-dir build/dev --parallel 1 --output-on-failure --no-tests=error \
  -R '^qindaqt\.display-runtime-'
```

The seven rows cover state-root precedence and rejection, D5 load before D4
writer startup, loaded-journal recovery without forward replay, composed
writer/lock/logind safety, authenticated suspend and resume descriptor
lifetime, terminal owner loss, source and installed public-header poison, and
packaged missing/unsafe/malformed-state rejection before bus authority. The
boundary-poison stage is disposable and may live in an ordinary in-tree or
out-of-tree build root; it is guarded against the narrow `display_runtime`
source module and must still reject every planted dependency.

Run the adjacent D0–D6 contract set, including the resident same-owner rejection
regression and the lock-authentication dependency, with:

```sh
ctest --test-dir build/dev --parallel 1 --output-on-failure --no-tests=error \
  -R '^qindaqt\.(display-(protocol|identity|topology|transaction|service|client|writer|journal|runtime)-|session-lock-)'
```

These rows use pure values, disposable files, fake ports, and explicitly named
private D-Bus connections. They open no compositor or display and do not prove
KWin callback/observation ordering, target or rollback convergence, hotplug,
restart recovery against live output globals, mirror visibility, physical
hardware behavior, or the complete contained D6 matrix below.

## Contained interactive virtual desktop S0+S1

The first whole-desktop harness boundary is selected with:

```sh
cmake --build build/dev --target qindaqt-desktop-session-probe \
  -- $(portageq envvar MAKEOPTS)
ctest --test-dir build/dev --parallel 1 --output-on-failure \
  -R '^desktop\.virtual\.(sandbox-unit|package-contract|stage-closure)$'
```

Building `qindaqt-desktop-session-probe` also builds the exact production graph
needed by the stage. `desktop.virtual.sandbox-unit` opens no display, bus, or
session. It checks deterministic typed bubblewrap argv, a fresh environment
allow-list, private roots and endpoints, absence of host input/runtime mounts,
cross-worktree locking, staged path/symlink/escape rejection, direct
Settings1/Audio1 resolution, proc parsers, exact PID identity, PID-reuse safety,
bounded cleanup phases, complete PSS schema, simultaneous readiness polling,
observed application identity, fresh result-root authentication, failure-safe
artifact/log archival, and the complete boot-topology model.

`desktop.virtual.package-contract` performs a CMake install beneath the same
build root, authenticates the production executables and compositor plugin as
regular files inside that prefix, validates both service descriptor identities,
and writes a path manifest. Descriptor `Exec` values are recorded but never
executed; Settings1 and Audio1 are started directly from the resolved stage.
CMake discovers Python, bubblewrap, `dbus-daemon`, `kwin_wayland`, and the
dual-row `kscreen-doctor` plus `KSC_KWayland.so` backend inputs and passes their
exact paths. The sandbox binds each discovered installation prefix read-only;
the outer and inner drivers preserve the exact selector/backend paths instead
of encoding `/usr/bin` or a distribution-specific Qt plugin directory.

`desktop.virtual.stage-closure` independently installs only the
`DesktopVirtual` component into a fresh build-local prefix. Without starting a
bus, bubblewrap, compositor, or display, it parses every staged ELF executable
and shared library with `readelf`, resolves every `DT_NEEDED` edge through the
artifact's installed RPATH/RUNPATH plus the configured system-library roots,
and rejects source/build-tree fallback. The shell's linked Controls, Launcher,
and Global Menu libraries must resolve inside that prefix. The row derives the
built-in applet imports from `BuiltinAppletContent.qml` and the production
panel QML sources, and derives the complete Settings route inventory from
`SettingsApp/Main.qml`; every non-embedded product import requires a regular
staged `qmldir`. Customize, PowerBackend, and ColorBackend are explicit
embedded-static
exceptions and an exemption becomes invalid when its import disappears. The
row then runs the staged shell's `--help` path and keeps the staged Settings
Center alive offscreen with loader, display, Wayland, and host-bus state absent
and the QML/data roots confined to the stage. Finally it copies the stage twice,
removes Global Menu's shell-linked library in one copy and the Settings Power
`qmldir` in the other, and requires each closure check to fail for that exact
omission. This is a package/loadability guard, not nested-session or
rendered-applet evidence. The same `DesktopVirtual` stage also carries the
four-file production KWin `qindaqt` WindowSwitcher package under
`share/kwin/tabbox/qindaqt`; `desktop.virtual.window-switcher-stage` checks the
metadata and three QML files in that staged XDG data path. The normal `QindaQt`
install component continues to own the identical source package, so the stage
rule does not create a copied fixture or change ordinary install ownership.

The registered live row is `desktop.virtual.boot.1080p`. It is intentionally
inaccessible to an ordinary CTest invocation: the manager must allocate the
sole private-runtime lane, no other private session may be active, and the
caller must then supply the exact acknowledgement:

```sh
QINDAQT_PRIVATE_RUNTIME_LANE=interactive-virtual-desktop \
ctest --test-dir build/dev --parallel 1 --output-on-failure \
  -R '^desktop\.virtual\.boot\.1080p$'
```

CTest marks the row serial, takes a build-local resource lock, and automatically
requires the staged-package fixture. The driver additionally takes the per-user
`/tmp/qindaqt-private-session-<uid>.lock`, which serializes other worktrees.
Missing manager acknowledgement returns skip code 77 before bubblewrap starts.

Bubblewrap creates PID/network/IPC/UTS/user namespaces, parent-death and new-
session semantics, an empty root, private `/dev`, `/tmp`, `/run`, machine ID,
HOME/XDG roots, D-Bus socket, and Wayland socket. Only exact read-only system
tool roots, stage/source/probe inputs, and bounded writable runtime/log/evidence
directories are visible. The empty root adds only relative `/lib` and `/lib64`
merged-usr aliases to its already mounted `/usr/lib`; it does not bind another
host path. Fresh authenticated passwd/group files contain only the mapped
qualification UID/GID and private home; host account databases are not bound.
There is no host HOME/config, runtime directory,
Wayland/X11/session-bus/PipeWire socket, input/uinput node, render node, or
network namespace. [ADR-0026](../adr/0026-contain-virtual-desktop-qualification.md)
owns this trust boundary.

Each probe samples service ownership immediately. During cold boot it emits a
complete schema with explicit `service-not-ready` method placeholders instead
of consuming the driver's readiness budget internally. The driver treats that
service-ownership gap as retryable and reacquires complete probe snapshots
until all public topology inputs are valid at once or the 15-second deadline
expires. Once every required service is owned, a malformed service or any
public method error fails immediately. An incomplete app/dock startup state may
also retry. Settings and Text Editor
must match their exact compositor-observed `applicationId`, nonempty window ID,
and title. Settings requires the installed application's production Qt identity
`org.qindaqt.Settings`, bound by the executable to its installed desktop entry
before window creation. The executable-basename fallback `qindaqt-settings`
must fail. Text Editor requires `org.qindaqt.TextEditor`. A matching title with
another application ID is never rewritten into QindaQt evidence.

Each probe receives a fixed one-second lifetime, and a new attempt starts only
when that complete lifetime remains inside the 15-second total cap. The driver
flushes the exact stdout snapshot into the attempt log before validation. If
the outer budget or a probe lifetime expires, the failure names the last
pending topology observation; it never passes a dwindling subsecond outer
remainder to a new process and loses the causal evidence.

Every invocation reserves a new sentinel-authenticated persistent result root
at `build/dev/tests/session/desktop-session-results/<run-id>`. Before deleting
the private run root, a `finally` path copies every artifact and process log,
combined sandbox output, and `result.json` with run ID, outcome, return code,
timeout flag, bounded timestamps, and failure text. Existing, symlinked, or
nonempty destinations fail closed, so a later failure cannot inherit a prior
attempt's files.

The immutable S1 evidence model requires:

| Area | Exact `1920x1080@1` evidence |
| --- | --- |
| Processes | `kwin_wayland`, `qindaqt-session`, notification host, shell, Settings1, Audio1, Settings, Text Editor, probe, and private bus with unique PID/role/parent bindings |
| Services | Unique owners and exact executable-bound PIDs for Compositor1, Settings1, Audio1, and freedesktop Notifications |
| Display | One output at `(0,0)`, `1920x1080`, scale 1; derive its canonical KWin virtual-backend identity `Virtual-<zero-based decimal index>` from the exact Outputs inventory; require the ShellVisibility inventory to carry the same identity, geometry, and scale; require equal canonical nonzero generations |
| Input | Exactly one enabled `QindaQt Development Input` whose production `capabilities` array contains exactly `keyboard` and `pointer`; no invented per-capability booleans and no host input node |
| Shell | At least one compositor-observed `scope=dock` surface mapped and committed with current and desired output identities equal to the one derived from Outputs/ShellVisibility, with canonical client `processId` equal to the authenticated current production-shell PID; authenticated `ShellDevelopment1.taskList` must be `ready` with a positive generation and at least one real window |
| Applications | Mapped Settings and QindaQt Text Editor windows with exact observed application/window IDs, titles, and declared process roles |
| Resource/exit | Exact `residentPssKiB` plus 1,048,576 KiB ceiling; authenticated role/PID/group/path/start-time terminal phase (`already-exited`, `term`, or `kill`); zero surviving PIDs and no private run root |

The integrated boundary extends Notification Live's development-only
layer-surface allowlist with the production `dock` scope. The probe calls that
interface deliberately and the boot row must fail if the method or exact record
is absent; ordinary `Windows` or `ShellVisibilitySnapshot` data does not prove
a layer surface. The manager-assigned private 1920x1080 row now passes this
exact topology/PSS/teardown contract; it does not qualify the later display and
interaction matrix.

S0+S1 makes no screenshot, input-action, screenshot-baseline, OpenGL/render-
node, DPI/theme variant, multi-output mutation, idle-CPU threshold, or physical
device claim. Those rows follow a successful repeatable boot/teardown boundary.

### Private interactive 1080p S2

The shell icon-first slice adds two host-independent gates to the focused shell
matrix: `qindaqt.shell-icon-runtime-configuration` consumes the catalog's
already-parsed icon hint and validates hostile hints, oversized-theme parity,
and XDG root fallback, while `qindaqt.shell-icon-coverage` requires every
literal built-in summary icon to resolve against the pinned intersection of
Breeze and Breeze-dark names. Individual offscreen applet rows require a real
provider source from injected icon fixtures, plus exact icon names, accessible
identities, empty in-panel labels, token recoloring, and the stock minimal
panel's 18-pixel live-content row under fatal QML warnings. These gates use
injected fixtures and the software renderer only.

The launcher, Task List, Bluetooth applet, and Power applet focused lanes also
retain standalone configure entry points. These are configure-only dependency
closure gates and write only beneath the assigned build root:

```sh
cmake -S tests/shell/launcher -B build/standalone-launcher -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake -S tests/shell/task_list -B build/standalone-task-list -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake -S tests/shell/bluetooth_applet -B build/standalone-bluetooth -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake -S tests/shell/power_applet -B build/standalone-power -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

Contained `desktop.virtual.interactive.1080p` and the two
`desktop.virtual.panel-visibility.single-*` rows remain the live visual and
horizontal/vertical surface evidence. Their screenshots may be archived for
review, but a screenshot does not replace the structural offscreen assertions.

The additive S2 row keeps S1 unchanged and is selected under the same allocated
private-runtime lane:

```sh
QINDAQT_PRIVATE_RUNTIME_LANE=interactive-virtual-desktop \
ctest --test-dir build/dev --parallel 1 --output-on-failure \
  -R '^desktop\.virtual\.interactive\.1080p$'
```

Weston's required backend and kiosk-shell modules are resolved under `lib` or
`lib64` within the authenticated executable prefix, supporting Gentoo and
private tool installations. Missing modules, non-files, dangling links and
symlinks escaping that prefix fail closed before the sandbox is launched.

The native parent Weston and its framebuffer capture child receive explicit,
canonical `/usr/lib` and `/usr/lib64` loader roots when using the system prefix.
This parent-only opt-in rejects escaping symlinks, leaves staged application
loader environments unchanged, and does not export ambient Qt plugins or QML.

The sandbox starts a Weston 15 headless/pixman kiosk parent at exact
`1920x1080@1` on `qindaqt-parent-wayland`. KWin's windowed backend connects to
that endpoint and publishes a different `qindaqt-<run-id>` child socket for all
QindaQt clients. The topology therefore requires one canonical KWin
`WL-<zero-based decimal index>` output while retaining every S1 service,
application, dock, resource, and teardown assertion. Both compositor processes
are PID/path/start-time authenticated, but the 1,024 MiB product PSS aggregate
covers the eight QindaQt production roles—compositor, session, notification
host, shell, Settings1, Audio1, Settings, and Text Editor—rather than the test
parent.

After simultaneous readiness, a second probe first requires the stable
`qindaqt_toggle_notification_center` action to expose both its exact default and
active Meta+N bindings through KGlobalAccel. Registry metadata alone does not
qualify: the probe resolves the exact `qindaqt-shell` component object and
requires a valid active state immediately before input because an inactive
component can retain bindings without receiving them. The probe subscribes to
that component's exact action press and release signals, requires zero active,
mapped, committed notification-center surfaces, and sends exactly one Meta+N
sequence through the scenario-gated QindaQt development input device. Binding
readiness uses a bounded event-loop observation before injection; it never
substitutes a fixed startup delay, direct action invocation, warm-up input, or a
retry of the target sequence. Success authenticates both ordered per-action
press/release delivery and one compositor-observed notification-center surface
mapped and committed by the shell PID on the exact output. A failure therefore
distinguishes missing KGlobalAccel delivery from delivered input that did not
map the surface. The probe never opens a host input node or uinput. Weston
screenshooter then contacts only the private parent socket. The fresh image must
be a checksum-valid, bounded,
non-symlink RGB/RGBA PNG at exact 1920x1080 with at least 16 colors across the
complete deterministic sample grid. The exact compositor-observed center
rectangle must independently contain at least 16 sampled colors; its geometry
and full-region digest are recorded beside the full-frame digest. The stable
`desktop-1080p.png`, its bounded evidence, all logs, and the final JSON document
are archived in the fresh build-local result root before teardown. Cleanup
records the final re-observed authenticated survivor set rather than inserting
an assumed empty value.

Shell presentation readiness is a separate authenticated prerequisite. Each
fixed one-second regular probe takes at most one 250 ms
`org.qindaqt.ShellDevelopment1.Snapshot()` sample from the unique owner whose
bus PID is joined to every mapped, committed, positive-size dock after current
and desired output names converge inside the exact public `Outputs` set. The
probe calls that sampled unique name and re-resolves the well-known owner after
the call, so a service replacement cannot splice the old PID to a new
snapshot. The existing 15-second outer readiness loop owns every retry. After
public topology is complete it retries only an absent service, the bounded
service-before-object registration gap, or evidence-bearing privacy, created-
window, and selected-output convergence. Every other D-Bus, schema, owner,
PID, canonical counter, geometry, or envelope disagreement fails closed.

Immediately before the sole Meta+N batch, the interaction probe takes one more
synchronous sample and requires the same authenticated shell PID and unique
owner, private presentation allowed, a created but closed and hidden center,
and the selected output. Its baseline `centerOpenedCount` is retained. Success
then requires that exact owner and PID to report `centerOpen=true`, a visible
center on the selected output, and a strictly increased counter alongside the
canonical KGlobalAccel action/component press and release and the compositor
surface owned by the same PID with matching current and desired outputs. The
canonical interaction document carries both shell samples and activation
identity; a standalone diagnostic marker is not acceptance evidence. The probe
adds no separate ShellDevelopment polling loop: each attempt in the existing
post-input surface-observation loop takes one bounded sample. No startup sleep,
warm-up input, direct action call, or second Meta+N attempt is permitted.

The input inventory contains the one combined QindaQt development device plus
the exact anonymous pointer/keyboard pair forwarded by Weston's fake private
seat. S2 requires their zero bus/vendor/product metadata, distinct KWin IDs,
and exact capabilities. Those two devices prove the private parent protocol;
they do not broaden the sandbox to a host seat.

[ADR-0049](../adr/0049-capture-private-parent-framebuffer.md) owns the narrowly
enabled parent capture protocol. S2 proves one rendered 1080p frame and one
private-seat interaction only. It makes no WUXGA, 1440p, fractional-DPI,
multi-output, theme, GPU/OpenGL, physical input, or screenshot-baseline claim.

The current-base repaired S2 run `a005baa7ad090a0a76bbddec59f92b89`
passed this exact row in 5.23 seconds. It recorded `WL-0`, zero active center
surfaces before input, then mapped the active notification center at
`(1464,46)` with size `440x640`. Its complete-frame sample contained 77 colors;
the exact center rectangle contained 48 and has independent SHA-256
`fea9e0afd5dd32b1018f3de6b63454069098d879b9fa20eeee5d6e3bb1701e31`.
The run measured 154,433 KiB across all eight production roles, archived a
46,231-byte RGB screenshot with SHA-256
`1eb2ba389c2d98c040e6b627560879c8858f2c432432bd1c180b2462cb47332c`,
and recorded authenticated `term`/`already-exited` phases for all eleven roles
with an independently observed empty survivor set. Direct visual inspection
confirmed the screenshot contains the QindaQt global bar, two docks, Text
Editor, Settings Notifications route, and open notification center. The
unchanged S1 row passed immediately afterward in 1.20 seconds against the same
staged graph.

### Focused contained desktop matrix S3

S3 reuses ADR-0049's private Weston/KWin topology without changing the accepted
S1 or S2 evidence schemas. Its focused selector is:

```sh
QINDAQT_PRIVATE_RUNTIME_LANE=interactive-virtual-desktop \
ctest --test-dir build/dev --parallel 1 --output-on-failure \
  -R '^desktop\.virtual\.interactive\.matrix\.'
```

The five approved rows deliberately maximize representative breadth before the
complete release matrix:

| Row | Applied output | Profile/theme |
| --- | --- | --- |
| `single-wuxga` | 1920x1200 at 100% | `xfce-inspired` / `qinda-light` |
| `single-1080p-125` | 1920x1080 at 125% (1536x864 logical) | `gnome-inspired` / `qinda-light` |
| `single-1440p-125` | 2560x1440 at 125% (2048x1152 logical) | `unity-inspired` / `qinda-dusk` |
| `single-1080p-150` | 1920x1080 at 150% (1280x720 logical) | `nextstep-inspired` / `qinda-dark` |
| `dual-1080p-horizontal` | two 1920x1080 outputs at `(0,0)` and `(1920,0)` | `qinda-bliss` / `qinda-light` |

Every S3 row must report a ready normalized launcher; every declared task-list
must be ready and unique within its panel. The validator requires the exact
`smart-shelf` composition only for the `qindaqt` profile. Other layouts are
qualified through their own composition, including GNOME's overview-only top
bar, the NeXT-style right-edge tile column, and the Bliss taskbar. The 150%
and dual-output rows pick a vertical dock and a bottom taskbar so the five
rows between them cover a top bar, a top-plus-bottom pair, a left rail, a
right-edge column, and a single bottom taskbar.

Window-aware panel interaction has two additive installed qualification rows:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error \
  -R '^(qindaqt\.shell-visibility-(popup-bounds|settings-private-bus)|desktop\.virtual\.panel-visibility\.(capture-loader(-cpp)?-unit|validator-unit))$'

QINDAQT_PRIVATE_RUNTIME_LANE=interactive-virtual-desktop \
ctest --test-dir build/dev --parallel 1 --output-on-failure \
  -R '^desktop\.virtual\.panel-visibility\.(single-1080p|single-wuxga)$'
```

The deterministic rows enforce the 32-source/128-lease registry, owner loss,
30-second hard expiry, canonical signed-64-bit Settings1 round trip, exact
phase/state/geometry envelope, and hostile identical-frame rejection without
opening a display or inherited bus.

`desktop.virtual.sandbox-unit` must pass before either row. The rows are serial
and reuse the S3 bubblewrap stage, private buses, nested Weston/KWin sockets,
authenticated production processes, development input device, and private
parent screenshooter. A fixture profile supplies a `never` top panel, an
`intelligent` left panel, and an `always` bottom panel. A real painted client
first covers the left panel fullscreen. A setup Meta-drag restores it onto that
panel; the row then re-establishes hidden authority immediately before a second
private-seat Meta-drag. The causal drag must change compositor window geometry
and move the client clear of the panel. It makes the client fullscreen again,
captures that second hidden precondition, closes the client,
requires its compositor identity to disappear,
and captures the restored panel. Private pointer input
reveals the bottom panel at its one-pixel edge sensor, `Meta+Space` provides the
shortcut reveal, and the installed notification center opened with `Meta+N`
holds the panel visible after that shortcut lease expires. A second `Meta+N`
closes the center and must allow the panel to hide again.

### Optional fullscreen control for a private runtime row

The panel-visibility probe normally completes those eight phases and exits. An
explicit `--control-file /var/lib/qindaqt-evidence/<name>` instead stops after
its real moved-away drag, writes `<name>.ack` with a schema-v1 `ready` record,
and waits for the private runner to atomically replace `<name>` with one command:
`{"schemaVersion":1,"sequence":N,"action":"fullscreen","enabled":true|false}`
or `{"schemaVersion":1,"sequence":N,"action":"close"}`. Every accepted
command replaces the acknowledgement with the matching sequence and observed
client fullscreen state. The wait is bounded to 45 seconds and records
`timed-out` before failure.

This is a test-client control boundary only. The runner maps the file through
the existing per-run writable evidence directory, uses unique increasing
sequences, and still proves compositor state through public snapshots. A
controlled row may additionally pass `--title <unique title>` after its control
file so two probes are independently addressable through public window
snapshots; omitting it retains the stable default title. The probe does not
activate its window while processing fullscreen commands, so the runner's real
drag and focus transitions retain ownership. The default panel row passes no
control file and therefore preserves its original phase flow.

System-KWin rows keep the private Weston prefix out of the sandbox-global
`LD_LIBRARY_PATH`; this is what prevents `/usr/bin/kwin_wayland` from borrowing
an ABI-incompatible private libkwin. The launch boundary instead passes the
parent process's authenticated absolute loader search path as a dedicated
probe argument. The C++ probe applies it only to each
`weston-screenshooter` child, which targets `qindaqt-parent-wayland`. The
`capture-loader-unit` row pins the Python command separation and fails closed
on a missing, relative, or empty path component. The separately compiled
`capture-loader-cpp-unit` row proves that the C++ probe applies the validated
path to the screenshot child's environment while retaining its base
environment. Phase diagnostics distinguish an authority
settlement timeout from a screenshot start, exit, output-count, or rename
failure; capture failure never weakens or substitutes for the eight required
images.

The interaction probe records exact compositor surface inventories and one
framebuffer capture for each of `window-overlap-hidden`, `window-moved-away`,
`window-close-hidden`, `window-closed-restored`, `edge-revealed`,
`shortcut-revealed`, `popup-held`, and `popup-closed`. Each PNG must have the
scenario's exact pixel dimensions, be a regular non-symlink file, pass checksum
decoding, and contain at least eight colors. The validator derives the stable
left/bottom panel rectangle from mapped/committed authority records, samples
that complete rectangle in every corresponding phase, and rejects equal region
digests across every hidden/visible pair. Eight copies of one valid unrelated
frame cannot qualify. Every phase also requires the top panel mapped and
committed with exclusive zone 30. Canonical evidence includes all eight
captures, the final pre-drag surface-authority snapshot, before/after drag
geometry, an authoritative pre-close geometry and post-close absence,
process/PSS authentication, bounded terminal phases, and a final independently
observed empty survivor set. Cleanup gives the authenticated KWin process one
bounded orderly `SIGTERM` turn before terminating remaining authenticated
groups, so KWin owns its `--exit-with-session` child teardown. A `Session
process has crashed` diagnostic fails the row at any point; captures and an
empty survivor set never waive it. The capture-heavy panel rows have a bounded
100-second sandbox attempt inside CTest's 110-second row, leaving the outer
archiver a separate ten-second margin; ordinary desktop attempts retain their
70-second bound. The 1080p row and the existing
S3 `single-wuxga` output geometry are qualified; no fractional-scale,
multi-output, GPU, physical-input, or screenshot-baseline claim follows from
these two selectors.

Together with S2's 1080p/dusk row, this covers WUXGA, 1440p, representative
125% and 150% scaling, light/dusk/dark, and one executable multi-output
arrangement. Scenario ids are selected from a closed set. Each scenario's
common pixel mode, scale, output count, and horizontal positions must be exactly
representable; another catalog row cannot silently inherit this qualification.

The harness keeps process launch, private-seat interaction and failure
diagnostics, canonical evidence assembly, immutable topology models, topology
validation, capture, and top-level orchestration in separate session modules.
Their public boundary is the typed scenario/topology plus the authenticated
process and evidence records; an orchestration edit must not reach around those
collaborators to infer runtime state from paths, process names, or catalog data.
Focused runtime-boundary tests are separate from the generic stage, sandbox,
and archive tests so failures identify the owning contract.

The `DesktopVirtual` component also installs the QindaQt icon theme and all five
bundled wallpapers. Its stage closure requires the theme index and each named
PNG, so a source-tree-only artwork installation cannot qualify the desktop.
Production Shell and Appearance component installs require the same artwork
payload. Actual desktop captures separately verify rendering and selection;
the presence check alone does not establish visual correctness.

The `DesktopVirtual` install component must carry the complete import closure
of every Settings route compiled into `Main.qml`. Its external route inventory
currently includes Appearance, Display, Network, Audio, Bluetooth, Power,
Clipboard, and Color backing libraries, plugins, `qmldir` files, typeinfo, and every QML
source named by those module directories, in addition to Tokens and Controls.
Customize, PowerBackend, and ColorBackend are linked into the Settings
executable as embedded static QML modules, so the closure row records those
exceptions explicitly and proves
the executable reaches its offscreen event loop. The package contract separately
authenticates the exact Network library/plugin pair, metadata, and all five
deployed QML files. Missing
payloads, final-artifact symlinks, escaping symlinks, and traversal mutations
fail closed. A contained intermediate directory symlink is accepted only when
every resolved payload remains a regular file inside the same authenticated
module; it does not weaken stage containment or exact-payload checks. A
package-only pass is
insufficient if a required application does not map: topology readiness must observe the installed
`org.qindaqt.Settings` window before interaction or capture can qualify a row.

The October 4 r13 lock incident delivery has a bounded discrepancy against the
Network disk-fallback contract: five named nested files are absent while flat
copies remain. Independent actual-library inspection authenticates all six
preferred embedded QRC aliases/cache symbols and the correct module/plugin
registration; static runtime closure passes. This does not waive the disk-only
authenticator, which fails, or qualify the full package-contract CTest. Align
`src/apps/settings/network/CMakeLists.txt` installation with qmldir before
claiming that separate contract complete. The contained incident gate covers
[native session locking](../architecture/native-session-lock.md).

The component also carries an install inventory for every applet module
imported by the production panel dispatcher: Audio, Bluetooth, Clipboard,
Global Menu, Launcher, Power, Task List, and Status Notifier. The non-nested
`desktop.virtual.stage-closure` row guards their `qmldir` payloads and the
shell's direct shared-library closure before any private runtime is allocated.

Every run retains distinct private parent/child Wayland sockets, the fake-seat
pointer/keyboard pair plus the development input device, exact Meta+N surface
causality, all eight production roles under the 1,048,576 KiB aggregate PSS
ceiling, authenticated teardown, and a final observed empty survivor set. The
live session command line must contain the selected profile and theme, while
Text Editor must receive the same theme explicitly. This binds presentation
selection to observed production processes rather than copying scenario JSON
into evidence.

Outputs are matched by their complete `WL-<ordinal>` set across both public
inventories. Geometry, scale, and horizontal arrangement must agree exactly,
and an authenticated mapped production dock is required on every output. Weston
headless retains one private parent framebuffer; screenshooter must create one
nonuniform PNG bound to the interacted child output in each row.
The dual row additionally runs the exact private
`kscreen-doctor output.WL-1.primary` selector, then reacquires and archives a
complete public Outputs envelope before injecting any pointer event. That
post-selector observation must advance the pre-selector output generation,
retain the exact topology, and publish ordered authority `[WL-1, WL-0]` with
priorities `[1, 2]`. The envelope is preserved as canonical
`postSelectorOutputs` evidence and revalidated after teardown. Only then does
the harness move the private development pointer into `WL-1` and accept the
notification center when both desired and actual output are `WL-1`. The
registered row passing is required evidence; selector success, pointer-routed
surface placement, or the catalog alone proves nothing.
For fractional rows the compositor-global logical notification-center geometry
is converted to the smallest outward-rounded physical rectangle containing the
complete surface; only that owning output receives the independent region
digest/color assertion. This admits at most one compositor-owned boundary pixel
per axis while preventing a pre-interaction or wrong-output frame from satisfying
the proof.

Exact S3 readiness candidate
`4d4b3dc395d80135a8f66f5ffcb2395cf1874c60` passed two independent
different-worker reviews. Claude source/archive review recorded P0/P1/P2/P3
`0/0/0/2`; its two nonblocking findings are duplicated canonical numeric
helpers and two test-owned files close to the decomposition threshold. The
fresh dynamic review recorded `0/0/0/0`, configured the exact detached
candidate, completed 882/882 strict serial build actions, passed the five
focused gates, repeated the formerly failing 1080p@150% row with its package
fixture 2/2, and passed one package-plus-four-row matrix 5/5. The four fresh
matrix archives recorded aggregate PSS of 184157, 181376, 174795, and 233471
KiB, 12/12 false host-reachability flags, independently verified capture
hashes/dimensions/content, bounded empty teardown, and exact dual authority
`[WL-1, WL-0]` with priorities `[1, 2]` and interaction/capture on `WL-1`.
The review also confirmed the canonical pre/post shell owner, PID, privacy,
window, output, counter, shortcut-activation, and compositor-surface joins in
all four rows.

Fresh manager-tree replay after merging coordination head `5198d73` completed
the same exact-split configure, strict serial three-target build 882/882, and
registered focused selector 5/5. The formerly failing 1080p@150% plus package
gate passed 2/2 in 8.18 seconds as run
`252e5387a1b6ee1382a3a7edb39258d0`. One unretried package-plus-four-row
matrix passed 5/5 in 33.94 seconds with runs
`666752f4269e52104526c3ee34b60cd5`,
`6c6f251de6a49c2d182ba2446572a823`,
`73d82c54025c6345d511b6017390d8eb`, and
`93ab1392f37cee40b1127e3696784698`. Their aggregate PSS values are 181587,
183622, 172356, and 231414 KiB. All four retain 12/12 false host-reachability
flags, matching PNG bytes/hashes/dimensions with visually coherent notification
centers, canonical readiness and mapped/committed/active surface joins, bounded
teardown with empty survivors, and exact dual `[WL-1, WL-0]` priority order
with interaction and capture on `WL-1`. The separate former-red archive records
174184 KiB and the same containment, readiness, capture, and empty-teardown
contract. Final process inspection found no CTest, KWin, Weston, or QindaQt
desktop survivor.

S3 is not the complete display release gate. Portrait/rotation, mixed output
modes or scales, negative coordinates, vertical placement, hotplug/reorder/lid
events, primary-transfer sequences beyond the one exact dual-row transfer,
mirroring, GPU/OpenGL/DRM, physical input, perceptual baseline comparison, and
physical hardware remain unqualified.

## Bluetooth BlueZ B1 private-bus proof

The focused selector is:

```sh
ctest --test-dir build/dev --output-on-failure \
  -R '^qindaqt\.bluetooth-bluez-'
```

`bluetooth-bluez-adapter` and `bluetooth-bluez-operations` each start their
own private `dbus-daemon`, inject that connection into the production
`BluezAdapterBackend`, and provide a fake exact owner of `org.bluez`. They
cover absent startup, ObjectManager inventory, Adapter1/Device1 property and
interface churn, bounded hostile values, deterministic duplicate suppression,
power, one-session reference-counted discovery, connect/disconnect replies,
caller and BlueZ owner loss, owner return, and late-reply fencing. The mode row
proves only exact `deterministic` opts out of the packaged production default.
The installed-boundary row stages only `QindaQtBluetoothB1` and verifies its
archive plus exact two-header public surface without private transport/store
leaks. The boundary and boundary-poison rows enforce module direction, the
permitted BlueZ method set, injected-bus test isolation, composition linkage,
install component registration, and hostile-checker rejection.

`qindaqt.bluetooth-bluez-pairing` uses the same private-bus fixture and proves
AgentManager1 registration of the injected `KeyboardDisplay` Agent1, all seven
supported Agent1 methods (confirmation, passkey/PIN entry and display,
authorization, and cancellation), exact prompt-ID replies while Device1.Pair
remains pending, stale-ID rejection across prompt replacement, one-prompt
admission, the 60-second timeout seam, explicit cancel, canonical cancellation
reason tokens, Agent1 unregistration on shutdown and final-adapter loss, BlueZ
owner loss, malformed passkey/PIN/display values, Trusted mutation, and
RemoveDevice. Protocol and Qt transport rows separately pin both the frozen
Bluetooth1 v1 signature/method set and the additive Bluetooth2 signature,
prompt IDs, and pairing methods.

These rows never use the ambient session/system bus, a host BlueZ, rfkill,
Bluetooth hardware, uinput, or a nested compositor. They do not qualify a
physical adapter, a distribution BlueZ build, real-device pairing
interoperability, suspend/resume, or Bluetooth audio routing. Settings and
applet offscreen rows run under `QT_FATAL_WARNINGS=1` and prove accessible
keyboard prompt paths without a display server.

## Clipboard C0/C1 service proof

The focused Clipboard C0 selector is:

```sh
ctest --test-dir build/dev --output-on-failure -R '^qindaqt\.clipboard-'
```

Four suites cover the pure model boundary: `clipboard-model-media`
(canonicalization shapes, allowlist classification and every class
permutation, label sanitization, limits validity and constructor
sanitization), `clipboard-model-history` (fail-closed defaults, gate and
refusal ordering, capacity atomicity under mixed pinned/unpinned byte
pressure, dedup/pin/eviction determinism, mixed-class precedence
permutations, purge/authority semantics, pins and clears, byte totals),
`clipboard-model-history-lineage` (stale-generation fencing,
counter-exhaustion fail-closed behavior at all three lineage ceilings,
constructor sanitization, purge-on-privacy-loss and disable behavior, and
the gated bounded metadata search), and `clipboard-model-codec`
(value/descriptor round-trips, encode/decode rule symmetry including
duplicate rejection, and hostile decode mutations: truncation,
magic/version/flag corruption, oversized declared lengths, duplicate and
non-canonical media, aggregate-overflow claims, unsanitized metadata).

The C1 rows add `clipboard-protocol` hostile structures and canonical QCDL
snapshots, `clipboard-client` exact-owner/epoch/revision fencing and uncertain
operation results, `clipboard-service` opt-in/lock/purge/copy behavior,
`clipboard-privacy-admission` synchronous revocation, owned descriptor encoding,
aliased capture cancellation and reentrant Copy/Changed uncertainty,
`native-clipboard-startup` actual private-bus split-owner/ordinary socket/native
receipt composition (including old legacy refusal, wrong PID, receipt spoofing,
owner loss before queued watchers, delayed first Session1/timeout/stop and delayed native object),
`clipboard-settings-consent` schema/profile-default denial plus explicit
user-override acceptance, `clipboard-request-cache` FIFO result eviction and
the exact 64-caller ceiling,
`clipboard-private-bus` real client/service round trips and owner loss on an
ephemeral private `dbus-daemon`, and `clipboard-wayland-adapter` compiled
generated-client behavior against an in-process `libwayland-server` fake. The
fake advertises both selection kinds and services nonblocking pipes so MIME
preflight, sensitive no-read behavior, the one-MiB read ceiling, advertised-name
and pending-offer bounds, global removal, and compositor disconnect exercise the
real adapter without `WAYLAND_DISPLAY` inheritance. Boundary-poison and pinned-
XML checksum rows reject persistence/logging dependencies and protocol drift.

All runtime roots are below the assigned build tree. These tests never connect
to the host clipboard, Wayland display, session bus, compositor, hardware, or
network. They prove generated protocol behavior and private-bus semantics, not
interoperability with a packaged KWin session or physical input.

## Power PB-2 production-upstream proof

The focused production-adapter selector is:

```sh
ctest --test-dir build/dev --output-on-failure \
  -R '^qindaqt\.power-service-(sysfs-backlight|upstream-composition|upower-adapter|upower-startup|profiles-adapter|logind-adapter|logind-actions|production-activation|boundary)$'
```

`qindaqt.power-service-upower-startup` supplies a private activatable UPower
service and an actual temporary backlight inventory to the production battery
composition. It proves dormant startup, failed activation, the bounded
three-second activation timeout with later owner recovery, stop/restart,
destruction and competing owner arrival. The helper admits only the fixture's
pinned private bus endpoint; no host activation directory is loaded. Late
activation cannot revoke newer ready battery truth.

UPower, Power Profiles, and logind rows create one private `dbus-daemon` per
fixture and connect only by its printed address. Production activation exports
that same address as both bus environments to the activated executable and
injects a backlight root below the configured build scratch directory. The
rows cover daemon absence/loss/replacement, device removal, service and device
property changes, line-power `Online` transitions, exclusion of peripheral
`PowerSupply=false` batteries from mixed inventories, hostile property types
and ordinals, estimate bounds, modern/legacy profile roots and cookie holds,
sanitized inhibitors, `PrepareForSleep`, dispatch-time `Can*` reauthorization,
no-prompt actions, duplicate operation lineage, restart with a reused operation
ID while the stopped generation's authorization reply is delayed, sysfs
disappearance/read-only/write/re-observation, the explicit composition modes,
and installed activation descriptors. The production activation row also
proves exact name ownership, constructing-bus-loss exit, and fresh
owner/epoch/process truth on an independent replacement bus, preserving the
legacy activation contract without using its `/tmp` fixture.

The selector does not contact an ambient system/session bus, the host
`/sys/class/backlight`, hardware, polkit, uinput, a compositor, or a desktop
session. It proves only the injected adapter and package contracts; physical
battery/backlight behavior and suspend/resume remain hardware evidence.

## Installed PowerDevil idle-inhibition qualification

The release-matched desktop adds one serialized, explicitly enabled row:

```sh
QINDAQT_PRIVATE_RUNTIME_LANE=powerdevil-inhibition \
  ctest --test-dir build/release \
  -R '^desktop\.virtual\.powerdevil-inhibition$' \
  --output-on-failure --no-tests=error
```

The row registers only when the complete desktop stage, bubblewrap, KWin,
PowerDevil, the portal frontend and KDE backend, Gentoo package query tool,
and KScreen DPMS client are available. Before entering the sandbox it requires
KWin, KScreenLocker, libkscreen, PowerDevil, and the KDE portal backend to be
installed from release 6.6.6. The existing authenticated desktop stage and
cross-worktree private-session lock remain the install and serialization
boundaries.

Inside the empty-root PID/network/IPC namespace, the runner starts a private
session bus, the staged QindaQt compositor launcher over KWin's virtual 1080p
backend, installed PowerDevil, and explicit installed portal frontend and KDE
backend processes. It verifies that the PowerDevil, PolicyAgent, portal
frontend, and portal backend bus names belong to those exact child PIDs and
records the real ScreenSaver provider PID. The staged portal selector routes
only `org.freedesktop.impl.portal.Inhibit` to KDE; no ambient activation
directory, host bus address, host Wayland socket, system bus, render node, or
power device is mounted.

Each of the native `zwp_idle_inhibitor_v1`, portal Idle flag 8, and legacy
`org.freedesktop.ScreenSaver.Inhibit` paths holds inhibition across the
upstream 30-second minimum unlocked DPMS timeout. The probe requires no DPMS
Off signal during a 35-second hold, releases the real inhibitor, then requires
exactly one Off signal within 35 seconds and restores the nested output to On.
Portal and legacy phases additionally require PowerDevil PolicyAgent type 4 to
be true while held and false after release; the native Wayland path requires
that policy to stay false because KWin suppresses idle directly. The private
`powerdevilrc` sets the same display timeout for AC, Battery, and LowBattery,
disables dimming and auto-suspend, and never changes the user's configuration.

The emitted evidence contains exact provider PIDs, request/cookie identity,
PolicyAgent transitions, and timestamped KScreen DPMS mode signals. This row
qualifies installed idle-off behavior on a virtual KWin output. It does not
exercise a physical monitor, DRM/KMS, suspend, logind, UPower, polkit, or host
power policy.

## Text Editor S2 focused proof

The `^qindaqt\.editor-` selector is a process-local proof for Text Editor's
multi-document, find/replace, restore-policy, packaging, and retained S1
persistence contracts. Every row receives HOME, XDG state/data, and TMPDIR
beneath the configured build tree, empty display/session-bus variables, and a
nonexistent system-bus address. Qt presentation rows use only the offscreen
platform; file selection and Settings1 are injected fakes or disconnected
transports.

The selector includes independent tab state/undo and canonical duplicate-path
coverage; bounded dirty summaries and sanitized tab labels; AppShell action
IDs and tab shortcuts; literal, whole-word, case, wrap, no-match, hostile-regex,
and one-step Replace All behavior; exact paths-only atomic restore files with
malformed, oversize, final-symlink, and symlinked-ancestor rejection; Settings1
baseline loss, conflict, fresh confirmation, and no-replay uncertainty; `%F`
desktop metadata; bounded multi-path/hostile CLI probes; source-boundary poison;
and installed-prefix theme/startup/PSS evidence. All rows that launch offscreen
Qt register `QT_FATAL_WARNINGS=1`, including the two CLI scripts and installed
package probe; a dedicated registry-policy row prevents those properties from
silently regressing.

These rows do not start a compositor, use a host chooser, contact an ambient
bus, synthesize input, qualify a real portal/global menu, capture screenshots,
or claim whole-application assistive-technology coverage.

## Display Color C0 model and C1 discovery/assignment proof

The focused Display Color selector is:

```sh
ctest --test-dir build/<debug|release> \
  -R '^qindaqt\.display-color-' \
  --output-on-failure --no-tests=error
```

The C0 pure-model rows (header validation, catalog, model, boundary,
boundary-poison, installed C++ consumer) are unchanged. The C1 discovery and
assignment rows extend the same selector with:

- `qindaqt.display-color-discovery` — injected-root enumeration and
  classification, hostile-file diagnostics (empty, truncated, garbage,
  mislabeled declared/actual size, declared oversize, planted symlinks,
  unsafe file names), order-independent conflicting-duplicate rejection,
  including body-only byte differences under otherwise equal inspected
  metadata, exact-duplicate collapse by bounded byte comparison, canonical
  containment rejection for symlinked roots, lexical `..` components, and
  candidates outside the one resolved root, plus invalid injected origins
  before enumeration and invalid-origin descriptor-assembly defense,
  bounded enumeration truth, case-insensitive
  `*.icc`/`*.icm` acceptance, silent dot-prefixed-name exclusion, bounded
  tag-table/description degradation diagnostics, 'desc'/'mluc' description
  parsing, and the unproven-semantics guarantee that a scanned profile can
  never become the truthful sRGB default.
- `qindaqt.display-color-discovery-import` — atomic import truth: validated
  copies with SHA-256 lineage fingerprints, idempotent re-import, rejection
  atomicity for hostile sources (including dot-prefixed destination names,
  and non-ICC suffixes, which discovery could never re-list), destination conflicts,
  interrupted-write recovery (stale temporary removal, directory collision
  fail-closed), missing/unusable injected user roots, `..`-hidden root
  redirection, and rejection before destination inspection proven through a
  recording filesystem seam and outside-root canary, plus the discovery round
  trip of an imported profile.
- `qindaqt.display-color-discovery-boundary` and
  `qindaqt.display-color-discovery-boundary-poison` — the discovery module's
  no-transport/no-GUI/no-Display1/no-Settings dependency policy and its
  poison-negative proof.
- `qindaqt.display-color-assignment-document` — strict canonical codec round
  trips, deterministic record ordering, empty/absent document truth, hostile
  document rejection (shapes, grammars, lineage hex, output cap), fail-closed
  encoding, draft validation including duplicate targets, and pure draft
  application with cap enforcement. Untargeted records are retained explicitly,
  including assignments for currently disconnected outputs, until a removal
  draft targets them.
- `qindaqt.display-color-assignment-store` — optimistic apply over the public
  Settings1 client seam with a fake transport: applied and applied-no-op
  truth with authoritative-value verification, conflict and uncertain-timeout
  terminal outcomes without replay, unusable-document fail-closed refusal,
  authoritative-value mismatch uncertainty, legal synchronous completion, and
  unavailable truth on transport loss.
- `qindaqt.display-color-assignment-boundary`,
  `qindaqt.display-color-assignment-boundary-poison`, and
  `qindaqt.display-color-assignment-installed-cpp-consumer` — the assignment
  module's dependency policy, its poison proof, and an installed staged
  consumer composing the pure codec and the store without any D-Bus daemon.
  Each installed consumer stages only its explicit development component and
  transitive public artifacts, so the selector remains runnable after the
  documented focused build without unrelated repository libraries.

All rows are deterministic in-process evidence. None claims compositor
application, HDR/WCG runtime behavior, colord interaction, or physical
hardware qualification; discovery tests read only injected temporary roots,
and no test touches the host's real profile directories.

## Welcome first-run proof

The focused selectors are:

```sh
ctest --test-dir build/<debug|release> \
  -R '^qindaqt\.(welcome-|session-supervisor)' \
  --output-on-failure --no-tests=error
```

The Welcome lifecycle row runs the real compiled QML root at its 900x640
initial size and verifies its 640x480 minimum, QindaQt Controls navigation, and
exact **Show at next launch** checkbox. An empty application-local configuration
opens in `--first-launch` mode with the checkbox selected; changing that real
control persists false, suppresses a later first-launch invocation before QML
construction, and still permits a manual UI invocation. The preference unit
row independently checks default and reopen persistence.

The session-supervisor row holds an optional Welcome helper beside the essential
children, reads the exact process arguments from the live child, and verifies
`--first-launch`, no restart, and no effect on session liveness after Welcome
exits. Existing private desktop rows write the false preference into their
fresh sandbox configuration. This keeps their window/topology and screenshot
expectations stable while `DesktopVirtual` gains the real Welcome executable
and launcher entry.

These focused rows prove application construction, preference lifecycle,
session ordering, and package inclusion. Human review of the fresh nested
first-run screenshot remains required for the tutorial's visual quality,
legibility, responsive composition, and optional Qinda Punk hero.

## Required display matrix

Single-output scenarios cover:

- 1920x1080 at 100%, 125%, and 150%;
- 1920x1200 WUXGA at 100% and portrait rotation; and
- 2560x1440 at 100%, 125%, and 150%.

Multi-output scenarios cover dual 1080p horizontal and vertical layouts; mixed
1080p/1440p scaling; portrait WUXGA beside landscape 1440p; laptop plus external
display and lid closure; negative coordinates; unequal heights; gaps; mirroring;
adjoining-edge panels; primary-output transfer; and repeated hotplug, reorder,
rotation, and scale changes.

Every built-in [layout profile](../shell/layout-profiles.md) runs at 1080p,
WUXGA, and 1440p in light, dusk, and dark themes. Focused pairwise coverage may
run per change, but the complete matrix is a release gate. Qinda macOS also has
a focused decoration regression covering left-side traffic lights and
right-to-left tabs. A Qt Quick shell-preview interaction test and an offscreen
Hybrid-chrome renderer test independently move hover state into and out of the
traffic-light cluster and verify glyph visibility. Neither is a screenshot of
the live KDecoration or KWin scene item.

`hybrid.decoration-visuals` renders the native frame offscreen and checks all
four straight edges while leaving the interior transparent. It also inspects
the public KDecoration shadow image, padding, center stretch cell, falloff, and
the maximized no-shadow result. The nested desktop screenshot remains the gate
for compositor placement and edge separation against the wallpaper.

`qindaqt.decoration-theme-formats` and `qindaqt.decoration-documents` gate
decoration theme documents ([ADR-0207](../adr/0207-decoration-themes-are-their-own-documents.md)):
every shipped document loads with six distinct personalities, colors are
optional, invalid values are rejected, and the resolution that the compositor
and the Appearance previews share (theme surface, then the selected or paired
document, then the user's arrangement) is checked for v1 themes (the shipped
chrome, no material keys in the map), for the pairing and override
precedence, for material round trips through the chrome map, and for Luna
Classic over a v2 theme and Glass over a Luna theme. `hybrid-chrome.renderer`
adds a material row: the default material paints the shipped pixels, opacity
scales the surface alpha, the highlight adds the catch light and the border
strength dims the identity frame. `qindaqt.shell-capture-matrix` captures
every stock profile under `qinda-glass-dark` and `qinda-paper` beside its
existing rows, so panel and popup dressings are recorded over a translucent
dark and an opaque light theme, and each desktop experience with the theme
it pairs with ([ADR-0268](../adr/0268-familiar-desktop-experiences-are-layout-and-theme-pairs.md)).
`qindaqt.profile-formats` pins those pairs, the vendor-free names, the
Mac-style dock's permanent ends and the `workflow.fileManager` hint;
`qindaqt.theme-formats` and `qindaqt.decoration-title-options` pin each
experience theme's button style and the theme-authored double-click,
minimize-to-icon and clean title bar.

`qindaqt.member-handle-layout` exercises the contained-window handlebar at its
108-logical-pixel supported minimum and at a roomy width. It covers classic
left-side and glyph right-side controls, maximized and restored frames, every
in-bounds/non-overlap invariant, the retained native drag rectangle, and a
handle-only pixel probe proving the centered grip never paints through a
button target. The adjacent decoration-painter, plugin-load, visual, and
window-menu rows remain the production renderer/factory regression boundary;
no live compositor or screenshot baseline is involved.

## Determinism and acceptance

Scenario data can declare output geometry/scale/rotation/refresh, profile,
theme, applications, fixture state, and input actions. Backends must report
which declarations they actually consume before a run counts as coverage.
Visual baselines pin fonts, wallpaper, locale, time, animation clock, and sample
data. Perceptual comparison allows documented antialiasing tolerance;
intentional baseline changes require human review.

Release tests must cover Qt server-side decoration, GTK/Electron client-side
decoration, XWayland, SDL, Wine, Java, dialogs, fullscreen, crash, and
unresponsive clients. Window grouping must exercise all
[container invariants](../architecture/window-containers.md), including mixed
DPI, hotplug, overflow, detach, and restoration.

Virtual tests precede hardware checks on Intel, AMD, NVIDIA, hybrid graphics,
laptops, suspend/resume, touch, and stylus. The first integrated-session gate is
a bootable QindaQt desktop under an isolated parent Wayland compositor with a
private runtime directory, private buses, test-only input devices, and captured
screenshots. It must exercise 1920x1080, 1920x1200 WUXGA, and 2560x1440 plus the
required scale/profile/theme variants without connecting to the host seat or
moving the host pointer. See [ADR-0015](../adr/0015-qualify-function-before-resource-refinement.md).

Performance gates initially measure a 1,024 MiB aggregate idle PSS ceiling and
1% average idle CPU budget, startup, frame pacing, panel reveal, docking
latency, overview animation, and metrics overhead. The memory ceiling is a
bring-up budget, not a reason to block functional integration prematurely;
measure first, then lower it from evidence after the nested desktop is stable.

### Settings service recovery regressions

`qindaqt.audio-activation` and `qindaqt.power-activation` start a cold public
client against private activation descriptors.
`qindaqt.network-networkmanager-adapter` covers a 90-AP neighborhood with current
connectivity and retained controls; `qindaqt.network-settings-model` separates
current partial inventory from stale retained rows.
`qindaqt.session-activation-environment` runs a publisher subprocess against a
private broker and fake user manager, proving startup environment propagation.
These rows never start, stop, or reconfigure host services.

## Nested Wayland scale limitation (September 2026 checkpoint)

KWin 6.6.6's nested Wayland backend deliberately ignores output-configuration
scale requests in `WaylandOutput::applyChanges`; scale comes from the parent
compositor's fractional-scale protocol. The exact release source, checked
against the local release archive, is available in
[KWin's implementation](https://invent.kde.org/plasma/kwin/-/blob/v6.6.6/src/backends/wayland/wayland_output.cpp).
Do not treat a position-only response in this backend as successful scaling.

Run `085a865f3f804842b342c06f088e0213` drives the real Settings interface:
the wire trace contains the requested scale 1.25, while the backend keeps 1.0
and the transaction restores the original arrangement. It also verifies
member-title hide/restore and whole-group minimize/restore after correcting
the pointer target relative to the actual menu anchor. Its overall result
remains failed because the nested scale requirement cannot converge.

The physical-display evidence is separate: Display1 Preview/Cancel and Keep
cycles reached 125% and restored both physical outputs to 100%, recorded in
`.cache/live-scale-proof/result.json` and `confirm-result.json`. Combined with
the real Settings request trace, this establishes the two integration boundaries;
it does not claim a physical Settings pointer-driven scale cycle. Use the
physical backend for that end-to-end check, or a parent-controlled scale
scenario when testing the nested backend. Do not modify production display
code to make this unsupported nested request pass.

The production shell surface row also owns a private bus with an empty service
activation directory. Rendering and layer-surface checks exercise the real Qt
Quick RHI path without activating the installed desktop portal from the test.

For renderer qualification, `QINDAQT_SHELL_RENDER_DIAGNOSTICS=1` retains the
probe's bounded raw shell stderr on a successful run as well as a failure. It
also enables `QSG_INFO=1` and `QT_LOGGING_RULES` for `qt.scenegraph.*` and
`qt.rhi.*`, then captures only those renderer lines in a separate bounded
`rendererDiagnostics` result field over the shell's full stderr lifetime. This
establishes the actual
backend and render loop without enlarging the raw Wayland protocol capture or
inferring renderer selection from environment settings.

Workspace adoption policy tests are registered in `tests/compositor/WorkspaceTests.cmake`,
included from the compositor test directory so relative sources and test properties
retain the same scope.

## Saved workspace lifecycle

Run `ctest --test-dir build/dev -R '^shell\.workspace-reopen\.two-session$'
with the native plugin enabled. The runner owns a temporary XDG data root and
a fresh private session bus for each of its two compositor sessions. It drives
the native dialogs through the development input device and verifies the
stored document and resulting live layout. Its fixed 1080p coordinates are
intentional; it does not establish a resolution matrix or host-session logout
coverage. See [workspace acceptance](../architecture/workspaces.md#two-session-acceptance).

## Tray application-menu interaction

The StatusNotifier controller and compiled QML fixtures cover real pointer
primary/secondary/context gestures, signed horizontal and vertical wheel input,
global logical anchor coordinates, menu-only primary activation, native fallback,
keyboard submenus, checkbox truth, and captured revision fencing. Exported-menu
transport tests use private D-Bus fixtures; no test targets the host watcher.

`qindaqt.status-notifier-applet-menu-integration-offscreen` composes the production
watcher, adapter, controller and compiled tray with a real private-bus exporter.
Its two orientation fixtures exercise menu actions, checkbox updates, submenus
and opening a fixture configuration window. Captures stay in the ignored test
build directory and report the actual platform.

The same `qindaqt_tray_native_probe` can be explicitly enabled on private Wayland
with `QINDAQT_TRAY_NATIVE_PROBE=1`, but direct QTest mouse events do not supply a
compositor popup-grab serial. The attempted native fixture therefore did not
qualify menu capture or configuration activation; native menu/grab evidence
requires compositor-delivered input. Do not report offscreen captures as native
Wayland proof. No fixture changes Gabbee, mouse hardware preferences or the host
session.

## Desktop gap rows (September 11)

Five lanes added these rows. Every one runs on private buses with fakes or
private daemons and never touches the host session.

| Area | Rows |
| --- | --- |
| Keyring ([ADR-0135](../adr/0135-gnome-keyring-secret-service.md)) | `qindaqt.secret-service-provider`, `qindaqt.secret-service-wrong-password`, `qindaqt.secret-service-no-daemon` (skip with exit 77 without `gnome-keyring-daemon`), `qindaqt.keyring-check-parsing` |
| Portals ([ADR-0133](../adr/0133-route-every-portal-family.md)) | `qindaqt.portal-frontend-routing`, `qindaqt.portal-frontend-routing-negative` (real frontend, fake backends, `RUN_SERIAL`) |
| Locking ([ADR-0132](../adr/0132-finish-session-locking.md)) | `qindaqt.settings-screen-lock-resume`, `qindaqt.settings-power-lid-presence`, `qindaqt.session-powerdevil-lid` |
| Night light ([ADR-0136](../adr/0136-night-light-through-kwin.md)) | `qindaqt.night-light-values`, `qindaqt.night-light-config-port` (includes the `ConfigChanged` announcement), `qindaqt.night-light-state-port`, `qindaqt.night-light-boundary`, `qindaqt.night-light-boundary-poison`, `qindaqt.display-night-light-section` |
| Input ([ADR-0134](../adr/0134-input-and-shortcut-settings.md)) | `qindaqt.settings-input-pointer-port`, `-keyboard-config-port`, `-keyboard-layout-port`, `-shortcut-port`, `-pointer-devices-model`, `-keyboard-models`, `-shortcuts-model`, `-page` |

`qindaqt.settings-power-installed-route` and
`qindaqt.settings-app-installed-routes` fail on a host that also has QindaQt
installed under `/usr`: Qt resolves the withheld Power or Appearance module
from the system QML path, so the relocated application keeps running instead of
exiting. Both rows are correct on a host without a system install. The
installed-routes gate keeps its poison runtime directory under `/tmp`, because a
Wayland socket path inside a deep build tree exceeds the 108-byte limit.

The integration probes that settled the KWin mechanisms ran a virtual
`kwin_wayland` on a private D-Bus session with private XDG directories. They
are not ctest rows; their logs live under
`builds/qindaqt/gap-integration/proof/`. They established that:

- a configuration written by absolute path reaches KWin only after an explicit
  `ConfigChanged` announcement;
- layouts apply from `qindaqt/kwinxkbrc` only with `Use=true`;
- a kglobalaccel key sequence must carry four ints, and a one-int sequence
  aborts the compositor;
- a command component's `_launch` action runs its `Exec` line.

## Current windowManagement bridge proof

The live `windowManagement.*` bridge ([ADR-0209](../adr/0209-bridge-window-management-settings-into-kwinrc.md))
is proven in three layers. `qindaqt.window-management-preferences` and
`qindaqt.kwin-window-management-writer` cover the total decode and the KConfig
mapping (foreign qindaqt/kwinrc groups survive; an unchanged file reports no change).
`qindaqt.window-management-bridge` runs the real resident Settings1 service on
a private `dbus-daemon`, a real writer, and a fake `org.qindaqt.KWin` object that
counts `reconfigure` calls: the first snapshot writes and reconfigures once, a
burst of four confirmed edits lands in qindaqt/kwinrc with a debounced reload, and an
invalid value is rejected as a whole without touching the file.
`compositor.window-management-config` covers the plugin's `[QindaQt]` parser;
the rebind cases in `hybrid.interaction-controller` and
`hybrid.late-shift-takeover-detector` cover the two chord judges.

The nested row `compositor.window-management-bridge.docking-chord.single-1080p`
(`tests/session/window_management/run_docking_chord.py`, driver
`docking_chord_driver.py`) reuses the shade-visibility harness: a private
virtual session, CSD GTK members, planned dock gestures through the
development input device. It rewrites the private session's own `qindaqt/kwinrc` and
calls the real `org.qindaqt.KWin.reconfigure`, then judges nine verdicts: the
shipped Meta+Shift chord docks; after `DockingModifier=alt` Meta+Shift is
inert and Alt+Shift docks; after `disabled` neither docks; click-to-focus
ignores a hover; after `FocusPolicy=FocusFollowsMouse` a hover activates in
both directions; and the restored chord docks again. Focus-follows-mouse is
judged on pointer-focus changes, so the driver always leaves for the backdrop
before entering the window under test.

## Private session autostart isolation

The production session supervisor consumes XDG autostart entries once at login
([session autostart](../architecture/session-autostart.md)). Every staged,
private-bus and nested test wrapper that invokes the real qindaqt-session
passes --no-autostart. Test cases for autostart itself inject disposable
user/system roots directly into SessionProcessOptions and never read the
developer's XDG autostart tree. A compositor probe supplied as --session is
not qindaqt-session and has no autostart behavior.

## Manual audio peer regression

`qindaqt.audio-vban-store` covers typed definition persistence,
invalid/wildcard receivers, exact source-address admission, duplicate
receive ports, and no-fallback route arguments. The isolated
`qindaqt.audio-vban-peer-runtime` row starts private PipeWire and
WirePlumber instances with temporary runtime/config paths, declares a
sender and receiver with two physical-output fixtures, and checks that
`active` follows connected selected links, not merely registered nodes.
It changes private default-sink metadata and destroys selected nodes to
prove no fallback or silent retargeting. `qindaqt.audio-vban-operations`
replays a connected sender, retargets it, delivers delayed old link evidence,
disables/re-enables the same saved definition, and removes it; every transition
remains inactive until evidence carries the current activation token. It
never changes the user's live default sink. `qindaqt.settings-audio-page` exercises the compact 420×320
tab, keyboard, focus-scroll, and peer editor path.

For two-host PCM qualification, build
`qindaqt_audio_vban_peer_crosshost_smoke` on compatible hosts, or copy
the built test binary to the other host. In separate terminals, run
`qindaqt_audio_vban_peer_crosshost_smoke receive <sender-ipv4> <private-udp-port>`
on the receiver and wait for `READY receive`; then run
`qindaqt_audio_vban_peer_crosshost_smoke send <receiver-ipv4> <same-port>`
on the sender. Reverse the host roles with a fresh port. Each process
creates a private PipeWire/WirePlumber runtime, a null sink, and a bounded
synthetic stereo signal. The receiver checks nonzero captured PCM through
the chosen private output; neither process changes the live desktop graph
or uses real user media. Record sender/receiver exit codes and packet/PCM
evidence separately. This proves transport and private graph routing,
not physical speaker audibility or a Settings UI walkthrough.

### Private session activation setup

Private and nested `qindaqt-session` processes do not publish activation variables
or refresh the shared user manager's resident services. A harness that requires
D-Bus activation must configure its own broker with its private display/socket
environment before activating consumers. Sharing the real session bus does not
grant a virtual compositor permission to change its activation environment.
See [Private desktop isolation](../architecture/compositor-session.md#private-desktop-isolation)
for the physical-compositor witness and focused regression gates.

## Panel ownership feedback regression

`compositor.kwin-shell-window-actions` includes a private virtual KWin proof
that 80 raster panel repaints produce zero directed identity/task invalidations
while the owner remains unchanged. A second process commits a conflicting dock
role, both authenticated reads fail closed, and client teardown restores the
first owner's admission. Destroying and recreating the final original panel
separately proves revocation and recovery. These assertions exercise production
KWin hooks and session-bus signals; they do not measure physical GPU frame
pacing or establish a long-session memory trend.


## Installed-plugin staging containment

The `session.installed-plugin-discovery` release gate stages its full install
with `DESTDIR` set to a validated child of its build tree and install prefix `/`.
This contains absolute production destinations such as `/etc/xdg/autostart`
without changing product install rules or requiring privileges. Relative
launcher/plugin lookup stays rooted at the stage, and the native launch still
omits `--plugin-root`. `session.installed-plugin-stage` uses a minimal real CMake
fixture to prove relative artifacts and an absolute destination remain staged,
including when the caller already has a different `DESTDIR`; it also checks
cleanup and artifact escape refusals. See the [release gates](releases.md).

## Native lock server candidate gates

The fork runs `qindaqt/tools/run-native-lock build/bin/testNativeSessionLock`
in a private virtual compositor with disposable HOME/XDG roots and D-Bus.
Its selected socketpair clients are authorized only in a compile-time build
that refuses installation. Production has no test authorization switch.

The PF6 candidate's one focused CTest runs 23 QtTest checks, including setup and
cleanup, with no skipped cases. Its executable evidence includes:

| Boundary | Private proof |
| --- | --- |
| Trust and protocol | Ordinary client denied despite debug bypass; explicit roles; ten fatal request/commit errors keep the fence |
| Presentation | Actual physical-output frame feedback before `locked`; pre-acknowledgement graphics/input denied; mirrors cannot bypass an inhibited output |
| Failure and topology | Crash never unlocks; trusted replacement recovers; hotplug remains fenced; presented output pixels remain black after crash and hotplug |
| Input | Ordinary keyboard/pointer/touch suppressed, native role receives events, ordinary delivery resumes after unlock; actual compositor-owned input-method socket restricted to native lock focus; effects grabs suppressed |
| Capture | Actual Screenshot2 IPC and five screencast requests reject locked requests; direct CPU/GL window/output/region sources produce black pixels; GL state restored |
| Production separation | Authorization-OFF, tests-OFF build with KScreenLocker lookup disabled builds compositor and capture plugins; production library has no test authorization symbol |

Existing screencast streams close synchronously on acquisition and recording
checks the lock state. The private fixture intentionally runs without a PipeWire
daemon; it proves request rejection before stream/node creation and source
blackening, not an external consumer's full revocation lifecycle. Physical DRM,
installed root-owned greeter binding, PAM/account validation and native session
services remain separate qualification gates. No live rollout is implied.
See [Native session locking](../architecture/native-session-lock.md).

### PF7 private launch and authentication slices

The native fork matrix adds a real child protocol probe plus an actually loaded
harmless preload module. The same executable sees the lock global only on the
compositor-owned connection; hostile self-launch sees none. The owned launch
omits injection variables and reports non-dumpable state; its parent is
also denied ptrace access to that disposable protected child. Root-file/alias trust,
whitelist environment and clientless physical Protected feedback have separate
rows. The probe and injected module are never installed.

`lock.authentication` covers authentication/account decisions, cancellation,
request/epoch isolation, crash invalidation and one-shot approval. Its scripted
port does not call PAM. `lock.native-pam-conversation` exercises the native libpam
adapter against a temporary `pam_start_confdir` and a non-installed synthetic
module: synthetic success, denial, account denial, cancellation, malformed style,
oversize prompts/message counts and embedded-NUL responses. It never reads system
PAM config or accepts an owner's password. The fixture-only constructor is
compiled solely into that test executable; the production worker has none.

`lock.worker-channel` runs the separate non-installed native worker on an owned
socketpair. It covers synthetic authentication plus account approval, wrong
password, account rejection, cancellation, stale response tokens, malformed
conversation styles, prompt/message bounds, EOF and caller-selected identity
rejection. Its missing-service row supplies only a private deny-all `other`
stack and proves immediate denial with no secret/visible prompt, while the
explicit synthetic service still prompts and authenticates. This guards the
[installed PAM service requirement](../adr/0349-package-native-lock-authentication-policy.md)
without exercising a host's authentication policy or credentials. Protocol
rows reject altered magic/version/kind/reserved bytes,
zero tokens, oversize or embedded-NUL payloads and incomplete frames; transport
rows cover a bounded deadline and EOF. Actual ptrace attachment to the protected
ordinary-UID disposable worker fails. Production has no configuration-directory
argument; only the non-installed executable compiles the private-confdir adapter.
The controller must enforce the whole-attempt deadline by terminating its own
worker, including a PAM module blocked outside a conversation callback.

These slices establish neither the installed Qt greeter nor real owner-password
qualification. See [ADR-0299](../adr/0299-native-locker-private-launch-and-authentication.md).

### PF7 native worker parent and Qt role interoperability

`lock.worker-process` exercises the actual asynchronous native parent and its
owned private-confdir worker: authenticated/account-approved completion,
password/account failure, cancellation, missing child, one-shot completion and
keyring notification fallback. A synthetic module reports entry into a blocking
PAM call; the native parent then terminates only that disposable child at its
whole-attempt deadline. Production root-managed executable/Qt paths reject a
user-writable alias; no runtime path/configuration injection is compiled into
the production client.

The fork's non-installable authorization build accepts an explicit
`QINDAQT_PRIVATE_QT_LOCK_PROBE` CMake FILEPATH pointing to the consumer's built
`qindaqt-private-lock-window`. PF7 qualification requires this fixture and the
`nativeQtSurfaces` rows; the baseline server matrix remains usable independently.
The client is the real Qt Wayland shell adapter, not a protocol mock: the rows
check two mapped/input-eligible roles and actual physical framebuffer pixels at
100% and 150%, incremental output add/remove, and protected black fallback after
owned-client termination. The fixture contains no PAM-success/unlock method and
is never installed. Qt initial construction must not commit before configure
acknowledgement; server protocol validation remains unchanged.


### PF7 native QtQuick / owned PAM fixture

Build `qindaqt-private-lock-greeter` and the fixed production `qindaqt-lock`
target. The former is never installed and compiles its own private worker
configuration constructor. It uses a temporary PAM configuration and real
synthetic module, not the system stack or an owner's password. Its input
commands represent bounded synthetic UI intent; no command asserts approval.

The fork's non-installable test configuration sets
`QINDAQT_PRIVATE_QT_LOCK_GREETER` to that exact built fixture. Native QtQuick
rows cover two real output roles at normal and 150% scale, denied password,
cancel/late response, account denial and current-worker standard unlock.
Since [ADR-0382](../adr/0382-start-native-lock-authentication-on-user-input.md)
the fixture locks into a ready state with no PAM conversation:
`NATIVE_GREETER_UI_READY` means locked with a visible, enabled field,
`NATIVE_GREETER_PROMPT` still means a prompt is waiting, and the stdin commands
`input` and `key` stand in for the person whose first input starts the attempt.
A scenario must send one of them before it waits for `NATIVE_GREETER_PROMPT`.
The [lock greeter lifecycle](../architecture/lock-greeter.md) lists the
deterministic `lock.greeter-*`, `lock.protocol-*` and `keyring_pam_manager_calls`
tests that need no compositor session; `lock.greeter-process` runs this fixture
itself against a fake `ext-session-lock` compositor.
The fixture keeps fatal Qt warnings enabled. Its compiled public Patrol/Reef
scenes load on the actual role; the pure OSK model exercises the QML credential
editing/submit sink. Credential screenshots contain only synthetic test data.

The installed Reef module's Qt6.11 palette collision is corrected in the separate
suite-source prerequisite. Private qualification explicitly sets
`QINDAQT_PRIVATE_REEF_QML_ROOT` to its built `build-reef/qt/qml` root.
This compile-time override exists only in the non-installed greeter fixture;
the production target imports only root-managed installed Qt/QML modules.
Released recipe/module replacement stays manager-held.

Run the exact server CTest name `kwin-testNativeSessionLock` with
`--no-tests=error`. Run the four LockAuthentication/worker CTests with
`QT_FATAL_WARNINGS=1`. Physical DRM, installed root-owned greeter binding,
owner-password/PAM-stack qualification and final coherent Portage delivery
remain distinct held gates; private matrix success does not claim live rollout.


### PF7 gathered scene and capture fence

The fork's non-installable test cache `QINDAQT_PRIVATE_GATHERED_PLUGIN`
accepts an exact matching built consumer KWin plugin. Its `nativeGatheredFence`
row creates actual Hybrid geometry through Meta+Shift drag, a gathered icon
through Meta+wheel, and a shaded group through the public QWidget popup UI.
The compositor test QPA is offscreen; the row does not expose a new production
command or patch the registry. It asserts chip/strip framebuffer ink before
lock and after authenticated recovery, uniform owned-greeter coverage of both
regions, screenshot rejection, black CPU/GL Window/Output/Region captures, and
whole-output crash blackness. The row also requires a nonempty standard wl_keyboard layout name and a subsequent physical frame presentation; its private marker reports English (US) in the default test keymap. The full optional matrix contains 33 Qt checks.
Run with the exact accepted consumer plugin artifact and rerun on integration.

The worker process fixture's late/inactive response and failed-process cases
remain covered. Outbound responses preflight a closed channel or occupied queue
before encoding another plaintext allocation; the by-value original frame is
wiped on every branch. No private production send/backlog bypass is added just
to mirror this implementation detail in a test.

## Native readonly lock observation

`qindaqt.native-lock-monitor` covers native protection combinations, exact
owner/PID admission, stale unlocked replies, failed-query epochs, immediate
getter revocation, direct signal-observer revocation, owner replacement and
transport loss. `qindaqt.native-lock-qt-transport` runs a real disposable D-Bus
daemon with QCoreApplication only: independently registered same-PID owners and
forged signals cannot disclose state; accepted native Locked/Protected changes,
denied attachment and bus loss are exercised. Its fixture exposes no RequestLock
method. The native and legacy Qt transport tests share one isolated bus fixture.
Since ADR-0379 both rows also prove that every failed, refused or timed-out probe
and query retries on injected manual timers (0.25 s doubling) and that
`refresh()` leaves Unknown at once after re-attachment.
`qindaqt.session-native-lock-recovery` runs the real supervisor lock assembly on
a private bus: `ScreenSaver.GetActive` keeps answering through a 700 ms frozen
daemon, reports Unavailable on genuine compositor loss, answers again after the
owner returns and manual lock is admitted, all without a new login.
Run these focused rows with `QT_FATAL_WARNINGS=1` and `--no-tests=error`.

These gates qualify the [readonly native API](../architecture/native-session-lock.md),
not live sleep, a system bus, production locker deployment or a real owner
password. PF8 service policy and Settings qualification remain distinct gates.

## Native lock preference persistence

`qindaqt.lock-preferences-import` covers exact four-key conversion, per-key native
precedence, ignored password bypass, integer bounds, malformed UTF-8/config and
oversized sources, read-only source preservation, typed native decoding and
atomic failed-save/retry round-trip. `qindaqt.lock-preferences-provider` proves
owner replacement, stale reply, malformed typed preferences and bus-loss revoke
the public preference snapshot. `qindaqt.settings-service-lifecycle` additionally
proves name-ownership-before-import, explicit user choice preservation, persisted
marker and startup idempotence against changed legacy input on a private bus.
Fixtures use only temporary files; they do not read live user configuration.
Run these plus repository and existing PowerDevil import gates under
`QT_FATAL_WARNINGS=1`. These tests qualify
[ADR-0308](../adr/0308-native-lock-preferences-and-atomic-import.md), not native
Settings UI, runtime policy, live lock/sleep or installed rollout.


## Public ordinary compositor attachment and idle

`qindaqt.compositor-attachment` uses a private bus and ordinary UNIX listeners to
prove current caller session admission, actual owner/PID/kernel peer/PIDFD,
optional independently accepted peer expectation, CLOEXEC transfer, unsafe path
and symlink/name rejection, same-UID wrong process and pathname replacement,
synchronous admission loss, watcher-delivered owner loss, reentrant revocation
and real owned-process death published by the kernel notifiers while the daemon
is frozen. `qindaqt.compositor-attachment-recovery` (ADR-0379) freezes the
private daemon with SIGSTOP to prove getters never wait for it, then drives
genuine loss, automatic re-attachment, growing retry delays on injected manual
timers, stalled re-proofs and every retirement rule. No live compositor or
session is contacted.

`qindaqt.wayland-idle-observation` uses a real private libwayland server/socketpair
to prove actual protocol idled/resumed, elapsed-local-time non-authority, exact
live-lineage recheck, missing/duplicate initial globals, dynamic second-seat and
notifier rejection, global removal, peer failure, old queued events, reentrant
rearm/refresh and bounded listener-context rotation. Both fixtures run with
`QT_FATAL_WARNINGS=1` and Qt Core event loops; they qualify the public
[attachment/idle boundary](../architecture/compositor-attachment.md), not
consumer rewiring, runtime policy, attestation or live lock/sleep execution.

Declared keyring reasons add four private rows (ADR-0467): `keyring_reason_registry`
(pure bounds, binding, nearest-match, limit, agent table and SSH wording),
`keyringctl_options` (argument parsing), `keyring_declared_reasons` (a real daemon on
a private bus with the scripted prompt helper, child/grandchild/non-descendant,
disconnect, the 65th connection, agent ancestry and a simulated sshd ancestor) and
`keyringctl_commands` (the real `qindaqt-keyringctl` against that daemon, including an
sshd-like environment with only `XDG_RUNTIME_DIR`). The SSH rows compute their
expectation from the ancestry of the suite itself, so they pass whether or not it runs
under SSH. See [qindaqt-keyringctl](../reference/qindaqt-keyringctl.md).

The keyring consumer reruns `keyring_prompt_display`, `keyring_native_prompts`,
`keyring_idle_observer`, `keyring_lock_policy` and `keyring_resident_policy` against
those public modules. Its legacy activation sentinel belongs only to the daemon
adapter; failed metadata permanently retires fallback. Existing private fixtures
verify pinned owner/peer revocation and native late-result privacy separately
from standard Secret Service sharing. No fixture reads a real collection or
uses a live desktop.
The policy fixture implements the complete public idle port: refresh discards
the prior idle sample, and revoke clears both availability and idle state.

### Semantic grouping source qualification

`qindaqt.window-grouping-planner` and `qindaqt.window-grouping-activation` cover
all ownership cases, directions/first-child ratios, retained identity, candidate
activation, invariant/JSON round trips and prepare/commit rollback. Together with
the four exact Hybrid model rows and three semantic codec/context/endpoint rows,
the manager focused selector passes9/9 fatal-warning CTests. The extended native
probe passes7/7 at normal and actual150% DPR with74/73 scene snapshots, including
exact addressed focus and refusal without topology mutation. The first native
run reproduced representative-only focus; that behavior was repaired and both
scales rechecked. A broad selector initially selected ten unbuilt unrelated
Hybrid input/decoration rows; it was corrected to the nine built affected rows.
This checkpoint does not claim installed-session or physical-input coverage.

### Gathered pager input linkage

The transient overview's `qindaqt.gather-overview-surface-qml` row sends real
mouse and touch input to window tiles, icon chips, and container cards. It
clears the projection synchronously on background dismissal, checks exactly
one activation and no dismissal for each tile, and separately checks background
and Escape dismissal. `qindaqt.gather-overview-composition` verifies exact task
intent count, generation and target for ordinary, minimized, iconified and
container entries through the real task-list controller.

The private compositor input adapter compiles the Qt Core gathered-pager router
once. Both the production plugin and the focused input-adapter executable link
that same implementation, so pointer and touch pager calls cannot leave the
standalone adapter with unresolved symbols. The existing
`compositor.kwin-input-adapter` and pager router rows qualify this build boundary.


### Native manual lock facade

`qindaqt.resident_lock_service` uses a private session bus to check Unknown
ScreenSaver errors, admitted request vs actual protection, rejection and
uncertainty, one pending request across endpoints, stop cancellation, unsupported
unlock/activity/inhibition, and service-name collision rollback.
`qindaqt.qt_native_lock_request` joins that bus to an actual private ordinary
socket/PIDFD attachment and checks targeted actual-sender receipts, malformed
method progress, wrong-nonce and forged-sender signals, duplicate/missing
receipts, stale completion after cancel/rearm, owner loss/replacement, timeout
without replay, and a second daemon with colliding owner/PID identities. Its
composed monitor uses only RequestStateWithReceipt; properties and change
payloads cannot establish Protected. The compositor fixture separately proves
real caller-targeted admission and state receipts. Adjacent public
attachment/idle rows remain required. The real private-bus
`qindaqt.native-lock-qt-transport` row also starts with the compositor name
present and native object absent, then proves recovery only after a genuine
nonce receipt. It checks the five-retry startup limit, no retry for access
denial, and revocation before delayed object publication. These source gates
do not claim production activation, real host lock/sleep, PAM or mixed-output
qualification.


### Native Secret portal and synthetic legacy import

`secret_portal_policy`, `secret_portal_fd_wire` and `secret_portal_broker`
exercise actual private DBus FD transport, exact frontend/native daemon owners,
nonce-correlated policy/secret/native prompt receipts, caller/app isolation,
request Close, malformed/duplicate/rate bounds, closed/backpressured FD and
owned secret wipe on retirement. Native prompt rows distinguish failure2 from
cancel1 and reject forged/stale/duplicate completions.

`secret_portal_legacy_import` uses actual encrypted public CollectionStore and
checks exact opaque64 bytes/provenance/restart, idempotence, case-sensitive
app isolation, malformed/duplicate/whole-batch conflicts, pre-rename rejection
and a test-only wrapped directory fsync failure after rename. Unknown
durability leaves the store reloaded locked, never falsely reported committed.
The wrapper is linked only into that fixture, not production storage.

`secret_portal_native_keyring` and `secret_portal_native_import` compose real
native keyring, ordinary Wayland compositor state receipts, Settings1 and portal
backend on private buses. The installed frontend uses temporary Registry desktop
entries to prove host app-ID delivery, empty host failure and exact native32 or
legacy64 FD delivery. Synthetic imports precede daemon writer startup and cover
owned unlock, restart, malformed metadata and native lock failure. These gates
read no actual wallet and do not qualify real sandbox identity, live PAM/lock,
operator acquisition or installation. Adjacent standard sharing/client/storage
and public lock/attachment/idle tests remain required.

`keyring_client` additionally proves actual-owner metadata/byte provenance on a
private bus copying the installed session-policy allowances. It holds real
requests, injects other-sender method replies, checks forged/stale/kind-mismatched
metadata signals, duplicates, cancellation and owner loss, and accepts only fresh
actual-owner rows. The held native read fixture confirms no GetSecret/GetSecrets
call exists: foreign Completed bytes are rejected, while actual owned prompt
bytes with a final authentic policy receipt publish. Assertions compare only
synthetic lengths/booleans, never secret contents in diagnostics.

The `keyring_collection_import` warning-fatal private filesystem gate exercises
public catalog DTOs with synthetic encrypted collections: exact restart/retry,
all item bytes, wrong-password/conflict/cancellation/bounds,64 empty collections,
metadata/alias conflicts, pre-catalog file fsync/source-loss rollback, actual
post-rename directory-fsync uncertainty with locked reload, orphan recovery and
exclusive writer refusal. Test-only fsync wrapping is confined to its binary.
It does not acquire real legacy providers or switch service names.


`keyring_legacy_plan` checks complete source entry/type/metadata preservation,
reserved-session/colliding filename mapping, independent native alias grammar,
exact64 portal subset derivation and whole-plan rejection. `keyring_legacy_import`
executes the real one-time CLI against private running standard Secret Service
and KWallet providers plus ordinary native compositor/state receipts. It verifies
complete raw password/map/stream bytes through public encrypted CollectionStore,
fresh-process retry/idempotence, owned unlock/cancel, pinned reply provenance,
malformed/missing/mutating/duplicate/oversized/rate-limited sources, owner changes,
wrong destination passwords, closed/partial/oversized anonymous FD frames, native
lock/session retirement and observed source mutation while awaiting passwords.
The catalog fixture also queues retirement after file staging, proves checkpoint
rollback and nested-commit refusal, then exact publication/retry. No live provider,
real wallet/credential, installation, service-name switch or attack framework is
used. Framework wire allocation zeroization and atomic source export are not
claimed; compatibility limits are documented in [one-time import](../architecture/keyring-import.md).


`qindaqt.kwayland-dpms-controller` uses a private libwayland socketpair server
and fatal Qt warnings to exercise actual per-output requests, capability/removal,
reconnect and final restore. It holds server reads for 80 ms to prove final `On`
is dispatched before disconnect on both live and revoked lineage, with exactly
one admitted connection. A stalled peer exercises the one 250 ms sync deadline;
absent/disconnected peers exercise safe bounded teardown. These checks neither
change host DPMS nor qualify physical outputs or a nested compositor row. See
[Native idle display stage](../architecture/idle-policy.md).

## Ordinary native keyring UI journey

The focused `keyring_native_ui_journey` CTest requires `QINDAQT_KWIN_WAYLAND`
to name a qualified private production compositor. A missing producer skips
with exit77; qualification requires an actual run with no skip. Build
`tst_keyring_native_ui`, `qindaqt_keyring_ui_prompt`,
`qindaqt_keyring_clipboard_probe`, `qindaqt-keyring` and
`qindaqt-settings-service` using the configured host job/load limits and shared
exclusive build lease, then run:

```sh
ctest --test-dir build/dev -R '^keyring_native_ui_journey$' --output-on-failure
```

The orchestrator creates a private bus, ordinary Wayland socket, HOME/XDG roots
and synthetic sealed login; it never claims the ambient names/display or reads
host data, and its bus has no activation service directories. The actual production KeyringPage/route composition runs with fatal
warnings and published public theme tokens. A test-only prompt executable links
production main/controller/Main.qml; visible Qt event input supplies compiled
synthetic passwords. Approval remains production controller behavior, with no
fake output/result seam. The prompt checks ordinary kernel peer PID and exposed
window. A separate mapped Qt Wayland process checks actual clipboard transfer
without printing bytes. All secret-handling fixture processes disable cores and
dumpability. Teardown terminates/reaps only fixture children and removes their
private data.

Seven Qt checks (init, five journey behaviors, cleanup) cover create/unlock,
reauthenticated reveal/copy, sealed rekey, page retirement, exact daemon owner
loss, persisted confirmation/delete, and native lock retirement despite the
confirmed false collection-lock preference. Fourteen real exposed prompt
approvals are counted by action. Receiver/source empty bytes establish clearing;
QtWayland may retain the now-empty MIME provider's format marker. The owning
model/clipboard rows remain adjacent gates. Production locked-item omission and
asynchronous delegate replacement also run under fatal warnings; neutral locked
labels and explicit guarded row bindings preserve disclosure policy.

Qualified producer: `6ab6c01ede8143a7ddb477d6f0040e9b2f3753e4`, authorization OFF.
The real producer's native Locked receipt retires disclosure through its
clientless fallback while the compositor remains alive. This is ordinary
Wayland plus a test Window and injected Qt events; no physical/installed Settings,
DRM/PAM, trusted greeter admission or authenticated unlock is claimed. There is
no authorization fixture build or installation in this row. The
[native client](../architecture/keyring-client.md#ordinary-native-route-journey)
records the consumer/lifetime contract; installed/live delivery remains a
separate manager gate.

## Removable media acceptance

The [removable-media handler](../apps/removable-media.md) is covered by `qindaqt.removable-media-policy`, `qindaqt.removable-media-udisks`, `qindaqt.removable-media-notifications`, `qindaqt.removable-media-qml` and `qindaqt.session-removable-media-lifetime`. Policy tests cover insertion once per attachment, remembered-choice persistence, serialized automatic read-only mounts, stale notification/format refusal and failed-save rollback. The UDisks test runs on a private session bus used as its injected system connection and covers real method/options dispatch, hidden-sibling busy refusal, ordered unmount/power-off, delayed owner-loss replies and Mount/Remove continuations after attachment replacement. Notification transport tests cover owner loss during insertion, superseded updates sharing a current ID, withdrawal before the Notify reply and withdrawal before owner loss. QML tests activate real mount, read-only, preferences, unlock and format controls. Session tests prove start/restart, orderly stop-before-notifications, abnormal teardown and absent-helper login. Private desktop launch wrappers explicitly pass `--no-removable-media`; these tests never mount/format host storage. Physical disc/hotplug and disposable-media formatting remain separate hardware qualification.
## Native portal foundation fixtures

The [native portal foundation](../architecture/portal-foundation.md) has focused
private real-bus Access/Notification/Email/Inhibit rows and an ordinary private
Wayland consent/mail-draft fixture. The latter uses production QindaTK consent
QML/controller with test-only pointer input and verifies the selected compositor
peer on inherited ordinary FDs. Native clientless-lock retirement is distinct
from authorization/PAM or installed trusted-locker qualification. Native Power
zero-scope refusal is production evidence; injected public-port positive lease
rows do not qualify a real inhibitor scope. No host mail, notifications, data or
session services are used.

The `qindaqt.portal-native-frontend` row runs the real frontend over source
metadata and the production resident/foundation on a private ordinary display;
Camera routes Access consent, Email maps a synthetic configured handler, and
Notification reaches the native host. It checks public Close, frontend loss and
selected supervisor connection loss. `qindaqt.session-portal-lifetime` verifies
canonical display selection, same caller lifetime across backend unique-owner
replacement and disconnect-on-stop on a private bus. Neither row qualifies the
installed desktop, physical devices or PAM. Both require serialized runtime.
The frontend fixture is registered only when its production
`QindaQt::SessionSupervisorSupport` target exists. Bridge-only configurations
with the production shell disabled retain the other portal tests and the
existing compositor dependency-contract gate without referencing that omitted
target. The composite `qindaqt.portal-staged-package` row also requires that
native frontend fixture; its full runner and positive/poison assertions remain
unchanged. Full production-shell builds retain both rows and their helpers.


### Native protected sleep wire gate

ADR-0321 adds `qindaqt.logind_sleep_transport` and `qindaqt.sleep_coordinator`.
Disposable brokers inject the logind fixture as the system authority, while
real ordinary Unix socket/PIDFD admission and production targeted native nonce
receipt ports drive the lock gate. Pipe-backed D-Bus Unix FDs prove owned
inhibitor retention, release, stop/restart and late-reply closure. Identity
mismatch, daemon UID, foreign signals, owner/peer/supervisor loss, unknown and
incomplete protection, Lock/Unlock/LockedHint, resume rearming and protected
Sleep1 dispatch are covered without host bus/power actions. SessionActions also
proves native handoff and refuses suspend when only logind is available.
ADR-0379 adds logind restart rebinding, transient binding and Inhibit retries on
injected manual timers, admission events that release and re-acquire the delay,
and a count of `Sleep1.Changed` on the bus that equals real `canSuspend()`
flips and stays zero across an idle window.
`qindaqt.session-actions-bus-discipline` runs `dbus-monitor` on the private
broker to prove a 40-signal burst triggers at most two refreshes and no
`GetNameOwner`, `NameHasOwner`, `GetConnectionUnixUser` or `CanScreenOff` call.
These gates do not qualify installed logind delay timing, physical DRM output
protection, PAM or hardware resume. Keep those separate managed runtime gates.

### Native sleep mode wire gate

`qindaqt.sleep_modes` exercises the additive [Sleep1 mode
contract](../adr/0325-additive-native-sleep-modes.md), alongside the original
native-sleep/runtime/request and SessionActions regression gates. Every mode
uses a disposable broker with no service activation directories and an absent
system bus. The fixture uses actual daemon caller credentials, ordinary Unix
socket/kernel PIDFD admission, production Qt native nonce receipt ports and
pipe-backed inhibitor FDs. It covers mode-specific Can/action pairing, current
Protected Locked admission, duplicate/pending requests, no/na/challenge/missing
or malformed capabilities, contradictory/stale replies, owner loss before and
after dispatch, lost/malformed dispatch replies, exact serial cancellation,
unknown/incomplete state and missing current nonce. Existing suspend assertions
remain intact. The strict Debug/sharedON/pluginOFF exact-source gate passes all
original seven rows plus the mode row: 8/8 CTests in 60.10s, 143 Qt passes,
0 failures/skips (72 mode cases including lifecycle). This is candidate
qualification pending independent review, not PF2 completion. No host sleep,
lock, PAM, hardware hibernation or installed policy behavior is exercised.

The unchanged adjacent fixtures use `dbus-daemon --session` or
`dbus-run-session`. D-Bus 1.16.2 always appends compiled DBUS_DATADIR even with
private XDG roots, so use an empty-activation session.conf in a disposable
readonly mount namespace for this combined gate; XDG variables alone do not
prove isolation. Bind only `/dev/null` with device access: the readonly root
bind otherwise has nodev and prevents broker standard-FD setup. Use private
HOME/XDG roots, private `/tmp`, an unavailable system bus, fatal Qt warnings,
actual unchanged UID/GID and no PID namespace remap. Check null O_RDWR and
private temporary-file creation before tests; record mount entries, UID maps,
exact argv and unchanged installed session.conf hashes. The passing run's
private tmpfs was mode0755 owned by actual UID1000, and both preflights passed.

Disable core storage before any subprocess with RLIMIT_CORE=(0,0). Installed
systemd261.2 parses the kernel limit and returns before storage/processing for
limits below a page; this does not promise that a piped kernel core handler
cannot run or log metadata on a crash. The first nodev setup failure generated
two host crash files. Their opaque compressed bytes/stat/SHA were preserved in
task-owned ignored evidence, then only the exact task-generated originals were
removed under explicit manager authorization. The corrected 8/8 run had no
crashes or additional matching core files. Keep this failure history with the
handoff; do not claim that the entire qualification created no host artifacts.

### Native capture source qualification boundary

The PF19 [capture candidate](../reference/portal-capture.md) adds focused
wire/actor rows and `qindaqt.portal-native-capture`. Its source fixture uses the
real1.20.4 frontend, ordinary Qt dialogs and test-only actual pointer/keyboard
input over unchanged helper sources. Private policy-only WirePlumber excludes
hardware monitors; private PipeWire has no device nodes. Custom D-Bus has no
host activation directories and the system bus address is explicitly nonexistent.
EGL compositor rendering is required because the qualified fork cannot
create streams from QPainter composition. The direct fork argv omits its opt-in Xwayland and every session/app/input-method argument; launcher-only flags are not invented. Private process groups plus postexit audits cover broker/producer/controller descendants. Three fresh private compositor groups
isolate native Locked and actual compositor-owner-loss retirement without any unlock/PAM seam. The test controller remains GUI-free; a separate admitted ordinary Qt child supplies changing pixels, so compositor loss cannot kill the controller before it verifies withdrawal. The returned remote
FD is consumed directly; policy mocks and node integers alone do not prove frames.
The five focused capture and six adjacent Screenshot rows pass on candidate7bc9e6a5
(11 CTests,87 Qt passes, zero failures/skips); native groups were pending at that
historical checkpoint.
The protected driver is selected separately with its exact built bin/plugin prefix,
required by `QINDAQT_PRIVATE_CAPTURE_PLUGIN_PREFIX`; ordinary qualified tools supply
PATH only. Fixture desktop entries grant no restricted permission. The runner
retains raw authority/history/log and cleanup/core evidence beside the caller in
ignored build output. The real1.20.4 frontend requires an Access implementation before exporting
Screenshot. The private fixture selects the existing real foundation composition
for Access, and separately selects the protected broker for Screenshot/ScreenCast.
It introspects both actual frontend interfaces before the first request. Interactive
Screenshot still uses its actual protected native consent; no synthetic Access
reply supplies authorization. Current and historical helper audits are retained
from their exact runtime paths, along with the actual returned synthetic PNG
before helper retirement. Screenshot fd5 must expose only the two output globals;
ScreenCast additionally requires its screencast global.
Actual native execution requires task-only bwrap isolation,
new proc/private dev with only renderD128 (AMD1002:731f), read-only sysfs, no card/input/snd
nodes, and harmless namespace preflight. Software selection requires
LIBGL_ALWAYS_SOFTWARE=1, MESA_LOADER_DRIVER_OVERRIDE=swrast, GALLIUM_DRIVER=llvmpipe;
no inherited legacy plugin prefix or LD_LIBRARY_PATH substitutes the selected fork.
Metadata retains KDE Screenshot/ScreenCast routing until actual family gates pass.
Full window/multiple/cursor/revocable-restore delivery remains a PF19 successor.

The non-installable runner accepts `--renderer llvmpipe|render-node`, with
`llvmpipe` as the unchanged default. Explicit `render-node` mode verifies the
sole AMD1002:731f renderD128 character device, read-only sysfs and absent card/input/
sound nodes, clears swrast/llvmpipe overrides, and sets LIBGL_ALWAYS_SOFTWARE=0.
The caller authenticates the private compositor PID and queries its public
`supportInformation`; actual OpenGL vendor/renderer lines are retained. Software
requires reported llvmpipe; render-node requires AMD/Radeon/radeonsi and rejects
llvmpipe. Both modes keep every real pixel/frame/privacy assertion.

The retained exact447 software probes on scope-correct consumer97c63 return an
actual1100x820 fully transparent black Screenshot PNG and a real ScreenCast node/
remote FD that fails the required decoded-frame count. Earlier assertions did
not print the count; they do not establish zero frames. VirtualEglLayer allocates through EglSwapchain and the
GBM allocator, whose software allocation requires DRM_IOCTL_MODE_CREATE_DUMB;
render-only isolation denies that operation and the actual layer fails repeatedly.
These failures establish rendering limits, and do not qualify screenshots or
streams. Hardware render-node allocation uses GBM dma-bufs; explicit native
qualification remains separate, without a primary-card/host-display fallback.

The changing Qt widget producer now reports readiness only after an actual
public `wl_surface.frame` completion on its own painted/committed Qt surface.
The fixture follows the existing foreign-exporter native-surface access pattern;
it fabricates no Wayland buffer, image, or callback. The retained producer-frame
audit distinguishes local exposure/paint from compositor frame completion.
A missing callback fails the bounded initialization before Screenshot/ScreenCast.

Exact consumer3a8e48a1 with fork447 and matching driver/plugin/library images
passes actual AMD/radeonsi renderer provenance and producer callback readiness.
The retained producer audit records a real Qt paint and `wl_surface.frame`
completion before the request. Screenshot still returns Response0/local1100x820
PNG whose902000 pixels are entirely RGBA(0,0,0,0); the unchanged fixture-color
assertion fails. A separate ScreenCast diagnostic obtains the actual node and
frontend remote FD, then fails the unchanged requirement for more than3 decoded
frames: the diagnostic reports2 decoded frames,3 visible nodes and an empty
consumer error string. Neither probe has cleanup errors, owned survivors or
task-local core files. The completed callback proves frame callback readiness,
not presentation or useful captured scene content. The remaining bounded blocker
is actual captured scene pixels and continuing changed frames; cancellation,
PickColor, Close and the remaining native privacy matrix remain unqualified.
All earlier failure logs/commands/hashes and this actual PNG remain preserved
in ignored qinda evidence directories. An incorrect diagnostic case spelling
was rejected before any compositor launch and is retained separately.


Subsequent driver-only scene observations on exact447 show the synthetic pixel
window initially eligible, visible and backed by a real1100x820 buffer, then
closed before the capture helper maps. An unchanged-producer stderr probe
identifies Qt host-portal registration failing with an empty desktop app ID;
`QT_FATAL_WARNINGS=1` therefore terminates the producer after its first completed
frame. The fixture now supplies `org.test.CapturePixels` as its QApplication
desktop identity and a matching real task-only desktop entry. The real frontend
starts before that identified Qt producer because registration is immediate; an
earlier repair attempt retained a fatal ServiceUnknown failure from the opposite
startup order. It retains fatal
warnings, producer stderr/lifecycle evidence, and liveness checks alongside the
unchanged actual pixel, continuing-frame and privacy assertions. This bounded
fixture repair on consumerbf82b66b with immutable fork447 passes the original
Screenshot/pixel/PickColor/cancel and PipeWire/changed-frame/Session.Close/cancel
cases independently (3/3 Qt each, no skips). The actual Screenshot is1100x820,
with902000 opaque fixture-green pixels; producer stderr is empty. The unchanged
full matrix first group passes Screenshot, Close/requester loss, foreign-parent
loss and frontend/broker loss, but the later stream decoder fails after prior
stream retirement (0frames,2nodes, target not found; group6pass/1fail). The
remaining fresh lock/compositor-loss groups were not reached. The decoder puts
a returned node ID into PipeWire target.object, whose documented value is an
object serial or node name. The decoder fixture now resolves only the offered
node ID through the actual returned remote registry, waits for its bounded real
sync barrier, and connects by its authentic object serial using PW_ID_ANY. It
records each ID-to-serial pair and fails closed on missing/retired targets; there
is no default-node fallback. The repaired executable ca29910d passes the first
five-case compositor group (7/7 Qt results), including real returned node25 to
serial27 after retirement and continuous changed colored frames. The fresh
second compositor fails its initial Screenshot before any lock request, with
response2 and no helper audit; its lock assertions and the third compositor-loss
group remain unqualified. Source review identifies a separate asynchronous
native-state admission handshake beyond the fixture readiness checks; whether
that timing causes this denial remains to be traced. No admission guard is
relaxed and no delay or retry is substituted for a public readiness condition.
One unchanged fresh-lock probe with an observational private-bus monitor passes
its initial Screenshot and all three Qt results, but the runner correctly fails
because the compositor exits with SIGSEGV during RequestLockWithReceipt. The
trace shows the broker received the authentic unlocked state receipt before
Screenshot, then no lock-state or admission receipt before compositor loss.
Thus this probe does not reproduce the earlier initial denial, and does not
qualify native-lock retirement: compositor survival remains an explicit gate.
The separately owned fork repair68c4d74f (executable42604a8f) defers source QObject
destruction until synchronous scene-view snapshots finish, while revocation and
frame gating remain immediate. Its original447 driver plus repaired plugin
passes one unchanged monitored native-lock row (Qt3/3, runner0), including real
locked/protected transitions, stream/file retirement and compositor survival.
The same unmonitored row had failed initial Screenshot admission before lock;
the monitored success does not resolve that recurring prerequisite. Full matrix
and independent review remain held, and no routing or milestone is advanced.
All earlier blank PNG, two-frame and startup-order failures remain retained.
No installed routing or full PF19 completion is claimed.

### Capture backend startup ordering

The focused `qindaqt.portal-capture-startup` gate launches the real protected
backend against a private native-lock receipt endpoint and retained seqpacket
peer. It withholds receipt/reply independently and checks actual backend name
absence and lack of QCC1 Ready, then releases both and checks the real unique
sender/PID and StartJob admission. Initial Locked/Locking becomes available while
denying StartJob. Owner replacement fences late old-owner completion. The fixture
uses actual message and Peer.Ping boundaries, never elapsed time as readiness,
and needs no GPU or privileged native authorization hook. Exact ca299 eager
publication is the negative control. Exact63e33ecd passes7/7 Qt startup rows and13/13 existing authority-channel
checks; the eager negative fails at premature public name presence. These focused
gates do not resolve historical intermittent native response2 by inference and
do not replace the original native pixel/frame/privacy matrix.

### PipeWire decoder target retirement

`qindaqt.portal-decoder-target` runs its own private PipeWire/WirePlumber policy
graph, actual default metadata and two task-only real `pw_stream` RGBA sources.
Their frame clocks drive actual graph processing; red offered and blue default
pixels distinguish the sources. Available explicit targets must deliver mapped
frames with the expected color and link to their exact source. The destructive
row removes the resolved offered node immediately before actual connection; the
unrelated default remains present, and the corrected consumer must fail with zero
frames. Its linker hook exists only in this separate test target. The old ca299
CPP/header can be compiled unchanged against that same hook for a meaningful
negative control, with actual fallback link/node/frame evidence required rather
than treating any failing test as proof. `run_decoder_graph.py` preserves private
logs, hashes, process exits and cleanup under decoder-graph-evidence. Native
frontend remote permission restrictions and original GPU pixel/privacy gates are
separate and unchanged.

### Integrated bounded capture qualification

Exact consumer `d6002623` has independent foundation ACCEPT `85b0b285`: own
eleven portal/Screenshot extraction tests pass 87 Qt checks, with exact source,
MOC, artifact and production-prefix identities. Separate startup ACCEPT
`361445370` and decoder ACCEPT `3278ce24` preserve their genuine negatives.
The manager integrates these sources and reviews before running affected
combined consumer and dynamic package gates; installed routing stays KDE.

The manager built the complete exact `68c4d74f` production fork with capture and
lock test authorization off: 1,418 actions, 455 collision-free stage paths and
identity check pass. Its separate standard noninstallable native test build has
capture authorization on and lock test authorization off, with 1,228 actions.
The unchanged existing native matrix passes all seven behaviors / thirteen Qt
checks on AMD `1002:731f`, overall 16.002 seconds, 50 observed descendants gone,
stable artifact hashes and zero scoped cores. Four focused fork CTests pass
28 Qt checks in 5.748 seconds. An earlier CTest attempt ran no Qt row because
Testing/Temporary was readonly; only its owned writable Testing bind changed.
These are separate coherent production/test images, never a mixed core/plugin
or authorization-enabled installed image.

The source hub and clean fork checkout now match accepted `68c4d74f`; reviewed
consumer development pin `cb0877f4` selects tree
`9165a8817dfe190bfed59b20e42acc6291d82a27`. Final release serial, Portage atoms,
consumer rebuild and installed delivery remain coupled by the upgrade procedure.
The helper-PID/cohort and ordinary property-exclusion fixtures are separate
unqualified source checkpoints; no content result follows from their existence.
Window/multiple/cursor/restore permissions and full PF19 remain future gates.

### Native remote-input artifact preflight

The historical noninstalled native remote-input fixture embeds the resident
portal composition; it does not launch a separate resident executable. Its
explicit final protected-broker mode retains that composition for Access while
input, capture and Clipboard select the actual protected broker (ADR0341). Its CMake target
depends on both the native consent helper and ordinary Wayland clipboard peer.
The runner checks fixture/helper presence and executability before starting a
private compositor; fixture setup checks the frontend and clipboard peer. A
qualification receipt must also bind the coherent candidate driver, EIS plugin,
core library and resolved runtime dependencies. Missing artifacts are setup
failures, not evidence of backend denial or native behavior acceptance.

The ordinary clipboard peer copies on an actual Ctrl+C key delivered by the
consented libei sender. A focus-only timer has no newer input serial and cannot
prove replacement of a remote selection. The fixture waits for client readiness,
then requires both the public local-owner signal and exact SelectionRead payload.

### Unified protected input/capture candidate gates

ADR0341 adds actual frontend combined RemoteDesktop screen/device/clipboard
rows to the existing private capture runner. They use the real protected
broker/native capability, mapped input consent and monitor choice, real EIS,
returned PipeWire FD/decoded frames and ordinary clipboard peer; Close and native
lock must remove both producer nodes and input transports. The native-input
no-broker sentinel is unsuitable for these rows.

The explicit remember/restore row launches installed xdg-permission-store only
on its private bus/config/data, clicks the production remember checkbox and
round-trips the real frontend token. Restore must preselect the same stable
output without test selection changes, still require actual Share input, and
deliver actual protected frames. No PermissionStore grant is fabricated. New
rows are source candidates until exact coherent artifacts compile and run.

The final input gate reuses this same capture runner with the existing native
input fixture as its first artifact and exactly one selected input case:
--case remoteDesktopCaptureAndClipboardJourney or
--case nativeLockEndsRemoteDesktop. The runner sets only the test fixture's
protected-broker mode, selects the actual PortalCapture1 endpoint and qindaqt-8
display, and preserves the default capture matrix. The first input case must
reexercise real barrier activation, KEY_Q delivery, Release transport stop,
absence of post-release KEY_W, both ordinary clipboard payload directions and
Close. The second requires real native lock revocation and new EIS denial.
Historical resident-owner receipts do not qualify these final-owner cases.
Before either launch, preflight the coherent frontend, protected broker,
capture/input consent helpers, ordinary clipboard peer, fixture, compositor
driver, EIS plugin and resolved core dependencies together.

The protected broker's production environment sanitizer intentionally removes
all test variables. The noninstalled consent input helper therefore verifies
the real Wayland SO_PEERCRED PID against the current unique native compositor
owner's PID on its private bus, retaining an explicit environment PID as an
additional check when supplied. Sanitized children write deterministic audit
evidence under XDG_RUNTIME_DIR; the capture runner preserves it. The helper
clicks only real visible offered checkbox choices and the actual Grant button;
a no-choice lock question still requires that button. No sanitizer, production
consent, privilege or peer assertion is weakened. The native driver launches
directly; the failed pre-exec environment experiment is preserved separately.

### Native clipboard startup repair gates

The native composition repair selector includes the existing Clipboard model,
protocol, client, adapter, consent, host and private-bus rows and the new native
startup row:

```sh
ctest --test-dir build/dev --output-on-failure \
  -R '^qindaqt\.(clipboard-|native-clipboard-startup$)'
```

The new admission fixture can be compiled separately with immutable old Host
source/header and QINDAQT_CLIPBOARD_LEGACY_PRIVACY for direct old/fixed evidence.
New dependency objects must not substitute old production symbols/layouts.
Native fixtures use synthetic content, a private dbus-daemon and a real local
UNIX socket/PID peer; they never inspect a host clipboard or activate a real
service. The staged consumer must link the new strict Host/Resident constructors
from installed-only archives and deny empty admission. Withheld installed
public-header compile failure and restoration qualify the SDK boundary separately.
Source-authored tests do not count as executed gates or installed login recovery.

## Selected Bluetooth radio recovery proof

The source draft in [ADR-0359](../adr/0359-recover-only-the-selected-bluetooth-radio.md)
adds owning radio policy, complete-intent and current-owner/caller private-bus
fixtures, plus a real private BlueZ delayed-power/replacement fixture. Radio
policy uses injected platform values; it does not qualify a kernel rfkill write.
Private-bus tests use a local daemon and synthetic addresses, never host buses.
The backend fixture verifies one selected helper-to-BlueZ sequence, refusal and
no-write compatibility, caller/object retirement, late Failed/property truth,
and no optimistic snapshot change from an empty reply. Settings/applet fixtures
assert fixed typed feedback through their public boundaries.

Build the radio helper/client, radio operation/intent/authority/reply/session/native_service tests, BlueZ
power recovery and existing Bluetooth service/adapter/model/client/protocol
targets with strict warnings and the manager's configured native build options.
Nested staged-consumer builds use ordinary cmake build defaults. Run the owning radio,
BlueZ, service, Settings and applet rows under private XDG roots with both host
bus addresses invalid. The radio staged-install row installs the B1 component
inside the build cache, compiles an installed-only Core/DBus/libdbus public
session/port consumer, independently withholds each exact staged public
header, requires the expected compile failure and restores exact bytes/build/run. It never launches the radio helper.

The original native batch retained three failures, including the production
reply identity defect. New sender-preserving rows exercise actual native helper
dispatch over an in-memory radio platform, correct-serial/nonce foreign replies,
error/malformed/late replies, lost owners, cancellation/deletion during the
borrowed callback, and GUID/address refusal. Both helper and port must complete
the positive path. A forged reply may consume the pending call and cause
uncertainty; it must never cause success. A separate native pending-call witness
requires the actual returned frame to carry the foreign connection's real sender
and the held serial/nonce before asserting rejection, paired with legitimate
success. Callback cancellation is positively observed before the no-completion
assertion. The session broker uses its ordinary
permissive policy. Exact 3040022/7686226 passes 32 main private-fixture and
seven standalone applet gates. Independent manager integration at 3b4275ace
passes a strict 33-target build and 40 owning CTests, including the staged
production applet, with 282 Qt checks and zero failure/skip/blacklist.
The effective installed helper unit and physical selected-radio action remain
separate gates.

Separately record the effective installed helper namespace and RW-open
admission before any authorized selected-radio write/readback. A successful
synthetic suite or zero-byte transient namespace open does not close installed
control, hardware effects or whole-desktop acceptance.

The radio ledger fixtures retain A's unexpired nonce across actual A→B→A
well-known alias ownership and refuse a full global ledger without eviction.
These exercise injected platform writes only, not physical radio access.

Viewer text-bound fixtures use ordinary-size in-bounds glyphs and direct Poppler
ReadingOrder cap/cap-plus-one extraction preconditions before renderer admission.

## Container identity and compact applet regression checks

The October 23 maintenance slice is covered by 30 focused CTest groups, selected
in `ops/team/messages/container-identity/20261023-handoff.md`. The new
`core.page-names` row covers generated names, rename/reset, invalid text,
reorder/transfer and old/new JSON. `compositor.container-identity` covers the
switcher projection and native fallback. The existing Hybrid runtime and group
menu rows now cover atomic rename rollback and exact page targeting.

The four applet controller/QML rows cover snapshot withdrawal, owner replacement,
keyboard control and Settings routing. Power interleaves an actual held-button
drag with a provider snapshot, requires the same slider and grab to survive,
and requires exactly one final request on release. Its three-level backlight
fixture verifies a keyboard step reaches the next physical level. Bluetooth's
missing-readback fixture retires its convergence fence within five seconds and
never repeats the mutation. Optional `QINDAQT_APPLET_CAPTURE_DIR` captures each
real popup against deterministic fake services; screenshots stay in ignored
build output. The exact source also passes a native isolated container lifecycle
smoke; none of these fixtures mutates host radios, brightness or session power.

The standalone `tests/shell/power_applet` CMake project resolves its theme
fixture from the repository root, like the combined build. Use its
`qindaqt.power-applet-offscreen` and `qindaqt.power-applet-controller` checks
for a bounded delivery compatibility check.

## Keyring request review

[ADR-0432](../adr/0432-review-keyring-requester-before-credentials.md) adds three
focused gates: `keyring_prompt_metadata` rejects malformed/oversized QMP2 and
visibly escapes control/bidi text; `keyring_requester_identity` checks actual
private-bus PID/UID, identity changes and disconnect; `keyring_prompt_qml` checks
review-before-password, unknown identity refusal, safe initial focus and compact
scrolling with persistent Deny access. Existing private-bus Secret Service and
native prompt cases retain cancellation, shared unlock and reveal/rekey coverage.

`keyring_request_review_journey` is a bounded two-prompt native smoke. It uses a
private virtual compositor, bus, storage and test-only visible input driver to
review then create/unlock a synthetic collection at 800×600. It checks exact
compositor peer and separate visible review/approval actions; no real wallet,
host seat, installed service or user password is involved. The larger historical
Settings journey is not repeated for this focused prompt change.
