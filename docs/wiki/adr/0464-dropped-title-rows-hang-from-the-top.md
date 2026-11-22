# ADR-0464: Dropped container title rows hang from the top of the screen

- **Status:** Accepted
- **Date:** 2026-11-22
- **Owners:** Hybrid chrome
- **Supersedes:** None
- **Superseded by:** None
- **Amends:** [ADR-0463](0463-auto-hide-maximized-title-bars.md) (how a dropped container row is painted)

## Context

[ADR-0463](0463-auto-hide-maximized-title-bars.md) lets a maximized container
hide its shared title row and drop it down over the content from the top of
the screen. The overlay showed the row's ordinary title band there: the same
pixels as the attached row, which is drawn standing on the container's frame.

The owner reported that this looks wrong, most of all with the BeOS-style
(Corner Bar) themes. The band carries a few rows of the frame body below the
title row so that antialiasing is not left behind in the body
([ADR-0383](0383-coalesce-compositor-change-signals-and-repaint-titles-in-the-title-band.md)).
Dropped over the content, those rows showed:

- on a split-deck (Corner Bar) row, the body's top edge running across the gap
  between the name tab and the deck: a line hanging below the row, attached to
  nothing;
- the 3 px focused-member cue along the bottom of every row;
- a stub of the frame's side edge.

The row's corners were also wrong for its position: rounded on top, where it
meets the screen edge, and square underneath, where it meets the content.

## Decision

`ChromeRenderer` gains a title-row placement, `Attached` (unchanged) or
`DroppedFromTop`. A dropped row is the attached row turned upside down:

- its outline is the attached outline above the body, flipped about the
  middle of the row. Rounded or cut corners face the content, and the square
  edge faces the top of the screen. Buttons, names and tab cards keep their
  plan geometry; only the outline is flipped;
- a split-deck row gets a rail one frame line thick along the top, across
  the gap. It takes the place of the body's top edge, so the two pieces hang
  from the screen edge instead of standing on the frame;
- nothing is painted below the row: no body edge, no member focus cue, no
  dividers. Every paint step is clipped to the dropped outline or skipped.

`ChromeOverlayRaster` renders its band at a placement it holds apart from the
plan. The body is always rendered `Attached`, so changing the placement
repaints the band alone. `KWinSceneChromeOverlay` sets `DroppedFromTop`
whenever the container's row is auto-hidden, because that band is shown only
while it drops. Hit testing and the reveal geometry of ADR-0463 are unchanged.

## Consequences

- A dropped split-deck row reads as one bar hanging from the top of the
  screen, and nothing hangs below it. A dropped classic row keeps a thin
  outline along its bottom edge and its rounded lower corners; the thick
  focused-member cue is gone.
- The gap rail is painted but, like the gap, it is not chrome for input: a
  press on it reaches the content under it.
- The band of an auto-hidden container is not the attached band, so the
  ADR-0383 promise that band over body reproduces one full render holds only
  for `Attached`. The dropped band is never stacked on its body.
- `ChromeRenderer::paint()` keeps its three-argument form; the placement is a
  separate overload so already-built consumers keep their symbol.
- Windows are unaffected: a dropped window bar is the window's own decoration
  (ADR-0463).

## Revisit when

- A container row can be dropped from another edge (a bottom panel, a
  rotated output), when the flip would need a direction.
- The owner wants a dropped row to look different from the mirrored attached
  row, for example with a shadow over the content.

See [Hybrid container chrome](../architecture/hybrid-chrome.md#auto-hidden-maximized-title-bars).
