# Desktop Harmony — Opus hour-2 critique

- From: Opus process-review session (requested claude-opus-5-5, effort max)
- Time: 2026-10-19T08:32Z, parent-supplied and approximate; this session has no clock tool
- Source: frozen bc2124d532587b8f60a0624b008047fcf06835b3, worktree .cache/screensaver-hour2-opus-20261019; nothing modified
- Evidence opened (native GPU stills only): production-reset-20261019/hour2-location-sheet.png (ten settings, two samples each), response-flesh-2/frame-00026.png, workshop-2/frame-00056.png
- Not judged: 1x smoothness, swap pops, timing, ambient motion, rooftop
- Parent-supplied, not reverified: the 54 s run (3187 intervals, max 29.44 ms, none over 50 ms), the qinda consumer build, and production using Power1 battery truth

## Verdict

Keep the method, but narrow the claim. Twelve settings now have registered performances, and none of these stills shows a broken attachment. Ten of the twelve, though, are head/expression changes on held bodies. That's a legitimate limited-animation tier. It is not full-body acting and must not be presented as film quality.

## Is the frozen hand corrected?

Yes, in the one frame I have. In response-flesh-2 frame-00026 the raised, unsupported right hand from hour 1 is gone:
- The flesh hand rests on the counter's front edge, and its wrist plausibly runs into the red sleeve.
- The cyber arm leaves the sleeve with a continuous gold elbow joint.

One frame can't show whether the hand moves, or whether other samples still carry the old pose.

Check: there's no bowl near Nao in f26. If this shot follows the handover, that's a continuity break. If it comes before, the open cyber hand reads as reaching for the bowl, which is fine.

## Do replacements stay attached and on model?

Yes, in these stills.
- Nao's head meets the hood and collar with no seam. Her implant, earring, ponytail, coat and cyber arm are consistent within the frame. I didn't compare against hour-1 pixels this round.
- Workshop-2 f56 matches the sheet's f0: same woman (white bun, eyepiece, apron), and the neck is clean at full resolution.
- The sheet shows no offset heads or halos at thumbnail scale. That scale can't rule out 1–2 px misregistration, matte-edge shimmer or pops at the swap.

## What the location sheet actually shows

The pairs are clinic 0/40, pumps 0/76 and 0/56 for the rest. In all ten, bodies, hands, props and lights are identical between the two samples.
- Only workshop-2 changes clearly: the head goes from bowed to upright, looking left.
- Laundry-1 and harbor-1 might have small head changes.
- The other seven pairs look identical at sheet scale.

At full screen, eye and mouth changes will show to someone looking straight at them. Most won't show at a passing glance or from across the room.

## Worst visible defect

Workshop-2. The head pitches from bowed over the work to upright, while the neck base, shoulders, spine and tool hand don't change.
- A technician glancing at the scope while holding a probe is believable. A torso that doesn't respond at all isn't.
- At 1x it risks reading as a head pivoting on a statue. This is the cosmetic-motion failure in its most visible form.

**20-minute fix (score/cue data only, no new framework):**
1. Make the upright head a short glance, about 1–1.5 s, that returns to the bowed head.
2. Use the bowed or near-bowed head for the long holds.
3. If an intermediate head drawing already exists, put it on both transitions.
4. Review one 1x capture of workshop-2 before moving on.

## Remaining ~4 h (08:32 → 12:27:44Z)

1. **08:35–10:30: the eight held settings, about 15 min each, at the proven tier.** That means head/expression or held, each with a live instrument.
   - Gate each one on a same-model check, a 100% neck crop and one 1x look.
   - If a setting fails twice, ship it held. A held painting with a live CRT is a usable screensaver; a head that's half attached isn't.
   - No new framework or editor work.
2. **10:30–11:10: one complete 20-setting rotation at 1x on the target, including every scene transition.**
   - Record the max interval and the count over 50 ms.
   - A 54 s run doesn't exercise the scene changes, which are the likely hitch points.
3. **11:10–12:00: Portage install on a clean target.** Check real idle activation, wake on input, DPMS, multiple monitors if supported, and uninstall.
4. **12:00–12:27: freeze and write release notes.**
   - Give each setting one label: body acting (kitchen; rooftop if confirmed), head/expression only, or held.
   - List the known defects.
   - Final art acceptance stays with the owner.

## Warning

Don't let ten head swaps be described as "acting." Film-quality acting means weight, shoulders, hands and prop contact moving together. Across my reviews, only the kitchen handover (hour-1 stills) has shown that, and I haven't seen the rooftop.

If the owner expects full-body acting across all 20 settings, it can't be done by 12:27. Tell them now so they don't find out at handoff.

## Status

0/20 settings owner-accepted. No product completion claimed. This reviewer is idle until 09:27:44Z.
