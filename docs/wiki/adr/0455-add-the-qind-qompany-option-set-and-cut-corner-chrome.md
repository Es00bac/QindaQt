# ADR-0455: Add the Qind Qompany option set and a cut-corner chrome vocabulary

- **Status:** Accepted
- **Date:** 2026-11-15
- **Owners:** Themes, Decorations, Compositor chrome, Shell presentation, Controls
- **Supersedes:** None
- **Superseded by:** None

Extends [ADR-0206](0206-theme-schema-v2-surfaces-motion-and-decoration-themes.md)
(one more optional theme field), [ADR-0207](0207-decoration-themes-are-their-own-documents.md)
(three more optional document fields), [ADR-0264](0264-window-button-styles-are-data.md)
(a sixteenth style row), [ADR-0281](0281-split-deck-container-title-and-container-names.md)
(the split deck drawn with cut corners), [ADR-0223](0223-one-stock-profile-per-distinct-feel.md)
(a fourteenth stock profile) and [ADR-0125](0125-host-desktop-zone-applets.md)
(a second desktop-zone applet).

## Context

The owner asked for a complete appearance for QindaQt based on his game *Qind
Qompany: Origin of Species*: layout, themes, window and container chrome in
the title-tab manner on both, wallpapers, and whatever widgets the look needs,
with the global menu required, nothing in common with the shipped looks, and a
desktop that neither wastes space nor strips itself bare.

The game already has an interface language, "workshop issue": equipment a
company issued and a crew repaired by hand. Its marks are flat navy enamel
plates with corners cut at 45 degrees, a fine bone line inset from the edge, a
marigold stripe on the left edge of whatever is in use, embossed label tape,
seams drawn as a hairline with three stitches, and bone keycaps with a heavier
bottom edge. None of that can be authored today:

- Every corner in the decoration painter, the container renderer and the shell
  panels is a rounded rectangle; a theme can change the radius, never the shape.
- A title tab is filled with one color. Nothing marks the window in use except
  that color, and the only title texture is ADR-0124's weathering.
- The fifteen button styles have no key-shaped plate.
- Panel dressing other than the token material exists only for one panel id
  (`bliss-taskbar`), and a theme cannot ask for a dressing.
- The task list shows a container as one button. The container is QindaQt's
  distinguishing feature, and the panel hides its members.
- The desktop zone hosts exactly one applet, by a plugin-id test in QML.

The existing Corner Bar layout and its Qinda Marigold themes already give a
yellow title tab without a global menu. The new set must not be a recolor of
that.

## Decision

1. **Shape is data.** Two optional fields are added, both defaulting to the
   shipped behavior:
   - theme schema v2 root `cornerStyle`: `round` (default) or `chamfer`. It is
     the shell's surface shape: panels and applet chips. It is published in the
     theme map only when it is `chamfer`.
   - decoration document `cornerStyle`: `round` (default) or `chamfer`. It is
     the shape of window and container chrome, so a user can still pair any
     color theme with any decoration document.

   A chamfer cuts a corner at 45 degrees by the surface's radius. A window's
   title tab is cut at its top-left corner. A window body is square, because
   the compositor cannot clip client content to a cut. A container's name tab
   is cut top-left, its card deck top-right, and each card top-left.
2. **The livery stripe is a title dressing.** Decoration document
   `titleDressing`: `plain` (default) or `livery`, with an optional
   `liveryColor` that falls back to the color theme's accent. A livery title is
   flat and clean; on the window in use it carries a 4 px stripe down its left
   edge and a fine inset line that starts to the right of the stripe. A focused container's name tab carries the
   stripe in the container's own identity color
   ([ADR-0139](0139-identity-borders-focus-and-rolled-up-badge.md)). Focus is
   therefore a stripe, a lifted fill and a line, never color alone.
3. **A sixteenth button style, `keycaps`.** Bone keys with a darker skirt along
   the bottom and a navy legend; the face takes the action's color on hover and
   the key travels one pixel when pressed. A one-pixel rim in the skirt color
   keeps a key legible when the document is paired with a light title. It is
   one more row for the one style painter, with its own fill, and is offered in
   both Appearance menus. No preference key is added.
4. **Three painted primitives join `QindaQt.Controls 1.0`**: `ChamferPlate`,
   `StitchSeam` and `LabelTape`. They are C++ painted items because the Controls
   import allowlist excludes `QtQuick.Shapes`. They hold no state and read no
   token: the caller passes every color, so QST-1 remains the only palette
   authority. Every cut corner, seam and tape in the shell is one of these.
5. **Plate dressing follows the theme, not a panel id.** When the theme map
   says `cornerStyle: chamfer`, every panel is an opaque plate with an inset
   line and stitched seams between its zones, and applet chips are bare at
   rest, a cut plate on hover and a striped plate when selected. This is a new
   derivation beside `dockMode` and `lunaMode`, and unlike them it survives a
   renamed or copied panel and applies to any layout.
6. **Three presentations, selected per applet instance**: the clock's `tape`
   (date and time as a strip of label tape), the workspace switcher's `rungs`
   (desktops as the rungs of a ladder) and the task list's `roster`. In the
   roster a window is a plate and a container is one taller plate that holds an
   icon for each member, always marked by a stripe in the container's color; a
   click on a member activates that window.
7. **The chapter card is a desktop-zone applet.** `chapter-card` draws the day
   of the year on label tape, the weekday, the date and the time on a plate in
   a corner of the panel work area. It takes no input and holds no capability.
   `DesktopSurface` gains a dispatch for it beside desktop icons.
8. **The option set.** Two color themes, `qind-qompany` (dark) and
   `qind-qompany-seawall` (light), name each other as twins and pair with the
   `workshop-issue` decoration document. The `qind-qompany` profile, "Ledger and
   Roster", has a 28 px top panel (system menu, focused window, global menu,
   tray, status, tape clock) and a 48 px left panel (launcher, pins, roster,
   rungs, gather, show desktop). Seven wallpapers are bundled: five paintings
   in the manner of the game's look targets and two procedural badge plates.
   A packaged saver, The Lantern, holds the three night paintings still for
   the idle screen and the lock screen ([ADR-0400](0400-discover-packaged-saver-scenes-and-options.md)).
   The document authors the active title color and leaves the inactive one to
   the color theme, so an unfocused tab recedes on a dark theme and on a light
   one. The themes name Fira Sans; signage text uses Barlow when it is installed and
   the theme family otherwise.

Nothing about the default theme, the default layout, any shipped theme,
document or profile changes.

## Consequences

- Counts move: 25 to 27 themes, 6 to 7 decoration documents, 15 to 16 button
  styles, 13 to 14 stock profiles, 37 to 38 applet manifests, 14 to 21 bundled
  wallpapers, one to two installed savers, and 5 to 6 layouts that show the
  global menu. The contrast and derivation gates pinned 21 themes while 25
  shipped; they now pin the true 27. The built-in gates (theme catalog,
  contrast, decoration shapes, stock-profile invariants, icon coverage) cover
  the new files.
- Every new field is omitted from chrome maps and theme maps at its default,
  so published maps, saved snapshots and the pixel-pinned styles are unchanged.
- A cut corner exists in four painters (window frame, window shadow, container
  frame, split deck) that must agree with the input cutout. The window side
  keeps one tab-width function; the container side keeps one silhouette.
- When a decoration document authors a title color but no inactive title
  color, the inactive color now comes from the color theme's own decoration
  block before falling back to the active color. No shipped document was in
  that position before this one.
- A window body cannot be cut, so a chamfer chrome has square window corners.
  This is a limit of clipping client content, recorded here so nobody "fixes"
  it by cutting into an application's pixels.
- Plate dressing is opaque by design. A panel's translucency quick setting has
  no effect while a chamfer theme is selected.
- Fira Sans is a dependency of the desktop package from revision r55. Barlow is
  not packaged: where it is missing the signage falls back to the theme family,
  so the look loses some of its lettering, not its function.
- A chapter card moved to the top-right corner can overlap the shortcut note
  card, because nothing publishes the note's rectangle to the desktop surface
  yet. The default corner cannot; the card's `avoidRect` seam is in place.
- The roster shows which windows a container holds, not how they are tabbed
  or split: the task rows do not carry that structure.
- The wallpapers are raster paintings at 1672 x 941, like the rest of the
  bundle; the two badge plates are rendered by `tools/render-stitched-ring` at
  2560 x 1440 and can be rendered at any size.

## Verification

Recorded in [Qind Qompany](../shell/qind-qompany.md#verification).

## Revisit when

The compositor can clip a window to an arbitrary outline (then a body may be
cut too); applications adopt the cut-corner primitives (they would move from
shell dressing into QST-1); or a second theme wants a different dressing, at
which point `cornerStyle` should become a small dressing vocabulary rather
than a growing enum.
