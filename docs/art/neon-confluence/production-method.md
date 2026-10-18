# Native anime production method

## Rejected work and current candidate

The owner rejected the first flat vector study and the subsequent two-setting,
twenty-second painted edit. The latter had visibly unnatural trotting and a
corner telemetry widget. Mechanical foot-contact tests and smooth presentation
did not make that animation credible. Those runtime drawings and walk code are
removed from this candidate; commit `18f609463a115cfa8ebc83db5020dc450922c440`
preserves the rejected study. Its asset ledger is archived separately.

The current candidate has **twenty distinct locations, 34 cuts and 288 seconds**.
It is a native Qt Quick scene, not a movie player. Original generated raster
art supplies backgrounds, separations and drawings; local code supplies their
registration, exposures, staging, compositing, timing and physical live data.
This is still a production candidate. It is not accepted broadcast animation.

## Method and its limits

[Toei's production process](https://corp.toei-anim.co.jp/en/company/animation_production.html)
separates layouts, key animation, inbetweens, backgrounds, coloring and compositing.
[OpenToonz's exposure-sheet workflow](https://opentoonz.readthedocs.io/en/latest/working_in_xsheet.html)
separates the drawing from its exposure duration. The consequence here is to
judge a complete performance at ordinary speed before multiplying a mechanism.
Reading these references or generating a coherent still does not supply that
judgment or constitute animation training.

1. Stage an original location with a readable focal action, social context,
   coherent lighting and an actual piece of equipment that carries live data.
2. Separate only the parts that will move. Restore a clean background. Inspect
   alpha edges, occlusion and attachment landmarks against the original layout.
3. Draw distinct poses and breakdowns. Uniformly register crops and pins;
   examine consecutive cels for changing volume, costume or face drift.
4. Direct exposures, gaze, anticipation, action and settle. Use held body ink
   with a registered face region where appropriate. Never dissolve solid poses.
5. Layer the scene deliberately. Machine rotation belongs on a painted machine
   plane, traffic behind foreground railings, rain outside the room. Avoid a
   generic whole-picture distortion masquerading as character animation.
6. Review wide, medium and insert compositions, consecutive frames and normal
   playback. Reject seams, boiling anatomy, sliding support, motion without
   weight, arbitrary camera drift and unreadable or unrelated instruments.
7. Measure uncaptured native frame presentation separately. A PNG export is
   evidence about compositing, not performance or acting quality.

## Implemented performances

- Kitchen: six usable upper-body drawings, registered facial exposures and held
  torso, plus a separately registered cook's forearm/ladle. The last atlas column
  is clipped and unused. The arm is a small rigid hinge; its integration requires
  native visual review and does not constitute a fully drawn cooking action.
- Laundry: seven robot-cat poses with measured support pins, eye/ear/head/tail
  changes and a small grounded shadow. It does not walk.
- Pirate radio: twelve upper-body drawings for a chin-to-earcup listening action,
  including a drawn return. A genuine alpha desk/boom foreground fixes a rejected
  rectangular cut line. Two painted reels rotate on measured equipment planes.
- Control cab: four selected driver head drawings over a clean plate and an
  opaque collar/uniform foreground. Unused larger-turn atlas drawings require
  further breakdowns. The final instrument insert conceals the head reset.
- Skybridge: a restored city background and exact near-people/rail/terminal
  foreground separate the depth planes; an original painted transport traverses
  a bounded curved path behind the commuters. The people do not walk.
- Other locations: composed painted figures with restrained environmental
  activity. **Most figures remain held. Twenty layouts are not twenty completed
  animated performances.**

The art direction is darker and more explicitly mechanical/cyberpunk than the
rejected study, but consistency, performance richness and normal-speed visual
acceptance remain open. Small periodic breathing, water drift, scan light or
weather cannot by themselves satisfy the owner's request for anime animation.

## Telemetry in the world

The shared host owns real sampling, freshness, history and output descriptions.
A plain-value snapshot enters the scene; `WorldConsole.qml` emits it onto a
painted physical display through a four-corner homography. CPU, RAM, GPU/VRAM,
battery/power, network and disk readings retain real units and unknown/stale
states. Output name, physical mode/Hz/scale are distinct from render FPS, buffer
size and DPR. Fictional equipment labels never replace actual hardware values.

No new runtime off switch exists. The host restores its required fallback when
an embedded scene/instrument cannot render. Rain, scene choice, quality and ink
options must not hide telemetry. Portrait and ultrawide layouts may letterbox to
keep the physical instrument in view.

## Source, edit and verification

`city-scenes-v2.json` contains the twenty layout briefs and generation prompts.
`acting-prompts-v2.md` records the additional drawing/separation briefs and
selection limitations. `painted-assets.json` records dimensions and hashes for
all currently consumed raster sources; the old ledger is under `archive/`.

`city/scenes.json` owns asset registration and instrument geometry. The index
builder validates it and generates `SceneIndex.js` and manifest choices. Existing
`score.json` remains the director's edit: regeneration must preserve its camera
tracks and cuts. The native Studio supplies scrubbing, held-frame stepping,
reference comparison, onion skin and validated atomic score saving.

Only the current and next settings are instantiated. Future prefetch failure
cannot blank a ready current picture. Passive ambient time continues through a
single-setting edit; acting can reset behind a deliberate insert. Image decode
and uploads must still be measured through cuts on the target renderer.

This source is default-off for ordinary packaging. Older two-setting timing
reports do not qualify the new twenty-location candidate. Native screenshots,
focused tests, an uncaptured pacing report and independent artistic critiques
must name their exact source revision. Physical scanout, installed package
cutover and the broader desktop power/lock integration remain separate gates.
Music is optional and unimplemented; lock-screen audio must remain off.
