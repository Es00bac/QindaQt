# ADR-0407: Author native animation with bounded scores and painted cels

- Status: Accepted
- Date: 2026-10-18

## Context and decision

The owner requires locally authored animation, directorial control and original
anime artwork. A video player or external video-generation dependency does not
meet that requirement. The first primitive vector/cutout treatment was rejected.
A host build and attractive references are not animation-quality evidence.

`ScreensaverAnimation` owns a passive bounded score evaluator and reusable
painted-cel rendering. A score contains contiguous named cuts and numeric tracks,
with deliberate holds/easing and a fixed drawn cadence. Continuous camera tracks
retain the host's time precision. It owns no clock, telemetry, authentication,
process launch or settings policy. Only bounded local JSON is read; malformed
replacements retain the entire last good score and expose an error.

Painted character layers use explicit image registration points and fixed-length
contact constraints. A contiguous head/neck/torso drawing avoids collage seams.
A 24×40 GPU grid permits at most three degrees of head movement through a narrow
neck transition; larger turns require new drawings. Eye/expression cels replace
only a feathered facial region, keeping the rest of the original drawing fixed.
This is a small native texture/geometry operation, without image editing, readback,
blur, timers or a video decoder during playback. Software rendering displays
unwarped drawings and cannot qualify the GPU deformation.

`PaintedLevel` exposes 1–64 preloaded drawing crops with per-cel source/registration
metadata, readiness/errors and a passive drawing selector. Solid drawings and
their root pins hold together; continuous camera motion is separate. Only
translucent effects use optional adjacent-drawing dissolves. Offline SVG pose
guides and registration data constrain the drawing request before finished art.

The build adds Qt ShaderTools to compile portable shader resources. Packaging
must declare the build dependency through Portage. The existing Qt Quick runtime
renders them; the native lock host retains its protected input/PAM boundary.

## Authoring and acceptance

The noninstalled `qindaqt-saver-studio` development target supplies scrubbing,
frame stepping, key/easing editing, atomic conflict-aware saves, reference
comparison, previous/next drawing overlays and bounded offline frame export.
Its own preview clock remains swap-driven. Runtime scenes consume only the
ordinary host clock. Capture timings are never passed off as playback timings.
Optional scene `assetsReady`/`assetStatus` projections let offline capture wait
at most ten seconds per frame for decoded artwork. Failure or interrupted export
returns an error, including nested QML Loader failures. This authoring boundary
adds no runtime capture timer or authority. Camera focus is confined to the
painting so alternate aspect ratios cannot expose empty canvas.

Keep [ADR-0406](0406-render-the-kinetic-observatory-with-bounded-3d.md)'s
Neon installation gate: `QINDAQT_INSTALL_NEON_STUDY` remains default off. A
twenty-second, six-cut market/bridge edit is currently a production study; the
sixteen-cut/118-second sequence remains direction, not delivered animation. Require
normal-speed visual review, coherent anatomy/contact/exposures, no conspicuous
seams or style mismatch, and measured native pacing before acceptance.

## Consequences

The artist can inspect and revise timing/drawings locally, without rendering a
movie or changing the saver host. Technical bounds/tests protect mechanics but
do not replace artistic review. See [Screensaver authoring](../development/screensaver-authoring.md)
for the source-backed production method and executable workflow.

## Subsequent scope

[ADR-0408](0408-place-live-saver-instruments-in-directed-world-scenes.md) extends
the scene contract and records the rejection of the historical two-setting art.
The current candidate and its limitations are described in the authoring guide.
