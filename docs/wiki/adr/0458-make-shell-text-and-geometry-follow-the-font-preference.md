# ADR-0458: Make shell text and geometry follow the font preference

- **Status:** Accepted
- **Date:** 2026-11-15
- **Owners:** Shell presentation, Shell surfaces
- **Supersedes:** None
- **Superseded by:** None

Extends [ADR-0120](0120-panel-translucency-and-blur.md)'s rule that the
shell reads one published token truth, and the QST-1 type ramp in
[Design tokens](../architecture/design-tokens.md). Refines the status-tray
projection of the StatusNotifier applet.

## Context

The owner reported that text in every QindaQt surface is too small and that
Settings → Appearance → Font size does not fix it. Apps that read
`QindaQt.Tokens` already follow `fonts.pointSize` × `accessibility.textScale`
(the QST-1 `type` ramp, in points). The shell did not:

- about forty QML sites hard-coded `font.pixelSize`/`font.pointSize` (clock,
  menus, notifications, desktop icon labels, the chapter card, the Start menu);
- every string that names no size (plain `Label`, `Menu`, `Button`) inherits the
  process's application font, which nothing set;
- a panel's thickness is authored in the profile (Ledger 28 px, Roster 48 px),
  so even text that did follow the preference had a fixed box to clip against;
- the status tray drew the KDE Xwayland Video Bridge (`Status: Passive`, an
  unresolvable icon name) as a boxed "X".

## Decision

1. **Type-ramp rule for the shell's own surfaces.** Shell QML takes every text
   size from `Tokens.type` (`caption`, `body`, `subtitle`, `title`,
   `display`), in points, never from a literal. A role is used when its default
   size is within about one pixel of the old literal; otherwise the size is a
   multiple of `Tokens.type.body` (for example the chapter card weekday is
   `body * 3.3`, today's 44 px). At the shipped 10 pt / 1.0 setting every
   surface renders within one pixel of before.
2. **Unsized text follows too.** `ShellTokenPublisher` scales the application
   font by `body / 10` from the size the process started with, on every
   publication. A larger setting therefore grows every string that does not
   name a size when it is created (popups, menus and windows made after the
   change; Qt does not re-resolve an already-built unsized `Text`), and the
   default is the identity. Text that must change live reads `Tokens.type`.
3. **One growth factor for geometry.** `growth = max(1.0, body / 10.0)` where
   `body = basePointSize × textScale` (`ShellLayout::PanelTextGrowth::factor`;
   QML uses the same expression on `Tokens.type.body`). Text never shrinks a
   panel: below 10 pt the factor is 1.
4. **A panel's effective thickness follows it.** The shell runtime solves,
   reserves and paints a panel at `round(authored × growth)` (clamped to the
   profile schema's 192 px ceiling). The conversion happens in exactly one
   place, `ShellRuntimeApplication::reconcileSurfaces`, from the confirmed
   preference, so the layer-shell exclusive zone, the surface size, the
   visibility inventory, the desktop work-area reservation and the painted
   panel always agree; a confirmed font change re-reconciles live. The stored
   profile and the Customize editor keep the authored value. For a 28 px
   panel the effective thickness is 28 / 34 / 42 px at 10 / 12 / 15 pt. Dock
   tile sizes are user-chosen and are not scaled.
5. **Shell furniture scales by the same factor.** Plate and rung metrics,
   desktop icon tiles, the chapter card tape, popups and notification
   surfaces (`NotificationSurfaceLayoutPlanner` takes the factor) multiply
   their authored 10 pt dimensions by `growth`, so a larger label gets a larger
   container instead of clipping.
6. **Passive tray items are hidden.** Per the StatusNotifierItem specification
   a `Passive` item is dropped from the tray projection before the presentation
   cap and the overflow count; a tray holding only Passive items reads as
   empty. This tray has no expanded view to show them in. An item with no
   descriptor (unknown status) is kept. An item whose icon name does not
   resolve and that ships no pixmap renders the theme's `application-x-executable`
   icon; the flat boxed placeholder remains only for a theme without it.
7. **Evidence.** `qindaqt-shell-preview` takes `--point-size` and
   `--text-scale`, feeding the same `AccessibilityInputs` the production shell
   takes from Settings1.

## Consequences

- Raising the font size (or text scale) visibly grows panel text and the
  panels holding it; at the default the desktop is unchanged.
- The screensaver runner reads `fonts.pointSize` and `accessibility.textScale`
  on its existing purpose-scoped client (both keys exist in schema v2) to scale
  its telemetry panel.
- Authored panel thickness stays the profile contract; effective thickness is
  derived state and is never persisted.
- New shell QML must not introduce literal font sizes; review treats one as a
  defect.

## Revisit when

- QST-1 grows a `headline` role or a geometry scale of its own; the shell
  should then take its growth factor from there instead of `body / 10`.
- A tray overflow or "show hidden items" view exists, at which point Passive
  items belong in it.
