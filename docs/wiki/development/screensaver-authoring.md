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
source. A six-second painted market study now uses coherent contiguous character
drawings, separately registered arms/props, blink/expression drawings and a
painted maintenance terminal for live metrics. The rest of the sixteen-cut
sequence remains unfinished. Studio capability and tests are not artistic
acceptance. Source direction, generation provenance and detailed production notes
are under `docs/art/neon-confluence/` in the repository.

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

The output must be a new directory. At most48 native item grabs and a JSON index
are exported. These are review frames, not a video or timing benchmark. Software
captures cannot verify the GPU head deformation or feathered facial composite.
Use a private virtual compositor for native graphics qualification, following
the isolation rules in the [testing harness](testing-harness.md).

`--play --quit-after 20000 --report <new-file>` collects native frame-swap
intervals after750ms warmup. Do not combine performance qualification with
screenshots, filmstrip export, compilation or unrelated load. Frame swaps are
not physical scanout latency. A scene must meet both its artistic and pacing
gates; average FPS alone cannot establish smoothness.

## Score contract

Schema1 documents are at most256KiB, with1–64 contiguous cuts, total duration
at most600s, 12/24/30/60 drawn cadence, at most128 tracks per cut and8192 keys
per document. Each cut has a unique id, scene id, readable name, duration0.25–90s
and tracks. A track contains `clock` (`cel` or `continuous`) and ordered keys
`[localSeconds,value,outgoingEasing]`. Easing is `hold`, `linear`, `smooth`, `in`
or `out`. Missing endpoints hold the nearest drawing/value. Duplicate times,
nonfinite values, unsupported clocks/easing and out-of-range times are refused.

The evaluator takes host time and an optional setting filter. Cuts meet exactly
at their boundary; looping never inserts an empty frame. Cel tracks quantize
local time; continuous camera tracks retain it. The evaluator has no independent
animation loop or source of system readings. Generic saver options remain in the
root-trusted manifest and confirmed Settings1 store.

## Verification

```sh
ctest --test-dir build/harmony --output-on-failure \
  -R '^qindaqt\.(animation-.*|saver-runtime)$'
```

Score fixtures cover malformed replacement retention, exact cuts/looping,
setting filtering and independent drawn/camera cadence. Motion fixtures cover
fixed bone lengths, unreachable targets and planted stance. The painted-shot
fixture samples every authored frame for finite reachable contacts and QML
warnings. These are guards against defects, not evidence that the scene looks
like finished anime. No native sleep/lock/session transition is needed to author
or inspect a saver.
