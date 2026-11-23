# Urushi

Urushi is a complete opt-in appearance for QindaQt built around architectural
Japanese lacquer, smoked glass, and burnished gold inlay: two color themes, a
custom decoration document and 17th window button style, a three-zone desktop
layout with an upper-left Mac-style global menu, five deterministic 2560 × 1440
wallpapers, a desktop timepiece widget, an animated screensaver, and
multi-input applet upgrades. The architectural decisions are recorded in
[ADR-0465](../adr/0465-add-the-urushi-option-set-inlay-chrome-and-multi-input-applets.md).

## The aesthetic: lacquer inlay

| Element | On the desktop |
| --- | --- |
| Smoked lacquer plate | Translucent dark obsidian (`qinda-urushi`) or warm handmade washi (`qinda-urushi-washi`) surfaces with subtle blur, satin top catch-light, and soft rounded geometry (`cornerStyle: inlay`). |
| Burnished gold inlay | A tapered metallic gold rail on active panels, focused window title tabs, active roster plates, active container tabs, and focused split panes. |
| Medallions | Recessed circular lacquer wells containing jewel-enamel cores (`medallions`, 17th button style) that illuminate with crisp action glyphs on hover and press. |
| Typography | `Zen Kaku Gothic New` for crisp UI labels, `Zen Old Mincho` for editorial timepiece numerals and screensaver typography, and `Hack` for monospace. |

## Themes

| Theme | Id | Canvas | Surface | Raised | Text | Accent | Danger |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Urushi Lacquer (dark) | `qinda-urushi` | `#0D0B0E` | `#171318` | `#231D25` | `#F5EFE6` | gold `#E8B85A` | vermilion `#F06A5B` |
| Urushi Washi (light) | `qinda-urushi-washi` | `#EFE9DF` | `#F7F3EC` | `#FFFDF9` | `#1B161B` | bronze `#8C5808` | cinnabar `#B02E20` |

Both themes are schema v2 light/dark twins
([ADR-0284](../adr/0284-themes-name-their-light-and-dark-twins.md)), author
`cornerStyle: inlay`, enable panel/surface blur (`blurEnabled: true`), use
`QindaOrbit` icons, and pair with `data/decorations/lacquer-inlay.json`.

## Window, container, and split-pane chrome

- **Windows (`lacquer-inlay`)**: Rounded smoked-lacquer title tabs with satin
  top sheen and a tapered burnished-gold inlay rail along the active title tab's
  bottom seam. Buttons use `medallions` on the left.
- **Containers**: Uses `split-deck` with translucent lacquer card decks, an
  accent card outline + luminous jewel beacon on the active tab, and full
  support for auto-hidden dropped title rows ([ADR-0464](../adr/0464-dropped-title-rows-hang-from-the-top.md)).
- **Unmistakable active split-pane focus**:
  - Live splits reserve a crisp 4 px seam; dividers not touching the active pane
    recede to muted `border`, while only the divider segment bordering the
    focused pane glows in the container's identity/theme accent with a
    directional luminous sheen and centered grab beacon.
  - Top-row focused split panes display a luminous active focus rail along the
    chrome header seam directly above the active pane (visible even for CSD
    windows or when native member titlebars are hidden).
  - Unfocused sibling outer edges dim to `borderDimmed` while the focused pane
    retains the full-strength outer border.
  - Focused member handlebars always receive the container's resolved accent
    (even when no custom container color is assigned), plus a 2.5 px all-around
    focus border and an illuminated active grip with flanking indicator pips.

## Layout: Urushi Atelier

The `urushi-atelier` profile preserves the spatial familiarity of
[Ledger and Roster](qind-qompany.md) while separating pinned launchers from
running tasks and sizing targets comfortably for touch, trackpad, mouse,
keyboard, and gamepad:

| Panel / Zone | Geometry | Applets |
| --- | --- | --- |
| `atelier-bar` | Top, 36 px, full width, never hide | **Start:** `system-menu`, `active-application`, `global-menu` · **End:** `command-palette`, `status-notifier`, `voice`, `agent-usage`, `audio`, `network`, `bluetooth`, `power`, `clipboard`, `notification-center`, `clock` (`presentation: atelier`) |
| `atelier-rail` | Left, 58 px, full height, never hide | **Start:** `launcher`, `gather-overview`, `places-menu` · **Center:** `task-list` (`grouping: always`, `presentation: roster`) · **End:** `workspace-switcher` (`presentation: rungs`), `show-desktop` |
| `atelier-dock` | Bottom, 68 px, centered overlay, `hideMode: intelligent` | `quick-launch` (`dockMode: true`) hosting all pinned apps, groups, and Trash |
| Desktop zone | Primary display | `desktop-icons` (mac style, right) and `atelier-card` (bottom-left translucent timepiece with gold solar progress arc) |

## Multi-input and applet enhancements

- **Clock**: Clicking or pressing Return/Space on any clock lazily opens
  `ClockCalendarPopup` with a 42-day interactive calendar grid (4-way arrow /
  gamepad D-pad navigation, Prev/Next month, Today button), Focus Timer with
  quick presets (5 / 15 / 25 / 45 min), and Stopwatch.
- **TaskList Roster**: Vertical mouse/trackpad wheel scrolling, clickable
  overflow chevrons, per-member context menu (Activate, Detach, Close via
  right-click, touch long-press, or Menu key), "Show all windows…" container
  members popover, and 4-way keyboard/gamepad navigation across plates and
  members.
- **Gather Overview**: Spatial 4-way arrow / gamepad D-pad navigation across
  icon chips, container cards, and window tiles with visible focus ring,
  Return/Space activation, Escape dismissal, touch drag scrolling, and smooth
  trackpad scrolling.
- **Active Application**: Adds **Bring to front** (`raise()`) and **Ungroup
  container** (`ungroupContainer()`).
- **System Status**: Expanded lanes add audio output device selection,
  microphone mute, paired Bluetooth quick connect/disconnect, keyboard backlight
  slider, and direct Settings links.
- **Global Menu & Workspaces**: Keyboard/gamepad activation on the `+N`
  overflow menu button and mouse/trackpad wheel workspace switching on both
  `WorkspaceStrip` and `WorkspaceRungs`.

## Wallpapers and screensaver

Five deterministic 2560 × 1440 wallpapers generated by
`tools/render-urushi-wallpapers`:

- `urushi-kintsugi-night` (*Urushi Kintsugi Night* — dark default)
- `urushi-washi-gold` (*Urushi Washi Gold* — light twin companion)
- `urushi-vermilion-moon` (*Urushi Vermilion Moon*)
- `urushi-celadon-mist` (*Urushi Celadon Mist*)
- `urushi-obsidian-rings` (*Urushi Obsidian Rings* — quiet working plate)

The bundled screensaver **`urushi-kintsugi`** (*Kintsugi Nocturne*) cycles four
Urushi plates with gentle parallax drift, counter-rotating gold astrolabe rings,
rising warm embers, and a Mincho timepiece.

## Selecting it

1. Settings → Appearance → Themes → **Urushi Lacquer** (or **Urushi Washi**).
2. Settings → Customize → **Urushi Atelier**.
3. Settings → Appearance → Wallpaper → any **Urushi** wallpaper.
4. Settings → Screen Saver → **Kintsugi Nocturne**.
