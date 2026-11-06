# ADR-0418: Project saver battery readings from the power service

- Status: Accepted
- Date: 2026-10-19
- Supersedes: ADR-0411's direct battery fallback and automatic-only Power1 reader lifetime

## Context

Ordinary laptop playback had repeated70–138ms frame gaps although isolated
rendering passed. Disabling the sampler in a private diagnostic package removed
all long gaps in the same24-view run. Direct BAT0 capacity reads measured up to
65.9ms; CPU/GPU sensor reads measured below1ms. A worker prevents UI-thread IO,
but cannot prevent firmware from interrupting rendering across the machine.

## Decision

SaverEnvironment uses the existing authenticated read-only Power1 client for
battery state, composite percentage and power rate. Its aggregate Linux reader
explicitly disables battery sysfs discovery/reads. The platform reader retains
its opt-in-by-default direct mode for standalone tools and offline fixtures;
it acquires no service dependency.

The host's `readings` map combines aggregate CPU/GPU/memory/network/disk data
with current-owner Power1 battery truth. The scene receives only this value map.
Owner loss, missing Supplies capability, absent battery or unknown fields clear
those readings instead of preserving or synthesizing values. Battery rate is
the magnitude of the composite signed charging/discharging rate. Charge state
remains separate. Battery update cadence belongs to the power service; aggregate
sample age does not establish a separate battery measurement timestamp.

Power1 runs while a visible scene requires telemetry, including manual quality
and reduced-motion modes. It also runs for automatic cadence where needed.
Manual cadence still overrides profiles, and the saver never changes power
policy. Without current Power1 battery truth the values remain unknown; the
saver never silently resumes firmware polling. No user telemetry-off option is
introduced.

## Consequences

Battery display, cadence, lid/critical policy and shell indicators now consume
the same service authority. Pure projection tests cover owner loss and unknown
fields; platform fixtures cover disabled battery reads. Ordinary uncaptured
playback must be remeasured with required telemetry enabled. The diagnostic
sampler-off result is causal evidence only, never a production configuration or
acceptance claim. See [screensaver runtime](../architecture/screensaver-runtime.md).
