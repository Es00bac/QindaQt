# ADR-0404: Sample aggregate telemetry off the render thread

Status: Accepted; candidate implementation, release gates pending.

Date: 2026-10-17

## Context and decision

Screensavers must display actual system and monitor readings without moving
procfs, sysfs, subprocesses or device discovery into the compositor/render loop.

The public SystemTelemetry module owns one low-priority worker and allows at
most one queued sample. Blocking LinuxTelemetryReader is a separate plain reader
with injected proc/sys roots for offline fixtures. The GUI receives bounded
aggregate maps and a 60-sample CPU history at 1 Hz. All output views share the
process model. Shutdown joins the worker; generation fences retire old results.

CPU deltas exclude guest double counting. Network rates use one actual default
route interface; physical disk counters exclude partition duplication. Counter
resets, device changes and suspend gaps longer than ten seconds invalidate
rates. Missing sensors are absent, never synthetic zero. GPU readings identify
their DRM device. Battery selection excludes peripheral/gamepad batteries.
Sampling performs no process inventories, network requests or credential reads.

DisplayTelemetry belongs to its output window and borrows the process Display1
client. The physical mode/scale come from a current exact-connector public
snapshot. Qt render buffer size, rounded render DPR and advertised Qt refresh
are distinct from those values and measured render frame swaps. Frame swaps do
not prove physical presentation or jitter-free playback. Sampling wall cost,
render pacing and actual video cadence require separate measurements. Live probe
results can validate fields, not certify animation quality.

See [Screensaver runtime](../architecture/screensaver-runtime.md).

Live windowed QA also establishes that rounded QScreen DPR is not a buffer
receipt. DisplayTelemetry uses QQuickWindow's actual size/effective DPR for
view-buffer readings, and Display1's exact connector/current mode for the
physical monitor. The private schema preview has no Display1 owner and
correctly shows unknown physical mode rather than inventing it from Qt.
