# QindaQt System Monitor

System Monitor is a native QindaQt application for watching a machine work
and for managing the processes doing the work. It belongs alongside the
bundled editor, terminal, and file manager.

## Everything at once

The window is a dashboard, not a set of tabs. Processor, memory, storage,
network and processes answer each other — a disk that is saturated and a
process that is writing are one observation, not two — so all of them are on
screen together, and the reading you need is never one click away behind
another view.

- **Processor:** the whole-machine trace, then every logical CPU with its own
  load bar and, where the hardware reports one, its temperature. Underneath:
  load average, current clock, uptime, and how many processes exist.
- **Memory:** used, cached and available as separate bars, plus swap. They
  are separate on purpose — on Linux, cache counts as used but is available
  on demand, and reading one bar as the other is the most common way people
  misdiagnose a machine.
- **Storage:** how full each filesystem is, and how hard each block device is
  being worked. Space and traffic are two questions about two different
  things — a mount point and a device — so they are two lists rather than
  rows implying a mapping that is not there.
- **Network:** received above the line, sent below it, on one shared scale so
  the two directions are directly comparable.
- **Processes:** filter, sort, fold into a tree, and act. Each row carries a
  small trace of its own recent CPU use.
- **Graphics:** GPU utilization, video memory, temperature and power, from
  whatever the installed driver exposes.
- **Sensors:** every hwmon/thermal sensor the machine exposes, grouped by
  chip or device (see [Sensors](#sensors)).

Every reading is coloured by its magnitude, so a core at 95% and a filesystem
at 98% look urgent without your having to read the number first.

## Rearranging it

Panels are dock panels. Drag a panel's header to move it to another edge, to
stack it with another panel, or to tear it off as a floating panel; drag the
seam between panels to resize them. **Layout → Reset arrangement**
(`Ctrl+Shift+R`) puts everything back, and **Layout → Show every panel**
(`Ctrl+Shift+A`) restores anything closed.
Your arrangement is remembered between sessions.

The process table is the centre and cannot be closed — it is the panel this
application would be pointless without.

**Open this panel in its own window** on any panel starts a second instance
showing only that panel, so you can keep the disk graph beside a build
terminal. The windows are independent: each samples on its own, and closing
one leaves the others running. This is also what `--panel` does from a
terminal:

```sh
qindaqt-system-monitor --panel network
```

Panel names are `dashboard`, `cpu`, `memory`, `disks`, `network`,
`processes`, `hardware` (the Graphics panel) and `sensors`.

## Graphs

Every time-series graph (processor, memory, storage throughput, network,
graphics, sensor trends) is the same chart component, drawn from history
held in the application's C++ ring buffers. Each panel header has a
**display options** button (sliders icon) that opens a popover with that
graph's options:

| Option | Choices |
|---|---|
| Style | Line, filled area, stacked area, bars, step; network adds mirrored |
| History | 30 s, 1 min, 5 min, 15 min |
| Scale | Auto, or fixed 0-100% (percentage graphs) / logarithmic (rate graphs) |
| Grid lines, Legend, Smoothing | on / off |

Stacked area sums its series, so it is offered where that is honest: memory
plots applications and cache (which add up to used memory) when stacked, and
used memory with cache drawn over it otherwise; network stacks received and
sent. **Mirrored** (the network default) draws received above a centre line
and sent below it on one shared scale. A graph whose scale is auto prints its
current ceiling in the corner. A gap in the data stays a gap; it is never
drawn as zero.

The processor panel can show per-core load as the bar grid or as a
**heatmap** (cores down, time across, coloured by load), using the same
history window as the processor graph.

## Single readings

CPU total, memory used, and GPU busy, memory, temperature and power can each
be shown as a **number**, a **bar**, a **radial gauge** or a **sparkline with
the value**; choose it in the owning panel's options popover. Magnitude
colouring is the same in every form.

## Sensors

The Sensors panel lists every sensor from hwmon, grouped by chip or device
(two identical chips are told apart by their address). For each sensor:

- the eye-off button hides it; the panel's options (or the "N hidden" button)
  bring hidden sensors back;
- the options button chooses number, gauge or **trend graph** (a graph shares
  the Sensors panel's trend-graph style and history window), and edits the
  warning and critical thresholds;
- thresholds default to the driver's own `*_max` (warning) and `*_crit`
  (critical) where it publishes them; a value above a threshold turns the
  reading and the card's border amber or red whatever the magnitude colour
  says. A sensor with no published limits and none set is never threshold-
  coloured. "Use the device's own limits" drops your values.

The panel option **Temperature unit** switches every temperature between
degrees Celsius and Fahrenheit. Thresholds are kept in Celsius, so changing
the unit never moves them.

## Customizing and resetting

All display options are per user and remembered between sessions, in the same
settings store as the dock arrangement. **View -> Reset display options**
(`Ctrl+Alt+D`) puts every graph, reading and sensor choice back to its
default; **Reset this graph** in a popover resets only that graph. Reset does
not move panels (**Layout -> Reset arrangement** does that). A stored value
that is not valid (an edited file, a newer version) is ignored rather than
trusted.

## Screen sizes

The dashboard is built for 1280x720 up to 3840x2160 at scale factors 1, 1.5
and 2, with no horizontal scrolling and no clipped figures. Sizes come from
the theme and from the room available, not pixel counts: the initial panel
sizes are fractions of the window (clamped), the per-core grid and the sensor
grid choose their column count from their width (about one column per
170-240 logical pixels, up to eight and six), and graphs take a share of
their panel's height, so a 4K window shows more columns and taller graphs
rather than the same small content stretched. A panel too short for all its
rows (memory and storage at 720p) scrolls vertically instead of squeezing
rows together. If you have moved or resized a panel, your arrangement wins;
the window-size fitting applies only to panels still at their default size.

### Large desktop text

The window is judged in text units (window size divided by the desktop body
font size), because 1280 px is 98 body-widths at 10 pt but only 53 at 18 pt.
Panel size floors, the core and sensor column widths, chart minimums, process
table column widths and its column-hiding breakpoints are all authored for the
12 px reference body and scale with `Tk.Theme.font.body / 12`. When the window
is under about 90 x 48 body units the dock is replaced by one scrolling column
of framed panels (`StackedDashboard.qml`): every panel stays whole and the
column scrolls. 1280x720 at 10 pt and 2560x1440 at 18 pt keep the dock;
1280x800 at 13 pt and 1920x1080 at 18 pt stack. Dock drag, hide and persisted
layout apply only to the docked arrangement; **Layout -> Reset** does nothing
while stacked. Single-panel windows (`--panel`) are unaffected: they were
already one panel that scrolls.

## Managing processes

Select a process to see its command line, resource use, thread count, nice
value and state, and to act on it. **Terminate** asks it to exit; **Kill**
stops it immediately and loses unsaved work; **Pause** and **Continue**
suspend and resume it. The **Nice** field changes scheduling priority —
lower runs sooner, and going below zero needs privileges. The same actions
are on the right-click menu of any row.

Actions are bound to process identity, not to a PID alone: a PID is reused,
and a signal sent to a recycled number would hit whatever inherited it.

Use the filter to match on name, command line, user or PID. The tree button
folds processes under their parents; the user button narrows the table to
your own processes.

## Where the menu is

The menu goes to the desktop's global menu in the top panel when the shell
offers one, and the window draws no menu bar of its own. Without a global
menu — another desktop, or the panel not running — the same menu appears in
the window instead. Both are built from one catalog of commands, so they can
never offer different things, and the keyboard shortcuts work either way.

## Controlling the sampling

**View → Pause updates** (`Ctrl+Alt+P`) freezes sampling while keeping what
is already on screen. **View → Refresh now** (`F5`) takes one sample. The
interval — Fast (`Ctrl+1`), Normal (`Ctrl+2`) or Relaxed (`Ctrl+3`), at
500 ms, 1 s and 3 s — trades freshness for sampling work. Hardware readings are collected on their own, slower
cadence: GPU and sensor files are slower to read than procfs, and some of
them wake a device.

## Reading the numbers

CPU percentages use the whole machine's capacity as 100%, in the process
table too. Memory in the process table is resident memory (RSS); shared
pages appear in more than one process, so adding those rows does not give
the machine's used-memory total.

Disk and network figures are rates in bytes per second, and use binary units
because every counter behind them is binary. The first reading establishes a
baseline, so a rate is unavailable until a second sample exists.

**An unavailable reading shows a dash, never a zero.** "This process did no
I/O" and "procfs would not tell us" are different statements about your
machine, and so are "this GPU drew no power" and "this driver does not
report power". Missing process I/O permissions, unsupported driver counters
and absent sensors all stay blank.

The filesystem list hides mounts with no meaningful capacity — the
pseudo-filesystems and the one-megabyte credential mounts — because twenty
rows of "0 B free" bury the four mounts worth watching. The eye button in the
Storage header puts them back.

## Implementation boundary

The [detachable-view decision](../adr/0108-compose-system-monitor-from-detachable-views.md)
defines ownership, and
[ADR-0220](../adr/0220-rebuild-the-system-monitor-on-qindatk.md) records why
the interface is QindaTK. Linux sampling and process actions belong to the
app's core; GPU and sensor adapters to its hardware module. The interface
consumes published snapshots and process models and never reads procfs
itself. Sampling runs away from the GUI thread and retains bounded history.

History, display preferences and sensor policy live in the application's
`charts/` module ([ADR-0449](../adr/0449-draw-monitor-graphs-with-one-chart-component-and-persisted-preferences.md)):
a ring-buffer history store fed by both samplers, a validated preference
model, a sensor catalog, and the two painted items (chart, heatmap). QML only
presents them. The layout and rendering tests load the real `Dashboard.qml`
against fake telemetry at each target size.

`--grab <file.png>` renders one frame and exits, which is how the interface
is reviewed and tested without a display.

## Installing and opening System Monitor

The Gentoo package is `gui-apps/qindaqt-system-monitor` in the QindaQt
overlay. It depends on the desktop's shared runtime and on
`dev-libs/qindatk`, and installs its own executable, launcher and icon. It
does not replace the compositor.

```sh
emerge --ask gui-apps/qindaqt-system-monitor
qindaqt-system-monitor
```

Open **QindaQt System Monitor** from the application launcher, or run the
command above. A desktop restart is not needed after installation.

## Design and data references

Counter semantics follow the kernel's
[procfs documentation](https://www.kernel.org/doc/html/latest/filesystems/proc.html)
and [I/O statistics reference](https://www.kernel.org/doc/html/latest/admin-guide/iostats.html).
AMD readings follow the driver's
[monitoring interface](https://www.kernel.org/doc/html/latest/gpu/amdgpu/thermal.html).
NVIDIA readings use NVML when it is already installed with the driver.
Installing System Monitor does not install or change a graphics driver.
Intel engine utilization is not currently collected.

## Follows the desktop theme and text size

This app composes `ApplicationTokenSession` in `main()` and its root QML
instantiates `QindaQtTheme {}`, so Settings → Appearance (theme, font) and
Accessibility text scale change its colours and text size live
([ADR-0460](../adr/0460-publish-qst-tokens-from-every-qindatk-first-party-app.md)).
Without Settings1 it keeps QindaTK's built-in look.
