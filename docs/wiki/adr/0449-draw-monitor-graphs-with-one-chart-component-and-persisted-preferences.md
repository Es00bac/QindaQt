# ADR-0449: Draw monitor graphs with one chart component and persisted display preferences

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** System Monitor
- **Supersedes:** None
- **Superseded by:** None

## Context

[ADR-0220](0220-rebuild-the-system-monitor-on-qindatk.md) built the monitor on
QindaTK, whose `Tk.Graph` draws only line and filled-area series from arrays
that every panel filled from QML. Readers asked for several chart styles,
other single-reading displays, a per-sensor panel with thresholds,
customization that survives restarts, and a layout that works from 1280x720 to
3840x2160. Doing that with per-panel QML graphs would duplicate sample
storage in each panel and give every graph its own option handling.
Alternatives considered: extending `Tk.Graph` (outside this module's
ownership, and the toolkit is a separate package); QtQuick Shapes with a QML
item per sample (per-sample item creation); a second preference file.

## Decision

1. **History is C++.** `HistoryStore` holds named channels in fixed-capacity
   `RingSeries` buffers with their own timestamps, fed by MonitorEngine
   snapshots and hardware samples. Charts ask for a time window resampled onto
   a column count, so series of different cadence share one axis and a long
   window is downsampled in C++. QML keeps no sample arrays.
2. **One chart component.** `ChartItem` (a `QQuickPaintedItem`) paints line,
   area, stacked, bars, step and mirrored styles with grid, scale (auto, fixed,
   log) and smoothing; `HeatmapItem` paints the cores-by-time view. `Chart.qml`
   adds the scale label, legend and the options read from preferences; every
   graph in the application uses it. Drawing is one repaint per history update
   with no per-sample scene items.
3. **Preferences are a validated C++ model, persisted with the dock
   layout.** `DisplayPreferences` owns scopes (graphs, single readings,
   per-sensor, global), their defaults and allowed values, and stores only
   non-default overrides as one JSON string in `QSettings` under
   `qindaqt/system-monitor/display/prefs`, next to the dock arrangement's
   `qindaqt/system-monitor/layout`. There is no second store. Invalid stored
   data is dropped value by value. QML reads `Prefs.options(scope)` and writes
   `Prefs.setValue`; a single command in the catalog (`view.reset-display`)
   resets everything.
4. **Sensor policy is separate.** `SensorCatalog` groups the sampler's sensors,
   merges preferences, converts units for display only and computes threshold
   levels. The hardware sampler publishes `chip`, `group` and, when hwmon
   provides them, `max` and `crit`; absence means "no default threshold".
5. **Layout is derived, not fixed.** Initial dock extents are clamped
   fractions of the window, re-fitted once when the window size settles for
   panels still at their default size; grids choose columns from width.

## Consequences

- The toolkit's `Tk.Graph` is no longer used by the monitor (`Tk.Sparkline`
  remains in the process table). The chart items are application code and
  must be kept in step with the style names `DisplayPreferences` validates.
- History memory is bounded (2048 samples per channel; about 15 minutes at the
  fastest interval).
- Per-process history stays in the process table model; only machine-level
  channels are in the store. Per-interface network history starts when the
  window opens (the engine seeds only aggregate history).
- New options need a default and a domain in `DisplayPreferences`, a control
  in the panel popover, and a test row; the layout and chart tests load the
  real dashboard at 720p to 4K and fail on overflow, QML warnings or a style
  that does not paint.

## Revisit when

QindaTK gains styled charts that cover these needs, or the monitor needs
history across restarts (which would require persisting samples, not just
preferences).
