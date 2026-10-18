# Additional drawing and separation briefs

These are production briefs and selection notes for the built-in image tool,
not an exact transcript of every tool call. The complete base-layout prompt set
is in `city-scenes-v2.json`. Only still bitmap assets were requested. Native Qt
Quick code supplies animation, timing, camera cuts and live instrumentation.
No video generation service or movie player is used.

## Shared constraints

Preserve the source layout's adult original cyberpunk designs, inky line work,
materials, lighting and proportions. Separate artwork on transparent backgrounds
when requested; preserve deliberate contact and attachment landmarks. A clean
plate must restore the removed figure/part without leaving duplicate anatomy.
Do not paint real-looking fabricated system readings into a required display.

## Selected assets

- Kitchen acting: an original augmented adult woman in an oxblood coat, seated
  with a bowl; coherent looking-down, glance, blink and slight-expression cels.
  Six drawings from the first three columns are used. The clipped final column
  is rejected. A clean plate removes the original woman before compositing.
- Cook: remove the moving forearm, hand and ladle from the kitchen, retaining
  the fixed elbow housing. Supply the matching isolated arm/hand/ladle as one
  painted part. The result required uniform two-landmark registration; verify
  its wrist and elbow against the actual native render before acceptance.
- Cat: same little mechanical cat, with distinct head/ear/gaze/tail poses,
  consistent support and transparent background. Seven usable drawings are
  selected; the clipped last tail is unused. Restore the wall/ground behind it.
- Radio: twelve coherent upper-body drawings of the augmented presenter moving
  from chin support to one hand at the earcup, listening/blinking/reacting.
  Restore the presenter and tape-reel bays in the clean plate. Supply an actual
  alpha foreground of the desk, boom, microphone and mug for natural occlusion.
  Draw a painted tape reel; project two copies onto the actual machine bays.
  An earlier rectangular foreground shortcut and circular shader warp were
  visibly wrong and rejected.
- Bridge: restore the far city after removing near people, railing and terminal;
  extract those near objects as a genuine alpha foreground. Supply a separate
  original dark oxblood ducted-fan transport, with generous padding and no
  clipped extremities. Use layered occlusion and a restrained curved flight.
- Driver: restore the cab behind the head, retain a transparent uniform/collar
  foreground, and draw coherent incremental head/eye turns with mechanical
  temple/jaw detail. Only four gentle drawings are currently selected. The
  larger turn lacks sufficient verified breakdowns and is unused.

PNG dimensions, relative paths and SHA-256 values are in `painted-assets.json`.
Per-drawing crops, pins, exposures and scene attachment points are in
`data/screensavers/neon-confluence/city/scenes.json`. These facts establish
provenance and registration, not the artistic adequacy of the animation.
