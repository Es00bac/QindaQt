# Screensaver runtime and extensions

The shared visual host separates package artwork from settings, telemetry,
output management and native locking. It follows [ADR-0400](../adr/0400-discover-packaged-saver-scenes-and-options.md),
[ADR-0404](../adr/0404-sample-aggregate-telemetry-off-the-render-thread.md) and
[ADR-0405](../adr/0405-confirm-single-value-preferences-after-readback.md).

## Adding a saver

Ship a directory with a stable lowercase identifier through a Portage package:
`/usr/share/qindaqt/screensavers/<id>/manifest.json`, `Scene.qml` and local assets.
Keep every directory/file root-managed and immutable to ordinary users.
Production discovery validates canonical paths and excludes user data roots.
No core token table, executable-path setting or greeter mapping is necessary.
A minimal package manifest is:

```json
{
  "schemaVersion": 1,
  "id": "example-city",
  "name": "Example city",
  "description": "An original animated city setting.",
  "icon": "preferences-desktop-screensaver",
  "scene": "Scene.qml",
  "lockScreen": true,
  "telemetryRequired": true,
  "configuration": [
    {"key":"quality", "label":"Animation rate", "type":"choice",
     "choices":["quiet","balanced","smooth"], "default":"balanced"}
  ]
}
```

`configuration` supports boolean, choice, integer and number fields. Numbers
require minimum/maximum/default; choices require a finite string list and one
listed default. Labels are bounded, keys are unique and code/URL/command fields
are rejected. `scene` must be a confined `.qml` file. Package code and all its
imports are trusted system code, not sandboxed user extensions. Packaging review
must preserve this boundary for every additional component or asset.

A scene is a passive Quick Item. Optional input properties are `configuration`
(a map of normalized declared values), `seconds` (the shared frame clock) and
`reducedMotion`. It owns its artwork/motion only. The common surface owns required telemetry and can project its values into
scene equipment; authentication remains outside the scene. A scene failure
leaves the plain native lock background and usable password UI.

The fixed runner is `qindaqt-screensaver --saver <id> --screensaver`. It creates
one ordinary fullscreen window per output and dismisses on input. It is visual
decoration, never a security lock. The compositor-owned native greeter hosts
lock-capable scenes on its ext-session-lock surfaces instead. It accepts no
CLI scene/import-root override. The noninstalled private saver fixture has
explicit package-root/screenshot/duration switches solely for isolated QA.

Dismissal (`SaverDismissal`, `src/screensaver_runtime/src/saver_dismissal_p.h`)
is one rule for Preview and the idle path. A key press ends the saver at once.
A click, touch or wheel ends it only once 800 ms have passed since the first
frame any covering window **presented**, never since process start; pointer
motion also needs more than 12 px (Manhattan) of travel from the first
position seen after that grace. The Lantern presents its first frame about
2.5 s after launch, so a grace counted from launch had expired before it was
visible and the first pointer event closed it with exit 0 — Settings showed
nothing ("Preview does nothing", 2026-11-16). A scene that never reports a
frame becomes pointer-dismissible after 10 s. Row `qindaqt.saver-dismissal`
pins the rule.

## Preferences and telemetry

The existing `power.screensaver` and `power.screensaverMinutes` remain the shared
selection/idle delay. `power.screensaverOptions` is a bounded JSON string keyed
by saver id; restore defaults removes only that id. SaverConfiguration borrows
a dedicated public SettingsClient. Visual hosts are read-only; the Settings
editor uses ConfirmedValueWriter and never claims a save from a Commit reply
alone. Unknown/invalid saved values use declared defaults. Required telemetry
cannot become an option, while reduced motion/transparency remain global
accessibility inputs.

SystemTelemetry owns one low-priority worker shared by all outputs, sampling
aggregate Linux counters at 1 Hz. CPU, RAM/swap, CPU temperature/frequency, DRM
GPU load/memory/temperature, default-route network rates and
physical-disk rates are real readings where available. Missing readings display
an em dash. A sample older than three seconds is visibly stale. The first rate needs two samples; counter resets, device changes
and suspend gaps invalidate deltas. A controller battery cannot substitute for
the laptop battery. The saver disables direct battery firmware reads and projects current-owner
Power1 composite battery values through SaverEnvironment.readings;
[ADR-0418](../adr/0418-project-saver-battery-from-power-service.md) records the
measured firmware stalls and authority/lifetime change. Missing Power1 truth
remains unknown, without falling back to firmware polling.
The model performs no external network requests or process
inventory. See the public headers for threading/lifetime contracts.
`sampleAgeMilliseconds` uses CLOCK_BOOTTIME (including suspend), returns−1
without a sample and notifies on the existing sampling tick. Optional plain
scene `telemetryAgeMilliseconds` receives it; scenes never derive freshness
from animation time. The host fallback also shows known age.

[ADR-0411](../adr/0411-follow-current-power-truth-and-project-honest-scene-instruments.md)
adds automatic cadence from current-owner Power1 profile/source truth with fresh
battery fallback. Profile caps are power-saver24, balanced30 and performance60;
source fallback is battery24/AC60, with unknown/stale truth30. Quiet24,
balanced30 and smooth60 are explicit manual overrides. Cap changes preserve
acting time and sampling cadence. The Power1 reader now also runs for every visible telemetry-required scene,
including manual quality and reduced motion, to share battery truth. It never
controls power and is process-shared across outputs.
Teardown disconnects reconciliation before retiring readers.

DisplayTelemetry belongs to a view. Physical mode, refresh and output scale
come from a current public Display1 snapshot joined to the exact Qt connector.
The actual view buffer dimensions and effective window DPR remain separately labeled,
as does measured render FPS. On this laptop QScreen reports DPR 2 for the 1920×1080 panel at output scale
1.25, but a 1280×720 window actually renders/captures 1600×900 at effective DPR
1.25. Multiplying QScreen size by its rounded DPR establishes neither the
monitor mode nor the window buffer. The candidate uses window size and
QQuickWindow::effectiveDevicePixelRatio for the buffer. Missing Display1 authority shows unknown
mode data, never the buffer masquerading as physical resolution.
Offscreen fixtures have synthetic QScreen dimensions; those are not laptop mode
evidence. Frame swaps are rendering measurements, not proof of physical output
presentation or smooth animation. FrameClock is one rate-capped coalesced
shot after actual swaps, so compositor frame suppression naturally stops scene
animation. Telemetry and scene animation have independent rates.

## Artwork and acceptance

The Lantern (`the-lantern`, [ADR-0455](../adr/0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md))
holds three finished night paintings from the Qind Qompany wallpaper set
still: a slow drift, rain down the launch shaft on that picture only, the day
of the year on label tape and the picture's name. Every value is a pure
function of the host clock; with reduced motion the drift and rain stop and
the cross-fade between pictures becomes a cut. Options: `picture` (`cycle`,
`the-lantern`, `the-climb`, `the-marigold`), `minutes` per picture (1–30),
`motion`, and the shared `quality` and `hudDensity`. It is installed with the
shell.

Kintsugi Nocturne (`urushi-kintsugi`, [ADR-0465](../adr/0465-add-the-urushi-option-set-inlay-chrome-and-multi-input-applets.md)) and Kinetica Printworks (`kinetica-orbit`, [ADR-0466](../adr/0466-add-the-kinetica-option-set-graphic-press-chrome-and-floating-islands.md)); Kintsugi Nocturne
cycles four 1920 × 1080 Urushi artwork plates with gentle parallax drift,
counter-rotating burnished-gold astrolabe rings, rising warm embers, and a
Mincho timepiece driven purely by the host clock.

Tidal Observatory uses bounded Quick geometry. The owner rejected Neon
Confluence's initial camera/weather and vector treatments and its later
two-setting painted study. The current candidate contains twenty distinct
painted locations in a35-shot,283-second edit. Two locations have hand/tool
performances, seventeen have limited head/facial substitutions, and archive
holds its reading pose after an abrupt head turn was rejected. It is
**not a finished anime sequence**.
Directed action, stable drawing and material continuity, readable physical
instruments, purposeful editing and smooth playback remain acceptance gates.
The current direction, layout prompts and asset ledger are under
`docs/art/neon-confluence/`; the earlier five-key prompts are historical.
The current layout keys are 1672×940/941 still images. Optional music is not an
acceptance dependency. [ADR-0408](../adr/0408-place-live-saver-instruments-in-directed-world-scenes.md)
records the revised world-instrument and residency contracts.

The shared host, artist assets and an actual finished animated sequence are
separate deliverables. Never promote one based on evidence for another.

## Focused verification

`qindaqt.system-telemetry` exercises fixture counters, missing/invalid sensors,
reset/suspend boundaries, physical-device grouping and worker restart/coalescing.
The noninstalled telemetry probe reads three real host samples without changing
power or display state. `qindaqt.screensaver-manifest` exercises trust, confinement,
malformed fields/options, fixed-runner resolution and package precedence.
`qindaqt.settings-confirmed-value-writer` exercises applied/readback separation,
stale revision, conflicting value and owner loss without replay.

Render each scene through the noninstalled private host, inspect the actual UI,
and measure frame pacing on the target Wayland renderer. Native greeter UI and
nested role/input tests must continue to protect authentication independently
of art. Source tests and offscreen screenshots alone cannot certify suspend,
hibernate, real-output smoothness or finished anime quality.

## Unlocked playback admission

The desktop-controls launcher now borrows public Power1 truth and an
asynchronous SaverActivityGate. The current Session1/ScreenSaver owner quorum
provides the unlocked readback; an active edge retires older inactive replies.
Lost/unknown ownership, relevant shared idle leases and preparation for sleep
withdraw playback and its relaunch timer. Inactive edges require fresh readback.
No blocking GetActive call or periodic healthy-state probe remains in the idle
callback. This is admission for passive visuals, never a protected lock receipt.
Native compositor protection and greeter authentication remain authoritative.

The Tidal Observatory candidate now uses bounded Quick 3D geometry with static
marbling, rigid ring/satellite poses and restrained camera motion. It has no
postprocess stack, shadow maps, screen blur or independent animation timer.
Its renderer/dependency/performance qualification is pending; the former sparse
Quick outline study is superseded, not accepted artwork.

[ADR-0406](../adr/0406-render-the-kinetic-observatory-with-bounded-3d.md) requires
Qt Quick 3D through the distribution package. The unfinished Neon production
study is excluded from the ordinary desktop package. An optional Portage
`gui-apps/qindaqt-neon-confluence-preview` package owns only its declarative
saver directory and depends on desktop r33 or newer. The source-tree
`QINDAQT_INSTALL_NEON_STUDY` switch still defaults off. Original city wallpaper assets
and the usable theme are independent of the still-open animation acceptance.

## Native animation authoring

[ADR-0416](../adr/0416-use-mannequin-blocking-for-reusable-screen-art.md) adds an
offline mannequin reference and reusable scene-owned character parts. The
explicit, owner-rejected `walk-reference` study projects baked fixed-length world poses using host time; its
root continues across pose cycles. Native playback predecodes painted crops
or compiled SVG image caches, creates no3D scene and adds no animation timer.
Inactive scenes create no cast loaders. Decoded-part readiness joins the
existing scene readiness gate, and reduced motion holds the initial pose.

[ADR-0417](../adr/0417-separate-people-from-scene-environments.md) removes that
unmatched figure from the main edit and separates original people/crowd pixels
from clean environments across20 settings. Package-owned SVG masks retain exact
source-canvas registration. Each Shape owns its fill Image provider, with
immutable source data shared through Qt's URL cache. A replaceable external
provider can die before Shape polish and crash ordinary scene cuts; the
provider must outlive its renderer.
People readiness joins the two-slot residency gate; an optional foreground mask
separates the driver's body from cab equipment. Held-object grouping and local
Studio layer inspection do not alter the installed saver's telemetry or cadence
policy. The optional OpenCV edge helper is offline authoring only. Some masks
still contain occluding scenery fragments and most characters hold; separation
is not finished acting, camera calibration or artistic acceptance.

[Screensaver authoring](../development/screensaver-authoring.md),
[ADR-0407](../adr/0407-author-native-animation-with-bounded-scores-and-painted-cels.md)
and [ADR-0408](../adr/0408-place-live-saver-instruments-in-directed-world-scenes.md)
define passive scores, preloaded drawings, projected instrument planes and the
local workbench. The owner rejected the former two-setting study, its walk and
corner housing. The current candidate contains twenty distinct dark city layouts
and a35-shot/283s edit. These are twenty distinct places. Background figures
often remain held poses; broader animation quality remains open. The optional
preview is installed on the laptop, with the delivery boundary below.
The rebuilt kitchen has three separately drawn views, four cuts and a complete
provisional bowl-transfer sequence. Its exposure sets are specific to the cuts
that use each view; the return shares the master layout. Staging, drawing
consistency and normal-speed acting remain under revision.
An additional six-second, fixed-camera acknowledgement study reuses canonical
art with parented neck/elbow/wrist joints and separate eye/mouth patches.
[ADR-0414](../adr/0414-reuse-painted-parts-with-parented-joints-and-facial-exposures.md)
defines its bounded scene-owned metadata and readiness/reduced-motion contracts.
This alternate score does not advance completion of the main edit or count as
another completed setting.
The main kitchen also replaces whole-arm sliding with a bounded registered
forearm bend and hand-only drawing replacement, preserving the canonical cuff.
Its four camera compositions now hold. The optional passive painted-level
extension and software/reduced-motion behavior are in
[ADR-0415](../adr/0415-bend-registered-limbs-with-canonical-attachment-art.md).
Equipment now has six authored instrument designs with a dedicated long-strip
reflow. The runtime equipment-display choice can override the authored design;
phosphor remains configurable and telemetry remains required. Host CPU traces,
load needles and memory banks use real readings, explicit units and stale age.
The first GPU is device-labeled and never asserted to be the renderer GPU.

SaverSurface optionally binds plain `telemetryReadings`, `displayReadings` and
`telemetryFresh` inputs on trusted scenes. Sampling and per-output mode/buffer
truth stay host-owned. A scene declares `telemetryEmbedded` only with a complete
current picture and its real instrument plane. The mandatory host fallback stays
visible otherwise. No telemetry-off preference is introduced. The legacy
`telemetryMount` interface remains supported; no authentication or new service
object is passed through the presentation projection.

Neon places the live content on four registered glass corners under the same
camera as the painting. Readings follow its perspective, framing and physical
housing. Narrow outputs may letterbox to retain the whole instrument.
[ADR-0409](../adr/0409-retain-ready-scene-assets-and-prefetch-the-directed-successor.md)
defines two resident assets by scene/layout identity and the actual directed
successor. Returning or reordered cuts do not depend on catalogue parity. A late
decode cannot evict the retained complete picture to prefetch a third asset.
Export waits for the requested picture; visible playback may retain its last
camera and pose for two advancing host seconds before restoring the fallback.
Reduced motion does not wait on frozen time. The inactive scene receives frozen
motion inputs after brief texture warmup. Ambient motion follows continuous host
time while acting follows its exposure sheet, preserving selected-scene loops.
All motion freezes under reduced motion while real telemetry remains active.

SaverSurface requests the next window update after each host-clock advance
while effectively visible. This lets a held drawing keep time even when no
scene-graph property changes. The clock still advances only after presentation;
hidden saver surfaces do not drive the authentication window's frame loop.
Rigid base and foreground art stays intact; material motion requires its own
separations or masks rather than whole-picture deformation.

The choice ceiling is32 entries per option (twenty locations plus All scenes);
all other manifest/trust/transport bounds remain unchanged. The default-off Neon
installation gate remains in force. Original still art, engineering checks and
normal-speed animation acceptance are distinct evidence.

## Laptop delivery on 2026-10-19

Desktop `0.1.0_pre20261002-r33` pins source `011a523b7`; optional preview
`0.1.0_p20261019-r1` pins `c2d632256`. Both were built and signed by Portage
on qinda, verified with signatures required, then installed through the
existing binhost. Desktop owns no Neon scene files; preview owns only its
248 declarative assets. Installed readback matched all2407 desktop files,
four symlinks and248 preview files. The catalog name is **Neon Confluence · Preview**.

Open Settings → Screen saver, choose that entry and use Preview. Required
telemetry remains enabled in every quality mode; location and instrument
preferences are ordinary confirmed package options. The production launcher
accepts only installed saver identifiers. This delivery does not restart the
compositor or current session. New session code is adopted at the next login.

Native-power exclusivity remains OFF, preserving the current logind/manual
policy until the consumer-receipt and physical resume gates pass. No physical
suspend, hibernate, lid, authentication or scanout acceptance is implied. The
artwork remains predominantly limited animation, without owner or film-quality
acceptance. The six-hour deadline is a stop boundary, not a release criterion.
