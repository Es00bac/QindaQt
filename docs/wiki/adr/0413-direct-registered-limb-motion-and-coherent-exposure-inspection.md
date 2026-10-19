# ADR-0413: Direct registered limb motion and coherent exposure inspection

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0410](0410-edit-drawing-exposures-and-registration-in-the-local-workbench.md)

## Context

Changing whole handover drawings changed the bowl's size and its contact with
the hands. A rigid prop needs one registered drawing while the separate arms
approach, support and withdraw. Frozen exposure inspection also mixed a selected
drawing time with the current playhead's spatial pose, hiding contact defects.
Generated keys can move nominally unchanged joints and must be registered and
inspected rather than trusted by filename or requested pose percentage.

## Decision

A Neon drawing level may map `x`, `y`, `rotation` and `scale` to named score
channels. Names are bounded ASCII identifiers of at most80 characters. X/Y are
world-pixel offsets at the registered pin; rotation is a degree offset from the
optional static orientation; scale multiplies placement uniformly. Missing or
nonfinite values use zero offsets/rotation and scale1. The presentation clamps
orientation to±180 degrees and placement scale to0.05–4. Reduced motion uses
the static placement. Raw crops, pins and cel scales remain unchanged.

The scene snapshots only its required channels with the camera and drawing
clock when the requested picture is ready. While retaining an old complete
picture, it retains that picture's pose too. Channel names are derived when the
asset definition changes; scenes without channels do not allocate per-frame
performer maps. No independent clock, body/architecture UV deformation, media
decoder, physics process or new service authority is introduced.

The source workbench edits bindings and base orientation in **Motion**, and can
create named tracks with explicit cel/continuous timing. Existing keys retain
their clock unless an explicit clock is supplied. Binding a name does not create
a score key or save either document. All changes remain drafts until validated
save. The existing independent source fences and interrupted multi-file-save
limitation remain in force.

The passive GUI-thread `Score::poseAtTrackValue` query evaluates all channels in
the current cut at one continuous, strictly monotone reference track value.
It changes no playhead, document or signal state. Missing, cel-quantized, held,
nonmonotone, out-of-range or nonfinite queries return an empty map. Neon queries
`scene.seconds` for frozen exposure inspection and reports an unmappable frame
instead of silently borrowing another time's motion. The registration pane can
still inspect any drawing independently of the active cut.

`tools/register-animation-drawing.py` is optional offline source tooling using
Portage-provided Pillow/NumPy. It reads bounded PNGs and a user-chosen stable
patch, measures bounded translation/uniform scale and emits suggested raw-pixel
crop/pin/scale metadata with error and limit indicators. Atlas cells and known
source scale are supported. It never edits or writes PNGs, auto-saves metadata,
installs software, or approves anatomy/contact. Its numerical samples are for
measurement only. Keep moving fingers/cloth out of the stable patch and inspect
the result natively; a low patch error cannot establish a convincing performance.

## Evidence and remaining boundary

Focused tests cover pinned transformed coordinates, reduced motion, coherent
frozen poses and cut invalidation, nonmutating forward/reverse clock queries,
refused ambiguous queries, saved binding/orientation round trips, explicit track
clocks and numerical registration including transparency and half-resolution
cells. Native frame review remains necessary for occlusion, finger/rim contact,
weight, model consistency and ordinary-speed acting. The kitchen and the other
nineteen settings remain unfinished production work; this decision is not
artistic acceptance or permission to enable the default-off package.

See [native authoring](../development/screensaver-authoring.md).
