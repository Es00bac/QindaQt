# ADR-0465: Add the Urushi option set, lacquer-inlay chrome, multi-input applets, and split-pane focus clarity

- **Status:** Accepted
- **Date:** 2026-11-23
- **Owners:** Themes, Decorations, Compositor chrome, Shell presentation, Controls, Screensavers
- **Supersedes:** None
- **Superseded by:** None

Extends [ADR-0206](0206-theme-schema-v2-surfaces-motion-and-decoration-themes.md)
(one more `cornerStyle` value), [ADR-0207](0207-decoration-themes-are-their-own-documents.md)
(`inlay` corner style and title dressing), [ADR-0264](0264-window-button-styles-are-data.md)
(a seventeenth window button style, `medallions`),
[ADR-0281](0281-split-deck-container-title-and-container-names.md) (split-deck
inlay dressing and unmistakable multi-pane focus clarity),
[ADR-0139](0139-identity-borders-focus-and-rolled-up-badge.md) (default-container
focused-member accent publication and split-pane active framing),
[ADR-0223](0223-one-stock-profile-per-distinct-feel.md) (a fifteenth stock
layout profile, `urushi-atelier`), [ADR-0125](0125-host-desktop-zone-applets.md)
(a third desktop-zone applet, `atelier-card`), and
[ADR-0455](0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md)
(shared `roster` and `rungs` presentations extended for inlay mode and full
multi-input control).

## Context

The user requested a complete, custom opt-in appearance overhaul for QindaQt:
custom dark and light themes, window and container decorations, desktop layout
with a Mac-style global menu in the upper-left corner, custom fonts, custom
wallpapers, a custom screensaver, a desktop timepiece widget, full multi-input
usability (mouse, trackpad, touch, keyboard, and gamepad), and fully featured
applets — while addressing real ergonomic problems in the existing
`qind-qompany` ("Ledger and Roster") layout and making the active window inside
split and multi-window containers unmistakable at a glance.

Audit of the current `qind-qompany` desktop and chrome implementation identified
six concrete problems:

1. **Left-rail pin/task starvation and duplication:** Putting both 26+ pinned
   Quick Launch apps and ~19 running windows/containers onto a single 48 px left
   rail forced scrolling/overflow on both strips while duplicating running pins.
2. **Tight touch and gamepad targets:** 28 px top bar and 48 px left rail with
   no touch-drag scrolling, no 4-way spatial D-pad/arrow navigation in Gather
   Overview, no keyboard activation on the Global Menu `+N` overflow button, and
   no touch/gamepad popover for container member actions.
3. **Under-featured status and utility applets:** The clock was click-inert (no
   calendar or timer), `SystemStatus` omitted output device switching, mic mute,
   paired Bluetooth actions, and keyboard backlight sliders, and
   `ActiveApplication` lacked Raise and Ungroup Container controls.
4. **No lacquer/smoked-glass inlay vocabulary:** Schema v2 offered `round` and
   `chamfer` (`workshop-issue`) but no translucent architectural lacquer with
   metallic inlay fillets and recessed circular medallion window controls.
5. **Subtle active-window cue inside split / multi-window containers:**
   - `KWinHybridSession::publishMemberChromeIdentity()` omitted `identityColor`
     whenever a container had no manually assigned custom color, so 99% of
     containers painted focused member handlebars with only the neutral title
     surface.
   - `paintMemberHandle()` always painted a neutral 1 px `chrome.border` frame
     even on the focused member.
   - `ChromeRenderer::paintFrameEdges()` painted every split divider in full
     `palette.accent` regardless of which pane held focus, and the 2 px live
     divider + 3 px ring blended into the outer container border.

## Decision

1. **Inlay chrome vocabulary (`cornerStyle: "inlay"`, `titleDressing: "inlay"`,
   17th button style `medallions`):**
   - Theme schema v2 and decoration documents accept `cornerStyle: "inlay"` and
     `titleDressing: "inlay"` (both optional and default-off; all existing
     themes and decorations stay unchanged).
   - `data/decorations/lacquer-inlay.json` pairs rounded smoked-lacquer title
     tabs with satin top catch-lights, a tapered burnished-gold active inlay
     rail, and the seventeenth button style `medallions` (recessed circular
     lacquer wells holding jewel-enamel cores that illuminate with action
     glyphs on hover/press).
   - `QindaQt.Controls` gains `InlayPlate` and `InlayDivider` (`QQuickPaintedItem`
     primitives), and shell panels whose theme authors `cornerStyle: "inlay"`
     automatically adopt translucent lacquer inlay dressing (`PanelInlay`,
     `PanelInlaySeams`, `AppletChipInlay`).

2. **Themes, fonts, wallpapers, and screensaver:**
   - Two schema v2 light/dark twin themes: `qinda-urushi` (*Urushi Lacquer*,
     smoked obsidian `#0D0B0E`/`#171318`, warm ivory `#F5EFE6`, burnished gold
     `#E8B85A`, vermilion danger `#F06A5B`, `blurEnabled: true`, `QindaOrbit`
     icons) and `qinda-urushi-washi` (*Urushi Washi*, warm handmade washi
     `#EFE9DF`/`#F7F3EC`, sumi ink `#1B161B`, antique bronze `#8C5808`,
     cinnabar `#B02E20`).
   - Typography uses `Zen Kaku Gothic New` for UI, `Zen Old Mincho` for display
     numerals/timepieces/screensaver, and `Hack` for monospace.
   - Five deterministic 2560 × 1440 bundled wallpapers rendered by
     `tools/render-urushi-wallpapers` (`urushi-kintsugi-night`,
     `urushi-washi-gold`, `urushi-vermilion-moon`, `urushi-celadon-mist`,
     `urushi-obsidian-rings`) and one bundled animated screensaver
     `urushi-kintsugi` (*Kintsugi Nocturne*).

3. **Three-zone layout (`urushi-atelier`, "Urushi Atelier") and `atelier-card`:**
   - Top bar (`atelier-bar`, 36 px, fill, never hide): `system-menu`,
     `active-application`, and Mac-style **`global-menu`** at the upper-left;
     `command-palette`, `status-notifier`, `voice`, `agent-usage`, dedicated
     `audio`, `network`, `bluetooth`, `power`, `clipboard`,
     `notification-center`, and `clock` (`presentation: "atelier"`) at the end.
   - Left rail (`atelier-rail`, 58 px, fill, never hide): `launcher`,
     `gather-overview`, `places-menu` at start; dedicated `task-list`
     (`presentation: "roster"`, `grouping: "always"`) in center with zero pin
     competition; `workspace-switcher` (`presentation: "rungs"`) and
     `show-desktop` at end.
   - Bottom dock (`atelier-dock`, 68 px, centered overlay,
     `hideMode: "intelligent"`): `quick-launch` (`dockMode: true`) owning all
     pinned apps, groups, and Trash so the left rail never starves.
   - Desktop zone: `desktop-icons` plus the new `atelier-card` desktop
     timepiece widget (`bottom-left`, translucent lacquer plate, Mincho clock,
     gold solar progress arc, non-interactive input pass-through, note-card
     yield).

4. **Multi-input and full-featured applet upgrades (all layouts):**
   - **Clock**: Clicking/activating any clock lazily opens `ClockCalendarPopup`
     (42-day calendar grid with 4-way keyboard/gamepad D-pad navigation, month
     stepping, Today button, Focus Timer with presets, and Stopwatch).
   - **TaskListRoster**: Vertical trackpad/mouse wheel scrolling, clickable
     overflow chevrons, per-member context menu (Activate / Detach / Close via
     right-click, long-press touch, or Menu key), touch/gamepad
     `TaskListRosterMembersPopup` ("Show all windows…"), and 4-way arrow
     navigation across plates and members.
   - **GatherOverview**: Full 4-way spatial keyboard/gamepad D-pad navigation
     with focus ring, Return/Space activation, Escape dismissal, touch drag
     scrolling, and trackpad `pixelDelta` scrolling.
   - **ActiveApplication**: Adds `isContainer`, `raise()`, and
     `ungroupContainer()` with corresponding menu items.
   - **SystemStatus**: Adds expanded per-lane controls (audio output picker,
     microphone mute, paired Bluetooth quick connect/disconnect, keyboard
     backlight slider, and Settings links).
   - **GlobalMenu & Workspaces**: Adds keyboard/gamepad activation on the `+N`
     overflow menu button and mouse/trackpad wheel stepping on both
     `WorkspaceStrip` and `WorkspaceRungs`.

5. **Unmistakable active-window visibility in split and multi-window containers:**
   - `KWinHybridSession::publishMemberChromeIdentity()` always publishes the
     resolved container accent (`plan->identityColor` if custom, else
     `plan->identity.border`) so focused member handlebars light up in default
     containers as well as custom-colored ones.
   - `KWinHybridSession::chromeMetrics()` sets `dividerVisualThickness = 4.0`
     for live splits.
   - `paintMemberHandle()` renders a 2.5 px all-around active focus border,
     luminous top/bottom accent rails, and a bright 0.95-alpha active grip with
     flanking pips on the focused member, while keeping unfocused siblings
     quietly framed.
   - `ChromeRenderer` delegates split divider and member-focus cues to
     `HybridChrome::MemberFocus`: non-adjacent dividers stay calm
     `palette.border`, only the divider segment touching the focused pane
     lights up in `identity.border` with a directional sheen and centered grab
     beacon, unfocused sibling outer edges dim to `borderDimmed`, top-row
     focused split panes gain a 3.5–4 px luminous top rail inside `paintClip`,
     and active multi-tab cards gain an accent outline and jewel beacon — all
     strictly preserving the transparent native-window hole contract.

## Consequences

- Default theme, default layout, and existing theme/decoration contracts remain
  unchanged unless a user selects Urushi or splits a container.
- Split and multi-window containers now clearly communicate the focused pane
  across both SSD windows (vivid handlebar + 2.5 px all-around border) and
  CSD / hidden-titlebar panes (illuminated divider segment, top focus rail,
  widened perimeter ring, dimmed sibling edges).
- Every applet added or upgraded remains lazy on popup creation (ADR-0396),
  follows QST-1 tokens (`QindaQt.Tokens`), and respects the 500-line
  source-shape limit.
