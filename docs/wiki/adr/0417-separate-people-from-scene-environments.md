# ADR-0417: Separate people from scene environments

- Status: Accepted
- Date: 2026-10-19
- Supersedes: ADR-0416's use of an unmatched walking figure in the main alley edit

## Context

The owner rejected people baked into background art, mixed character styles,
and the new walking figure's perspective and scale. A kinematically consistent
mannequin does not establish a match to the painted scene camera. Repainting
characters for each attempted action also changes their appearance and wastes
their existing detailed drawing.

## Decision

Neon separates physical people, including androids and crowd groups, from its
environment presentation. Existing character PNGs remain unchanged and supply
registered texture pixels selected by bounded source-coordinate SVG silhouettes.
The clean environment has no physical people. Printed portraits, advertisements,
sculpture and stored disassembled robot components remain environment props.

Each silhouette Shape owns its Image fill provider as a child. Qt's URL-keyed
image cache can share immutable source data between people and held objects.
Do not put providers in a separate scene Repeater: that Repeater can delete an
Image while a Shape still holds its provider through the next polish, causing
`QQuickShapeCurveRenderer::setFillTextureProvider` to dereference a dead item
on an ordinary full-screen scene cut. Provider lifetime must enclose renderer
lifetime; presentation still uses the existing two-slot scene residency. Masks cannot independently rescale,
translate or change camera; people, props and live instruments share the layout
canvas and the directed camera. Clean/foreground raster sizes allow at most one
pixel of rounding; character textures retain the exact original canvas.

An optional foreground mask separates the driver's body from the original cab
equipment. A held foreground object can follow the person inspection group.
Drawing levels explicitly distinguish people, animals and props. No new scene
timer, runtime image processing, network request or3D engine is introduced.

Studio adds composite, environment and people inspection, including bounded
`--inspect-layers` offline capture. Normal Preview restores the composite.
The installed screensaver has no new telemetry-off or layer-isolation setting.

The optional local `refine-neon-people` authoring helper uses existing
Portage-provided Qt/OpenCV development packages. It compiles only into an ignored
build directory, reads original PNGs and an authored seed, and suggests SVG
metadata. It never writes a source PNG, installs software or runs in playback.
Zero search margin preserves the authored silhouette; a1–12px search refines
edges through local GrabCut. Results require native visual inspection.

The rejected walking figure remains available only through the explicit
`walk-reference` layout and `walk-study.json`. It is absent from the main score.
Its invented camera has not been calibrated to the alley and must not be
described as correct perspective or finished acting.

## Consequences

Twenty settings and their existing kitchen views can be inspected without their
people. Asset prompts/hashes are retained in the people-separation production
receipt. The `peopleReview` value records environment-separation inspection,
not artistic acceptance or a completed performance. Some visible masks retain
occluding prop/background fragments; their fine boundaries and underlap art
need work before articulated motion. Hidden limbs are not reconstructed by a
silhouette. Most people still hold their drawing.

This is a layer repair. High-quality acting, a matched3D stage/camera, additional
drawn poses and the20-scene animation acceptance remain open. Source/canvas,
readiness, provider ownership and subject-isolation checks are automated; native
captures establish visible composition, and uncaptured playback separately
measures cadence. Neither a passing test nor a clean environment establishes
broadcast-quality animation.

The renderer, validation and offline edge helper remain separate components;
the authored scene catalogue contains data rather than new rendering/policy
logic. No hand-written production code file crosses the decomposition limit.

See [Screensaver authoring](../development/screensaver-authoring.md) and
[Screensaver runtime](../architecture/screensaver-runtime.md).
