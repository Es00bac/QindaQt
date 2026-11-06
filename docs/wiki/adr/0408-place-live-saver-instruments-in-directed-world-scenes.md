# ADR-0408: Place live saver instruments in directed world scenes

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0407](0407-author-native-animation-with-bounded-scores-and-painted-cels.md)

## Context

The owner rejected the two-setting production study after normal-speed viewing:
the walk looked like trotting, the terminal was a detached corner widget, and
the designs were insufficiently cyberpunk. At least twenty distinct scenes are
required. Contact tests and good swap intervals did not establish convincing
animation. The earlier five-setting direction is superseded by that scope.

## Decision

Root-managed saver scenes may consume three optional **value projections**:
`telemetryReadings`, `displayReadings` and `telemetryFresh`. SaverSurface retains
the process-shared sampler, per-view display provider, freshness and required
telemetry policy. It supplies no new service/client, authentication, window or
settings-authority objects through this contract. Projection happens on the GUI
thread; the existing low-priority sampler continues at1Hz off rendering.

A scene declares `telemetryEmbedded` only while its current picture and real
instrument surface are ready. The host keeps its mandatory fallback panel when
that declaration or the input properties are absent. Unknown readings remain
unknown and stale readings remain visibly stale. No telemetry-off preference is
added. This is trusted packaged QML presentation, not an untrusted-code sandbox.
Legacy `telemetryMount` packages and ordinary host panels remain compatible.

`ProjectedSurface` maps ordinary Quick content to four authored glass corners
inside the painting's camera ancestor. Scene geometry, prop housing and live
light share the same transform. Required glass stays inside the camera; narrow
outputs may deliberately letterbox instead of cropping it away.

Neon uses a bounded two-slot current/next scene pool. Future prefetch failure
cannot blank a complete current shot. Ambient movement uses continuous host time,
so a selected setting does not reset rain or water at every editorial loop.
Drawn acting uses the cut's explicit exposure time. Both are passive; no new
clock, emitter, process or sampler belongs to the scene.

Registered `PaintedLevel.animatedRegion` can hold the torso while replacing drawn
head/eye poses. Crop sizes and pins must agree; mismatches fail readiness.
Software displays complete cels and cannot qualify the GPU region composite.
Painted foreground separations supply real occlusion. Rotating components move
in their own projected plane; sampling a rotating circle out of the background
was visually rejected and removed.

The manifest choice ceiling increases from16 to32 so twenty named locations plus
All scenes fit in one selector. The64KiB manifest,24-option, root ownership,
confined-path, fixed-runner and confirmed-settings boundaries are unchanged.

## Source and acceptance

`city/scenes.json` owns artwork, instrument geometry and performance registration.
`score.json` owns direction and remains editable in Studio. Index generation
preserves existing direction and seeds only newly added locations. Different
crops/cuts never increase the location count. See [authoring](../development/screensaver-authoring.md).

The twenty original locations, drawn performances and native environmental work
are a production candidate. Most background figures still use held poses. The
Neon default-off installation gate remains until the artwork passes ordinary-speed
review and its packaging/deployment gates. Tests protect geometry, freshness,
loading, looping and bounds; audience-quality claims require actual review.
