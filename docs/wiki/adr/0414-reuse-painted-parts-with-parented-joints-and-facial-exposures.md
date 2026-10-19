# ADR-0414: Reuse painted parts with parented joints and facial exposures

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0413](0413-direct-registered-limb-motion-and-coherent-exposure-inspection.md)

## Context

Independent full-character generations change faces, clothing and proportions
when only an eye or hand should move. Registering planted boots cannot repair
that drift. The owner requested reusable layers, separate eyes and mouths,
better framing and deliberately timed actions. The process critique recommends
one short native proof before more assets or editing infrastructure.

## Decision

Neon drawing levels may optionally carry a `cutout` definition. Scene-owned
`CutoutFigure.qml` reuses one unchanged canonical PNG through native Qt Quick
Shapes texture fills. No new library, installed dependency, clock, image-writing
process, video player or editor is introduced.

Paths, pivots and facial-patch placement use raw source pixels. Up to eight
named parts rotate by bounded ±10-degree score values around fixed joints.
A part's optional integer `parent` must name an earlier part; absent/-1 means
the figure root. This ordering refuses cycles. Child joints and facial patches
inherit their parent's transform. The parent's odd-even fill removes immediate
children; an optional smaller `hole` leaves a painted neck/cuff underlap to
prevent cracks during rotation. Authors must inspect overlapping boundaries
and avoid incompatible overlapping masks.

Each joint may own up to eight facial patches, each with up to eight registered
PNG crops and a 24fps held exposure sheet starting at frame zero. Patch `at`
coordinates register its crop in the canonical drawing. An optional patch
channel supplies a small 0.85–1.15 vertical scale about its own pivot for a
subtle expression/breath. This does not implement speech or phoneme synthesis.
The validator caps total resident drawings per figure at 64, SVG path text at
4096 characters, finite path coordinates at ±8192, and channel names at 80 ASCII
characters. All crop references retain the package's existing confinement.

The scene snapshots joint/patch channels with its already retained camera and
acting pose. All canonical/patch textures must be decoded before readiness.
There are no Qt animation objects or independent oscillators. Reduced motion
uses zero joint angles and facial drawing zero while telemetry remains active.
Outer placement/rotation/scale keep the existing drawing-level contract.

## Consequences and verification

The separate six-second `acknowledgement.json` study uses a fixed customer
camera, eye lead/blinks, a neck joint, parented elbow/wrist and a slight mouth
settle. Its real system/display readings remain in the painted CRT. The main
35-cut edit remains unchanged; the study is additional source, not accepted
finished animation or a new completed location.

Geometry tests check fixed neck/elbow pivots, inherited wrist attachment,
parented facial transforms, independent exposures and reduced-motion freezing.
Metadata tests reject cyclic/forward parents, invalid pivots/paths, out-of-crop
eyes and exposures beyond the shot. Native GPU frame inspection and ordinary
speed review remain necessary: these contracts cannot certify convincing acting
or high-budget anime quality. A source mask cannot supply unseen anatomy or a
new perspective; those still need targeted drawings.

Subsequent [ADR-0415](0415-bend-registered-limbs-with-canonical-attachment-art.md)
updates the main kitchen's withdrawal and camera holds. The six-second study
remains a separate alternate score, without advancing accepted-scene counts.

See [screensaver authoring](../development/screensaver-authoring.md) and
[Qt ShapePath texture fills](https://doc.qt.io/qt-6/qml-qtquick-shapes-shapepath.html#fillItem-prop).
