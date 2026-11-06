# ADR-0415: Bend registered limbs with canonical attachment art

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0413](0413-direct-registered-limb-motion-and-coherent-exposure-inspection.md)
  and [ADR-0414](0414-reuse-painted-parts-with-parented-joints-and-facial-exposures.md)

## Context

The cook's withdrawal translated an entire arm400 stage pixels. Rotating that
whole layer instead swung clothing across the required CRT. A rigid skin cutout
opened a crack at the cuff. The painted arm needs a small continuous bend while
its attachment stays fixed. A replacement finger drawing must also preserve
the original sleeve's ink.

## Decision

A drawing performance may supply `deformation` with a registered pin-space
`pivot: [x,y]` and increasing `transition: [x0,x1,y0,y1]`. `channels.bend` maps a
score value to degrees, clamped to ±10. The mesh's rotation weight is the product
of smooth X/Y transitions: either coordinate below its start leaves the vertex
fixed, and both above their ends apply the full local rotation. This is limited
skin/cloth attachment motion, not perspective reconstruction or whole-scene UV
distortion. Ordinary drawings keep the previous default behavior.

`PaintedLevel` renders this optional bend with a64×40 vertex grid. All geometry,
pivots, weights and texture lookups share registered pin space. Each cropped,
scaled image's rectangle is projected there before composition. The mesh covers
the union of the canonical and current drawing, preserving new silhouette
extents. A crop, pin or uniform-scale change cannot relocate the elbow.

An optional increasing `replacement: [x0,x1]` interval keeps drawing zero below
the start and the currently exposed drawing above the end. The seam is feathered
spatially between them. It never dissolves solid poses over time. This allows
the cook's hand release to change while retaining the canonical cuff/forearm.
Omitting the interval retains normal full-drawing replacement. All source PNGs
remain unchanged and all cels remain predecoded before scene readiness.

The new optional `joint`, `jointTransition` and `jointReplacement` properties
extend the existing passive GUI-thread painted-level boundary. They have inert
defaults and borrow only score-derived visual values. The existing compiled
animation resource embeds the vertex/fragment pair; no library, image-writing
process, service, installation or independent clock is added.

The authoring validator rejects nonfinite pivots, collapsed transition/replacement
intervals and combinations with a rigid cutout or head-region replacement.
Reduced motion disables the bend and holds drawing zero through the existing
performance contract. Software rendering uses ordinary cels without procedural
bending; it does not qualify this GPU effect's appearance.

## Consequences and verification

The main kitchen withdrawal now uses one continuous elbow bend after shared
support, with the existing drawn finger release. Its four cameras hold their
authored compositions. The in-world CRT remains visible; later camera movement
must serve a staged action rather than add default creep.

Geometry checks cover the same registered joint across distinct crops, pins and
scales, clamping and reduced motion. Authoring checks reject invalid joint
metadata. Native Vulkan review compares the sleeve across the release: two
checked regions remain within one8-bit channel value while the hand moves.
Readiness/cadence/telemetry and Studio gates remain applicable. This establishes
bounded rendering and continuity evidence, not finished acting, unseen anatomy,
physical scanout quality or twenty completed anime scenes.

See [native authoring](../development/screensaver-authoring.md) and the primary
[Qt ShaderEffect mesh/uniform contract](https://doc.qt.io/qt-6/qml-qtquick-shadereffect.html).
