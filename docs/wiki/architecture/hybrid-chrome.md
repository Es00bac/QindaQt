# Hybrid container chrome

`src/hybrid_chrome` owns the compositor-independent geometry, hit-testing, and
Qt painting contract for grouped-window decorations. It does not own KWin
windows, mutate container topology, or decide whether an action is permitted.

## Render-plan boundary

The layout engine accepts one value request containing a shared outer frame,
resolved visual style, logical metrics, stable tab order, member tile frames,
and divider axes. It returns an owned render plan with:

- one compact shared row that combines outer title/tab presentation and outer
  move/resize regions;
- close, minimize, and maximize-or-restore controls for the whole container;
- a native-member-title toggle, a roll-up/unroll (shade) toggle, and one entry
  point for group management;
- a tab strip whose stored vector remains logical order;
- one preserved title-drag region per member tile; and
- visual and deliberately larger pointer hit rectangles for every divider.

Plans contain no `KWin::Window`, decoration, scene, or input-event pointers.
The engine is a reentrant value transformation. `ChromeWidget` copies a plan
and is GUI-thread-only; it exists for settings previews and toolkit-focused
tests, not as the production group surface. `ChromeRenderer` paints the same
plan into the compositor-owned scene image.

Every container receives one identity color. The renderer derives contrast-safe
border, fill, and ink variants from that color plus the resolved theme. The
active tab receives an identity tint and underline, the shared row carries an
always-visible identity stripe, and the focused container strengthens its
identity border and glow. Invalid or absent identity falls back to the theme
accent, preserving compatibility without making the renderer choose policy.

Focus cues are a separate snapshot from tab selection. The KWin session samples
the workspace active native window and passes ownership into the immutable plan:
the focused tiled member gets a stronger identity ring and identity-filled
handlebar only on the paintable side of its native frame. The ring is intersected with the renderer's transparent-member
clip, so it remains visible when native titles are compact or hidden without
painting client content. See
[ADR-0139](../adr/0139-identity-borders-focus-and-rolled-up-badge.md).

The pure hit tester orders window control, outer resize edge, tab, divider,
member title, outer title, then client content. A hit returns a typed action plus
stable ID or logical tab index; it never performs the action. At the production
ordinary-input boundary, the KWin adapter deliberately overrides this order for
the complete native member-title rectangle, including overlap with an enlarged
divider or outer edge. That region must reach KDecoration rather than shared
chrome. The exact-modifier semantic path may still use the pure typed hit.

## Qinda macOS contract

`ChromeStyle::qindaMacOS()` fixes the behavioral presentation while accepting
colors resolved by the theme catalog:

- traffic-light controls are placed on the left in close, minimize, and
  maximize-or-restore order;
- idle traffic lights contain no symbol, while hovering the control cluster
  reveals `x`, `_`, and `[]` action glyphs; and
- tab rectangles are assigned from right to left.

The render plan's tab vector is never reversed. Logical indices, stable IDs,
keyboard traversal, and persistence therefore remain unchanged even though
tab zero is visually rightmost. Standard symbolic styles support either left
or right control placement; the conventional right-side order is minimize,
maximize-or-restore, close.

The shared row reserves left traffic lights, right-to-left tabs, and a minimum
outer drag region without stacking a separate tab strip below it. The two group
controls occupy the side opposite the standard window buttons and remain
separate from tabs and the drag region in left- and right-side layouts. Native
member decorations stay visible as compact 14-logical-pixel handlebars: they
retain a bounded native member drag region and per-window controls, while the
shared row owns group controls, tabs, and outer resize. The constraint solver
reserves the shared row once; the chrome plan and scene content frame therefore
keep identical bounds.

The production Hybrid session currently selects this Qinda macOS style with
the palette resolved by the live AppAppearance projection. Theme changes
therefore update shared chrome and the Qinda KDecoration handoff together; the
pure factory still accepts the resolved palette without owning theme
persistence.

That projection also derives a scoped `QPalette` for QindaQt-owned native menus
and a read-only semantic color map for the bundled KWin switcher. It never
changes KWin's application palette, so third-party decorations, switchers, and
menus retain their selected platform theme. The switcher uses Kirigami colors
when the optional bridge cannot load or before the first confirmed map, and
follows later confirmed changes through the bridge's retained binding. See
[ADR-0092](../adr/0092-project-confirmed-palette-into-compositor-ui.md).

## Split-deck row (Corner Bar)

A style may arrange the shared row as a split deck instead of the classic
full-width row
([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md)).
The theme's `decoration.containerTitleLayout`, a decoration document's key of
the same name, and the `appearance.containerTitleLayout` preference resolve
into `ChromeStyle::titleLayout`; the six Corner Bar treatments (Qinda Marigold,
Sea Glass and Lilac, light and dark) author `split-deck`.

`ChromeSplitDeck` rearranges the engine's plan:

- a **title tab** at the left edge holds the window buttons in the theme's
  placement and order and the container's name. It is as wide as its content
  but never wider than 20% of the row; on a narrow container the buttons and a
  24 px drag surface are always kept and the name elides first. The whole tab
  moves the container and takes the title double-click;
- a **deck** anchored to the right edge holds the group controls at the far
  right and the page tabs growing leftward from them, never wider than 75% of
  the row, and it yields so that at least 5% of the row stays a gap;
- tabs that fit sit side by side in logical order (the tab direction still
  picks which end is first). Otherwise the deck is a **card carousel**: the
  active tab is a full-size front card in the middle, each card behind it is
  scaled by 0.84 per step and overlapped by the nearer card, receding toward
  both ends. Three cards per side are painted; deeper cards sit exactly behind
  the third. Every tab remains a plan tab in logical order with a `deckDepth`,
  so accessibility, keyboard traversal, tab drag and the context menu see all
  of them; the nearest card owns a point for hit testing and paint order.

The **gap** between the pieces is not chrome. The renderer fills, clips and
strokes only the silhouette of the body and the two pieces (the identity frame
and focus glow are clipped to it), and the hit tester returns nothing in the
gap and no top resize edge above it, so a press there reaches the window
underneath. Because container chrome is a paint-only scene item, this needs
none of the KWin input-shape patch that ordinary Corner Bar windows use
(ADR-0277).

A plain vertical wheel over the deck, on a card or on the deck's own surface,
steps the active page one tab in logical order (away from the user toward the
first tab) and stops at either end, like a Qt tab bar. The router reports a
tab step; `KWinChromeManager::dispatchTabStep` revalidates it against the
published plan and emits the same page activation as a click. A wheel with any
modifier (Meta in particular) is never a deck step, and a wheel over the title
tab still rolls the container up. A change of front card glides over the
theme's `motionDuration` in the scene overlay; `accessibility.reducedMotion`
makes it instant. The glide is paint-only: the published plan, and so every
hit test, is already final.

The title tab wears the theme's `titleBarColor` while the container is
focused and `titleBarInactiveColor` otherwise (falling back to
`surfaceRaised`), with name ink that keeps 4.5:1 against it. The split-deck
row is painted opaque whatever the material.

`hybrid-chrome.splitdeck` covers the geometry, hit testing, wheel stepping,
paint and glide. Setting `QINDAQT_SPLITDECK_EVIDENCE_DIR` makes its
`cornerBarThemesRenderEveryDeckState` row save each Corner Bar treatment
(light and dark, a roomy row and a 16-tab deck, focused and unfocused) over a
checkered backdrop for visual review; those are offscreen renderer frames,
not a live-session capture.

## DPI and output coordinates

Every metric and input rectangle is expressed in device-independent logical
pixels. Changing device pixel ratio does not change layout geometry. The plan
records the ratio and derives a one-physical-pixel border width for raster
painting. A compositor adapter must convert pointer device coordinates to the
plan's logical coordinate system exactly once before hit testing.

On each synchronization the KWin adapter resolves scale from the active-page
representative's current output and rebuilds the plan with the same logical
metrics. Output scale, transform, association, and placement remain compositor
responsibilities; the chrome model must not query global Qt screens or cache an
output object. The virtual matrix covers 1080p, WUXGA, 1440p, fractional 1080p,
and dual common-mode outputs, but a live group moving between heterogeneous
scales remains Platform/Release qualification work.

## KWin and KDecoration composition

Grouped presentation uses two layers, as accepted in
[ADR-0004](../adr/0004-process-local-hybrid-topology.md):

1. the `org.qindaqt` KDecoration3 plugin preserves each application's own
   title bar, caption, and standard close/minimize/maximize actions; and
2. one paint-only KWin scene `ImageItem` per topology container paints the
   shared outer frame, group controls, tabs, member-title alignment, dividers,
   and outer resize edges.

The production item is an ARGB image parented to the topmost active-page
member's `WindowItem`, with a positive child z-order inside that member's stack
slot. The renderer clears the complete outer image and leaves every member
frame transparent, so application content and native KDecoration pixels remain
owned by their real windows. Reanchoring follows the group's topmost member;
failure to resolve a live, paintable anchor hides chrome rather than publishing
a plan-only surface.

Published plans and pointer hit tests stay in global logical coordinates. The
scene image painter receives one localized copy translated by the outer-frame
origin, including buttons, tabs, member/divider geometry, drag regions, and all
three container-control rectangles. This all-fields translation is one bounded
adapter rather than per-field paint logic; otherwise controls remain clickable
through global hit testing while being clipped out of the local image.

### What a change repaints

Each container's chrome is two scene images
([ADR-0383](../adr/0383-coalesce-compositor-change-signals-and-repaint-titles-in-the-title-band.md)):
a **title band** (the shared title row plus a 4 px spill margin), parented to
the **body**, which covers the whole outer frame with the band rows left
transparent. `ChromeOverlayRaster` compares every new plan with what it last
painted (`compareChromePlans()`):

| Change | Repaint and upload |
| --- | --- |
| Identical plan (most synchronizations) | Nothing; only item placement is refreshed |
| Member titles only (painted by KDecoration) | Nothing |
| Tab titles, rolled-badge label, split-deck glide frame, hover or press | The title band only |
| Anything else (frames, focus, identity, style, members, dividers, tabs set) | Body and band |

A maximized 2560x1408 container's band is 0.34 MB against a 14.4 MB frame.
Band and body stacked are identical whichever repaint produced them; the band
is always its own band-sized render, because QPainter strokes the wide focus
glow one antialiasing step differently on a shorter device. A new style can
swap only the button painter, which plans cannot compare, so a style or palette
change forces one full repaint (`KWinChromeManager::invalidateRendering()`).

Window captions take their own path. The registry delivers caption changes per
window at most four times a second with a trailing flush; the session re-derives
only title text with `HybridChromePlanBuilder::refreshTitles()` (the same page
and member title rules as a full build) and publishes it through
`KWinChromeManager::updateTitles()`, which refuses anything but a text change.
A caption change never re-plans a container or runs `synchronizeChrome()`.
Tabs use their own numbered or manually assigned page names (ADR-0429), so
application spinners no longer repaint the shared title band. A page rename
uses the topology transaction and republishes the relevant text and layout.
The group menu exposes **Rename Tab…** for every page; accessibility and shaded
pills consume the same page names.

Shared chrome creates no production `QWidget`, `QWindow`, internal window,
input mask, focusable surface, or `outputOnly` property. It consequently cannot
be focused, independently raised, or admitted to the managed-client registry.
This scene-resident choice and the superseded internal-window design are
recorded in
[ADR-0005](../adr/0005-scene-resident-hybrid-chrome.md). The separate transient
dock-preview widget remains a frameless, input-transparent internal window; it
sets `outputOnly` on its backing `QWindow` before map because Qt's transparent
input flag alone does not remove an internal window from KWin hit testing.

`HybridChromePlanBuilder` accepts only a validated container plus the copied
committed solution for its active page. It walks the layout tree for stable
member/divider order, verifies scene and chrome content frames agree, and
rejects missing or stale geometry. `KWinChromeManager` stages every fallible
scene-adapter creation before reconciliation, refuses stale revisions or a
changed topology at the same revision, and closes obsolete items only after a
complete replacement plan exists. Stack, activation, registry-output, and
window-state bursts coalesce into next-turn synchronization; only active-page members
participate in chrome ordering. A container ranks at its topmost KWin member,
and reentrant stack signals caused by compacting the group are suppressed.
Registry-output republish resamples committed geometry and live device pixel
ratio without itself claiming an output remap or group reflow.

## Click and drag behavior

The scene item exposes no pointer surface. A pure compositor-side
`HybridChromePointerRouter`, wired into KWin's input filter at Decoration order,
resolves global logical positions against the published plan. KWin's Popup
filter runs first, so the outside press that dismisses a popup cannot also
activate or mutate shared chrome; the QindaQt filter still runs before native
KDecoration starts a title operation. It owns ordinary, unmodified left-button
sequences only for group buttons, group controls, tabs, dividers, outer-title drag, and outer
resize. It pushes hover state back to the scene renderer and, after Qt's
configured drag distance, emits value-only begin/update/commit events with
total displacement from the original press:

- the outer title moves the entire container;
- an outer border resizes it, subject to the current 240x160 minimum outer
  frame; the border offers no resize handle while maximized, but the keyboard
  and the modifier + right-drag chord resize a maximized container from its
  maximized frame, leaving maximize (ADR-0282);
- the outer title of a maximized container restores it under the pointer and
  keeps moving; Escape re-maximizes (ADR-0282);
- a tab represents exactly one complete page: it reorders within one container,
  moves to another container's tab target, detaches to empty space, or regroups
  its whole tree with an independent tab target;
- a divider derives a constrained split ratio from its committed split frame
  and publishes `ResizeSplit` on release; and
- clicking without crossing the threshold activates a tab or group window
  action, never both a click and drag.

Member-title and client hits are never consumed by the ordinary router. A plain
member-title drag therefore starts KWin's native KDecoration interactive move.
Member policy observes that start, commits `DetachMember` atomically, and lets
the same native move continue with the restored independent size and pointer
anchor. In the qualified two-member workflow, the dragged window follows the
pointer to its new position while the sibling returns to its exact original
frame and both owners clear. Explicit docking or rearrangement from a member
title remains the exact `Meta+Shift+Left` path. Escape, a lost button release,
target invalidation, or shutdown cancels an owned shared-chrome grab and never
synthesizes a click.

Coordinate hit testing is additionally gated by the live KWin stack at the
point. Chrome is addressable only when its current member anchor is paintable
and no eligible native input owner above that anchor covers the point. Ordinary
clients, internal windows, popups, dialogs, and other transients can therefore
occlude shared chrome without click-through; target discovery stops at the
first real KWin input owner rather than tunneling to a manageable window below.
During an explicit dock drag only the dragged source may be excluded from this
test, allowing it to target chrome beneath itself while every other covering
window still blocks the target. For a tab drag the exclusion covers the dragged
page's complete membership, since the press raises the whole source container
and every one of its page members floats above the destination.

A double-click on the unshaded shared outer title is reported to the session,
which runs the container style's title double-click
([ADR-0264](../adr/0264-window-button-styles-are-data.md)): the container's own
maximize/restore or minimize window action, or its wheel roll-up. The default
`theme` follows the theme's `containerTitleDoubleClick` (the Corner Bar themes
roll up; [ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md))
and otherwise keeps the row inert, as it shipped; `none` keeps it inert
whatever the theme says. A double-click on the shaded badge still unrolls.

The shared row's window buttons are the built-in traffic lights or flat
plates unless the style carries a `ChromeButtonPainter`: the decoration
painter supplies one for every named button style (ADR-0264), so a container's
buttons match a window's. The style may also override the button cell and gap;
the layout keeps a cell inside the title row.

An unmodified right-button press and matching release on the shared outer title,
a page tab, or a grouped native member title opens the same nonblocking QindaQt
group menu. The visible management control in the shared row is the keyboard
and touch-accessible route to that menu.
Its first actions are **Arrange windows**, **Detach active window**, and
**Ungroup**, followed by **Minimize group**. Minimize uses the existing typed
whole-container action, so every member is iconified together and activating
the collapsed task restores the active page without exposing inactive pages.
Next are **Roll up group**/**Unroll group** (the same toggle as the
shared-row shade control; label reflects current state) and **Rename…**,
which opens a synchronous rename prompt after the popup finishes hiding (see
the queued-dispatch guard below) prefilled with the current override, if any.
A **Group Color** submenu offers a fixed curated palette
(`Compositor::containerColorSwatches()`) plus **Default**, radio-exclusive
against the container's current color. Rename and color are process-local
`ContainerAppearance` overrides (`HybridContainerAppearanceStore`, owned by
`KWinHybridSession`): the name is the container's title
([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md)):
the user's rename, else the translated default "Container", never a member's
application title. It is painted in the classic row's leftover drag region
(muted while it is the default), in the split-deck title tab, and on the
rolled-up badge, and a rename also replaces the collapsed dock/task entry's
title; the color replaces the shared row's resolved accent (active-tab
underline, rename text, and other accent-derived cues) for that container
only. Neither is part of `Core::WindowContainer`/`TopologyCommand`. An
explicitly saved workspace carries the displayed name and color beside its
durable layout and reapplies them after adopting a fresh live container ID.
Unsaved live container topology is not automatically restored after a
compositor restart, so its presentation has no topology to attach to. Each
accepted name or color edit also invalidates the shell task facts through
`shellVisibilityStateChanged`, so the dock refreshes the override even when
native geometry, focus, and task flags are unchanged. Rejected edits publish
no invalidation. See [Saved workspaces](workspaces.md). The menu's remaining live,
stable-ID actions cover Keep Above, Keep Below, pinning to all workspaces,
individual workspace membership, all or individual activities, and moving the
group to an output. These context actions mutate one current representative;
the queued whole-group transaction described in
[Hybrid constraints](hybrid-constraints.md) adopts the final state atomically.

An ordinary QindaQt-decorated window also owns its chrome right click. Its menu
exposes only actions supported by that live window through KDecoration's public
requests: minimize, maximize or restore, optional roll up or down, workspace
pinning, always on top or below, and close. Commands run after the popup hides
so an action that closes or minimizes the window cannot invalidate the open
menu.

The adjacent title control, or `Meta+Shift+C`, toggles server-drawn member title
bars for the active group. The choice lasts for the compositor session and is
also applied to members later added to that group. QindaQt records each native
member's exact `noBorder` value before changing it and restores that value when
the member detaches, the group is released, or the plugin shuts down. Existing
borderless windows remain borderless. Client-drawn title bars cannot be hidden
through KDecoration and stay under their application's control; the group menu
and keyboard shortcut therefore remain available as recovery controls.

Tab-to-edge drops are intentionally rejected: a tab owns a page tree, and no
typed subtree-as-split command exists. A member dropped on a different page's
tab target extracts only that member into a new page. Exact page-command
semantics are documented in [Hybrid topology](hybrid-topology.md).

Group controls minimize/restore all members together and maximize/restore the
complete outer frame. Close opens a nonblocking **Close All**, **Ungroup**, or
**Cancel** prompt; cancel is the default and escape action. Ungroup uses the
same atomic release path as detach and teardown. The shade control rolls the
whole group up to a compact identity badge at its current position. Its width
shrinks to the metric-derived control/label/tab-pill footprint, capped by the
former container width; the badge uses the container color, and up to eight page pills plus a bounded
overflow counter.

The label is painted at all, and measured rather than fitted into a constant
([ADR-0189](../adr/0189-size-the-rolled-up-badge-to-its-label.md)). Both badge
rectangles are translated into the scene item's image-local space by
`localizeChromeRenderPlan`, which is what puts the label on screen: until that
was fixed, a rolled-up container drew its controls and pills frame-local and
its label at global coordinates, outside the image. One
resolution produces both the text and its width — the text's advance plus the
label rect's 4 px padding on each side, clamped to 48-320 logical pixels — and
both travel on the layout request, so the strip frame the compositor sizes and
the string the badge paints can never disagree. `shade()` reserves the minimum
because the placement controller has neither page titles nor a font; chrome
synchronization then resizes the strip to the measured label, which is also how
a strip grows and shrinks when its container is renamed while rolled up. The strip keeps its top-left and never outgrows the
frame it was shaded from. When a strip cannot hold both, page pills drop into
the "+N" counter before the label gives up any of its measured width: the label
identifies the container even when no page pills fit.

That label is the container's own name
([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md),
superseding the page-title label of
[ADR-0168](../adr/0168-a-generated-name-never-displaces-a-real-title.md)):
the user's rename, else "Container". The generated `Container N` numbering of
[ADR-0163](../adr/0163-generated-container-names-for-the-rolled-up-badge.md)
is retired. The page title is only the fallback for a caller that supplies no
name, and it is never prefixed or appended. Container
names are not automatically restored after a process restart. Explicitly saved
workspaces retain the name and color together with tab names/numbers and the
layout; see [Saved workspaces](workspaces.md).
No member is minimized (the container never becomes one collapsed dock
entry) and no member's real frame is resized, but every member's content and
pointer input are genuinely hidden while shaded, and only the shared-chrome
anchor stays scene-paintable so the strip remains visible and draggable. The
anchor is held marginally below full opacity so KWin never lets its hidden
client surface occlude the desktop beneath the strip, which would otherwise
leave a stale ghost of client-side-decorated, Electron, Firefox, or borderless
members. KWin's own activation cannot reveal a shaded member: the adapter
re-hides it and hands focus to the next shown window. Member transients hide
with their owner, a closed anchor is replaced by a surviving member, and an
explicit unroll returns focus to the member that held it at roll-up; see
[Hybrid constraints](hybrid-constraints.md) and
[ADR-0099](../adr/0099-shade-whole-containers-by-hiding-member-content.md) and
[ADR-0139](../adr/0139-identity-borders-focus-and-rolled-up-badge.md).

An AppAppearance controller owned once by the compositor projects each confirmed
theme into both grouped chrome plans and native Qinda decorations. The native
handoff is process-local and reapplied after decoration recreation; other
decorations continue to use their KDecoration window palette. See
[ADR-0081](../adr/0081-project-confirmed-appearance-into-window-chrome.md).

Member decoration buttons continue to invoke KWin's per-window actions. An
active-page member's maximize or fullscreen request enters temporary focus mode
without changing the page tree: other group members and shared chrome hide,
and the selected member occupies the group outer frame or KWin fullscreen. The
real maximize bit is cleared for maximize focus; `QindaDecoration` receives a
process-local property so its button shows restore, and a second maximize or a
fullscreen exit restores the exact group baseline. Fullscreen exit preserves a
current outside-window focus chosen through Alt-Tab or a panel. Focus
presentation is tracked per container, so one container's shared chrome hides
and reappears only with its own member's presentation, and a whole-container
action on another container never restores it. A competing member focus
request from the same container is rejected after the KWin adapter clears
only that requesting member's native fullscreen, maximize, and quick-tile
state and restores its committed frame. It never reveals a hidden peer,
shared chrome, or changes activation while the accepted focus owner remains
active. While the
group chrome is hidden the zoomed member's own title bar is the group's only
title: a wheel away from the user there rolls up the whole container, leaving
member focus first (`titleWheelRoute`, ADR-0282). Minimizing
the focused member restores the group then leaves that member minimized;
closing it restores surviving members; native drag commits the topology detach
before clearing temporary focus presentation; shutdown restores focus state
before release-all.

Non-popup dialogs/transients associated with grouped owners remain floating,
never become topology leaves, and follow stable owner-relative geometry,
output, desktops, activities, and stacking. User/client movement updates the
preserved offset. Context following never raises a transient by itself: the
group-stacking policy keeps associated transients above the complete contiguous
member block, so updating a dialog cannot split the group or pull it above an
unrelated active window. A focused dialog remains the valid active window while
scene transactions preserve its opaque KWin focus token.

A shaded container needed three corrections, all live-verified against a real
nested compositor, to keep its published chrome overlay
(`chromeOverlayCount`/`publishedGroupStackingCount`) and strip
click/drag eligibility past the first shade action instead of permanently
dropping to zero:

- `KWinChromeManager`'s per-container plan validation compares the badge pills
  against the topology's real page order and active page, while shaded plans
  deliberately omit member and divider geometry. The shaded branch accepts
  that exact shape instead of either rejecting the pills or admitting hidden
  member geometry.
- Group stacking's same-KWin-layer/contiguous-live-stack validation exists to
  protect visible, input-eligible members; it was never given an exemption
  for shade's design of marking every member (anchor included) genuinely
  `Window::isHidden()`. A shaded container now narrows its required members
  to just the content-preserving anchor before that validation runs; its
  hidden siblings are exempt rather than treated as a broken group.
  Unrelated hidden/unmapped windows outside a shaded container are
  unaffected and still fail synchronization normally.
- A shared-chrome press, dock click, or task-list raise/activate normally
  raises the group's real KWin stack position *and* grants native activation
  to its active-page representative, so focus/task policy sees a genuine
  client. For a shaded container that representative is the anchor, which is
  deliberately hidden, not a real client; activating it anyway unhid and
  natively detached the container's other, plain-hidden member as a side
  effect. `KWinHybridGroupStacking::RaiseActivation` splits the two: a
  shaded container's raise still performs the real z-order raise (so a
  partially occluded strip comes back to front on a press to its exposed
  area) but never activates the anchor, and skips only the
  activation-specific postcondition that assumes a real, activatable
  representative — every dead/layer/contiguous-block check still runs
  identically either way. Every caller that can raise a container (the
  chrome pointer router, dock/task-list window actions) chooses `RaiseOnly`
  for a shaded container and the ordinary activating behavior otherwise.

## Auto-hidden maximized title bars

Both chrome sets have a **When maximized** option
([ADR-0463](../adr/0463-auto-hide-maximized-title-bars.md)):
`appearance.windowMaximizedTitleBar` and
`appearance.containerMaximizedTitleBar`, each `shown` or `auto-hide`. With
`auto-hide` a maximized window or container gives its title rows to the
content, and the bar drops down over the content, never above it, while the
pointer rests at the top of the screen. Nothing is resized or moved when it
appears.

| Piece | Owns |
| --- | --- |
| `TitleRevealPolicy` | When a bar is shown. Pure: pointer positions, a candidate and a clock in; the next deadline out |
| `KWinMaximizedTitleReveal` | The pointer (a KWin input spy), finding the candidate under it, the slide, and at most one presented bar |
| `KWinWindowTitleOverlay` | An ordinary window's bar: paints the window's own decoration into a scene image and forwards its mouse input |
| `ChromeTitleReveal` | Where a container's row is painted and addressed while hidden; read by the scene overlay and by `KWinChromeManager` |
| `HybridContainerPlacementController::maximizedTitleOffset()` | The rows a fully maximized container's outer frame starts above its maximize area |

**Trigger and timing.** A hidden bar's trigger zone is its window's column
from the top of the output down through the first two rows of the place the
bar drops into: the panel above the window, or the screen edge when there is
none. Resting there for 140 ms drops the bar; merely crossing it does not, so
a pointer on its way to the application's own top row shows nothing. The bar
stays while the pointer is in the zone or on the bar (plus six rows of
slack), lingers 320 ms after it leaves, and is dismissed at once by a press
elsewhere. A press that began on the bar holds it. A bar never drops while a
button is down: that motion is a drag someone else owns, such as a text
selection reaching the top edge. The slide takes 130 ms and
is instant under `accessibility.reducedMotion`. A pointer more than 160 px
from the top of its output is in no zone and costs no stack walk.

**An ordinary window.** `QindaDecoration` in auto-hide mode reserves no
border, so the client fills the maximize area. KWin neither paints nor routes
input to a decoration without borders, so the compositor does both:

- the decoration publishes the bar's height as `qindaqtTitleOverlayHeight`
  and still lays out a full title bar in its top rows;
- `KWinWindowTitleOverlay` calls the decoration's `paint()` into an image
  that is a child of the window's `WindowItem` (z 1, like container chrome),
  with a six-row shadow beneath, cropped so the bar slides out from under its
  top edge rather than being painted above the window;
- it sets `qindaqtTitleOverlayRevealed` on the decoration while the bar is
  shown. Only then does the decoration expose a title rectangle, so the wheel
  roll-up and touch pick-up, which read `titleBar()`, leave the client's own
  top rows alone while the bar is hidden;
- `KWinInteractionFilter` offers the overlay each mouse event no QindaQt
  router claimed. The overlay takes it only on the painted bar and only where
  its window is the input owner, and forwards it to the decoration and to
  KWin's title handling the way KWin's own decoration filter does.

The dropped bar is therefore the window's real title bar: buttons, context
menu, double-click, drag out of maximize and wheel roll-up behave as they do
on a bar with borders. A panel that slides in over the bar's place (an
auto-hidden top panel) pushes the bar below it; while shown the bar never
moves back up, so it cannot slip from under the pointer.

**A container.** The layout metric is unchanged. A fully maximized
container's outer frame starts 29 px (the row and its border) above its
maximize area, so its members fill the area and the row's published plan
geometry lies above it, unpainted. The session copies
`maximizedTitleOffset()` into the chrome manager on every chrome
synchronization. While the row drops, the scene overlay paints the title band
`hiddenOffset * progress` lower, cropped at the top of the content, and
`KWinChromeManager::pointerHitAt()` maps positions through
`chromeTitleRevealPlanPosition()`: the plan's own location above the content
matches nothing, and the rows painted over the content match the row. Hover,
clicks, tab drags, the group menu and the wheel therefore follow the row
without any of them knowing it moved.

The dropped row is painted hanging from the top of the screen, not standing
on a frame ([ADR-0464](../adr/0464-dropped-title-rows-hang-from-the-top.md)).
While the row is auto-hidden the overlay renders its band with
`ChromeTitleRowPlacement::DroppedFromTop`, and the body stays `Attached`. The
renderer flips the row's outline about its middle, so rounded or cut corners
face the content and the square edge faces the screen edge. A split-deck row
gets a rail one frame line thick along the top, across the gap, in place of
the body's top edge. Nothing is painted below a dropped row: no body edge
across the gap, no focused-member cue, no dividers. Buttons, names and cards
keep their plan geometry, and the rail, like the gap, takes no input.

Leaving that state puts the row back inside the area: a title drag restores
under the dropped row, a resize starts from the area, a roll-up places its
strip inside the area, and an inset (fractional) maximize never hides its
row. Changing the option re-fits every maximized container at once. A member
presented alone (member focus) fills the visible frame, and the dock preview
outlines it, not the hidden rows above the area.

**Limits.** Only QindaQt's server decoration takes part; client-decorated
windows draw their own header. The pointer cursor over a dropped bar is the
one the client under it last set. A touch-only session has no gesture for the
bar yet. Accessibility rectangles of a hidden container row report the plan
geometry above the work area.

`compositor.title-reveal-policy` covers the timing,
`compositor.hybrid-container-title-autohide` the placement,
`compositor.chrome-title-reveal` the container hit mapping,
`qindaqt.maximized-title-options` the preference model, and the nested
`compositor.title-autohide.*` rows the whole journey with real clients; see
the [testing harness](../development/testing-harness.md#auto-hidden-title-bar-proof).

## Contained window handlebar and wheel roll-up

Container members draw a 14 px handlebar instead of a full native title bar:
title color, a centered grip, miniature controls on the effective button
side (the 8 px stoplight dot for the traffic-light family, the shared style
painter's plate, such as keycaps, for every other button style,
[ADR-0457](../adr/0457-chrome-typography-follows-the-interface-font.md)), and a "more" control that opens the window menu. The compositor's
`memberTitleHeight` equals the handlebar height, so member title regions match
the painted bar. One painter-owned value layout also supplies the live
decoration's control clusters and its button-free native drag rectangle. At
the 108-logical-pixel supported minimum, all four 12 px targets remain in
bounds on either button side and the centered grip contracts to 8 px without
overlap; it grows to 36 px when space permits. Narrower geometry is explicitly
incomplete and paints no grip. A modifier-free vertical wheel over the
container title row, a tab or control, or a member handlebar rolls the
container up (wheel away from the user) or down, except over a split-deck
deck, where it steps the active tab (see "Split-deck row" above). Over an ordinary window's
title bar the same wheel rolls that window up to its icon chip (next section),
not into KWin's shade. See
[ADR-0131](../adr/0131-contained-window-handlebar-and-wheel-roll-up.md) and
[ADR-0203](../adr/0203-an-ordinary-window-rolls-up-to-its-icon.md).

## Chrome typography

Window titles and container chrome use the QindaQt interface font, not
KDecoration's or the compositor's default: `KWinChromeAppearance` projects one
typeface (`fonts.family` at `fonts.pointSize x accessibility.textScale` points)
once a Settings1 snapshot confirms it. Windows receive it as `fontFamily` and
`fontPointSize` in `qindaqtChromePalette`; containers receive it as
`ChromeStyle::typeface`, which the plan builder measures with and
`ChromeRenderer::paint` paints with, so the split-deck name tab, rolled-up
badge and icon-chip label are never sized for one font and drawn in another. A
window title bar grows to `max(authored, ceil(line height + 4))`; a container
row keeps its 28 px thickness (the scene solver bakes it into member frames), so
its text is fitted to the row instead of clipped. An unset typeface leaves every
surface on its fallback font. See
[ADR-0457](../adr/0457-chrome-typography-follows-the-interface-font.md).

## Iconified windows

An independent (ungrouped), server-decorated window rolls up to a floating
application-icon chip when a modifier-free wheel turns away from the user over
its decoration title bar. `KWinInteractionFilter` consumes that axis event at
Decoration order, before native KDecoration, and asks the session to iconify
the topmost input owner under the pointer; popups, panels, dialogs, grouped
members, and client-side decorated windows (which have no title bar the
compositor knows) never qualify. The decoration itself no longer shades on
wheel; KWin's shade remains reachable from the window menu.

Iconified is a session-local state like shade, never a container state and
never persisted. `HybridIconifyController` (pure) records each rolled-up
window's restore frame, chip frame, and focus at roll-up, and knows which
platform treatment to undo; `KWinIconifyPlatform` (`kwinhybridiconify.cpp`)
applies the ADR-0099 technique per window: `Window::setHidden` removes the
window from pointer targeting and the focus chain, `WindowItem::refVisible`
keeps its scene item paintable so the chip parented to it renders, the
window's own container and shadow items are hidden explicitly, its opacity is
held at 0.999 against the occlusion ghost, and its transients hide and restore
with it. Focus moves to the next shown window.

The chip is shared chrome, not a window. `ChromeIconChip` (`src/hybrid_chrome`)
lays out and paints a 48-logical-pixel identity pill anchored at the title
bar's leading edge and clamped into the output: the raised surface with an
identity border (the theme accent; a container-style identity color is
accepted), the application icon KWin resolved for the window, a hover label
with the caption beside the pill (flipped to the left at the output's edge), a
close glyph straddling the pill's top-right edge while hovered, and the
identity glow while hovered. `KWinIconChipPresenter` paints it as a paint-only
scene `ImageItem` parented to the window's own `WindowItem`, exactly like
container chrome ([ADR-0005](../adr/0005-scene-resident-hybrid-chrome.md)):
it creates no `QWindow`, input surface, or managed client, so it is reachable
only through the compositor's own pointer routing. When a chip is hovered,
the presenter also projects that chip's hover image into KWin's public
WorkspaceScene::overlayItem() layer. This raises only the hovered
presentation above sibling chips; it does not raise the window or change
focus/stack order. The overlay item is removed when hover ends or the record
is restored/closed, and KWin's scene renderer filters non-lock-role overlay
items while the session is locked. A minimized iconified window shows no chip
until it is unminimized. Chip scene items are released before a compositor
scene teardown. Once compositing is enabled again, the
session queues one iconify-specific refresh rather than depending on the larger
chrome transaction reaching its final icon-chip phase. If KWin did not create a
replacement `WindowItem` for a still-hidden iconified window, the platform uses
`Window::setupCompositing()` only for that missing item, reapplies its content,
shadow, opacity, and hidden-state treatment, then reparents the chip and
recomputes its gathered placement. Shutdown and session-lock fences suppress
the queued refresh.

Pointer input over a chip goes through `HybridIconChipRouter`, a sibling of
the chrome pointer router with the same modifier semantics. Hit testing walks
KWin's live stack from the top: an exposed chip wins, and any real input owner
above the iconified window covers it; a chip stacked above a container's
anchor makes container chrome yield the point. With no modifier held:

- a left press on the body raises the window (and so the chip) at once;
- a drag past Qt's drag distance moves the chip, and the restore frame moves
  with it, so the window reappears with its title bar under the chip; the
  chip stays inside its output;
- a double-click on the body, or a wheel toward the user, unrolls and
  activates; a wheel away from the user over a chip is swallowed;
- the close glyph closes the window; a right click opens a small
  **Unroll**/**Close** menu whose commands run after the popup hides;
- Escape or a lost release cancels a chip drag.

Any held modifier passes the event through, which is what lets the exact
`Meta+Shift+Left` chord reach the `InteractionController` with the chip as its
source: `KWinInteractionTargetResolver` reports an exposed chip as the hidden
window's own `IconChip` source kind, which docks exactly like a member title
except that a release over nothing still commits (an independent title's
would cancel). On a valid drop the session un-iconifies first
(restore frame, no activation) and then hands the window to the ordinary
docking runtime, so it joins the container as a tab or an edge split at its
restore size; a drop with no target moves the chip to the drop point; Escape
leaves it where it was. See
[Window containers](window-containers.md) "Dock, rearrange, and detach".

KWin activation is an unroll, never a reassert. `Workspace::activateWindow()`
clears `isHidden()`; the platform reports the reveal, the controller forgets
the window and undoes the treatment, and the window reappears at its restore
frame as a real, focusable client. Dock and task-list **Activate**, a client's
own activation token, and an unminimize all unroll. Closing the window while
iconified drops the record and the chip. Compositor shutdown restores every
iconified window at its recorded frame before release.


## Minimized gathering

The compositor also keeps icon chips and rolled-up container strips in a shared, output-local gather layout. The pure `planMinimizedGather()` planner follows the overview's stable lane ordering: iconified windows oldest-first in the left lane, followed by shaded-container strips, with both lanes stacked top-down and wrapped rightward. The input work area is KWin's maximize area, so the top bar and other reserved zones stay clear. Each item kind participates in the same collision plan, regardless of the window's original fullscreen state.

Automatic placement changes only the visible chip or strip frame. It leaves an iconified window's restore frame intact, and unrolling a gathered strip returns the container to its recorded pre-gather position. A user-dragged chip retains the existing contract of moving its restore position with the chip; manually moving a strip replaces its automatic gather restore point. Item changes and output work-area changes reflow the output's gathered layout. When all items do not fit, the planner reserves a pager row inside the output's usable work area before placing cards. It compacts strip presentation width to the overview card width while preserving the strip's saved restore geometry. The pager shares its exact planned frame and hit rectangles between painting and input routing, and shrinks to arrow-only controls on narrow outputs. Mouse, touch and the `Meta+Alt+PageUp` / `Meta+Alt+PageDown` actions page the same persistent set. Page state is clamped when items or outputs change. Each chip tries application-specific desktop icon metadata and rejects generic Wayland/executable fallback names and KWin's inherited generic window icon. If no specific icon is available, the chip renders a monogram from the resolved application label and exposes the full label plus caption on hover. When catalog metadata is missing for a reverse-DNS application class, presentation uses its final nonempty class component as the short label while retaining the full application ID for identity and lookup; an empty component falls back to the window caption. The 90 logical-pixel inset is the same default as the transient overview planner. Window metadata resolves an exact desktop-entry/application ID first, then a unique case-insensitive StartupWMClass alias from the cached public application catalog; ambiguous aliases fail closed.

Task facts publish `iconified` for the window
([Task list](../shell/task-list.md)); the task list keeps the entry, because
the window is still on screen as its chip, and shows it as a rolled hint.
The `Capabilities.hybrid` diagnostics report `iconifiedWindowCount`,
`visibleIconChipCount`, and every `iconifiedWindows` chip and restore frame
([Compositor1 reference](../reference/compositor-control-v1.md)).

The nested row compositor.gathered-visibility.mixed-pager.single-640x480 checks a maximized-origin shaded group and a genuine fullscreen independent window together. It verifies fullscreen survives iconification and restoration, then checks oldest-first mixed ordering, disjoint frames below a real layer-shell top-panel reservation, and mouse paging through the last icon on a compact output.

Focused rows: `qindaqt.hybrid-chrome-icon-chip` (layout, clamping into
bounds, scaling, hit precedence, icon ink, hover-only glyphs, the placeholder
glyph), `compositor.hybrid-iconify-controller` (platform rollback on refusal,
restore-once, chip relocation within bounds moving the restore frame,
reveal-as-unroll, close, shutdown restore order), and
`compositor.hybrid-icon-chip-router` (raise on press, double-click unroll,
close release, thresholded cumulative drag, context menu, cancel and
invalidation, wheel direction, modifier pass-through). The nested
`compositor.iconify-visibility.*` rows judge the real scene; see the
[testing harness](../development/testing-harness.md) "Iconified window proof".

## Touch on shared chrome

A finger over compositor-painted chrome is the router's left button
([ADR-0193](../adr/0193-a-finger-is-the-left-button-and-a-held-finger-the-right.md)).
`KWinInteractionFilter` receives KWin's `touchDown/touchMotion/touchUp/
touchCancel` at Decoration order. The first finger is hit-tested through
`HybridChromePointerRouter::hitNear`: the exact point and, only when that
hits nothing at all, eight probes at half the radius and at the full 40 px
radius, accepting only targets the router owns (tabs, window buttons,
container controls, dividers, the outer title drag and outer resize
regions). The ring runs only where KWin reports nothing (or the desktop)
under the finger and its probes stay on the finger's output, so a finger on
a member title bar, on client content, on an un-contained window or on a
panel is not consumed and is never pulled onto nearby chrome: decorations,
applications and the shell keep KWin's own touch handling. The probe point that hit becomes the synthetic press
position and its offset from the finger follows every later motion, so the
router's own hit test agrees with what the finger selected.

`HybridChromeTouchPolicy` decides what the sequence means, without KWin:

| Gesture | Meaning |
| --- | --- |
| Tap (down, up within 8 px) | left press and release: activates a tab, button or control, raises the container |
| Drag (beyond 8 px) | the router's drag: title row moves, divider and outer edge resize, tab reorders |
| Hold (500 ms within 8 px) | the router's press is cancelled and the container context menu opens at the finger, where a right click would; other targets just cancel |
| Second finger on a roll target, 40 px vertical travel | swipe up rolls the container up, swipe down rolls it down (the wheel request) |

After a hold, a swipe, or any two-finger sequence (whichever finger lifts
first) the rest of the sequence is consumed silently, so a lift never
activates and a swipe never drags, and the gesture stays owned until every
one of its fingers is up so no finger reaches a window without its down.
Only one gesture runs at a time; a second finger joins it only on the same
container's chrome, and a finger anywhere else is KWin's and is not
consumed. A gesture that receives nothing for 5 s is abandoned by the next
finger; a touch cancel resets the gesture and is passed on to the rest of
the filter chain. The 40 px radius is a hit-test courtesy; nothing paints
larger.

The development input device injects `touch-down`, `touch-motion` and
`touch-up` contacts (each framed) and reports `isTouch` when the row sets
`QINDAQT_DEVELOPMENT_INPUT_TOUCH=1` (the touch rows do; pointer rows keep a
pointer-only seat), so the private harness drives real fingers. The
`Containers` control method's hybrid entries publish each container's `outerFrame`, `outerTitleBar` and `tabs[]` (with rects and
`active`) from the chrome plan, which is how the touch rows aim.

### Touch edges and touch preferences

The plugin also owns the screen's touch edges
([ADR-0205](../adr/0205-touch-edges-and-touch-preferences-belong-to-the-compositor.md)).
`TouchEdgeGestures` keeps one `QAction` per edge and reserves it on KWin's
`ScreenEdges` (`reserveTouch`) while the edge has an action; KWin recognises
the swipe (a finger down within its 8 px edge target, 44 logical px of
travel) and triggers the action on release. The plugin never opens anything:
it announces `org.qindaqt.Compositor1.EdgeGestureTriggered(edge, action)`
and the shell runtime's `EdgeGestureSubscriber` dispatches — `overview` to
the overview applet's popup (`DesktopControlsAccess.overviewRequested`),
`notifications` to the notification center toggle, `task-switcher` to
KGlobalAccel's `Walk Through Windows`. Defaults: left → overview, top →
notifications, bottom → task switcher, right → nothing. KWin's own
`[TouchEdges]` and `[TabBox] TouchBorderActivate` stay unset so no edge has
two owners.

`KWinTouchPreferences` is the compositor's purpose-scoped Settings1 client
for `input.touch.*`: the long-press threshold reaches
`HybridChromeTouchPolicy` through `KWinHybridSession::setTouchPolicyConfig`
(a gesture in flight keeps the thresholds it started with), the edge actions
reach `TouchEdgeGestures::apply`, and `input.touch.onScreenKeyboard` reaches
`KWinOnScreenKeyboardPolicy`, which stops KWin's input method for `off`
and restores it for `auto`; whether a started keyboard shows stays KWin's
own rule, a finger or pen focused the field
([ADR-0204](../adr/0204-the-on-screen-keyboard-is-the-compositors-input-method.md)).
Without a Settings1 service the defaults apply and the log says so.

`KWinInteractionFilter::keyboardKey` hides a visible on-screen keyboard
when a hardware keyboard key is pressed; keys the keyboard itself forwards
never pass through the filters, so they cannot hide it.

## Compositor scene restart

Scene image ownership ends before KWin dismantles its `WindowItem` tree.
Direct handlers for `aboutToToggleCompositing` and `aboutToDestroy` first mark
the scene unavailable, invalidate in-flight chrome targets, and clear chrome,
stack anchors, and accessibility roots. Synchronization is suspended until
`compositingToggled(true)`, which occurs after the replacement scene and client
`WindowItem` objects exist; the same immutable topology and committed layouts
then create and anchor fresh image items. KWin's earlier `sceneCreated` signal
is deliberately not used because client items do not yet exist at that point.

The nested development workflow exercises this boundary through the gated
`ReinitializeCompositingForTest` control method. It requires an inactive-to-
active compositor transition and then the same Hybrid container and topology
revision with one visible, anchored scene item. Production rejects that method
with `control-disabled`; the full control contract is in the
[Compositor1 reference](../reference/compositor-control-v1.md).

The separate exact `Meta+Shift+Left` compositor gesture can start on an
independent or grouped title and shares the same semantic docking runtime.
Keyboard modes provide docking/detach, group move, active-divider adjustment,
group resize, and the `Meta+Shift+C` active-group title toggle. Exact bindings
and commit/cancel behavior are documented in
[Hybrid topology](hybrid-topology.md).

## Decoration discovery and defaults

The member decoration is installed at qindaqt-kwin's decoration namespace (ADR-0291), exported as the KDE plugin
directory under module ID `org.qindaqt`. qindaqt-kwin's compiled-in default and
fallback is `org.qindaqt`, so `qindaqt-wm` no longer writes
`[org.kde.kdecoration2] library`; a user-selected decoration in the fork's
namespace is never overwritten.
The Appearance **Windows** destination is the explicit user-facing authority
for changing that selection: it lists installed native and Aurorae choices,
writes only KWin's decoration keys, and requests live reconfiguration
([ADR-0160](../adr/0160-select-installed-kwin-window-decorations.md)). QindaQt
theme and button preferences affect ordinary windows only while `org.qindaqt`
is selected; container chrome remains QindaQt-owned for every selection.

Every non-maximized window using the QindaQt server decoration paints the
theme's `border` color into its reserved one-logical-pixel outer frame. It also
publishes one reusable KDecoration nine-patch shadow derived from the theme's
`surface` color, with a 12-logical-pixel extent. KWin composites that shadow
outside the decoration rather than extending the decoration paint into client
content. Maximized windows retain the flush screen-edge geometry and publish no
outer frame or shadow. Palette, scale, activation, and maximize changes refresh
the native material in place.

Corner Bar uses the shared painter's caption-dependent tab width for its shadow
as well as its painted outline and input cutout (ADR-0277). Its shadow texture
keeps the complete top silhouette at the actual window width, including the
vertical tab edge and the lower body shoulder. Only an opaque body row stretches
vertically; stretching a conventional rectangular shadow would recreate the
invisible full-width bar. Width, height, caption, icon, font, and theme changes
refresh this shallow texture. Ordinary rectangular titles and grouped-member
handles retain the compact shared shadow, and maximized windows remain shadowless.

Caption ink retains its existing theme color when it reaches 4.5:1 contrast
against the authored title color. If an inactive muted color is too faint on
the separate title material, the shared preview/live painter first tries the
theme's primary text, then the higher-contrast black or white. This checks the
resolved title color; translucent material over arbitrary client content is
not a guarantee of that contrast after compositing.

The focused plugin test loads the factory and metadata, while the staged-install
test proves that both compositor and decoration artifacts are installed and
that a fresh isolated `qindaqt/kwinrc` receives the default. The nested Hybrid-unload
workflow also requires three mapped probe windows to be server-decorated and
their live KDecoration meta-object class to contain `QindaDecoration`; a silent
fallback to another selected decoration therefore fails the workflow.

Focused QTests cover the native one-pixel frame, bounded nine-patch shadow,
maximized no-outer-material rule, Qinda macOS placement and hover rendering, standard
left/right controls, maximized restore behavior, logical-DPI invariance,
right-to-left visual tabs with stable logical indices, member/divider regions,
hit precedence, malformed geometry, typed widget activation, thresholded drag
lifecycle, cancellation, plan/scene agreement, scene-image lifecycle,
anchor-aware exposure, ordinary router ownership/pass-through, popup ordering,
right-click menu routing, hover forwarding, group-context reconciliation,
focus mode, transient following, stale reconciliation, teardown/rebuild,
the shade/unroll control's checked state, compact badge/pill geometry and
identity paint, and rename-override text painted into the shared row. Focused
`HybridContainerPlacementController` tests cover the shaded strip's
shrunk metric-derived width and independent frame tracking (never touching the real committed layout while
shaded, one real reflow on unroll to the original size at the strip's current
position), drag/cancel of the strip, and the maximize/shade mutual exclusion.
`HybridShadeController` fake-platform tests cover the member-hiding
orchestration itself: only the current anchor gets the content-preserving-
visibility treatment, every other member gets plain hide/show, a rejected
shade rolls every already-hidden member back, a failed unshade still forgets
the container so teardown cannot get stuck, a revealed member gets exactly its
original treatment back, an unroll releases enforcement, a closed anchor is
replaced by a survivor (or reported when none can anchor), and the member
focused at roll-up is remembered. `HybridContainerAppearanceStore` tests cover
name/color normalization, rejection, and per-container independence. The
`compositor.shade-visibility.*` nested rows shade live grouped clients in a
private KWin session and judge captured framebuffer pixels, real client
presses, window inventory, and focus; their fixture matrix and missing
coverage are recorded in the [testing harness](../development/testing-harness.md).
The nested pointer workflow uses native KDecoration for an ordinary no-modifier
detach; a second workflow unloads the plugin with a process-local group still
owned and verifies restoration. These are functional input proofs, not pixel
screenshots of the live scene item. The qualifying Debug/Release, sanitizer,
live-stress, documentation, and final-audit commands are maintained in the
[testing harness](../development/testing-harness.md) rather than represented by
a frozen test count from the shared registry. Live cross-output DPI migration
and physical input/GPU rendering remain later qualification gates.

The pure shadow texture and nine-patch layout live in DecorationPainter. The
KDecoration adapter wraps that value unchanged; the Settings preview paints
its eight cells directly. This shares the exact Corner Bar contour across
live windows and previews without importing KWin into Settings.
