# QindaQt Settings — Appearance route

`qindaqt-settings --page appearance` is the first-party Appearance settings
surface. It is one modular route beside the Notifications route inside the
ordinary `qindaqt-settings` Qt Quick application. The domain module
`src/apps/settings/appearance` owns validated appearance values, the QST-1
preview projection, the Settings1-backed route model, and the narrow installed
KWin-decoration controller; the executable owns only their additive route
seams. The durable composition decisions are recorded in
[ADR-0028](../adr/0028-compose-appearance-settings-through-settings1.md) and
[ADR-0160](../adr/0160-select-installed-kwin-window-decorations.md).
The route keeps its transaction state machine separate from preview projection
and divides presentation into dedicated Themes, Wallpaper, and Fonts
destinations. The destinations share one route-level draft and Apply/Revert
boundary; none imports persistence or platform APIs.

## What the route offers

One page covers the appearance preference set stored through Settings1:

| Group | Controls | Settings1 keys |
| --- | --- | --- |
| Themes | A preview window (ADR-0127) painting the previewed theme's real window chrome around Fusion controls, over the draft wallpaper; twenty-seven theme cards that choose the theme, matching light/dark scheme, and authored window/container chrome together, including three Corner Bar color and radius treatments and their dark twins (ADR-0281); **Fine tune this theme** opens the advanced controls described below; the **Translucency** and **Motion** switches; and the palette row naming each QPalette role on hover | `appearance.theme`, `appearance.colorScheme`, chrome keys below, `accessibility.reducedTransparency`, `accessibility.reducedMotion` |
| Advanced theme details | A catalog of installed native and Aurorae KWin decorations with an explicit **Use decoration** action; a **Window decoration** chooser of decoration documents (ADR-0207) painted by the shared painter; QindaQt-only application-window controls and preview while QindaQt is selected; a **Container decoration** chooser and two-window container preview (ADR-0129, ADR-0160) | KWin `[org.kde.kdecoration2]` `library`/`theme`; Settings1 `appearance.windowDecoration`, `appearance.containerDecoration`, `appearance.windowButtonStyle`, `appearance.windowButtonSide`, `appearance.windowButtons`, `appearance.windowTitleAlignment`, `appearance.containerButtonStyle`, `appearance.containerButtonSide`, `appearance.containerTabOrder`, `appearance.containerButtonGlyphs`, and the ADR-0264 title-bar options `appearance.windowButtonSize`, `appearance.windowButtonSpacing`, `appearance.windowTitleHeight`, `appearance.windowCornerRadius`, `appearance.windowTitleWeight`, `appearance.windowAppIcon`, `appearance.windowRollUpButton`, `appearance.windowTitleDoubleClick`, `appearance.containerButtonSize`, `appearance.containerButtonSpacing`, `appearance.containerTitleDoubleClick`, and the ADR-0281 `appearance.containerTitleLayout` |
| Wallpaper | A **Show on** scope (all displays or one display from a miniature of the arrangement, and all desktops or one virtual desktop, ADR-0286), bundled previews (any of png/jpg/jpeg/webp/bmp beneath the wallpaper data directories, ADR-0228), native image chooser or local path, scaled/centered/tiled mode, and the list of separate wallpapers | `appearance.wallpaper`, `appearance.wallpaperMode`, `appearance.wallpaperAssignments` |
| Text and size | One-tap **Text size** presets Small 10 pt, Standard 11 pt, Large 13 pt, Larger 15 pt, Largest 18 pt (each writes the `fonts.pointSize` draft; the 6 to 36 pt slider stays under Fonts), the effective size once Accessibility's text scale applies with a button to that route, live body and caption samples, and an **Interface density** choice (Compact, Standard, Comfortable, Spacious; ADR-0456) | `fonts.pointSize`, `appearance.density` |
| Fonts | Independent interface and installed fixed-width family pickers with live samples and saved/draft monospace state, size slider (6–36 pt), antialiasing, hinting, and subpixel choices | `fonts.family`, `fonts.monospaceFamily`, `fonts.pointSize`, `fonts.antialiasing`, `fonts.hinting`, `fonts.subpixelOrder` |

Display scale belongs to the separate **Display** route, which owns the live
output configuration. Appearance offers a direct route action rather than a
second, stored-only scale control.

The Wallpaper destination's preview and the path field read the route
model's projections, never their own resolution: the preview paints the same
`previewWallpaper` file URL the Themes preview and advanced chrome previews use, and the
path field adopts draft changes that come from the bundled grid, the "No
wallpaper" choice, the file dialog, Revert, or a baseline rebase while
leaving the user's own in-progress typing untouched.

The **Show on** scope decides what the gallery edits
([ADR-0286](../adr/0286-per-display-and-per-desktop-wallpapers.md)). With all
displays and all desktops selected it edits `appearance.wallpaper` exactly as
before, including the typed path field. Picking a display tile or a desktop
makes the gallery, **No wallpaper** and **Add image…** save a choice for that
scope in the same draft (the path field hides, since it names the everywhere
wallpaper). A line under the picker says what the scope shows and where it
comes from; **Stop using a separate wallpaper here** removes the scope's own
choice. The saved list names every choice, including displays that are not
connected and desktops that no longer exist, each with **Remove**. The route
model resolves every answer through the shared precedence, so the preview is
what the desktop paints. Displays come from snapshots of the public Display1
client the Settings process already runs (ambiguous twins are shown but not
selectable); desktop names come from a read-only workspace controller the
composition root builds (`SettingsWallpaperTargets`). Without either, the
scope simply offers less. An unreadable stored value is reported above the
picker and replaced by the next explicit choice. **Fit** stays global. See
[Wallpapers](../shell/wallpapers.md).

The wallpaper gallery combines bundled images with a user folder, defaulting to
`Pictures/Wallpapers` (using the XDG Pictures location). **Add image…** copies a
readable local image into that folder, selects its copied path in the draft,
and displays it in the gallery. **Set wallpaper** uses the existing shared
Apply transaction; Revert restores the prior selection without deleting imported
files. Imports preserve originals and use numbered names on collision.
**Choose folder…** changes the local gallery preference; **Refresh** rescans,
and ordinary file additions/removals are also watched while Settings is open.
The folder preference lives in `$XDG_CONFIG_HOME/qindaqt/wallpaper-gallery.ini`
and changes immediately, independently of the appearance draft. See
[ADR-0279](../adr/0279-keep-custom-wallpapers-in-a-user-folder.md).

The Themes preview and palette row are presentation-only. Its chrome is
`DecorationChrome::fromTheme` (the derivation the QindaQt compositor publishes)
painted by the shared decoration painter, and its client area is the Fusion
`QStyle` painted with `nativeAppearance`'s palette and the draft font. It
therefore previews the QindaQt appearance theme rather than claiming to render
an unrelated active KDecoration plugin. The preview follows the draft: a theme
card, scheme, or font change shows before Apply. Without a widgets application
(headless tests) the client area degrades to flat palette rows.

The advanced details in Themes read the real KWin decoration selection separately.
It discovers supported native plugins in qindaqt-kwin's decoration namespace
(`qindaqt-kwin/decorations` below Qt's plugin roots) and valid Aurorae theme
directories from the standard XDG data roots, but lists Aurorae themes only
when an Aurorae plugin exists in that namespace: stock Breeze and Aurorae are
plugins of stock KWin and never load in the fork (ADR-0291). Applying one choice
preserves unrelated `qindaqt/kwinrc` keys and synchronously requests KWin reconfigure.
QindaQt's renderer is shown only for QindaQt; a foreign plugin's authoritative
preview is the Settings window's own frame after apply. Container chrome is
always available because the QindaQt compositor owns that renderer regardless
of the application-window decoration plugin.

Every built-in theme authors real decoration behavior. The current catalog
contains at least four distinct families across left/right controls,
traffic-light/symbol/glyph styles, tab direction, hover glyphs, and colors.
The theme-card flow reports its wrapped height to the scroll layout, so later
cards are visible rather than existing only in the model or preview. External
legacy themes may still use the schema's unauthored compatibility fallback.
See [ADR-0159](../adr/0159-author-distinct-decoration-presets-for-every-builtin-theme.md).
Since [ADR-0207](../adr/0207-decoration-themes-are-their-own-documents.md)
a theme may instead name a decoration document from `data/decorations`, and
the two chooser keys select `theme` (follow the color theme's pairing) or any
installed document id for windows and for containers separately; the
arrangement rows still refine whichever document is in effect. The chooser
cards, the theme thumbnails and both previews are painted by the same
renderers from the draft theme, document, arrangement and wallpaper, so the
route never shows a mock of a material.

Since [ADR-0264](../adr/0264-window-button-styles-are-data.md) the **Buttons**
row of both sets is a menu of the same sixteen named styles (Lights, Flat,
Glyphs, Gel, Bevel, Blue tiles, Wide, Tab, Bold, Minimal, Pills, Dots, Outline,
Chunky, Keycaps, or the theme's own). Each is a row of data for the one style painter,
so the window preview, the container preview and the desktop draw the same
buttons. Under the arrangement rows, **Button size**, **Button spacing** and
**Double-click** appear for both sets, and windows add **Title bar** height,
**Corners**, **Title weight**, **App icon** and a **Roll-up button**. Both
sets also have **When maximized**
([ADR-0463](../adr/0463-auto-hide-maximized-title-bars.md)): **Always show**
keeps the bar where it is, and **Auto-hide** gives a maximized window or
container the bar's rows and drops the bar down over the content while the
pointer rests at the top of the screen. It is behaviour rather than look, so
choosing a theme does not reset it. The
window roll-up button and a roll-up double-click roll the window up to its
icon ([ADR-0203](../adr/0203-an-ordinary-window-rolls-up-to-its-icon.md));
maximize and minimize are the window manager's own actions. The window
double-click's **Default** is the theme's double-click where the theme
authors one (Qinda Marigold rolls up), else KWin's own
([ADR-0268](../adr/0268-familiar-desktop-experiences-are-layout-and-theme-pairs.md)),
and the container's **Default** is its theme's container double-click where
the theme authors one (the Corner Bar themes roll up), else nothing; its
**Nothing** keeps the bar inert whatever the theme says (ADR-0281). The
container section's **Title bar** row chooses **Theme**, **Shared bar** (the
classic full-width row) or **Name tab and card deck**, the split-deck row the
Corner Bar themes author
([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md)). A theme
may also put the roll-up control in minimize's place (Qinda Classic Grey)
and paint its colored title bar clean. A container
bar's height belongs to the container layout, so containers have no height
option. The rows live in `TitleBarOptions.qml`, built once per set.

The page is QST/Controls-only: QindaQt.Controls primitives, QST-1 semantic
roles, `Accessible` names/descriptions/roles on every control, radio
semantics for the scheme and enum choices, an explicit initial focus on the
first theme card, and a visible focus chain through the draft action row. A
single `QindaQt.Controls` tab strip above the form selects Themes, Wallpaper,
or Fonts at every width — glyph-first tabs on one shared rule with an accent
indicator, each explained by a tooltip and accessible description rather
than a paragraph — so Appearance does not introduce a second vertical
navigator beside the Settings Center's route sidebar. The form has a visible vertical
scrollbar, Page Up/Page Down and Ctrl+Home/Ctrl+End scrolling, and automatic
focus reveal; every forward and reverse Tab stop stays inside the compact
420×320 viewport.

## Truthful state surface

The route model projects the same Loading/Ready/Saving/Conflict/Unavailable
truth as the DND controller, extended to a draft workflow:

- **Draft** — edits accumulate locally and are validated immediately
  (installed theme, non-empty family, installed fixed-width monospace family,
  6–36 pt, 0.5–3.0 scale, no embedded NUL). Invalid fields expose per-key
  error text and disable Apply; they never reach Settings1. The monospace
  picker lists Qt's installed fixed-width families and keeps an in-progress
  typed name in the shared draft before focus moves.
- **Preview** — the draft drives one complete published QST generation, so
  the page chrome, theme previews, and font sample stay consistent. When the
  configured theme id is not installed, the page shows which theme the
  scheme preference would select instead; it never silently renames the
  stored preference.
- **Apply** — writes only the changed keys, one public single-key optimistic
  commit at a time in fixed key order. The model waits for each fresh
  authoritative snapshot before the next key, so no write uses a stale base
  revision. Per-key outcomes are reported truthfully; the sequence is never
  claimed to be atomic. A bounded accessible result ledger names every key in
  the captured sequence as Applied, Failed, Conflict, Uncertain, or Not
  attempted, so a later-key failure cannot hide an earlier durable success.
- **Revert** — discards the draft and republishes the confirmed generation.
  Revert is refused while a commit sequence is in flight. From an answerable
  Conflict it also clears conflict intent, confirmed diagnostics, and the
  previous result ledger before returning to clean Ready.
- **Conflict** — a rejected key whose authority differs stops the sequence,
  keeps the draft, and requires an explicit re-Apply (or Revert) against the
  refreshed baseline. The controls remain non-editable during the commit-
  reply-to-snapshot gap; after the same owner/epoch supplies a fresh snapshot,
  the retained draft becomes editable again. If authority already equals the
  draft, the key counts as done.
- **Uncertain/loss** — timeouts, owner replacement, and bus loss surface the
  last confirmed values, forbid writes, and never replay anything; Retry
  refreshes authority only, and a new explicit Apply is the only resubmit.
  An owner/epoch replacement between a successful reply and its authoritative
  snapshot also discards every queued key while retaining the draft.
- **Confirmed failures** — validation/persistence/rejection diagnostics stay
  visible across automatic rebaselines until a new explicit write dismisses
  them.

Draft intent is tracked per key rather than inferred from one stale draft
snapshot. Every untouched field rebases to a later same-owner or replacement-
owner snapshot; only fields the user actually edited survive. If authority
changes Wallpaper while Theme alone is edited, Apply sends Theme only and
never restores the stale Wallpaper.

## Settings Center composition seam

The executable `qindaqt-settings` composes the two current routes once per
process so [Settings Center navigation](settings-center.md) can switch pages
without discarding confirmed state:

1. parse `--page` (`notifications` unchanged, `appearance` additive,
   otherwise exit 2 with the existing diagnostic);
2. scope one public `SettingsClient` to `AppearanceKeys::scopedKeys()` for
   the appearance model and a separate client to notification quieting; each
   client owns an independent `QtSettingsTransport` so their local request
   tokens cannot collide on one signal source;
3. discover bundled wallpapers (png/jpg/jpeg/webp/bmp, ADR-0228) from `$XDG_DATA_DIRS/qindaqt/wallpapers` and the installed prefix, with earlier roots winning duplicate identities and the priority format winning a duplicate basename inside one root; choosing one writes its portable `qindaqt:<basename>` identity while a saved custom path or empty choice remains unchanged until the user edits and applies it;
4. merge every theme directory from the same search contract as the text
   editor (`$XDG_DATA_DIRS/qindaqt/themes`, then beside the installed
   executable; `--theme-directory` prepends a developer path). Earlier
   directories win duplicate IDs, while unique built-ins remain present; an
   invalid theme fails closed and no themes exits 3 instead of rendering
   token-less controls;
5. construct the KWin-decoration controller with the user's `qindaqt/kwinrc`, standard
   Aurorae data roots, and the bounded KWin reconfigure call; it performs no
   write until the user explicitly invokes **Use decoration**;
6. bind the engine-owned `QindaQt.Tokens` singleton, hand it to the model,
   and only then load `Main.qml`; one presentation-active route host
   instantiates exactly one route component with its required model property,
   while both bounded domain models remain alive. The executable adds
   the generated build QML root only when it is actually running from that
   build tree; installed/relocated runs use the prefix's `lib/qt6/qml` root
   and a relative Tokens RUNPATH, never developer import paths.

QML never consumes either settings client or transport directly. The
navigation library owns no appearance values or notification policy, and each
page receives only its own model even though both models share the process.

## Deliberate non-goals for this slice

- Settings1 Apply never mutates compositor or shell surfaces directly. The
  separate **Use decoration** action changes only KWin's documented decoration
  configuration and requests one live reload. After Settings1 Apply publishes
  a confirmed snapshot, the production shell adopts appearance preferences.
- Font families are listed from the local Qt font database for selection. The
  monospace catalog filters to fixed-width families and checks typed draft
  names against that catalog. Where Qt reports an installed family as variable
  pitch, the catalog accepts it only if its styles resolve to that family and
  representative glyph advances are equal. This admits the shipped Noto Sans
  Mono default on Qt 6.11 without offering proportional Noto Sans or a missing
  saved family as a new choice. The persisted values remain separate validated
  strings: `fonts.family` changes interface text; `fonts.monospaceFamily`
  flows through FontSettingsBridge and the Qt platform theme's `FixedFont`.
  First-party session bootstrap applies the confirmed preferences before
  application construction. A missing previously saved family stays visible
  as confirmed state so the user can choose an installed replacement.
- No multi-key atomic transactions: the public client exposes single-key
  writes only; see ADR-0028 for the batch follow-up boundary.
- No accessibility-domain coupling: text scale, reduced motion, and reduced
  transparency stay in their own route; the preview derives high contrast
  only from the dedicated theme variant.

## Verification

Focused selectors:

```sh
ctest --test-dir build/dev \
  -R '^qindaqt\.appearance-' --output-on-failure
```

- `qindaqt.appearance-values` — bundled-wallpaper discovery precedence, token round trips, canonical decode, typed
  rejections including empty non-empty-schema strings, draft validation, and
  exact shipped-schema key/default/constraint contracts.
- `qindaqt.appearance-preview` — configured-theme precedence, scheme and
  platform fallbacks, complete preview maps for every built-in theme,
  high-contrast QST input, and an exact six-ID inventory including
  `qinda-macos` and `qinda-bliss`.
- `qindaqt.appearance-settings-model` — baseline decode, per-key commit
  sequence with fresh-base snapshots, conflict stop/explicit re-apply,
  uncertain no-replay, owner-loss and reply-gap owner/epoch replacement abort,
  diagnostic retention, fail-closed snapshot decode, answerable Conflict
  Revert, clean/partially dirty authority rebase, exact outbound keys, strict
  enum metatypes, later-key partial-failure results, and an independent
  monospace save/readback with untouched interface font and external rebase.
- `qindaqt.appearance-page` — offscreen Controls scene: focused-destination
  navigation, theme click selection/gating, installed-font and wallpaper
  selection wiring, tokenized font selectors and checked-only hinting emphasis,
  one shared Settings1 action row, per-key result truth, and accessible roles.
- `qindaqt.appearance-monospace-catalog` — a real offscreen GUI font
  inventory, shipped default validation and Apply, proportional-font rejection,
  and visible invalid readback for a missing saved family.
- `qindaqt.appearance-monospace-page` — real keyboard editing of the installed
  monospace picker at 420×320, typed unknown-family forwarding, independent
  interface draft, sample, and confirmed-versus-draft readout.

The existing `qindaqt.font-settings-bridge` and `qindaqt.native-theme` tests
prove that a confirmed `fonts.monospaceFamily` snapshot reaches the font
coordinator and that Qt's `FixedFont` reads the independent family. The
Appearance model test proves this route commits that exact key alone.
- `qindaqt.appearance-window-decoration-controller` — Aurorae discovery,
  stable selection identities, exact KWin library/theme persistence, unrelated
  key preservation, QindaQt-theme cleanup, and one reload request per apply.
- `qindaqt.appearance-window-decoration-page` — installed-decoration card and
  apply wiring plus the rule that foreign selections hide QindaQt's inapplicable
  preview and controls; both sixteen-style menus and every ADR-0264 title-bar
  option row forward their tokens to the draft.
- `qindaqt.decoration-button-styles` and `qindaqt.decoration-title-options` —
  the named styles' pixels (the shipped ones against their old painters) and
  the option tokens, resolution and layout behind these rows (ADR-0264).

Production application is defined by [ADR-0078](../adr/0078-own-wallpaper-surfaces-in-the-shell.md).
`qindaqt.shell-wallpaper-controller` proves the whole chain over a private
Settings1 service: a fresh profile's default-layer bundled identity reaches
one background window per screen, live commits of a custom path and fit mode
reconcile onto the same surfaces, and an explicit empty choice clears the
source without window churn. Its selection rows (ADR-0286) switch one output's
picture as the current desktop changes, fall back for unknown displays and
removed desktops, and cross-fade only when motion is allowed.
`qindaqt.appearance-settings-model` covers scoped draft edits, the Apply order,
Revert and unreadable stored choices; `qindaqt.appearance-wallpaper-scopes-page`
covers the **Show on** picker, where picks land, removal, accessible names and
an unplugged selection falling back.

The route also inherits the settings-app offscreen and unknown-route gates.
`qindaqt.settings-app-desktop-identity` proves the built executable embeds the
installed `org.qindaqt.Settings` desktop identity and declares it before any
window construction. Settings1 client/service suites remain the authority for
the generic transport and persistence boundary.
`qindaqt.settings-app-route-construction` creates both startup intents with
both bounded route models and a deliberately unavailable private bus, then
requires exactly one page Loader to remain active.
`qindaqt.settings-app-installed-routes` installs the bounded Appearance runtime
component into a clean prefix and launches both routes with host display,
Wayland, QML-import, and library-path overrides removed.

The bundled artwork follows QindaQt's [Mineral Light visual identity](../shell/visual-identity.md).

## Icon families

The Themes page's **Icons** chooser lists installed XDG icon themes independently
of the color theme, with **Follow theme** as the default. Selection uses the same
draft, Apply and Revert controls; it never changes the current desktop until
confirmed. Missing packages fall back to the color theme's icon family, and a
color theme's family that is not installed falls back to QindaQt, without
rewriting the saved choice ([QindaQt icon theme](../shell/icon-theme.md)). Discovery checks at most 32 roots, 1,024 entries and
128 themes, limits indexes to 256 KiB, and rejects path escapes. Reopen Settings
to refresh the installed catalog. See [ADR-0280](../adr/0280-independent-installed-icon-theme-choice.md).

The window preview paints only the real client area beneath the title and
subtracts the shared transparent-title region. Corner Bar's empty strip and
rounded tab corners reveal the canvas/wallpaper instead of an opaque backing.
Its shadow uses the same pure texture and nine-patch geometry as the live
KDecoration adapter, including authored extent, opacity, radius and tab width;
it does not approximate the window as a full-width rectangle.

The preview clips final decoration painting to the floating-point frame minus the client rectangle, matching KWin composition. Rounded title materials cannot extend below the client seam; side and bottom borders remain in the decoration region.

## Personal theme workbench

[ADR-0403](../adr/0403-edit-personal-themes-and-reload-valid-definitions.md)
adds **Customize a personal copy…**. It edits named palette colors, panel/dock,
popup, menu, container, window and desktop-icon materials/radii, and the four
shared motion timings/easings. Complete theme JSON is also editable and must
validate before replacing the draft. The original stays intact. Independent
icon families, window/container documents and full-width/BeOS geometry remain
with the existing Appearance controls.
The Settings1 schema admits only `theme`, `full-width` and `tab` for window
title shape. Its enum belongs under `constraints`; a misplaced top-level list
was ignored by the service and is covered by a bundled-schema rejection test.

**Save and preview personal theme** writes a validated copy under the user data
`qindaqt/themes` directory and selects it in the ordinary draft. Apply activates
that selection. Saving a personal theme already in use updates it live. Unknown
fields, malformed colors, excessive sizes and invalid metrics cannot replace
the valid editor draft; failed readback is not reported saved. Window/container
documents can override frame materials, and accessibility contrast/reduced
transparency still constrain the published result.

File notifications refresh existing application and shell definitions. A
malformed runtime edit retains the complete last good catalog. This is
event-driven, with a bounded debounce and no per-frame directory scanning.
The workbench is included in the installed desktop r33 package. Open a new
Settings process to load that executable; the existing compositor and service
processes adopt the broader appearance changes at the next login. Catalog,
round-trip and contrast checks do not replace visual acceptance of every
combination on the physical display.

Neon Confluence and Neon Signal each ship paired dark/light color documents.
Confluence uses warm amber against deep ink; Signal uses teal against blue
charcoal. Both use opaque materials, short motion and the installed QindaFacet
icons, and participate in the independent full-width/BeOS decoration choices.
The Neon global-menu profiles now resolve a real default theme rather than a
missing id. The theme-format gate checks every shipped profile reference.
Three matching clean city wallpapers are available in the ordinary gallery.

## Text and size and interface density

[ADR-0456](../adr/0456-add-interface-density-and-text-size-presets.md) adds the
**Text and size** destination. The presets, the density row and the samples
are draft edits like every other control; Apply confirms them. The Settings
window previews the draft density live through its own token facade, and the
window preview's title font is `fonts.family` at `fonts.pointSize` multiplied
by the confirmed Accessibility text scale, which the composition root mirrors
into the model with `setPreviewTextScale` (the model never reads that key
itself). `appearance.density` is part of this route's scope because the route
edits it. Every other consumer (applications, the shell, the Qt platform theme)
reads it on its own purpose-scoped client, so an older Settings1 costs only
density.
