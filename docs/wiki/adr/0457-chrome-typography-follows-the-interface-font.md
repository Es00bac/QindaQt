# ADR-0457: Chrome typography follows the interface font

- **Status:** Accepted
- **Date:** 2026-11-15
- **Owners:** Decorations, Compositor chrome, Hybrid chrome
- **Supersedes:** None (refines the handlebar button rule of ADR-0131)
- **Superseded by:** None

Extends [ADR-0081](0081-project-confirmed-appearance-into-window-chrome.md)
and [ADR-0092](0092-project-confirmed-palette-into-compositor-ui.md) (the confirmed
appearance projected into chrome),
[ADR-0127](0127-preview-window-chrome-and-toolkit-through-one-painter.md) (one renderer for previews and
live windows), [ADR-0264](0264-window-button-styles-are-data.md) (button styles
as data) and [ADR-0131](0131-contained-window-handlebar-and-wheel-roll-up.md)
(the contained-window handlebar).

## Context

Changing Settings, Appearance, Font size grew every app that reads
`QindaQt.Tokens` but not window titles or container chrome. A window title used
KDecoration's `settings()->font()`, and container chrome (`ChromeSplitDeck`,
`ChromeShadedBadge`, the icon chip) measured and painted with a bare `QFont()`,
the compositor process's own default font. Neither follows
`fonts.family`, `fonts.pointSize` or `accessibility.textScale`.

Separately, under a theme whose decoration document picks the `keycaps` button
style (Qind Qompany "workshop issue"), a window inside a container showed
macOS-style red, yellow and green dots on its handlebar while the container's
own tab showed keycaps. ADR-0131 drew miniature stoplights on every handlebar
regardless of the effective button style.

## Decision

### Where chrome typography comes from

`KWinChromeAppearance` reads `fonts.family`, `fonts.pointSize` and
`accessibility.textScale` on its existing appearance scope (the keys already
exist in schema v2, so an older resident service accepts them) and projects one
**chrome typeface**: the family, at `fonts.pointSize x accessibility.textScale`
points (the QST-1 body size, clamped like `AccessibilityInputs::normalized()`).
It exists only once a Settings1 snapshot has carried `fonts.pointSize`; before
that, and after a rejected snapshot, it is unset and every surface keeps its
fallback font.

- Windows: the typeface travels in the per-window `qindaqtChromePalette` map as
  `fontFamily` and `fontPointSize` (omitted when unset, so an untouched map is
  byte-identical). `decorationCaptionFont()` resolves it; `QindaDecoration`'s
  KDecoration font is only the fallback. The theme's caption weight rule
  (`captionWeight`) is kept.
- Containers: `ChromeStyle::typeface` (`ChromeTypeface`) is measured by the plan
  builder (`ChromeSplitDeck::titleFont(typeface)`,
  `ChromeShadedBadge::labelFont(typeface)`), set on the painter by
  `ChromeRenderer::paint`, and carried on the icon-chip request and plan. Because
  one value is measured and painted, a tab is never sized for one font and drawn
  in another.

Both update live: the appearance controller already re-publishes on a font,
size or text-scale change, and the decoration re-lays out on the palette-property
change.

### Growth rule

A window's effective title height is
`max(authored height, ceil(font line height + DecorationTitleFontPadding))`,
with a 4 px padding, computed in `decorationTitleHeight()`. Borders, input
shape, caption rectangle, button centering, chamfer cut and shadow all read that
one function. At the shipped 10 pt the authored height (24 px) wins, so the bar
is unchanged; at 16 pt it grows to hold the text. With no typeface the height is
the authored one.

Container rows are different: their thickness (28 px) is baked into the scene
solver's content insets, the aspect lock and the rolled-up strip, which are fixed
when the session starts. Growing them live means re-solving every container's
member frames. Until that is designed, container text is **fitted** to its row
(`ChromeTypeface::fittedTo`): it follows the preference up to the size the row
holds and is never clipped. See Consequences.

### Handlebar button style

A contained window's handlebar follows the effective window button style the
way a full title bar does. The solid traffic-light family (`traffic-lights`,
`symbols`, `dots`) keeps the 8 px stoplight dot it always drew; every other
named style (keycaps, gel, outline, bevel, tile, tab, bold, chunky, pills, wide,
minimal, flat, glyph) paints through the shared style painter in the handlebar's
12 px cell. This supersedes ADR-0131's statement that every handlebar carries
miniature stoplights; its layout, hit cells and drag region are unchanged.

## Consequences

- Window titles, tabs, the split deck, the rolled-up badge and icon-chip labels
  follow the QindaQt interface font and its size and scale settings.
- Windows grow their title bars for large text. Container rows do not yet; text
  shrinks to fit the 28 px row (about 13 pt for a typical sans family).
- The handlebar still has no caption, so typography changes nothing about its
  height (14 px); its controls follow the button style only.
- The Settings appearance preview paints through the same functions. To show the
  typeface it must set `fontFamily` and `fontPointSize` on the chrome it
  paints; until it does, it keeps `frame.font`.
- Adding `fonts.*` keys to the appearance scope means a service that rejected
  them would also reject the theme scope. The keys predate this change, so no
  shipped service does.

## Verification

- `qindaqt.chrome-typography`: map round trip and omission, malformed keys,
  caption font, height at 10 pt equal to the authored height and growth at 16 pt,
  handlebar keycaps and the dot family.
- `hybrid-chrome.typeface`: title, badge and chip fonts follow the typeface, the
  renderer paints with it, fitting never exceeds the row.
- `compositor.chrome-appearance-palette`: family x size x scale, an absent or
  rejected snapshot, and the map keys.

## Revisit when

Container rows should grow with the text: the scene solver's insets, the aspect
lock, the shade strip and a live reflow of every container must then derive from
one metrics value.
