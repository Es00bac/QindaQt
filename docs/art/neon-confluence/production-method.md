# Native anime production method

The owner rejected the first vector/cutout preview as drastically below the
requested quality. Its drawing and staging are rejected. The reusable score and
workbench do not establish animation quality. The saver remains excluded from
ordinary packaging until a convincing complete shot passes visual review.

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
   uncaptured 20s native workbench run had 1183 intervals, p95 17.75ms, max19.67ms,
   no intervals over50ms. That measured the earlier mechanism, not this new art or
   physical scanout, and is not a quality or final-performance approval.

## Current assets and status

- `keys/M02.png`: original layout/style reference.
- `backgrounds/M02-clean.png`: clean painted background, source image retained.
- `cast/nao-parts-v1.png`: first drawing atlas, torso separation rejected.
- `cast/vendor-parts-v1.png`: vendor drawing atlas; manual crop/registration needed.
- Runtime `painted/nao-cels.png`: corrected torso and isolated arm/prop pieces. Coherent `nao-bust.png` and `vendor-bust.png` replace provisional separately joined heads/torso. Native blink/acting samples only their facial regions.
- Runtime `score.json`: first six-second acting study. The 118s direction
  remains a plan; it is not sixteen finished animated cuts.

No generated movie, video player, external video service or additional model
worker is used. The current session authors native posing, exposures and cuts.
The primitive vector study is retained only in ignored local QA output, not in
runtime source or the shipped artwork.
