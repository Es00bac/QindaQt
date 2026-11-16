# Qind Qompany

Qind Qompany is an opt-in appearance for the whole desktop, based on the
owner's game *Qind Qompany: Origin of Species*: two color themes, a decoration
document, a layout, three applet presentations, a desktop widget, seven
wallpapers and a screen saver. Nothing about the default theme or layout changes; the set appears
when a user selects it. The decisions are recorded in
[ADR-0455](../adr/0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md).

## The look: workshop issue

The game's interface is equipment a company issued and a crew repaired by
hand. The desktop takes its five marks and nothing else from it.

| Mark | On the desktop |
| --- | --- |
| Enamel plate | Flat opaque navy surfaces whose corners are cut at 45 degrees, never rounded, with a fine line inset from the edge. No gradient, gloss, blur or glow. |
| Livery stripe | A solid stripe on the left edge of whatever is in use: the focused window's title tab, a focused container's name tab, the active roster plate, an open panel chip. |
| Label tape | Embossed capitals on a dark tape with notched ends: the panel clock and the day count on the chapter card. |
| Seam | A divider is a hairline with three short stitches at its start: between panel zones and on the chapter card. |
| Keycap | Bone keys with a heavier bottom edge and a navy legend: the window buttons. |

Focus is always a stripe, a lifted fill and a line together, never color
alone.

## Themes

| Theme | Id | Canvas | Surface | Raised | Text | Accent |
| --- | --- | --- | --- | --- | --- | --- |
| Qind Qompany (dark) | `qind-qompany` | `#0A1218` | `#13212B` | `#1E3341` | `#F3EBDD` | marigold `#F6BE4A` |
| Qind Qompany Seawall (light) | `qind-qompany-seawall` | `#E7E0D1` | `#F3EBDD` | `#FCF8F0` | `#13212B` | teal `#12695F` |

Both are schema v2, name each other as light and dark twins
([ADR-0284](../adr/0284-themes-name-their-light-and-dark-twins.md)), author
`cornerStyle: chamfer`, keep every surface opaque and unblurred, use a 2 px
control radius, and pair with the `workshop-issue` decoration document. The
names are the game's: night, navy, bone and marigold are its interface tokens,
and the light twin is the chalk, bone tile, navy enamel and teal trim of its
sea-cliff road. Title tabs stay navy enamel in both, as signage does in
daylight: the window in use has a `#1E3341` tab in either theme, and a window
not in use recedes, to `#13212B` on the dark theme and to slate `#4A5C66` on
the light one. The document authors the active color and the themes author the
inactive one.

The themes name **Fira Sans**, which the desktop package depends on since
r55. Signage text (the tape clock, the rungs, the chapter card) uses
**Barlow** when that family is installed and the theme family otherwise;
Barlow is not packaged yet.

## Window and container chrome

The `workshop-issue` decoration document can be paired with any color theme
from Appearance. Its fields are specified in
[theme schema v2](../reference/theme-schema-v2.md#decoration-theme-documents).

- **Windows** have a title tab. Its top-left corner is cut, and the window in
  use carries a marigold stripe down the tab's left edge and a fine inset
  line. A full-width title bar, where a user chooses one, is cut and striped
  the same way. The strip
  beside the tab is clear and clicks pass through it
  ([ADR-0277](../adr/0277-theme-choice-and-corner-tab-input.md)). The body is
  square: the compositor cannot clip an application to a cut corner. A
  double-click on the tab rolls the window up to its icon.
- **Buttons** are the `keycaps` style, on the left of the tab: bone keys with a
  darker skirt. A key takes its action's color under the pointer and travels
  one pixel when pressed.
- **Containers** use the split deck
  ([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md))
  with cut corners: the name tab is cut top-left and, when the container is
  focused, striped in the container's own color; the card deck is cut
  top-right; each card is cut top-left. A double-click on the name tab rolls
  the container up. A contained window's handlebar is cut top-left as well.

## Layout: Ledger and Roster

The `qind-qompany` profile has two panels and wastes neither edge.

| Panel | Where | Holds |
| --- | --- | --- |
| `issue-ledger` | top, 28 px, full width | system menu, the focused window's name, its whole menu; then tray, voice, agent usage, system status, clipboard, notifications and the tape clock |
| `issue-roster` | left, 48 px, full height | launcher, pins; the roster of windows and containers; the desktop rungs, gather and show desktop |

The global menu is shown, so application menus leave their windows. Horizontal
space is the plentiful dimension on a wide display, so everything that grows
with the number of windows lives on the left edge, and the top edge is left to
the menu. The desktop zone holds icons down the right side and the chapter
card in the bottom-left corner.

The pairing with the theme is advisory, as for every layout: selecting the
layout does not change a saved theme, and the plate dressing follows the
theme, so the layout works with any theme and the theme dresses any layout.

## Plate dressing

When the selected theme authors `cornerStyle: chamfer`, every panel of every
layout is painted as a plate: an opaque `bg.raised` fill, one divider line on
its inner edge, a fine inset line, and a stitched seam where its start zone
ends and its end zone begins. Applet chips have no background at rest, a cut
plate under the pointer, and a striped, lifted plate while their popup is
open. A panel's translucency quick setting has no effect on a plate.

A pin in a quick-launch strip on a plate panel grows on a lifted keycap with the
accent stripe, and the bar grows an enamel name tab beside it, cut on its outer
corners, stitched at the joint and carrying the name on label tape
([Quick launch hover](desktop-controls.md#quick-launch-hover)).

## Presentations

| Applet | Setting | What it shows |
| --- | --- | --- |
| `clock` | `presentation: "tape"` | The date in capitals and the time on a strip of label tape. Horizontal panels only; a vertical panel shows the standard clock. |
| `workspace-switcher` | `presentation: "rungs"` | Each desktop as a rung; on a vertical panel the rungs sit between two side rails. The current rung is wider and filled with the accent. |
| `task-list` | `presentation: "roster"` | A plate for each window, and for each container one taller plate that holds an icon for every member. |

The roster is the reason the layout exists. A container is a movable group of
windows arranged as tabs and splits; elsewhere it is one task button. In the
roster its members are visible and each is one click away. A container plate
always carries a stripe in the container's own color
([ADR-0139](../adr/0139-identity-borders-focus-and-rolled-up-badge.md)), dimmed
until one of its windows is in use; a window plate carries the accent stripe
only while it is in use. A minimized window's icon is dimmed, and a rolled-up
window also shows a short bar inside the top of its plate. One to four members
are a column of 22 px icons, five to eight a column of 18 px icons, and nine
or more two columns; the geometry, states and input are specified in
[Task list](task-list.md#roster-presentation).

## Chapter card

`chapter-card` is a desktop-zone applet
([ADR-0125](../adr/0125-host-desktop-zone-applets.md)): a plate in a corner of
the panel work area with the day of the year on label tape, the weekday, the
date and the time. It takes no input, holds no capability, appears on the
primary display only and refreshes on the minute. Settings: `corner`
(`bottom-left`, `bottom-right`, `top-left`, `top-right`), `showDayCount` and
`format`. `DesktopSurface` creates it only when a resolved `chapter-card`
instance is present, beside the unchanged desktop-icons path.

Known limit: the shortcut note card
([ADR-0084](../adr/0084-own-the-desktop-shortcut-note-on-wallpaper-surfaces.md))
sits in the top-right corner of the wallpaper surface, and nothing tells the
desktop surface where it is yet, so a chapter card moved to `top-right` can
overlap it. The default corner cannot. The card has an `avoidRect` seam, and
its test, ready for that wiring.

## Text size

The Ledger, Roster, rungs, tape clock and chapter card follow Settings →
Appearance → Font size and the text scale
([ADR-0458](../adr/0458-make-shell-text-and-geometry-follow-the-font-preference.md)).
Their authored 10 pt dimensions (panel thickness 28/48, plate 40, rung 14-16,
tape 20) are multiplied by `max(1, body / 10)`; text uses the QST-1 type ramp.
At the default the set looks as it did.

## Wallpapers

| Wallpaper | Character |
| --- | --- |
| Origin The Climb | Blue hour over the Glass Sea: the lit colony mountain at the right, the Ring and its tether above the peak, open sea and sky at the left |
| Origin Seawall Morning | A pale overcast morning on the sea-cliff road: navy guardrail and brass caps at the right, milk-glass sea at the left; the light twin's companion |
| Origin The Lantern | Looking up the kilometre launch shaft in the rain, gallery lamps thinning toward a circle of sky |
| Origin The Marigold | The crew's marigold-yellow tram at a tiled night platform, the tunnel receding into the dark |
| Origin Glassroot | The overgrown glass dome and canopy walks at golden hour over a valley of mist |
| Origin Stitched Ring | The crew badge, a ring split and stitched with three bars, on a navy plate; the quiet one for working |
| Origin Chalk Ring | The same badge on a bone plate, for the light twin |

The five paintings follow the manner of the game's approved look targets and
keep the left half and the top band quiet for windows. The two badge plates
are drawn by `tools/render-stitched-ring` and can be rendered at any size.
Provenance, prompts and source hashes are in `data/wallpapers/ARTWORK.md` and
`docs/art/qind-qompany/`.

## Screen saver

**The Lantern** (`the-lantern`) is the set's saver and lock-screen scene: the
three night paintings held still with a slow drift, rain down the shaft, the
day of the year on label tape and the picture's name. It is described under
[Screensaver runtime](../architecture/screensaver-runtime.md#artwork-and-acceptance)
and chosen in Settings → Screen Saver.

## Selecting it

1. Settings → Appearance → Themes → **Qind Qompany** (or **Qind Qompany
   Seawall**). The card sets the theme, the scheme and the chrome together.
2. Settings → Customize → **Ledger and Roster**.
3. Settings → Appearance → Wallpaper → any **Origin** picture.

## Verification

The candidate was reviewed as `62b10b4c1` and integrated, rebased onto main, as
`682f50b19` with its review follow-up. Debug build with strict warnings.

| Gate | Result |
| --- | --- |
| New focused rows | `qindaqt.controls-plates` (also at 1.25x, 1.5x and 2x), `qindaqt.decoration-chamfer`, `hybrid-chrome.chamfer`, `qindaqt.plate-mode-offscreen`, `qindaqt.task-list-roster-qml`, `qindaqt.task-list-roster-input-qml`, `qindaqt.desktop-chapter-card`, `qindaqt.shell-plate-review`: pass |
| Data gates | theme catalog and round trip (27 themes), built-in contrast for both new themes, decoration documents (7), decoration shapes for every theme and style, stock-profile invariants (14 profiles), manifest and catalog counts (38), icon coverage, `qindaqt.wallpapers-bundle` (21): pass |
| Broad sweep | 596 shell, theme, decoration, chrome, applet, profile, controls and compositor rows: 555 pass, `compositor.kwin-plugin-nested` among them |
| Still failing, not from this change | eight `qindaqt.audio-applet-*` rows and `qindaqt.bluetooth-applet-surface` fail identically on a build of untouched main; the nested pixel suites cannot read the private compositor's `/proc` maps on this host; `compositor.production-control-read-only` times out its 20 s nested boot; `qindaqt.launcher-contract-text`, `qindaqt.dev-harness` (no `kde.portal`), the install-stage consumer row and two OBS rows were red before |
| Source and docs gates | `tools/check-source-shape` reports no new error; `tools/docs_validation.py`, `mkdocs build --strict` and `tools/import-wallpapers --check` pass |
| Independent review | two reviewers read the exact commit, one the compositor-side C++ and one the shell, data and docs: both accept, no blocking finding; their non-blocking findings are fixed in the follow-up commit |
| Installed | desktop `0.1.0_pre20261002-r55` on qinda (Portage build from source) and qinda-top (the signed binary): `qcheck` 2761 of 2761 files on each, and the installed `qindaqt-shell --list` names the layout and both themes |

The compiled shell's own preview resolves the layout and dresses both panels
from the real theme file, and the private saver fixture renders The Lantern.
Not covered: a live or nested look at the cut-corner decoration inside the
compositor. Its painter, shadow, geometry and input cutout are covered
offscreen, and the first look on a real window is when the theme is selected.
