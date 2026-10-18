# ADR-0412: Review native animation with a clean readiness-gated preview

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0410](0410-edit-drawing-exposures-and-registration-in-the-local-workbench.md)

## Context

The editor's chrome reduced the actual art viewport and its changing time label
could conceal held-drawing clock starvation. Starting playback before drawing
decode skipped early action. Unconditionally accumulating frame intervals also
made ordinary long authoring sessions grow a report vector without requesting
a report; loading and pauses could contaminate timing evidence.

## Decision

Studio has a clean native full-screen preview (`--preview-only`, F11 or Preview).
The private full-HD QA output is1920×1080; interactive preview uses the current
display. Escape returns to editing. Clean preview enables
required live telemetry and removes guide, onion and reference overlays. It
renders the same local QML drawings and scene graph, with no media decoder.

CLI play and the Preview button wait for declared artwork readiness. A timed
run that never starts returns failure. The Studio clock explicitly requests a
visible window update after advancing, so held drawings keep time without any
GUI label; presentation still gates every next advance. This is an authoring
host repair, separate from the installed SaverSurface repair in ADR-0409.

Timing collection occurs only when a report is requested and starts with the
first ready contiguous play. Warmup is750ms from actual playback, not application
startup. Pauses end the measurement. The report bounds intervals to40000 and
detailed long-frame records to512, and identifies a limited measurement and any
enabled review capture. Normal editing has no growing timing vector.

## Evidence and limits

Focused tests cover a held preview with no time label, delayed-ready capture,
never-ready play failure and playback after delayed readiness. Native full-HD
measurement must be separate from capture, compilation and deliberate heavy
load. Individual QA runs remain at most60s; overlapping runs can cover a longer
edit. FrameSwapped intervals are not physical scanout latency, artistic approval
or a guarantee that every character drawing is convincing.

See [authoring and verification](../development/screensaver-authoring.md).
