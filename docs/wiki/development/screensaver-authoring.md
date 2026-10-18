# Screensaver authoring and native animation

The [shared saver host](../architecture/screensaver-runtime.md) owns required
real telemetry, settings and timing. A packaged QML scene supplies artwork.
[ADR-0407](../adr/0407-author-native-animation-with-bounded-scores-and-painted-cels.md)
adds the passive `QindaQt.Animation 1.0` score/painted-cel types and a local
workbench. It does not introduce a video player or a video-service dependency.

## Produce and judge a shot

[Toei's production process](https://corp.toei-anim.co.jp/en/company/animation_production.html)
separates layout/key animation, inbetweens, backgrounds, coloring and compositing.
[OpenToonz's drawing workflow](https://opentoonz.readthedocs.io/en/latest/drawing_animation_levels.html)
uses onion skin and shift-and-trace to inspect consecutive drawings. The local
adaptation is to finish one staged cut before multiplying its mechanism across
settings: layout, consistent drawing assets, image registration, key poses,
exposures and breakdowns, compositing, frame inspection, normal-speed review.

The first vector/cutout preview was rejected. Its art is absent from runtime
source. The current twenty-second, six-cut market/bridge study uses coherent
character drawings, registered arms/props, blink/expression drawings, held walk
cels, steam and road/rail traffic. The painted maintenance terminal contains
required live metrics throughout. The requested sixteen-cut/five-setting work
remains unfinished. Studio capability and tests are not artistic acceptance.
Source direction, provenance and detailed production notes are under
`docs/art/neon-confluence/` in the repository.

## Workbench

Build the noninstalled developer tool through the configured source build:

```sh
cmake --build build/harmony --target qindaqt-saver-studio
build/harmony/src/screensaver_animation/qindaqt-saver-studio \
  --package "$PWD/data/screensavers/neon-confluence" \
  --reference "$PWD/docs/art/neon-confluence/keys/M02.png"
```

Space plays/pauses; arrow keys step one drawn frame. Select a cut and track,
scrub to the desired frame, edit a value/easing and set or delete its key. JSON
editing validates before replacing the current in-memory score. Saving uses an
atomic file with exact readback and refuses symlinks or an externally changed
source. Saving does not write desktop preferences or install a package.

Onion skin compares the adjacent two-frame exposures; reference comparison
superimposes the layout. Use them to find seams, inconsistent volumes, grip
errors and drift, then review at ordinary speed. The workbench may hide telemetry
for art inspection; the installed runtime does not gain a telemetry-off option.

An offline frame review can use a software renderer without displaying a window:

```sh
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  build/harmony/src/screensaver_animation/qindaqt-saver-studio \
  --package "$PWD/data/screensavers/neon-confluence" \
  --filmstrip "$PWD/build/harmony/market-review" \
  --frames 0,24,48,56,57,58,59,60,72,96,120,143
```

The output must be a new directory. At most 48 native item grabs and a JSON index
are exported. These are review frames, not a video or timing benchmark. Software
captures cannot verify the GPU head deformation or feathered facial composite.
Use a private virtual compositor for native graphics qualification, following
the isolation rules in the [testing harness](testing-harness.md).

`--guides` includes native contact/staging guides in offline review; Neon hides
the foreground instrument there so the track can be registered. The installed
saver has no guide/telemetry-off setting. Malformed
scores and nested scene/QML failures exit unsuccessfully without exporting a
successful review frame. Never accept a blank export merely because Studio's
outer window loaded.

A scene may expose read-only `assetsReady` and diagnostic `assetStatus` properties
for the workbench. Neon aggregates its actual painted images/levels through
this boundary. Export waits at most ten seconds per frame for readiness, then
fails; interruption also fails. Older scenes without this projection retain
Loader-ready behavior and cannot claim decode-readiness qualification. A fixed
delay alone is insufficient for a direct cut into an asynchronously decoded
background. The runtime gains no timer or capture/readback dependency.

Produce construction references separately from finished artwork:

```sh
python 3 tools/animation-pose-guide.py --output build/harmony/walk-guides --render
```

The output directory must be new. SVG construction poses and JSON registration
pins require only Python; `--render` uses the installed `rsvg-convert`. Alternate
eight-entry `--phases` lists support key/breakdown sheets. No painted image is
edited by this tool. Follow the Portage-only installation policy for tools.

`--play --quit-after 20000 --report <new-file>` collects native frame-swap
intervals after 750ms warmup. Do not combine performance qualification with
screenshots, filmstrip export, compilation or unrelated load. Frame swaps are
not physical scanout latency. A scene must meet both its artistic and pacing
gates; average FPS alone cannot establish smoothness.

## Score contract

Schema 1 documents are at most 256KiB, with 1–64 contiguous cuts, total duration
at most 600 s, 12/24/30/60 drawn cadence, at most 128 tracks per cut and 8192 keys
per document. Each cut has a unique id, scene id, readable name, duration 0.25–90 s
and tracks. A track contains `clock` (`cel` or `continuous`) and ordered keys
`[localSeconds,value,outgoingEasing]`. Easing is `hold`, `linear`, `smooth`, `in`
or `out`. Missing endpoints hold the nearest drawing/value. Duplicate times,
nonfinite values, unsupported clocks/easing and out-of-range times are refused.

The evaluator takes host time and an optional setting filter. Cuts meet exactly
at their boundary; looping never inserts an empty frame. Cel tracks quantize
local time; continuous camera tracks retain it. The evaluator has no independent
animation loop or source of system readings. Generic saver options remain in the
root-trusted manifest and confirmed Settings 1 store.

## Painted drawing levels

`PaintedLevel` is a passive QML type with 1–64 resident crops, a drawing selector,
per-cel source/crop/pin metadata and readiness/error projections. `CelData.js`
records the current cast registration. Keep the whole drawing uniformly scaled;
normalizing each cel's bounds destroys its weight change. Hold the registered
root with the cel so a supporting foot stays planted. Camera tracks may remain
continuous. Dissolving translucent vapor is supported; do not dissolve solid
character poses or substitute it for missing breakdown drawings.

The scene exposes cycle/market/bridge selection, rain/clear atmosphere and
busy/quiet city activity. Required telemetry remains visible for each option,
including reduced-motion freeze. These settings qualify actual implemented
behavior, not the unfinished three other directed settings.

## Verification

```sh
ctest --test-dir build/harmony --output-on-failure \
  -R '^qindaqt\.(animation-.*|saver-runtime)$'
```

Score fixtures cover malformed replacement retention, exact cuts/looping,
setting filtering and independent drawn/camera cadence. Motion fixtures cover
fixed bone lengths, unreachable targets and planted stance. The painted-shot
fixture samples every authored frame for finite reachable contacts and QML
warnings, checks held-walk support/loop boundaries and exercises scene options.
Camera coverage includes 16:9, ultrawide and portrait bounds without exposed
canvas edges. A subprocess regression refuses malformed scores and failed nested
QML scenes, waits for delayed artwork and refuses an interrupted pending export.
These are guards against defects, not evidence that the scene looks
like finished anime. No native sleep/lock/session transition is needed to author
or inspect a saver.
