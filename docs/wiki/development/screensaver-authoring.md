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

The owner rejected both the first vector study and the later twenty-second,
two-setting painted study. In particular, the walk read as unnatural trotting,
and a corner instrument did not satisfy telemetry integrated into the setting.
Neither is an accepted animation reference.

The current production candidate has twenty distinct painted locations and a
35-shot,283-second native edit. Some performances use registered held cels;
many figures remain held. It is unfinished animation. The ordinary desktop
excludes it; the explicitly optional preview companion supplies it for review. Tests and still images do
not establish broadcast quality. [ADR-0408](../adr/0408-place-live-saver-instruments-in-directed-world-scenes.md)
records its scene-bound instrumentation and asset-pool contracts. Direction,
provenance and candid production status live under `docs/art/neon-confluence/`.

## Workbench

### Mannequin references and reusable cast

The owner-directed local mannequin tool supplies three synchronized cameras,
scrubbing, counter/terminal/walk blocking and projected pose exports:

```sh
python3 tools/neon-motion-reference.py --action walk --illustration
python3 tools/neon-motion-reference.py --check
python3 tools/neon-motion-reference.py --action walk --export build/harmony/new-walk-reference
```

`--export` requires a new directory and writes193 poses plus24 SVG guides.
`--snapshot <new.png> --at 3.3` exports the three-camera reference.
Qt Quick3D and the `qml` runner come from Portage. Only the three-quarter walk
currently has illustrated parts; the other actions/cameras remain mannequins.
They do not establish finished character animation.

The package's `city/cast/rig.json` contains part sources, atlas crops, two
registration landmarks, joint endpoints and widths. `walk.json` holds baked
world-space poses and root advance. Both have bounded validators. Edit those
or the SVG parts, then run:

```sh
python3 tools/build-neon-vector-cast.py
python3 tools/build-neon-scene-index.py
build/harmony/src/screensaver_animation/qindaqt-saver-studio \
  --package "$PWD/data/screensavers/neon-confluence" \
  --score walk-study.json --preview-only --play
```

The default `painted` material uses the immutable generated atlas with native
crop/transform controls. `vector-cache` uses regenerated512px PNG caches of the
editable SVGs. This avoids costly runtime contour rendering and first-entry
framebuffer creation. Generated QML shape files are standalone authoring
references, not the playback path. A new4×4 sheet can be converted with
`tools/trace-animation-parts.py --source sheet.png --output <new-directory>`;
Portage Pillow/NumPy/Potrace provide that optional conversion. No image, video
or model service is required during playback.

The owner rejected this figure's style, scale and scene-camera match. It is now
isolated in the `walk-reference` layout, reached only by `walk-study.json`, and
absent from the main laundry edit. It remains a rough, unmatched reference.
[ADR-0416](../adr/0416-use-mannequin-blocking-for-reusable-screen-art.md) records
the passive renderer, source format, cache choice and measured limitations.

### People and environment inspection

The main20 settings now separate their physical people from the environment.
`city/scenes.json` supplies `people` entries with a unique name, unchanged PNG
source, closed SVG silhouette and composition depth. They use the source's exact
canvas coordinates and scale. Each mask owns its Image provider under its Shape; Qt's URL cache shares
immutable source data. Never borrow a provider from a replaceable Repeater;
cached immutable image data avoids per-mask decoding. `foregroundMask` can remove
the driver from cab equipment, and `foregroundSubject: "person"` places a held
object with its owner during inspection. Existing drawn levels use `subject`
(`person`, `animal` or `prop`). Portraits, ads, statues and inert spare parts are
props, distinct from physical people.

The Studio selector shows **Composite**, **Environment** or **People**. Preview
restores the composite. A local24-view review includes every setting and kitchen
variation:

```sh
build/harmony/src/screensaver_animation/qindaqt-saver-studio \
  --package "$PWD/data/screensavers/neon-confluence" \
  --score people-study.json --inspect-layers environment
```

Use `--inspect-layers people` to inspect edges. Combine the option with a new
`--filmstrip` directory and `--frames` for native offline captures. This is an
authoring facility; the installed saver retains its mandatory scene telemetry.

An optional read-only local edge suggestion uses the original art:

```sh
python3 tools/refine-neon-people.py --scene 07-laundry-alley \
  --person seated-cyborg --margin 6
```

Existing Portage Qt6/OpenCV development packages and `g++` are required. The
helper compiles into ignored `build/neon-people-masks`, writes no source image
or catalogue, and prints suggested SVG metadata. `--margin 0` traces the authored
seed directly. Original seed paths are retained in `city/people/outline-seeds.json`.
Review a proposed path in the native renderer before replacing a catalogue path
and regenerating the index. The metadata validator refuses independent scaling,
duplicate names, malformed/unbounded paths and a person source reused as its
environment. Clean/foreground rasters permit at most1px rounding; people sources
must retain the original canvas exactly.

Separation does not finish the drawing or performance. Some masks contain visible
occluding scenery/prop fragments; refine them and add hidden underlap art before
moving limbs. Most people still hold. `peopleReview: "separated"` records the
environment-isolation check, not animated/artistic acceptance. The new camera
must be matched to real scene landmarks and floor levels before new3D-driven
motion enters the main edit. [ADR-0417](../adr/0417-separate-people-from-scene-environments.md)
records this boundary. Exact prompts and source hashes are retained under
`docs/art/neon-confluence/people-separation-20261019.json`.

### Painted and cutout workbench

A separate six-second layered study is available with the same native tool:

```sh
build/harmony/src/screensaver_animation/qindaqt-saver-studio \
  --package "$PWD/data/screensavers/neon-confluence" \
  --score acknowledgement.json --preview-only --play
```

It keeps one canonical Nao drawing and a fixed camera. Joint masks reuse that
texture; eyes/mouth remain children of the head, and the wrist follows the elbow.
Existing score tracks direct the small movements and facial exposure sheets
choose registered crops. A painted underlap prevents a crack at the neck.
The study remains separate from the main edit and remains unfinished art.
See [ADR-0414](../adr/0414-reuse-painted-parts-with-parented-joints-and-facial-exposures.md)
for the bounded source format. Edit these masks/pivots/patches in
`city/scenes.json` and run `python3 tools/build-neon-scene-index.py`; the existing
track editor supplies timing. No separate rig editor or image regeneration is
needed for each frame. Native GPU inspection must check seams and normal-speed
acting; software geometry tests do not qualify texture-fill appearance.

For a small soft attachment bend, a level can instead supply `deformation` with
a registered pin-space pivot, X/Y transition intervals, and a `channels.bend`
score track. An optional X replacement interval retains the canonical drawing
outside the changing hand. This keeps the cuff's ink stable while exposing a
finger-release drawing; its crop/scale registration cannot move the elbow.
Angles are limited to±10 degrees. Software uses ordinary cels and reduced motion
disables bending. These fields are authored in `city/scenes.json`; the existing
track editor supplies their timing. See
[ADR-0415](../adr/0415-bend-registered-limbs-with-canonical-attachment-art.md).

Build the noninstalled developer tool through the configured source build:

```sh
cmake --build build/harmony --target qindaqt-saver-studio
build/harmony/src/screensaver_animation/qindaqt-saver-studio \
  --package "$PWD/data/screensavers/neon-confluence" \
  --production
```

Space plays/pauses; arrow keys step one drawn frame. Select a cut and track,
scrub to the desired frame, edit a value/easing and set or delete its key. JSON
editing validates before replacing the current in-memory score. Saving uses an
atomic file with exact readback and refuses symlinks or an externally changed
source. Saving does not write desktop preferences or install a package.

The **Drawings** panel (`--production`) edits the selected view's exposure sheet,
per-drawing pin/uniform scale, world placement, front/behind separation and glass
corners. Choose a thumbnail, expose it at a24fps frame, then inspect holds and
contacts. Clicking a registration landmark edits its pin; comparison aligns the
previous drawing using its own authored pin and scale. **Use cut time** returns
from a frozen exposure preview to the directed score. Hidden drawing panels do
not load their thumbnails. See
[ADR-0410](../adr/0410-edit-drawing-exposures-and-registration-in-the-local-workbench.md).

**Motion** binds a level's X/Y, degree rotation or uniform scale multiplier to
score track names and sets its base orientation. The score track selector is
editable, with explicit cel/continuous timing for new or deliberately retimed
tracks. Type a name, set a key, then bind it to the level; binding alone creates
no key. Frozen exposure inspection queries the current cut's continuous monotone
`scene.seconds` track so its drawing and spatial pose share one time. An outside
or ambiguous frame is reported; use the registration pane or return to cut time.
See [ADR-0413](../adr/0413-direct-registered-limb-motion-and-coherent-exposure-inspection.md).

For a measured registration suggestion, select a stable joint/costume patch:

```sh
python3 tools/register-animation-drawing.py \
  --reference data/screensavers/neon-confluence/city/kitchen/human-contact-layer.png \
  --drawing data/screensavers/neon-confluence/city/kitchen/human-contact-grip.png \
  --region 1330,275,275,220 --pin 1350,325
```

This optional offline helper requires Portage-provided Pillow/NumPy, bounds its
search to64px and10% scale, and emits metadata/error/limit indicators only.
`--drawing-crop x,y,w,h --initial-scale 2` measures a half-resolution atlas cell.
Source PNGs are never edited. Exclude moving fingers/cloth from the patch;
inspect the proposed registration at contact and normal speed before using it.

**Validate and save artwork** validates the in-memory catalogue with the fixed
repository generator before atomically replacing each of its four known files.
It refuses an externally changed source and fences edits during validation.
An interrupted multi-file save may require retry or regeneration; it is not a
transaction across all four files. Score changes are saved before artwork.
PNG bytes remain unchanged. The tool acts on an explicitly chosen trusted local
package and supplies no runtime process or new installed dependency.
Symlinked source directories/files are refused before writing.

**Preview** enters a clean full-screen view and begins after artwork readiness;
F11 toggles the clean view, Escape returns to editing and Space pauses. Telemetry
is enabled while guides/onions/reference overlays are removed. For a native
full-HD QA view use `--preview-only --play`. Held drawings explicitly request
their next presentation even with no changing editor time label. A timed play
that never becomes ready fails. See
[ADR-0412](../adr/0412-review-native-animation-with-a-clean-readiness-gated-preview.md).

Onion skin compares the adjacent two-frame exposures; reference comparison
superimposes the layout. Use them to find seams, inconsistent volumes, grip
errors and drift, then review at ordinary speed. The workbench may hide telemetry
for art inspection; the installed runtime does not gain a telemetry-off option.

An offline frame review can use a software renderer without displaying a window:

```sh
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software \
  build/harmony/src/screensaver_animation/qindaqt-saver-studio \
  --package "$PWD/data/screensavers/neon-confluence" \
  --filmstrip "$PWD/build/harmony/city-review" \
  --frames 0,24,48,56,57,58,59,60,72,96,120,143
```

The output must be a new directory. At most 48 native item grabs and a JSON index
are exported. These are review frames, not a video or timing benchmark. Software
captures cannot verify GPU plate effects or the registered facial composite.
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
Export rechecks readiness after settling and records each cut's requested/shown
asset diagnostics; do not trust a correct frame number paired with an old view.

`tools/animation-pose-guide.py` remains an offline construction experiment.
Its old walk is rejected; do not treat mechanically planted guide points as
proof of natural locomotion or reuse its exposure timing without visual review.
Follow the Portage-only installation policy for additional tools.

`--preview-only --play --quit-after 20000 --report <new-file>` collects native
frame-swap intervals after750ms of actual ready playback. Collection occurs only
with a requested report, stops on pause and bounds samples/detailed stalls.
Overlapping≤60s runs can cover the whole283s edit. Do not combine qualification with
screenshots, filmstrip export, compilation or unrelated load. Frame swaps are
not physical scanout latency. A scene must meet both its artistic and pacing
gates; average FPS alone cannot establish smoothness.

## Score contract

Schema 1 documents are at most 256KiB, with 1–64 contiguous cuts, total duration
at most 600 s, 12/24/30/60 drawn cadence, at most 128 tracks per cut and 8192 keys
per document. Each cut has a unique id, scene id, readable name, duration 0.25–90 s
and tracks, plus an optional `layout` identifier for a separately drawn view.
A track contains `clock` (`cel` or `continuous`) and ordered keys
`[localSeconds,value,outgoingEasing]`. Easing is `hold`, `linear`, `smooth`, `in`
or `out`. Missing endpoints hold the nearest drawing/value. Duplicate times,
nonfinite values, unsupported clocks/easing and out-of-range times are refused.

The evaluator takes host time and an optional setting filter. Cuts meet exactly
at their boundary; looping never inserts an empty frame. Cel tracks quantize
local time; continuous camera tracks retain it. The evaluator has no independent
animation loop or source of system readings. Generic saver options remain in the
root-trusted manifest and confirmed Settings 1 store.

`poseAtTrackValue(name,value)` is a nonmutating current-cut query for coherent
inspection. Its reference clock must be continuous and strictly monotone with
no held intervals; outside, missing, ambiguous or nonfinite inputs return an
empty map. All returned channels share the solved local time and preserve their
own cel/continuous sampling. No playhead change or signal is emitted.

`upcomingShot` identifies the first following cut with a different scene/layout
asset, wrapping within the current setting filter; it is empty for one-asset
sequences. The generated index validates layout references and keys assets by
scene/layout identity. `SceneResidency` retains a complete picture until its
replacement is ready and then prefetches this actual successor, with exact-key
late-completion fences. See
[ADR-0409](../adr/0409-retain-ready-scene-assets-and-prefetch-the-directed-successor.md).

## Painted drawing levels

`PaintedLevel` is a passive QML type with 1–64 resident crops, a drawing
selector, per-cel source/crop/pin/uniform-scale metadata and readiness/error projections.
`city/scenes.json` records the current drawing registration. Keep drawings
uniformly scaled. A GPU `animatedRegion` may replace a registered face while
holding the original torso; all region drawings must share crop dimensions and
pins and scale. Incompatible registration fails readiness instead of stretching a face.
Solid characters use held drawings, never translucent pose dissolves.

`city/WorldShot.qml` composes clean backgrounds, registered performers, opaque
foreground separations, painted machine parts, weather and physical instruments.
An optional `performances` array contains at most eight independent drawing
levels; `layer: front` places a level in front of the foreground separation.
The default/`behind` layer stays behind it. Keep only drawings actually exposed
by that view's cuts in each level; repeated backgrounds are not new locations.
These are passive functions of the host clock. Rigid base/foreground art is not
warped to imitate breathing or water. Secondary material motion needs its own
separation or matte and cannot substitute for acting drawings. Every motion must
still be judged at normal speed. Layouts may declare their actual canvas size;
the index checks image dimensions, crops, pins and instrument bounds.

Each level may declare static `rotation` and an optional `channels` mapping for
`x`, `y`, `rotation`, `scale`. X/Y offset its registered world anchor, rotation
adds degrees, and scale multiplies placement uniformly. Missing values use
0/0/0/1; reduced motion holds static placement. Keep actual shape changes in
drawn cels. Separate a rigid prop from moving hands so contact and prop scale
can be judged independently. Retained pictures also retain their spatial pose.

`ProjectedSurface` maps ordinary Quick content onto a finite four-corner plane.
The scene accepts host-owned `telemetryReadings`, `displayReadings` and
`telemetryFresh` values and declares `telemetryEmbedded` only when its current
picture/instrument is ready. The host retains its required fallback otherwise.
Physical display mode and the actual render buffer are different readings.

The current scene has All scenes/individual-place selection, rain, city activity,
instrument design/ink and quality options. Six designs share real host readings;
long narrow housings reflow into a readable strip. CPU traces are host history,
needles are real load percentages and unknown needles hide. Age comes from the
host, not a decorative timer. Physical mode/scale remain distinct from render
buffer/DPR/rate. Telemetry has no runtime off option. Automatic quality follows
the current power profile/source; manual quiet/balanced/smooth remain available.
`tools/build-neon-scene-index.py` validates metadata and derives the QML index and
manifest. It preserves the existing Studio-directed score; `--check` refuses
stale derived files without writing. Adding a place requires an original layout,
a physical blank display, measured instrument corners, metadata, editorial
choices and visual review. Copying a camera crop does not create a new setting.

## Verification

```sh
ctest --test-dir build/harmony --output-on-failure \
  -R '^qindaqt\.(system-telemetry|animation-.*|saver-(runtime|frame-presentation|frame-cadence))$'
```

Score fixtures cover malformed replacement retention, exact cuts/looping,
setting filtering and independent drawn/camera cadence. Scene fixtures cover
twenty distinct places, projected corners, region registration failure,
current-picture versus future-prefetch readiness, options and required system /
display snapshots. Camera checks cover 16:9, ultrawide and portrait surfaces.
Host fixtures verify the snapshot boundary, fallback restoration and continued
visible presentation through a truly static drawing, then no hidden redraw loop.
Export regressions refuse malformed scores, failed nested scenes and interrupted
or incomplete artwork loads. These checks guard implementation contracts; they
cannot establish finished acting. No real sleep, lock or session transition is
needed to author or inspect a saver.

Run `python3 tests/screensaver_animation/test_drawing_registration.py -v` for
the optional numerical registration helper. Frozen native full-HD pacing at
source384516854 is preserved in
`docs/art/neon-confluence/native-pacing-20261018.json` in the source repository:
21104 intervals over overlapping whole-edit runs, three over50ms, max69.736ms;
the two focused repeats had none over50ms. No repeatable cause is established.
Those results do not qualify subsequent changes or establish finished acting.

The kitchen `response` layout uses one stable torso underlap, four registered
head drawings and six mechanical-arm drawings through the existing substitution renderer.
Six flesh-arm drawings lower the far hand onto the lap; the canonical torso
occludes the far sleeve while a registered hand crop stays above the lap. A
canonical foreground collar occludes the moving neck base. The bowl and both
receiving hands share a short weight dip after the cook releases support.
The main attention cut consumes it before the supported bowl handover.
`response.json` is a six-second authoring study. Source prompts/hashes are in
`docs/art/neon-confluence/replacement-drawings-20261019.json`. These are candidate
performances; a generated atlas or native export does not establish artistic
acceptance.

The rooftop mechanic reuses the original scene registration: one masked body
underlap, six head drawings and six tool-arm drawings. The tool contact stays
fixed during short ratchet strokes; the worker pauses to look across the city
and returns to the repair. `rooftop-study.json` isolates that performance.
Hour-one critique reports and prompts/hashes are preserved with
`docs/art/neon-confluence/hour1-drawings-20261019.json`. These still-reviewed
performances remain candidates; most other locations still have held acting.

For offline GPU inspection while the desktop is locked, set
`QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=rhi QSG_RHI_BACKEND=opengl` on the
Studio filmstrip command. The software backend cannot qualify texture-filled
people masks. These captures provide visual evidence, not display pacing.

Clinic, flood pumps, laundry, workshop, corporate lift, arcade, harbor, shrine,
checkpoint and server vault now have independent registered head/expression
levels. Their matching `*-study.json` files isolate the12s source performances.
Body selections preserve the original scene coordinates; foreground shoulders,
hands and collars occlude the replacement where authored. Prompts and hashes:
`docs/art/neon-confluence/hour2-drawings-20261019.json`. These are limited acting
candidates, not full-body animation acceptance. Optional `waterMotion` rectangles
select inspected open water for the existing passive LivingPlate shader; legacy
`water` bounds are deliberately ignored because they include rigid machinery.

Skybridge, tram, platform, archive, garden and canal now add registered head
and expression levels. Nineteen locations retain character substitutions,
including the existing radio/cab performances; archive holds its bowed reading
pose after the hourly critique found an abrupt head-pitch jump. This is mostly
limited head acting, not20 full-body performances. A small six-vehicle alpha atlas supplies
three outdoor air lanes through the existing travelling-prop renderer. The
workshop uses its original foreground collar to hide the moving neck boundary,
and its upright glance returns within1.5s. The tram retains the original left
coat underlap. Prompts/hashes and remaining picture defects are recorded in
`docs/art/neon-confluence/hour3-drawings-20261019.json`.

The radio view now retains the original painted body, headphones and supporting
hand through a source-coordinate mask. Only a70x115 eye/mouth patch changes
for brief listening blinks; the mismatched flat whole-body performance is
removed from the main edit. One compatible tape reel and required instruments
continue moving. See `docs/art/neon-confluence/radio-restoration-20261019.json`.
Other long upward glances now use the short glance-and-return exposure pattern.
Archive now holds cel0 after both hourly critics rejected the abrupt head pitch;
`docs/art/neon-confluence/archive-held-20261019.json` records that fallback.
The package is explicitly named **Neon Confluence · Preview**;20 settings and
limited head/facial motion do not establish the requested film-quality acting.

Frozen source011a523b7 completed a native1920x1080 hardware OpenGL rotation
in six overlapping roughly60s segments spanning all283s and the loop:
21880 frame intervals in total, four over50ms, max61.01ms.
Focused cut repeats at120/248/278s had none over50ms, maxima44.14/39.59/40.39ms.
The locked-desktop offscreen run is presentation evidence, not physical scanout
or normal-speed artistic acceptance, and precedes the radio/timing correction.
See `docs/art/neon-confluence/full-rotation-pacing-20261019.json`.
