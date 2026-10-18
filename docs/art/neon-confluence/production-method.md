# Native anime production method

The owner rejected the first vector/cutout preview as drastically below the
requested quality. Its drawing and staging are rejected. The reusable score and
workbench do not establish animation quality. The saver remains excluded from
ordinary packaging until the animation passes normal-speed visual review.

## Source study

[Toei Animation's production process](https://corp.toei-anim.co.jp/en/company/animation_production.html)
separates layout/key animation, inbetweens, background, color and compositing.
The consequence here is to resolve the picture and acting in a single cut before
scaling a mechanism across the sequence. Generated still art is a drawing asset,
never evidence that the animation works.

[OpenToonz's drawing workflow](https://opentoonz.readthedocs.io/en/latest/drawing_animation_levels.html)
uses onion skin and shift-and-trace to compare and register successive drawings.
Its [exposure-sheet workflow](https://opentoonz.readthedocs.io/en/latest/working_in_xsheet.html)
distinguishes a drawing from how long it is exposed. Our native score needs that
same distinction: held drawings and timed key poses are deliberate; a display
refresh setting must not alter acting. These are production references, not
claims of affiliation or that a tool can replace drawing judgment.

OpenToonz's [movement workflow](https://opentoonz.readthedocs.io/en/latest/creating_movements.html)
separates object/camera transforms, registration hooks and interpolation. Our
adaptation keeps the camera continuous while drawings and their root pins hold
together. [Blender Studio's animation-testing guidance](https://studio.blender.org/tools/pipeline-overview/asset-creation/animation-testing)
emphasizes consistent character models, expressions and reference poses. We use
explicit pose guides to make the intended limb arrangement inspectable before
asking for finished drawing assets; this is not a claim to have taken a course.

## Process suited to this implementation

1. **Layout**: a fixed camera, line of action, lighting and clean background plate.
   M02 preserves the painted market reference, removing baked foreground people.
2. **Model and drawing assets**: illustrated faces, blink drawings, torso, cloth,
   arms/hands and props preserve the character's design. Inspect every separation;
   Nao's first torso still had an arm attached and required correction.
3. **Registration**: record crop rectangles and attachment points in image pixels.
   Compare the assembled pose against the layout before animating. Uniformly
   register a part using two landmarks; do not stretch its width and height
   independently. Elbow and shoulder landmarks belong to the drawing.
4. **Key acting**: write anticipation, reach, support, transfer, release and settle
   on the six-second exposure sheet. Keep the bowl's weight supported. Eyes lead
   attention, then head; a blink is an exposed drawing sequence, not squeezed eyes.
5. **Breakdowns**: work through the arm arc and contacts at the drawn cadence.
   Fixed lengths and reachable targets are mechanical guards, not artistic approval.
   Add corrective drawings when a pose changes perspective or a hand/cloth shape.
6. **Compositing**: retain the painted lighting, depth and surface texture. Separate
   close steam, distant transit, environmental light and foreground occlusion.
   The required live Linux/display readings belong in designed physical equipment;
   scene labels are fictional but hardware readings are never invented.
7. **Review offline first**: inspect reference overlay, isolated joints, consecutive
   frames, cut boundaries and normal-speed playback. No live desktop preview until
   the shot is visually credible. Reject exposed seams, extra limbs, boiled faces,
   broken grip, hovering feet, paper-like movement or a style mismatch.
8. **Performance**: predecode resident drawings; never open or edit images per frame.
   The native host owns one clock. Measure normal playback separately from PNG
   capture. The previous captured timing run had a 647ms screenshot stall; an
   uncaptured 20 s native workbench run had 1183 intervals, p 95 17.75ms, max 19.67ms,
   no intervals over 50ms. That measured the earlier mechanism, not this new art or
   physical scanout, and is not a quality or final-performance approval.

## Current assets and status

- `keys/M02.png`: original layout/style reference.
- `backgrounds/M02-clean.png`: clean painted background, source image retained.
- `cast/nao-parts-v 1.png`: first drawing atlas, torso separation rejected.
- `cast/vendor-parts-v 1.png`: vendor drawing atlas; manual crop/registration needed.
- Runtime `painted/nao-cels.png`: corrected torso and isolated arm/prop pieces. Coherent `nao-bust.png` and `vendor-bust.png` replace provisional separately joined heads/torso. Native blink/acting samples only their facial regions.
- Runtime `market-acting.json`: the contact/expression acting level, shared
  across medium, hand insert and response cameras without restarting motion.
- Runtime `score.json`: a twenty-second, six-cut market/bridge production edit.
  The 118 s direction remains a plan, not sixteen finished animated cuts.

## Current production edit

The medium market shot runs 0–2 s; the hand insert continues the same action at
2–3.75 s; the acknowledgment returns to the two-shot at 3.75–6.5 s. The bridge wide
runs 6.5–12.5 s, the canal/city view 12.5–16.5 s, and a market/environment cut provides
a different view before the loop returns at 20 s. Every cut has an explicit
framing/focus point. Cutting away hides the acting reset rather than reversing
the bowl handover. Market-only and bridge-only selections retain editorial cuts.

`tools/animation-pose-guide.py` writes eight registered SVG construction poses
and JSON pins, optionally rendering through the installed librsvg CLI. It is an
offline drawing guide, not finished art. The first unguided sheet repeated a
leading-leg pose and was rejected. The guided Ren sheet has contact/down/passing/
up drawings and opposite support. The woman commuter interleaves key drawings
with a separate breakdown sheet. Synthetic-worker rows contain duplicated-arm
defects and are deliberately **not consumed** by the scene.

The reusable native `PaintedLevel` preloads up to 64 image crops, exposes a held
drawing and uses artist-registered pins. The registered pelvis preserves the
drawn down/up pose; the planted foot and root hold together. Large new poses
come from drawings, not the small head mesh. Translucent steam alone may
dissolve between drawings. Solid actors never crossfade or frame-interpolate.
Train/cars occupy separate rail/road planes. Exact painted near-rail crops
occlude traffic; two bounded rain planes have distinct depths. All are passive
functions of the host clock. No runtime image editing or independent timer.

Direct-cut review exposed a fixed-delay export race that could omit a background.
The scene now declares aggregate asset readiness, and offline export waits or
fails rather than accepting a blank picture. Empty optional facial drawings
explicitly fall back to the original base image. Camera focus is bounded for
wide, ultrawide and portrait surfaces. Native guide overlays registered the
city train to its upper rail; straight road trajectories are used only in the
lateral bridge view, not on the other camera's curved canal deck.
The hand insert also exposed the original torso's hollow sleeve opening under
the moving arm. A registered closed-coat base replaces it; facial exposures still
sample only their registered face regions. Inspect close cameras independently:
a seam hidden by a medium composition is still a drawing defect.

The master remains 24 fps; the current eight-drawing strides use deliberate
three-frame holds. That is limited animation, not a claim of full animation or
broadcast-quality acting. Review normal-speed stride, head/garment registration,
road alignment, first-cut texture upload and scene continuity critically. The
whole requested five-setting work, further poses, convincing crowds and artistic
acceptance remain open. The default-off installation gate stays in place.

Required actual system and display readings remain owned by the shared host,
inside the painted terminal throughout every cut. `setting`, `weather` and
`traffic` are real scene options; telemetry has no off option. Music is not yet
implemented. Asset provenance/hashes are in `painted-assets.json`; the drawing
prompt set is in `sequence-prompts.md`.

No generated movie, video player, external video service or additional model
worker is used. The current session authors native posing, exposures and cuts.
The primitive vector study is retained only in ignored local QA output, not in
runtime source or the shipped artwork.
