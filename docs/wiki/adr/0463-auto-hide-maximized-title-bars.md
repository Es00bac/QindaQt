# ADR-0463: Auto-hide maximized title bars

- Status: Accepted
- Date: 2026-11-20
- Supersedes: None
- Amended by: [ADR-0464](0464-dropped-title-rows-hang-from-the-top.md) (a dropped container row is painted hanging from the top of the screen)

## Context

A maximized window keeps its title bar, and a maximized container keeps its
shared title row, as rows permanently taken from the work area. On a layout
with a global-menu panel that is two bars of chrome above the content. The
owner asked for an option, for windows and for containers, that hides the bar
while maximized and drops it down from the top of the screen when the pointer
goes there: over the content like an auto-hidden panel, not above it, so
nothing is resized or pushed down when it appears.

Two facts shape the design. KWin neither paints nor routes input to a
decoration that reserves no border, and a decoration cannot paint outside its
borders, so a window's own bar cannot be laid over its client by KDecoration.
And a container's content insets are one fixed layout metric that the scene
solver, the plan builder, the shade strip, the aspect lock and the outer-frame
reconstruction all bake in.

## Decision

Add two Settings1 keys, `appearance.windowMaximizedTitleBar` and
`appearance.containerMaximizedTitleBar`, each `shown` (default) or `auto-hide`.
They are behaviour, not look: Appearance offers them beside the title-bar
options as **When maximized**, and choosing a theme does not reset them.
The compositor subscribes them through a fourth purpose-scoped Settings1
client, so an older resident service costs only this option (ADR-0129).

**When the bar is shown.** `TitleRevealPolicy` is a pure state machine. A
hidden bar has a *trigger zone*: its window's column from the top of the
output down through the first two rows of the place the bar drops into. With a
panel above the window the zone is the panel; without one it is the screen
edge. A pointer that rests in the zone for 140 ms drops the bar; one that only
crosses it does not, so travelling to the application's own top row shows
nothing. The bar stays while the pointer is in the zone or on the bar, lingers
320 ms after it leaves, and is dismissed at once by a press elsewhere. A press
that began on the bar holds it, and no bar drops while a button is down, so a
drag that reaches the top edge keeps its owner. The slide is 130 ms, instant under reduced
motion. `KWinMaximizedTitleReveal` watches the pointer through a KWin input
spy, so it sees motion a filter consumed and never consumes anything itself,
and presents at most one bar.

**An ordinary window.** In auto-hide mode `QindaDecoration` reserves no
border, so the client fills the maximize area, and publishes the bar's height
as `qindaqtTitleOverlayHeight`. `KWinWindowTitleOverlay` calls the
decoration's own `paint()` into a scene image that is a child of the window's
`WindowItem`, cropped so it slides out from under its top edge, and sets
`qindaqtTitleOverlayRevealed` while it is shown. `KWinInteractionFilter`
offers it the mouse events no QindaQt router claimed, and it forwards them to
the decoration and to KWin's title handling exactly as KWin's own decoration
filter does for a bar with real borders. The dropped bar is therefore the
window's real title bar: its buttons, context menu, double-click, drag out of
maximize and wheel roll-up all work unchanged. While hidden the decoration
exposes no title rectangle, so a wheel or a touch over the client's own top
rows is the client's.

**A container.** The layout metric does not change. A fully maximized
container's outer frame instead starts the row's height (29 px) above its
maximize area, so the members fill the area and the row's published plan
geometry lies above it. `ChromeTitleReveal` records that offset and how far
the row has dropped. The scene overlay paints the title band that much lower,
cropped the same way, and only while it drops; `KWinChromeManager` maps every
hit test through the same value, so the row is addressed exactly where it is
painted and not at all where its plan lies. Leaving that state puts the row
back inside the area: a title drag restores under the dropped row, a resize
starts from the area, a roll-up places its strip inside the area, and an inset
maximize never hides its row.

## Consequences

- A maximized window or container gains the rows of its title bar. Nothing is
  resized, moved or re-laid-out when the bar appears.
- Only QindaQt's server decoration can do this. Client-decorated windows draw
  their own header and are unaffected, as is any other KDecoration theme.
- A container's outer frame may now lie partly outside its work area. Code
  that needs the visible frame of a maximized container must add
  `HybridContainerPlacementController::maximizedTitleOffset()`.
- The pointer cursor over a dropped bar is whatever the client under it last
  set. KWin picks the cursor from pointer focus, which stays with the client,
  and offers a plugin no override outside mouse interception.
- The bar is revealed by a pointer. A touch-only session has no gesture for it
  yet; the task list, shortcuts and the window menu still reach every action.
- Accessibility rectangles of a hidden container row report the plan
  geometry above the work area.
- A dropped window bar forwards presses, motion and the wheel, but not the
  modifier-click window commands KWin's own decoration filter also runs.
- `Compositor1` `Capabilities` gains the diagnostics object `hybrid.titleReveal`.

## Rejected alternatives

- **Give the bar border rows while it is shown.** That resizes the client on
  every reveal and puts the bar above the content, which is what was asked not
  to happen.
- **Move a maximized window's frame up by the bar's height.** KWin owns a
  maximized frame and re-applies it on every work-area change.
- **Paint a second, compositor-drawn title bar for windows.** It would have to
  re-implement the buttons, menu, double-click and drag that the decoration
  already has, and would drift from it.
- **Per-container content insets.** Every consumer of the fixed metric would
  need the container's state, including the code that rebuilds an outer frame
  from member frames.
- **Reveal without a dwell.** A pointer on its way to a browser's tabs would
  drop a bar over them.

See [Hybrid container chrome](../architecture/hybrid-chrome.md#auto-hidden-maximized-title-bars),
[Window containers](../architecture/window-containers.md) and
[Appearance settings](../apps/appearance-settings.md).
