**Archive note from the manager:** Opus returned this critique through the local CLI because its file-write permission was denied. The manager saved the response below; only the machine-specific output-path prefix is normalized to `<active-worktree>`. The proposed board block is quoted model output, not an operational board or integration approval.

Neither file was written. The Write tool is denied in this session, so the critique and live-board files don't exist. The full critique is below, with the board record at the end.

# Opus 5.5 critique: Neon Confluence saver at `8f71b4c2`

## Handoff
- **Candidate:** `8f71b4c215f7e799132b1e9cdb5bdac4fa879457`, frozen detached checkout `.cache/screensaver-review-opus-20261018` (read-only). Rejected baseline: `18f609463a11`.
- **Reviewer:** opus, `claude-opus-5-5` / max. Independent: I didn't read Astra's review, and I used no subagents or other models. No builds, tests, windows or source edits.
- **Evidence I opened:**
  - All 16 `city-review-checkpoint` grabs.
  - 19 of the 40 `city-native-review-1` grabs, which together cover all 20 places.
  - 8 rejected-study grabs: 0, 155, 156, 162, 168, 174, 350, 396.
  - Atlases for the kitchen woman, cook arm, robot cat, radio presenter, driver heads and flyer; the radio foreground; the laundry, kitchen-clean and driver-clean plates.
  - Every source file named in the brief, plus `PaintedBust.qml`, `painted_bust.vert`, `RainLayer.qml`, `saver_environment.cpp`, `frame_clock.cpp`, `display_telemetry.cpp`, `src/shell/CMakeLists.txt`, and the rejected `PaintedWalker.qml` and `InstrumentHousing.qml`.

## 1. Verdict

The candidate fixes two of your complaints and leaves the main one unsolved. It is far below your bar.

- **Breadth: fixed.** There are now 20 genuinely distinct places.
- **Darkness and cyberpunk feel: fixed.** The layouts are darker and clearly cyberpunk.
- **Animation: not fixed.** It is still mostly a gallery of animated paintings:
  - 16 of 20 places have no character motion at all.
  - Only 29 drawings are in use across the 288-second loop.
  - Every camera is locked off.
  - The "diegetic" telemetry is one debug panel warped onto 20 rectangles, and it can't be read in most wide shots.

**The rejected study** failed on four things: a bright, cosy palette (grab `00000`); high-knee "trotting" walkers (`00156`, `00168`, `00174`); a nine-sliced corner bezel laid over the art (`InstrumentHousing.qml:16-23`); and having only two places.

**The current candidate** fails on three things: how much acting there is, camera language, and how the instruments are designed and how readable they are.

## 2. Visible failures, causes, and strengths

**Not enough acting.**
- `city/scenes.json` gives drawn performances to only 4 places (kitchen 6 cels, cat 7, radio 12, driver 4). Commonly cited figures for TV anime are a few thousand drawings per 22-minute episode; pro-rated to 288 seconds, that's several hundred.
- **The other 16 places** "breathe" by ±0.85 texture pixels (`living_plate.frag:31-33`). That is about 1 screen pixel at 1080p, so in practice they are stills.
- **Bridge** (`00768`, `00816`, `00840`): the people are frozen, and the only change is the flyer.
- **Kitchen** (`0`, `48`, `78`, `90`): only her head changes, and the cook's face and body never change. His arm rocks ±1.5° on a fixed 3.8-second sine (`scenes.json:187-188`, `HingedProps.qml:31`). That reads as a metronome, not scoop, lift and pour, and `direction.md` itself forbids global sine motion.
- **Too few in-betweens:**
  - The kitchen head lift is cel 0 → 1 → 2 over 3 frames (`scenes.json:125-162`).
  - The driver turns from the camera to profile in 6 frames with 2 in-betweens (`:1570-1587`, grabs `6576` → `6630`).
  - Expect pops at normal speed.
- **Radio** `06432` and `06528` are identical apart from the reel; she holds for about 6.5 seconds after her return.

**Drawing consistency and registration.**
- **Drift between cels.** Each atlas is a set of independent generations rather than one consistent drawing:
  - Radio: sleeve straps, hood and cuffs are redrawn differently in all 12 cels.
  - Cat: the armour discs, collar and overall size change between cels.
  - Driver: hair volume and head size change between cels.
  - At 2–4-frame exposures (radio frames 20–42), that reads as boiling costume.
- **Radio registration is unmeasured.** Its cels are all pinned at `[0,0]` with crop heights of 350, 358 and 360 (`scenes.json:1177-1322`). Registration is wherever the generator happened to place each figure.
- **The face swap is a spatial dissolve.** `painted_bust.frag:19-25` mixes the base cel and the current cel across a feathered rectangle. For the kitchen region that is a band of roughly 58×75 plate pixels, half-blending two drawings through her shoulder, chopstick hand and bowl. This breaks the project's own "never dissolve poses" rule. The structure is wrong; the visible extent needs a check at 1:1.
- **Red edge contamination** shows in the cat, radio and driver atlases. Whether it shows as halos in the scene also needs a check at 1:1.
- **Laundry** (`02160`, a pre-final grab): the cat no longer touches the man's hand, and it is lit brighter than the alley, so it reads as a sticker.
- **Character design works against animation.** Characters are rendered in the same high-texture painterly style as the backgrounds, which is the hardest thing to redraw consistently. The cast also leans on one archetype — a young pale woman with a black bob, red coat and implant — in the kitchen, tram, radio, cab, archive and server room. That undercuts the "social strata" theme.

**Camera and edit.**
- **No camera moves.** Every zoom/x/y track in `score.json` has equal start and end keys. The 34 cuts break down as:
  - 21 static wides.
  - 11 static crops.
  - 2 inserts (`NC01-3` at 2.6×, `NC20-3` at 2.4×), and both are of the telemetry screen.
- **Every shot is a crop of one plate.** `build-neon-scene-index.py:41` locks every plate to 1672×941. Grab `06768` shows sharp text over a painting upscaled about 2.8× at 1080p, which reads as an overlay. In anime, a close-up is a separately drawn layout.
- **The instrument dictates every framing.** `Framing.js:11-19` forces every shot to contain the single instrument. Face or hand close-ups are impossible, and the console sits at the centre of every composition.
- **Vehicle drift is wrong.** The tram, lift and cab exteriors slide back and forth by ±40, ±22 and ±14 pixels on a 48-second sine (`living_plate.frag:26`). A moving vehicle's view should stream one way.
- **The rhythm is uniform.** Every place gets 14–16 seconds on the same wide-then-medium pattern; 9 places get a single static wide.

**Strengths worth keeping.**
- **The 20 places and their contrasts** (`00432`, `01824`, `02496`, `02832`, `03840`, `04224`): clinic against the private lift, flood workers, checkpoint, the shrine of discarded heads, the "spare parts for a person" workshop.
- **The radio performance asset:** a 12-drawing action, a genuine alpha desk foreground, and reels rotating on their own planes.
- **The bridge depth separation** (foreground, background, and the flyer passing between them).
- **The driver's setup:** clean plate plus a collar foreground over the swapped head is the right cut-out structure.
- **The architecture:**
  - A passive scene driven by one presentation-paced clock (`frame_clock.cpp`).
  - Telemetry owned by the host.
  - Places defined as data.
  - Readiness gating and default-off packaging.
  - A `scene.seconds` that carries across cuts, so action matches across them.

**From the rejected study:**
- **Discard** the palette, `PaintedWalker`, and `InstrumentHousing`. Also discard the five pre-candidate paintings in `assets/` (including the rejected market and bridge), which are still installed as desktop wallpapers (`src/shell/CMakeLists.txt:461-465`).
- **Keep** the warm bowl hand-off beat, which you named as the best scene.

## 3. Can this production approach get there? A practical pipeline

Not as it is structured. The current method combines four things: independently generated cels, a feathered rectangular head swap, shader warps on flat paintings, and crops. Its ceiling is "animated painting with occasional pops". Scaling it to 20 places multiplies the quality you rejected. The infrastructure is reusable, so change the method:

1. **Plan before generating.** Per place: a beat sheet (5–8 beats over 15–25 seconds), and a shot list with 3–5 distinct setups (establishing, reverse or over-the-shoulder, close-up, insert, POV).
   - Block each place out in Qt Quick 3D, which the tidal-observatory saver already uses, so reverse angles share geometry.
   - Paint each setup over its blockout at the resolution its framing needs.
   - Lift the 1672×941 lock.
2. **Model sheets and a production style.**
   - Model sheets per recurring character: turnaround, expressions, hands.
   - Characters use cel shading with a clean line and 2–3 tones; painterly texture stays in the backgrounds.
   - Every new drawing is a masked edit of the model sheet or the previous key, never a fresh generation, so costumes can't drift.
3. **Layered characters.** Hair front and back, eyes, brows, mouth, head, neck, torso, arm segments, hands and props as separate parts. Decontaminate alpha edges.
4. **A native rig, `PaintedRig`.** Extend the existing `PaintedBust` GridMesh path:
   - Per-part meshes with handles.
   - Secondary motion (hair, cloth) computed deterministically from the score, so scrubbing still works.
   - Replacement slots for blinks, mouths and hands.
   - Drawn keys for large turns, with rigged in-betweens, and swaps hidden on blinks or smears.
5. **A moving multiplane camera.** 3–6 depth planes per layout, real pushes, pans and trucks, rack focus, and train shake.
6. **Make the places perform.** Animated environmental events are cheap and don't boil. Give each place at least one per visit:
   - Harbor: the crane lowers the swaying container.
   - Checkpoint: the camera arm pans and a scan sweeps the traveller.
   - Tram: light bars pass over faces while a sleeper nods with the sway.
   - Canal: the flare stack bursts across the water.
   - Server vault: a coolant purge.
   - Also: rain splashes, steam, sparks, neon flicker, and screen light spilling onto faces.
7. **Variants.** Author 2–3 beat or weather variants per place, chosen deterministically from the host clock so loops don't repeat exactly.
8. **Studio tools.**
   - Editing and inspection:
     - An exposure-sheet editor (frames × layers, with thumbnails).
     - Visual editors for pins, rig handles, masks and instrument corners.
     - Per-layer coloured onion skin, plus flip and difference views.
   - Review and preview:
     - Contact-sheet export.
     - 16:10, 21:9 and portrait previews (`Studio.qml:35` is fixed at 16:9).
     - A legibility overlay.
     - Loop-range playback at normal speed.
   - Studio currently edits only `score.json`. Exposures, pins and corners are typed by hand into JSON.
9. **Automated checks:** drift on held parts, alpha-edge contamination, minimum glyph size per output, and overdraw and texture budgets.
10. **Optional:** Krita, or Blender's Grease Pencil, for clean-up, but only if you approve a Portage install.

## 4. Telemetry: real and required, but not diegetic yet

**It is real.**
- Values change between frames (CPU 35 → 30 → 31 → 27% across kitchen grabs).
- Unknown values show as "—", and stale readings show STALE and dim (`WorldConsole.qml:34,37`).
- The physical display mode is kept separate from the render buffer (`display_telemetry.cpp:27-61`).

**It is diegetic only geometrically.**
- **One design everywhere.** The same `LOCAL SYSTEM / LIVE` header, four-column grid and diagnostic lines (`WorldConsole.qml:37-93`) appear in a near-identical khaki tint in all 20 places.
- **Overlay tells.** A translucent rounded backing panel (`:32`) contradicts the code comment at `:30`. An internal `NC/01`…`NC/20` code shows on screen (`WorldShot.qml:88`).
- **The arcade cabinet shows a system monitor instead of a game** (`03504`).
- **No material response.** The text is flat on the curved kitchen CRT (`00336`). There are no scanlines, bloom, reflections or light spill, and nobody in the scene ever looks at the screen.
- **Diagnostic content.** Lines like `Virtual-0 —×—` and `BUFFER 1440×1000 DPR 1.00` are developer diagnostics, not something you can read at a glance.

**Legibility in wide shots.** I computed these from the corners in `scenes.json`, the console sizes and `Framing.js`, assuming a 1920×1080 panel:

| Element | Approximate type size |
| --- | --- |
| Primary values | 11–20 px |
| Secondary lines, rooftop / platform / garden | ~6 px |
| Secondary lines, bridge / cab | ~8 px |
| Secondary lines, kitchen | ~10 px |

The radio desk screen is also rotated about 20° and sheared, and it is unreadable in `06240` and `06288`. In practice the readings are legible mainly in the two 3-second inserts.

**Recommendations:**
- **One data model, many skins.** Keep a single data model and author per-place instrument skins as data. Allow several instruments per place.
- **Replace the camera clamp with a "carrier" rule.**
  - Every frame must show a legible carrier of CPU, GPU, RAM and battery/power.
  - Each visit must show the secondary readings legibly at least once.
- **Setting-specific designs** (all real values, labelled with units):
  - Kitchen: a teletext page on a curved CRT.
  - Clinic: a patient-monitor trace of the real 60-sample CPU history, labelled HOST CPU.
  - Radio: the four painted VU meters as CPU, GPU, RAM and battery needles with printed scales.
  - Canal: the three gauges below the panel as CPU %, CPU °C and battery %.
  - Tram and platform: a dot-matrix board that flips only when a value changes.
  - Laundry: seven-segment numerals.
  - Workshop: an oscilloscope trace with a channel readout.
  - Arcade: an attract-mode table framed by the game.
  - Server vault and flood pumps: a full SCADA board carrying every reading.
  - Cab: a real needle on the painted dial.
- **Designed states:**
  - Unknown values explain themselves ("no GPU sensor").
  - Stale readings freeze, show their age ("HOLD 12 s"), and stop needles and traces.
  - The physical output mode appears only when Display1 reports it. The saver's render rate is labelled separately.
- **Gate.** In every cut, primary values at least 16 px and secondary lines at least 11 px at 1080p, with contrast of at least 4.5:1. Today `telemetryEmbedded` is set whenever the shot is ready, with no check that the readings can actually be read.

## 5. Priorities

**P0**
1. Stop scaling up and build one proof shot.
2. Replace the rectangular head swap with layered parts or a rig plus masked replacements; register the radio cels; decontaminate the edges.
3. Use distinct layouts and a moving multiplane camera.
4. Build the instrument skins, the carrier rule and the legibility gate; remove the backing panel and the `NC` code.
5. Fix the scene-pool issues listed below.

**P1:** character model sheets and the production style; varied, motivated cuts (trains and light sweeps as transitions); an effects library; the Studio editors; frame rate that respects battery power.

**P2:** optional ambient sound (never on the lock screen); per-place favourites; dark wallpapers that match the new direction.

**Source and correctness issues:**
- **Blank cuts for non-sequential edits.** `Scene.qml:39-41,74` chooses the slot by catalogue parity and prefetches catalogue order + 1. This breaks in three cases:
  - Any edit that skips or revisits a place (A→C, cross-cutting A→B→A, or a reorder in Studio).
  - An odd place count (the builder allows 21, where the loop from 20 back to 0 lands on the occupied slot).
  - In each case the new place loads into the slot already on screen. You get the black overlay (`:96-99`) plus the old corner widget (`SaverSurface.qml:38`) until decoding finishes.
  - Fix: prefetch the score's next cut into whichever slot is not current.
- **Next place rendered continuously.** `Scene.qml:88-90` draws the next place every frame at 0.001 opacity, by design. That doubles shader, rain and prop work for the whole loop. Warm it only for a short window before the cut.
- **60 fps on battery by default.** `saver_environment.cpp:50-52` with the default "smooth" setting (`manifest.json:20`) runs at 60 fps on battery, even though the acting is 24-fps cels and the cameras are static.
- **Effects that read as nothing or as error:**
  - `RainLayer.qml:13-25`: 54 strokes, 0.65 px wide, at up to 0.11 opacity on a fixed lattice — likely invisible or shimmering.
  - The breathing and drift issues noted in section 2.
- **Scaling limits:**
  - `build-neon-scene-index.py:41,43-51` allows a single plate size and a single instrument.
  - It doesn't validate pins, alpha edges or legibility.

**Next 3–5 actions**
1. Write the beat sheet for the kitchen proof, which continues your favourite bowl beat. Generate model sheets for the cook and the customer, and four layouts at their framing resolution.
2. Build `PaintedRig` and the exposure-sheet and pin editors in Studio.
3. Build the teletext skin for the kitchen CRT, plus a second carrier for the reverse angle and the legibility overlay.
4. Fix the slot logic, the continuous warm render and the battery frame rate.
5. Run an uncaptured pacing and power measurement on the laptop, then have you review the proof at normal speed.

**Proof shot: kitchen, about 22 seconds, 4 cuts**
- **A — wide, 6 s.** A train passes overhead with parallax and a light sweep; the hanging ladles swing. The cook scoops, lifts and pours with anticipation and a settle. Steam. The CRT is legible.
- **B — reverse over the cook's shoulder, 5 s.** She lifts her head with her eyes leading, blinks, and smiles; hair and hood follow through.
- **C — insert, 3 s, drawn at insert resolution.** Her prosthetic hand with chopsticks, lit by the CRT glow.
- **D — medium two-shot on a slow push, 6–8 s.** The cook sets the bowl down and glances at the CRT.

**Acceptance gates** (on the laptop, full screen, three loops at normal speed):
- **Your judgement:** you say this is the bar.
- **Animation:**
  - No boil, pops, halos, seams, dissolve bands or sliding contacts.
  - Nothing moves on a perpetual sine.
  - At least 3 distinct layouts, and at least 2 moving shots.
  - A seamless loop.
- **Telemetry:** legibility thresholds met in every cut, with stale and unknown states forced and checked.
- **Performance:**
  - In an uncaptured run, the 99th-percentile frame interval is at most about 1.25× the refresh period.
  - No interval exceeds 2× the refresh period.
  - No black frames at cuts.
  - Battery power is reported relative to the idle desktop.

**Tradeoffs:**
- **Rigs are cheap:** a few thousand vertices per character.
- **Multiplane adds overdraw.** Budget about 4–6 full-screen alpha layers at 1080p.
- **4K plates cost memory.** About 33 MB each, uncompressed, on this laptop's integrated GPU, which shares system memory. Size plates per shot, or use KTX-compressed textures.
- **Production effort is the real cost.** Drawing and rig work per place rises 10–20×, which is why the proof comes before scaling.

## 6. What this evidence cannot establish

- **How anything looks at normal speed:** radio boil, kitchen ghosting, whether the cook's arm reads as working or rocking, whether rain is visible, rubber-sheet drift. Stills and source only show the risk.
- **Frame pacing on the laptop for this revision.** The 2.6–30 fps shown in the grabs is capture overhead.
- **Real display readings and the actual panel size.** The grabs show `Virtual-0`, and my pixel estimates assume 1920×1080.
- **Installed behaviour:** lock, suspend, power, scanout, the settings ABI and packaging cutover.
- **Whether atlas halos are visible in the scene at 1:1.**
- **Which model or provider generated the images.**

**Requested next action:** add no more places or cuts. Do the five actions above and deliver the kitchen proof, an uncaptured pacing and power report, and contact sheets, all naming the exact revision. You judge it at normal speed.

---
**Live board record (not written; for pasting into `ops/team/workers/desktop-harmony-opus-screensaver-review.md`):**
```
- Status: completed — independent critique of 8f71b4c2 returned inline; Write was denied, so the critique file and this board were not written.
## Updates
- 2026-10-18T18:05Z — Claimed the single requested Opus review; read-only checkout; no other models, builds or edits.
- 2026-10-18 — Material finding: 4 of 20 places animated (29 drawings), all cameras static, one shared console unreadable in most wides, pool blanks on non-sequential edits.
- 2026-10-18 — Completed; full critique delivered in the response.
```

**Final verdict:** the 20 dark, distinct places are a real step up from the rejected study. But 16 of them don't animate at all, every camera is locked off, and the telemetry is the same panel in every place and too small to read in most wide shots. The approach needs a rig-and-layout pipeline, proven on one kitchen shot reviewed at normal speed, before it scales. The report was meant for `<active-worktree>/ops/team/messages/20261018T180500Z-desktop-harmony-opus-screensaver-critique.md`, but it was not written because Write was denied.
