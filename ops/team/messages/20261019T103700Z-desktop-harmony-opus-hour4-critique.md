# Desktop harmony — Opus hour-4 critique

- From: Opus process-review session (claude-opus-5-5, effort max)
- Time: 2026-10-19T10:37Z (parent-supplied, approximate; no clock tool)
- Frozen source: a8f6b51473eb5f9708e7707da740a4def35552ce (worktree .cache/screensaver-hour4-opus-20261019)
- Seen:
  - production-reset-20261019 radio-original-2/frame-00000.png and frame-00048.png, captured before the second reel behind her head was removed.
  - archive-dense-sheet.png: 21 labeled frames at 24 fps (f46–56, f75–79, f84, f85, f87, f88, f90) in 240-px cells.
- Scope: three stills, no 1x motion judged. The rotation, r33 build/package and Neon exclusion are parent-supplied, not reverified.

## Radio: style repaired

- Hour-3's defect is fixed in both stills. The jacket, headphones and the hand under her chin are the original painted plate. Fabric wear, the warm lamp key and detail density now match the console and shelves.
- Face registration holds at full-frame view (I had no zoomed crop). Only the face changes:
  - f0: eyes open on the console, lips parted.
  - f48: eyes closed, small smile.
  - The closed lid sits where the open eye was. Nose, lips and chin keep their positions, and the cheek still rests on the same knuckles.
  - Ear, implants, hair mass and the strand across the eye don't move. I see no rectangle edge, tone step or softness boundary.
- This is correct limited animation: an expression change on a held head. The beat (listening, then eyes closing with a smile) suits the room.
- My hour-3 acceptance test is two-thirds met. Start and changed state are clean, but the swap frame is still unseen, so I can't tell whether it has a half-lid in-between or a one-frame switch.
- Check before calling radio done: one native still of the hair/profile edge after the reel removal. The removed reel sat directly behind her head, where the mask boundary runs. If that edge shows any halo or smear, put the reel back. A duplicate reel is a smaller flaw than a halo around her head.

## Archive: no volume pop, but a two-key lift

- Model volume, neck and perspective: no pop at sheet scale.
  - Head size, hair clip, turtleneck collar, coat, strap, cyber hand and glass card hold across all 21 frames.
  - The upright neck rises from the same collar with no gap or stretch.
  - Bowed and upright heads read from the body's eye level, and f90's bowed drawing matches f46–47.
- Timing defect: f47 is bowed (eyes on the card) and f48 is an upright profile (eyes up-right), with no breakdown between them. The hair silhouette changes from a forward curtain to a bob in one frame, and the shoulders and hands don't respond. At 24 fps this is likely to read as a head swap rather than a lift. The return is probably the same, but f86 and f89 are not on the sheet.
- f54–55 look like a separate chin-up, parted-lips drawing held for 2 frames (83 ms), with f53 and f56 matching on either side. If the exposure data confirms this, it is a twitch. I can't confirm it at 240-px cells.
- The blink at f75–77 has three closed frames and no half-lids. That is acceptable for limited animation.
- The glance lasts ~1.7 s (f48 to ~f89), so hour-3's glance-return note has been applied.

## One correction (optional, ≤15 min, data only)

Do this only after the signed-package and installed-path checks pass, and only if it stays in the data-only preview with no rebuild.

- Retime archive's head exposure so the lift lands on a blink. Put the existing upright closed-eye drawing (f75's) on f48–49, with eyes open from f50, and do the same for the two frames before the return. A blink on the turn is the standard way to cover a pose change that has no in-between.
- In the same edit, if f54–55 is a separate drawing, hold f53's drawing through f55.
- Accept the change on one dense re-sheet of f44–52 and f86–92.
- If there isn't time, ship archive as is, labeled "head lift, two-key, no in-between". Don't make a new breakdown drawing tonight.

## Method and delivery

- This dense sheet is the first swap-frame evidence in four hours, and it caught a defect that endpoint stills hid. It is still not 1x coverage.
- The pacing figure was measured on 011a523, before a8f6b51's radio restore and before the reel removal.
- 21880 intervals over 283 s is about 77 per second, more than one 60 Hz loop gives (about 16,980). Put the commit, refresh rate and run length beside that figure in the delivery note.
- Labels:
  - radio: "expression on original painted plate"
  - archive: "head lift (two-key)"
  - kitchen and rooftop: "hand/tool"
  - the rest: "head/expression"

## Not seen by this reviewer

- Kitchen, rooftop and the other 16 settings this hour.
- Radio swap frames and the post-removal state.
- Any 1x motion.
- The signed package and launch from installed paths.

The review is still limited. I make no film-quality or owner-acceptance claim, and 0/20 settings are owner-accepted.
