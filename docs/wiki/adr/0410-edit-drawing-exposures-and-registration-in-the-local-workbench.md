# ADR-0410: Edit drawing exposures and registration in the local workbench

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0407](0407-author-native-animation-with-bounded-scores-and-painted-cels.md)
  and [ADR-0409](0409-retain-ready-scene-assets-and-prefetch-the-directed-successor.md)

## Context

The local workbench could edit score tracks but not the drawing exposure sheet,
pins, actor placement or physical glass corners. Manual JSON work was slowing
actual contact corrections. Reference-conditioned drawings also need individual
uniform registration without changing crop coordinates or stretching anatomy.
Loading every drawing for an entire performance in every view wastes decode and
texture residency even when the drawings are never exposed in that cut.

## Decision

The noninstalled Studio owns a separate `ProductionDocument` for the local Neon
catalogue. It projects plain asset values to the preview and keeps unsaved
mutations in memory. Its drawing panel edits exposures, pins/uniform scale,
foreground placement and glass corners; registered onion comparison exposes
drift. Previewing one exposure may override acting time while preserving the
chosen view. It supplies no new installed service or desktop preference.

Save runs the repository's fixed Python validator asynchronously with a staged
candidate and an explicit trusted local package. The process is bounded to five
seconds. Read-only `--bundle` emits exactly the source, derived index, score and
manifest paths; only those four known files may be written. The source must
still match the version opened, and all four inputs must remain unchanged while
validation runs. Each output uses `QSaveFile`. This is per-file atomicity, not a
multi-file transaction: a partial save stays dirty and requires retry or index
regeneration. Temporary candidates and child processes are cleaned up on close.
The installed animation library and scenes never launch this process.

Scene layouts may carry up to eight independently registered performers. The
foreground is a real separation between `behind` and `front` drawing layers.
Per-cel scale is uniform and does not change source crop dimensions. Registered
region replacement also requires identical scale. Views carry only the exposure
drawings their cuts need; this bounds cold decode and texture residency without
retiming or omitting visible action. A reused background or alternative drawing
set is not an additional location.

Scene/successor synchronization coalesces after dependent QML bindings update.
Requested readiness also requires the shown identity to match the request.
Offline capture rechecks readiness after its settle turn and records requested
and displayed asset diagnostics for every exported frame. A delayed-ready
red/green fixture failed before the capture repair; actual native cut exports
verify the intended view at the exact kitchen boundaries.

## Consequences

The workbench remains a source-build tool, not an installed product dependency.
The existing generator remains the authority for source assets, geometry,
exposure bounds and derived files. Save tests cover invalid geometry without
writes, valid exposure/registration round trips, unchanged PNG/score bytes and
refusal to overwrite an external source edit. None of these checks approves the
animation. The kitchen rebuild and the other nineteen settings still require
ordinary-speed artistic review.

See [authoring](../development/screensaver-authoring.md) and
[module boundaries](../architecture/module-boundaries.md).
