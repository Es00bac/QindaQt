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
`reducedMotion`. It owns its artwork/motion only. The common surface renders the
required HUD above it; authentication remains outside the scene. A scene failure
leaves the plain native lock background and usable password UI.

The fixed runner is `qindaqt-screensaver --saver <id> --screensaver`. It creates
one ordinary fullscreen window per output and dismisses on input. It is visual
decoration, never a security lock. The compositor-owned native greeter hosts
lock-capable scenes on its ext-session-lock surfaces instead. It accepts no
CLI scene/import-root override. The noninstalled private saver fixture has
explicit package-root/screenshot/duration switches solely for isolated QA.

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
GPU load/memory/temperature, system battery, default-route network rates and
physical-disk rates are real readings where available. Missing readings display
an em dash. A sample older than three seconds is visibly stale. The first rate needs two samples; counter resets, device changes
and suspend gaps invalidate deltas. A controller battery cannot substitute for
the laptop battery. The model performs no external network requests or process
inventory. See the public headers for threading/lifetime contracts.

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

Tidal Observatory uses bounded Quick geometry. Neon Confluence's five original
city keys define its setting and theme. Its earlier camera/weather and primitive vector treatments did not meet animation acceptance. The current painted market production study is **not the finished sequence**. Directed cuts, acting, convincing
character/environment movement, stable visual continuity and smooth playback
are explicit requirements. The detailed shot plan and original key prompts are
in `docs/art/neon-confluence/direction.md` and
`docs/art/neon-confluence-prompts.md` in the source tree. The keys are 1672×941 still
images, not 4K or animated footage. Optional music is not an acceptance dependency.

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
study is excluded from ordinary installs; the explicit developer-only
`QINDAQT_INSTALL_NEON_STUDY` switch defaults off. Original city wallpaper assets
and the usable theme are independent of the still-open animation acceptance.

## Native animation authoring

[Screensaver authoring](../development/screensaver-authoring.md) and
[ADR-0407](../adr/0407-author-native-animation-with-bounded-scores-and-painted-cels.md)
define the passive bounded score, preloaded drawing levels, painted cels and
local workbench. The current Neon production study has six directed cuts over
twenty seconds of market/bridge animation, not sixteen completed cuts. Scene,
weather and traffic selections drive actual scene behavior. The native scene
can expose a `telemetryMount` Quick item for a drawn instrument housing; the
shared host still owns the mandatory telemetry panel, data/freshness and
compact/full policy. Embedded font scaling preserves readability under scene
transforms. Other scenes retain the ordinary host panel. No authentication/input
authority enters scene code. The Neon default-off installation/quality gate
remains in force.
