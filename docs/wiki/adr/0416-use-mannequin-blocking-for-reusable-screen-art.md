# ADR-0416: Use mannequin blocking for reusable screen art

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0414](0414-reuse-painted-parts-with-parented-joints-and-facial-exposures.md)

## Context

The owner rejected the full collection's held figures, awkward walk and flat
vector study. Replacing a complete character drawing for each small movement
caused registration drift and consumed too much production time. The owner
proposed local 3D mannequins as rotoscope references.

## Decision

The noninstalled `tools/neon-motion-reference.py` uses distribution-provided
Qt Quick 3D to inspect one mannequin from three simultaneous fixed cameras.
Eight-second counter, terminal and walk blocks share the same rig. Two-bone
inverse kinematics preserves limb lengths; the bowl and wrists share world
coordinates. The walk has opposing arm/leg swings, weight transfer, stance,
swing and heel/toe roll. Numerical contacts are construction evidence, not
proof of natural acting. The tool exports193 poses at24fps and SVG joint guides.

Only the walk currently drives the illustrated character. The other gestures
and alternate drawing angles remain blocking references. A16-cell generated
part sheet supplies coherent reusable art. Its source PNG, editable SVG parts,
`rig.json` anchors/material and `walk.json` world poses belong to the Neon
scene package. The local authoring tool consumes the package's explicit passive
`VectorFigure.points` boundary; it does not inspect private renderer objects.
Points are named `[screenX,screenY,positiveDepth]` arrays on the GUI thread,
borrowed for one pose. The figure owns its loaders and readiness state.

`tools/build-neon-vector-cast.py` validates the restricted static SVG subset,
rig and fixed-length world clip, then regenerates JS data, standalone native
shape references and512px SVG caches. `tools/trace-animation-parts.py` converts
the source sheet to bounded flat-color SVGs using Portage-provided
Pillow/NumPy/Potrace. Source rasters remain unchanged. Runtime uses the original
painted atlas crops by default, preserving drawing detail; `vector-cache`
material uses the compiled PNGs after an SVG edit. Neither material renders
complex contours during a pose change. Qt Quick3D is an authoring dependency
for this method; Neon playback gains no3D engine or media player.

The package's `ProjectedWalk` borrows host score time and camera placement,
projects baked world joints through one fixed perspective camera and advances
the root across successive eight-second cycles. Wrapping a pose without its
root translation would teleport the character. Reduced motion holds frame0.
An inactive placement creates no character loaders. A maximum24 source parts,
193 finite poses, exact named joints, supported material and camera/lens bounds
are validated before generated data is saved. Missing decoded artwork keeps
scene readiness false through the existing host boundary.

## Consequences and verification

The laundry alley gains a14-second projected walk, retaining its painted
environment, robot cat, scene cuts and required live in-world instrument.
The standalone `walk-study.json` repeats that view for inspection. This is one
new reusable performance, not twenty finished animated settings. Character
volume, cloth, facial acting, alternate angles and artistic acceptance remain
open; no TV/film-quality claim follows from the construction checks.

Direct complex vector rendering failed the native pacing test at roughly
half a second per frame. Per-part framebuffer caching removed that cost but
retained a repeatable first-entry62–65ms hitch. Predecoded image parts remove
runtime contour work: the checked uncaptured Vulkan1920x1080 run recorded906
intervals through15.851 sequence seconds, p9518.178ms, max28.989ms and none
over50ms. Frame exports are separate and do not qualify playback pacing.
Broader edit/cut-entry, physical scanout and ordinary packaging remain separate
gates. See [screensaver authoring](../development/screensaver-authoring.md).
