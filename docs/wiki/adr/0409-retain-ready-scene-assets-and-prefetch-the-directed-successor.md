# ADR-0409: Retain ready scene assets and prefetch the directed successor

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0408](0408-place-live-saver-instruments-in-directed-world-scenes.md)

## Context

The two-slot Neon pool used catalogue parity and the next catalogue entry.
Editorial cuts may revisit a setting, reorder locations or use a separately
drawn view of the same location. Parity neither identifies the needed asset nor
protects the last complete picture while a replacement decodes. Held animation
also exposed a host defect: a frame with no scene-graph changes stopped the
presentation clock until an unrelated sensor update requested a redraw.

## Decision

The passive score accepts an optional bounded `layout` identifier per cut and
projects `upcomingShot`: the first following cut with a different scene/layout
identity, wrapping within the selected setting. One-asset sequences have no
successor. Missing layout retains the original scene asset. This is a value
projection; the score does not load images or own a timer.

`SceneResidency` is a GUI-thread, two-slot identity/readiness policy. A completion
must carry its exact slot and asset key; stale completions are ignored. The
current complete asset remains resident until the requested replacement is
ready. Only then may its slot prefetch the directed successor. There is no third
slot, catalogue parity or forced replacement to make prefetch progress.

Neon distinguishes requested `assetsReady` (offline export) from retained
presentation readiness. The retained picture keeps its last camera and acting
time for at most two seconds of advancing host time while the replacement
loads. Reduced motion does not extend this grace period with a frozen clock.
Missing current artwork restores the host's required live telemetry fallback.
The inactive scene receives frozen motion inputs and a brief 80 ms texture
warmup instead of a perpetual hidden animation. Physical canvas dimensions come
from the layout; the historical 1672×941 canvas remains compatible.

`SaverSurface` requests a window update after a host-clock advance while the
surface is effectively visible. The next advance still requires a compositor
frame presentation; there is no independent scene timer. A hidden greeter's
saver must not keep requesting frames. Static held-drawing fixtures verify both
continued visible time and quiescence after hiding, without a sensor or animated
time label masking the defect.

Rigid architecture and foreground silhouettes use intact images. Whole-picture
water/body UV deformation is removed. Material motion needs authored separations
or masks; it must not bend walls, counter edges or character anatomy.

## Consequences and evidence

The host fixture failed before the presentation repair and passes after it.
Score/residency/real-scene fixtures cover reordered and returning cuts, distinct
views, delayed and stale readiness, a 21-entry wrap and retention without a third
asset. These establish loading/timing contracts, not the artistic quality of any
drawing or performance. Neon remains a default-off production study.

See [authoring](../development/screensaver-authoring.md) and
[runtime ownership](../architecture/screensaver-runtime.md).
