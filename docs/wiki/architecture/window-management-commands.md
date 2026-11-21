# Native semantic window-management commands

The semantic command boundary is shared by native input adapters and the voice
provider. The policy and production transport pass focused private-bus/geometry tests and real private native scene qualification at normal and actual 150% scale. Gabbee source consumer31147a55 is integrated as eadb8995 with manager88 tests and20 subtests. Atomic grouping is qualified below; correlated application launch remains the next acceptance boundary. `src/window_management` implements bounded
typed decoding, fractional geometry and expiring command admission. The native
transport and compositor executor remain uninstalled. The accepted
choice is [ADR-0301](../adr/0301-share-semantic-window-management-with-voice.md).
The separate [application SDK](application-window-management.md) is executable
and retains its same-connection surface authority.

## Ownership and lifetime

`QindaQt::WindowManagement` is a Qt Core value/policy library. It owns no KWin,
QML, microphone, application-launch or persistence object. `Controller` borrows
explicit `Authority`, `Scene` and `Executor` interfaces; they outlive it and all
calls run synchronously on their common owning thread. The platform adapter owns
window discovery, atomic topology/geometry execution and launch correlation.
Gabbee owns speech recognition and parsing; raw transcripts do not cross this
window-management boundary. Dictation never dispatches window management.

A command-mode hotkey captures the current foreground subject before listening.
Contexts last at most 60 seconds, belong to the exact live provider unique bus
owner, and are single-use. A new capture replaces that provider's old context.
Owner replacement, confirmed Settings1 opt-out, lock and teardown invalidate
contexts. Admission checks authority and lock before decoding or target lookup;
stale foreground/topology ownership fails without retargeting. At most sixteen
contexts/rate records exist, with eight admitted requests per owner per second.
Submitted contexts are consumed even on invalid, ambiguous or unavailable results.

## Versioned wire contract

The production source endpoint is service `org.qindaqt.Compositor`, object
`/org/qindaqt/WindowManagement`, interface `org.qindaqt.WindowManagement1`.
It is distinct from development control and is not enabled by a development flag.

| Method | Inputs | Result |
| --- | --- | --- |
| `BeginCommand` | none | JSON bytes containing version, status, contextId, captured windowId/containerId and currently implemented capabilities |
| `ExecuteCommand` | contextId string, request JSON bytes | versioned status, message and optional bounded ambiguity candidates |
| `CancelCommand` | contextId string | versioned cancellation/stale result |
| `DescribeScene` | none | JSON bytes with version, status, message and, when accepted, the bounded [scene description](#scene-description); creates no context |

The live Voice1 unique owner must also have a current-owner, exact boolean true
confirmation of Settings1 `services.voiceInput`. A caller-supplied PID or provider
claim is not authority. The compositor must revoke before a later re-enable can
revive capture. This first transport admits the voice provider only. Shell operations retain
their existing panel-role credential join. The source endpoint publishes 23 operations, including atomic `group-tab` and
`group-tile`. Correlated `launch` execution remains pending and is omitted from
capability replies. No deployed capability claim is made.

Requests have exactly four fields:

```json
{"version":1,"operation":"maximize","target":{"kind":"current"},"arguments":{"fraction":0.9}}
```

Targets are `current`, `window` or `container`. Named targets contain exactly one
`id` or `name`; current has neither. Names resolve uniquely or return explicit
ambiguity candidates. IDs are server-issued subject identities, not process IDs.
Requests are limited to 4096 bytes. Unknown fields, operations, argument keys,
invalid Unicode/control text and out-of-bounds numeric values are rejected.

| Operation family | Arguments |
| --- | --- |
| focus, raise, minimize, restore, close | none; close uses ordinary application close policy |
| shade, unshade, iconify, uniconify | none; container/window model ownership determines the valid subject |
| maximize | optional fraction from 0.1 to 1; default 0.9, full maximize 1 |
| fullscreen | required boolean enabled |
| rename, color | name up to 128 characters; color value in #RRGGBB form |
| rename-tab | name 1 to 128 characters, optional one-based `index` from 1 to 256 (default: the page holding the target window, or the active page for a container target); only a window inside a container is valid |
| place | region array [x, y, width, height] inside normalized usable output |
| detach, next-tab, previous-tab | none |
| group-tab | destination target |
| group-tile | destination target, direction right/down/left/up, optional ratio from 0.05 to 0.95 |
| activate-tab, reorder-tab | one-based index from 1 to 256, further bounded by live page count |
| resize-split | ratio from 0.05 to 0.95 |
| launch | installed desktopEntryId, placement tab/right/down/left/up/independent, optional destination target, region and containerName |

90% maximize uses 90% of both usable width and height, centered to leave 5% on
each side. The usable area excludes the top bar and other committed reservations.
Regions compose independently of utterance vocabulary: halves, thirds, quadrants
and explicit fractions use the same normalized geometry. Rounded edges stay
inside the area and adjacent equal fractional regions share an edge.

Status values are accepted, dispatched, ambiguous, stale, invalid, denied,
unavailable, cancelled and resource-limit. Accepted means a mutation committed.
Dispatched means an application launch was submitted, not that a window arrived
or placement succeeded. Launch authority and a bounded arrival/result contract
must be qualified before launch is exposed by the native adapter. Unsupported
capabilities never fall back to simulated keystrokes or typed dictation.

Gabbee retains configured custom-command precedence. Its composable parser must
separate operation, target, spatial/ratio modifier and installed application
selection, rather than limiting commands to a fixed list of example sentences.
See [Voice input](voice-input.md), [Hybrid topology](hybrid-topology.md) and
[Module boundaries](module-boundaries.md).

## Scene description

`DescribeScene` ([ADR-0462](../adr/0462-describe-the-scene-to-the-voice-command-provider.md))
gives the voice interpreter a read-only snapshot. Admission is identical to
`BeginCommand` (unique `:`-owner accepted by `Authority`, lock denial, per-owner
rate limit) but no context is created or consumed; denied or limited replies carry
only version, status and message. The reply is compact JSON:

```json
{"version":1,"status":"accepted","message":"","activeWindowId":"","activeContainerId":"",
 "windows":[{"id":"","title":"","appId":"","containerId":"","output":"DP-1","active":false,
             "minimized":false,"fullscreen":false,"region":[0,0,1,1],
             "menuService":"","menuPath":""}],
 "containers":[{"id":"","name":"","renamed":false,"shaded":false,"activeTab":1,
                "tabs":[{"index":1,"name":"","renamed":false,"windowIds":[""]}]}],
 "truncated":false}
```

Windows are live normal windows with the same server-issued `id` that
`target.id` accepts; the voice provider's own surfaces are omitted. `region` is
clamped to [0,1] and rounded to three decimals. For an independent window it is
the window frame normalized to its output's maximize area; for a grouped window
it is the container's outer frame normalized to the work area `place` uses (the
frame a `place` on it would set), because a member's own frame is stale on
inactive pages and shaded containers. `menuService` and `menuPath` are the
window's exported `com.canonical.dbusmenu` address, both empty when none is
exported or the values are not a valid bus name/object path (255 characters at
most). The active window and container are always listed first so the caps never
drop them. Strings have control characters replaced by one space, bidi/format
characters removed and space runs collapsed. An empty scene (session not ready)
replies `unavailable`. `name` of a container is the painted display name and
`renamed` reports a user override; tab `index` is the one-based value
`activate-tab` and `rename-tab` take, and a tab's `name` is the title the chrome
paints. An unrenamed tab's name is a stable identity label (for example "Tab 3"),
not its position; `renamed` says whether the user set it, and clients must
address tabs by `index`. Bounds: 64 windows, 32 containers, 32 tabs per container, 32 window ids
per tab, strings cut to 128 UTF-16 units without control characters, reply under
64 KiB; `truncated` is true if anything was cut. The listing is a snapshot with
no subscription. `rename-tab` uses the ordinary topology `RenamePage` mutation,
so a tab name persists with the container topology; no separate persistence was
added. Native `Window` objects stay inside the KWin adapter
(`kwinwindowmanagementscene.cpp`).

## Focused evidence and remaining gates

`qindaqt.window-management-geometry_codec` verifies top-panel/negative-origin
inset geometry, thirds/quadrants and malformed/unsafe requests.
`qindaqt.window-management-context_controller` verifies authority before lookup,
single use, owner/context replacement, expiry, lock revocation, stale subjects,
ambiguity without mutation, unsupported capabilities, cancellation and floods.
Those rows, now extended with `rename-tab` decoding, `describe` admission/no-context/rate-limit rows and a private-bus `DescribeScene` owner/consent/lock row (8/12/3 Qt checks), the real private-bus `qindaqt.window-management-qt_endpoint`
owner/consent/replacement/lock scenarios, `compositor.semantic-fractional-maximize`
and six affected placement/preference/bridge rows pass with fatal Qt warnings. Private native scenarios pass six Qt checks per normal/actual-150% run, with 59 read-only scene snapshots each: ordinary raise/maximize/restore and thirds, original geometry after three repeated inset/fullscreen round trips, grouped rename/color/maximize/shade/restore/tab traversal/detachment, temporary icon/minimize restore, stale resize rejection and consent revocation. Actual DPR is asserted by the Qt client. Gabbee command-hotkey source is integrated (31147a55/eadb8995, manager88 tests and20 subtests). Grouping qualification below extends the compositor source to 23 operations (including `rename-tab`); correlated launch and installed-session qualification remain open.

An empty desktop can capture a context for a named target or independent app launch. Current-window operations still require a live normal subject at resolution; foreground changes after capture revoke that context. The platform scene currentness check scopes topology/geometry to the captured subject so mapping a provider-owned command popup does not invalidate its own hotkey.

Grouped fraction changes preserve the original restore rectangle, including roll-up/unroll and cancelled resize. Ordinary fractional maximize is owned by a small placement collaborator and refreshes when output/work-area reservations change. Provider popup exemption requires a Wayland surface whose kernel peer PID is the current Voice1 bus owner's PID; an X11 PID property is never enough. Scene currentness fingerprints only the captured subject geometry/state/container structure, so unrelated window mappings do not consume a valid hotkey.

Ordinary Wayland geometry acknowledgements may round server decoration/client boundaries by one physical pixel at fractional scale. Keep exact floating restore geometry, tolerate only that acknowledgement difference, and abandon inset state when the user starts moving/resizing. Native 150% acceptance must verify actual Qt DPR/output scale, not just a scenario filename.

## Atomic grouping and addressed focus

The transport-free `QindaQt::WindowManagementGrouping` planner maps two resolved
leaf identities into one Hybrid topology command. It owns no scene, window,
service or persistence object, and its input topology remains borrowed for the
synchronous call. The caller supplies a fresh canonical UUID; the planner checks
syntax and current structural collisions, while global freshness remains the
caller's obligation. The target container ID and candidate activation are fixed
before scene admission. This helper links Qt Core/Hybrid inside the compositor;
it is not an installed SDK export.

Independent-to-independent, independent-to-group, group-to-solo, cross-group and
same-group moves share the existing coordinator rollback boundary. Tab grouping
activates the moved page inside that one candidate; no fallible second activation
runs after publication. A tile direction identifies where the moved leaf goes;
ratio is the first child's share, so right/down moved leaves receive one minus
that ratio. Tile destinations must belong to the active page. Native minimization
of an inactive tab is visibility state and does not imply that its container was
explicitly minimized. Shaded, explicitly minimized, fullscreen or temporary
member-focus presentations must be restored before grouping.

An explicit source container is refused rather than silently moving only one
member. Grouping a leaf with itself or extracting a sole same-page leaf as a new
tab is refused without mutation. A semantic window `focus` target selects its
owning page and exact leaf; explicit container focus retains representative
activation. Ordinary shell/task activation keeps its container semantics.

Focused planner/activation and four Hybrid invariant/atomic rollback rows pass,
along with the three semantic codec/context/private-bus rows: nine fatal-warning
CTests. The native probe passes seven Qt checks at normal and actual DPR1.50,
with74/73 read-only snapshots, covering new tabs, same-group tile/extraction,
group-to-solo, insertion into a group, directional ratio geometry, exact addressed
focus and unchanged topology after whole-container refusal. Full installed
voice/application-launch and physical hardware qualification remain open.

The private native probe now also runs `describeSceneAndRenameTab` (second translation unit `native_probe_scene.cpp`) in a headless virtual compositor, with the build-tree `qindaqt_compositor.so` confirmed loaded from Qt's library-load trace. The probe owns the synthetic Voice1 name, so its own widgets are provider surfaces and are verified absent; three helper processes (same binary, `--window-helper`) supply the listed windows. It checks: every helper window listed once with the id a `BeginCommand` capture reports, `activeWindowId` equal to the captured window, regions within [0,1] and within 0.02 of a prior `place`, `menuService`/`menuPath` present, `group-tab` producing a two-tab container with one-based indices and `renamed:false`, `rename-tab` by window target and by container target with `index`, an out-of-range `index` and an independent window both refused without change, `activate-tab` by the reported index, and `denied` without a `windows` key after consent revocation. Results: normal scale (`single-1080p`) 8 Qt checks passed, 110 snapshots; actual 150% (`single-1080p-150`) 8 passed, 111 snapshots; each `"passed": true`. The runner reads Qt's loader trace instead of the compositor's `/proc` maps, which a non-dumpable process hides from its child under `ptrace_scope=1`. Still not run: the installed session, the real Gabbee provider and physical hardware.
