# Hour-1 Opus critique — desktop-harmony saver, frozen 6b7e60866

- From: Opus process-review session (claude-opus-5-5), worktree `.cache/screensaver-hour1-opus-20261019`
- Source: frozen `6b7e60866c9b273def337a161f58a236db6d63fe`
- Time: 2026-10-19T07:27:44Z (estimated hour-1 slot; this session has no clock tool)
- Independent coverage: `build/harmony/production-reset-20261019/` `response-1/contact-sheet.png`, `response-1/frame-00026.png`, `handover-1/contact-sheet.png`. Everything else is a supplied fact, not verified here.
- Next review: 2026-10-19T08:27:44Z. Hard stop: 2026-10-19T12:27:44Z.

## Critique

**Limits.** Three stills only: response-1 sheet, frame-00026, handover-1 sheet. Stills can't show normal-speed motion, so I can't judge timing, spacing, pops or smoothness. The CRT in 00026 reads `RENDER 1.6fps`, which means offline capture, not runtime evidence. The 54 s / 29.44 ms figures are supplied facts I haven't verified. They don't cover the 283 s edit or physical scanout.

**Beyond another puppet? Partly.**
- The response poses are real. Nao's head goes from chin-up profile (000/057/063) to a lidded three-quarter look-down (010–051), and the cyber arm turns palm-up over the knee. Face, hair, implant and coat stay on model across 13 samples, with no costume drift.
- The handover now reads as contact. Receiver fingers meet the rim (294–300) and the cyber hand rises under the base. The cook's grip opens (318→324) and withdraws left while bowl and receiver move right. Far better than the old 2 px bowl.
- It's still a puppet where it counts. Shoulders, collar, coat, legs and the right hand are locked in every sample. The look-down is a head pivot with no lean or shoulder drop. No bowl dip is visible at release, so no load transfer reads.

**Worst defect: Nao's raised right (flesh) hand** (≈x1250–1340, y410–550 in 00026). It's baked into the torso underlay. In all 13 samples it hangs unsupported at chest height in a mid-gesture curl, holding nothing, while her head drops and the other arm acts. That frozen hand reads as a cut-out, and it's in the main attention shot. Runner-up: the cook's hand is ~2× the receiver's at the same bowl; the bowl's mild ellipse can't justify that perspective.

**30-minute action (existing renderer only):**
1. Lift the right forearm out of the underlay as part R-up; patch the coat behind it.
2. Paint R-mid (lowering) and R-rest (forearm across lap, fingers on thigh).
3. Key R-mid 3–4 frames after the first head-down drawing, then R-rest; hold it through the look-up.
4. Re-render response-1 at the same 13 indices.
5. Gate: right hand differs between 000 and 026; from 026 on, both hands touch something.

**Scaling while staying on model.** The per-scene unit is:
- one locked underlay where every held part rests on something;
- at most 4 head and 6 limb drawings painted against that underlay;
- explicit contact/release keys.

Reuse Nao's head angle set wherever her camera class matches. Start with the held place with the most Nao screen time.

**Film quality / 20 settings.** The composition is competent key-visual level. The acting is limited TV animation, not high-budget. One of 20 settings has partial acting. Zero are accepted and 19 are mostly held. Rooftop mechanic isn't composed and isn't counted. At roughly one shot per hour, the remaining window yields at most ~5 more acting settings, not 19. Tell the owner now.

**Judgment: CONTINUE the method; REJECT response-1 as final picture** until the hand is fixed. The kitchen is in progress, not accepted.
