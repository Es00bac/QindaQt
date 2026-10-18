# ADR-0411: Follow current power truth and project honest scene instruments

- Status: Accepted
- Date: 2026-10-18
- Extends: [ADR-0404](0404-sample-aggregate-telemetry-off-the-render-thread.md)
  and [ADR-0408](0408-place-live-saver-instruments-in-directed-world-scenes.md)

## Context

One repeated console design did not make equipment feel specific to its setting.
Small source type was difficult to read after projection. Fresh/stale truth also
needed an explicit age. A fixed animation rate could work against the user's
power profile; changing that policy must not restart a performance or sampler.

## Decision

SystemTelemetry publishes read-only `sampleAgeMilliseconds` from CLOCK_BOOTTIME,
including suspend. Before a sample and after stop it is−1. The existing host
sampling tick notifies age even while a worker is pending; no scene timer or new
polling worker is introduced. Trusted scenes may consume the optional plain
`telemetryAgeMilliseconds` scalar alongside their existing value projections.
Legacy scenes remain compatible. Unknown is never fabricated as zero.

Neon uses service CRT, CPU-trace, load-meter, dispatch, status-board and memory-bank
presentations inside its registered equipment. Very wide housings reflow into a
dedicated readable strip. All use the same host snapshot, actual units and clear
stale status/age. A CPU trace is labeled as host CPU history, not a patient's
biological signal. Needles and memory cells represent actual percentages and
hide unknown needles. GPU0 means the first sampled GPU, identified by its device
name; it does not assert renderer-device identity. The physical Display1 mode
and actual view buffer/render rate remain distinct. Instrument component
readiness participates in artwork readiness, preserving mandatory fallback.

The authored equipment design is the default; a confirmed saver option may
select another presentation across locations. Existing phosphor choices remain.
The scene has no telemetry-off option and no independent animation timer.

`automatic` animation rate uses only a Ready current-owner Power1 snapshot:
power-saver24, balanced30, performance60 frames/s. Without a known profile it
uses current battery24/AC60 source truth, then fresh telemetry's discharging24
or charging/full60 fallback. Unknown/stale power chooses30. Explicit quiet24,
balanced30 and smooth60 remain overrides. Tidal and Neon declare automatic as
their new default; existing saved manual choices remain valid.

The process-shared environment starts its read-only Power1 client only for an
animated automatic scene. It never changes a profile, acquires a hold or controls
power. Profile/telemetry events update only the frame cap; the active clock's
epoch and sampler interval stay intact. Teardown disconnects reconciliation
before stopping readers so shutdown notifications cannot restart collaborators.

## Evidence and limits

Policy fixtures cover manual choices, profile precedence, source fallback and
stale/invalid truth. Clock fixtures verify cap changes do not reset time. Scene
fixtures cover all designs, age propagation, unknown values and hidden unknown
needles. Native instrument captures inspect real projection/readability.
These checks do not establish physical scanout smoothness, suspend correctness
or completed animation. Default-off Neon acceptance remains unchanged.

See [runtime ownership](../architecture/screensaver-runtime.md) and
[authoring](../development/screensaver-authoring.md).
