# Opus animation reset critique — returned transcript

Owner explicitly requested this review and hourly critiques. The first read-heavy request timed out300s with no prose. This completion request supplied a bounded, parent-authored source/image summary and had no tools or workers. Assistant response metadata identifies `claude-opus-5-5`; `--effort max` was requested. Source described: `0e69a4dd7396d7ccbcd0908c1f17a996fd585f8f`. This is a critique from supplied evidence, not a fresh independent image inspection or normal-speed review. The root agent archives the returned response below; it does not claim Opus wrote this file or repaired its old board.

**Basis:** supplied observations only; I observed nothing independently.

### Why "one small proof" failed
1. **It tested the wrong variable.** It tested transforms on one baked painting, which Harmony's docs call insufficient. The real bottleneck, consistent new drawings, went untested.
2. **The method capped the result.** ±10° clamps and 0.85–1.15 scale can only produce a lightly moving still; actual use was ≤2.8°. Rotating rigid parts of one drawing is the "Flash 2004" signature.
3. **The advice specified the container, not the content.** The demands (layers, fixed camera, anchors, 6 s, normal-speed review) never required a visible pose or silhouette change. So the cheapest compliant artifact won.
4. **There was no kill rule and no integration.** The proof never entered the main edit. Surrounding work kept producing tooling (walk, gates, docs) instead of shots.

### STOP now
- New tools, editors, gates, docs, research or test suites.
- Clamped or tweened cutout transforms as "acting".
- Invented-camera projection, and walks for this window.
- Runtime auto-framing. Meet the mandatory instrument with authored per-shot framing.
- Whole-figure generation, and off-model kitchen/radio/cat/driver sets in the edit.

### PRESERVE
- Frozen commit 0e69a4dd7.
- Plates, clean plates and the 46 masks, as the style and scale reference.
- Honest live instruments.
- Substitution renderer, exposure editor and shared clock.
- The mannequin, as reference only.
- The 15 passing suites: run them, don't extend them.

### Single action (≤60 min): same shot, method swapped
Redo the rejected Nao acknowledgement with the same plate, texture and 6 s, so the A/B isolates the method.
1. Match the mannequin camera to the plate horizon and Nao's baked scale and ground contact. Pose 3 keys plus 1–2 breakdowns, reusing terminal samples: glance → head turn → hand lift toward the instrument.
2. Using those silhouettes as guides, repaint only the head/arm/hand regions of Nao's original painting. Produce 4–6 drawings plus a half/closed blink pair; untouched pixels keep the style.
3. Expose on 2s/3s in the existing editor, with pegs for placement only and the camera locked. Slot it into the main edit and render 1920×1080 at normal speed beside the rejected proof.

**Pass gates (all required):**
- **Silhouette:** black-fill keys are distinguishable at thumbnail size. Rest↔extreme alpha IoU ≤0.92. One extremity travels ≥20% of figure height, which ≤3° rotations cannot do.
- **Timing (24 fps):** ≥3 distinct keys. Anticipation ≥3 frames, main move 6–12 frames, extreme held ≥8 frames, 2–4-frame settle. Zero interpolated body transforms.
- **Contact:** planted feet/hips and any touch on the instrument drift ≤2 px.
- **Model:** head height and cuff/boot landmarks within ±3%. No costume or face-volume change at 100% crop. Zero pixel difference outside the edit masks.
- **Camera:** transform delta exactly 0; figure scale matches the original.
- **Telemetry:** instrument live, fully framed and unmoved.
- **User verdict:** the user's normal-speed verdict decides. Until then, proceed on the gates and report "candidate", never "pass".

**Hard stop = fail:**
- 60 minutes pass without the render.
- The work needs code or tool changes.
- A drawing is off-model or needs more than 2 attempts.
- The travel or IoU gate is missed.
- Smoothness depends on tweening.
- The camera drifts at all.

A fail is a verdict on the method. It never justifies more preparation.

### Remaining 6 hours
- **Hour 1:** run the test. Let the pending full-sequence backtrace run unattended; if it produces a fix, that fix comes before later cuts.
- **If pass:**
  - Hours 2–3: two more acting cuts with the same gates and stop rule. Favor characters who physically use their instrument.
  - Hour 4: limited pass on the other settings: authored locked framing, foreground blinks, live instruments.
  - Hour 5: fullscreen segfault only.
  - Hour 6: integrate, run a fullscreen normal-speed review, and write a receipt that separates acting settings from limited ones.
- **If fail:** skip acting cuts and do the limited pass and stability work. State plainly that acting was not achieved and needs a consistent drawing source, such as human key animators.

### Unsupported promises today
- **High-budget acting:** best measured motion is ≤2.8°.
- **≥20 *animated* settings:** the 20 are plates, mostly holds.
- **Cleanly separated people:** masks carry floor and prop fragments.
- **Independent eye/mouth animation.**
- **Natural walking.**
- **Consistent art style.**
- **Stable framing.**
- **Legible telemetry.**
- **Matched mannequin perspective.**
- **Fullscreen stability:** SEGFAULT 139.
