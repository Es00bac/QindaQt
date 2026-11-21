# Window container model

A QindaQt window container makes multiple application windows behave as one
movable outer window while preserving each member's identity and title bar. A
container has a shared outer title bar and one or more pages; pages are selected
through top-level tabs.

## Domain terms

- **Client**: one compositor-managed application toplevel.
- **Member**: a client placed in a container tile, retaining its application
  title bar when available.
- **Leaf**: a page-tree node referencing exactly one member.
- **Split**: a horizontal or vertical node with exactly two child nodes and a
  bounded divider ratio.
- **Page**: one tab whose root is a leaf or recursive split tree.
- **Container**: outer geometry, output/workspace placement, page list, active
  page/member, and container-wide state.

## Invariants

1. A member appears at most once across all live containers.
2. Every page has exactly one root; a split has exactly two non-null children.
3. Mutation never leaves unary splits, empty pages, duplicate members, or an
   invalid active selection.
4. Divider ratios are finite and normalized within the policy bounds after
   honoring client size constraints.
5. Removing a leaf recursively replaces its parent with the surviving child.
6. A published session topology does not retain a container reduced to one page
   containing one leaf; compositor orchestration unwraps it into an ordinary
   window unless an atomic operation is about to add another member.
7. A mutation either publishes a complete valid topology or publishes nothing.

These invariants belong in the pure domain model and must not depend on QML or
KWin object lifetime.

## Dock, rearrange, and detach

Normal title-bar dragging moves a floating window. With the configured docking
modifier held, hovering over a window or container reveals targets:

- dropping on an edge creates a split at that target. Near a container's own
  edge (a band inside its content frame, 15% of the shorter side and never
  more than 64 logical pixels) the split wraps the whole active page, so the
  dropped window spans the full container beside the existing layout; deeper
  inside, the edge of the member tile under the pointer splits only that tile;
- dropping at the center of a member tile or on the tab strip creates a
  page/tab; and
- dropping outside a valid target leaves the source floating.

A completed drop activates the dropped window — or, when it landed as a
background tab, the receiving container's visible active-page member — so the
container under the pointer ends raised, never the one the window was dragged
out of. A tab drag never resolves its own page's members as targets: the
chrome press raises the source container, and without that exclusion the
dragged page's tiles would shadow the container underneath them.

Tabs, leaves, and split dividers are rearrangeable by pointer and keyboard. A
tab owns one complete page tree: it may reorder, move between containers,
detach as a leaf/window or split/new container, or regroup with an independent
tab target. Dropping a tab on an edge is deliberately rejected until a typed
subtree-as-split operation exists. Dropping one member on another page's tab
target extracts only that member into a new page.

Dragging a grouped member's preserved native title bar without modifiers starts
KWin's ordinary interactive move. Hybrid detaches the member at move start,
prunes the old tree, restores its independent size, and lets KWin continue the
move to the pointer drop. Explicit member docking/rearrangement uses exact
`Meta+Shift+Left` or the keyboard path; shared chrome never intercepts a member
title or client region. Production paints it as a member-anchored KWin scene
item, not a native overlay window.

An iconified window's chip (an ordinary window rolled up to its application
icon, [ADR-0203](../adr/0203-an-ordinary-window-rolls-up-to-its-icon.md)) is a
legal source for the exact `Meta+Shift+Left` gesture: the target resolver
reports an exposed chip as that hidden window's `IconChip` source, the same
targets reveal, and on a valid drop the window is unrolled at its restore size
and then docked through the same semantic path as a title drag, so it lands as
a tab or an edge split exactly where the drop says. A drop with no target
commits without a target (only this source kind does) and leaves the chip at
the drop point; Escape leaves it where it was. Container members are
never iconified; see [Hybrid container chrome](hybrid-chrome.md)
"Iconified windows".

## Container behavior

- Move, minimize, maximize, pin, workspace assignment, and output movement on
  the outer title bar affect the whole container.
- A container never locks up
  ([ADR-0282](../adr/0282-containers-never-lock-and-speak-modifier-chords.md)).
  Maximize is left by acting on the frame: a title drag restores the container
  under the pointer and keeps moving (Cancel re-maximizes), a resize starts from
  the maximized frame, and a maximized container rolls up and unrolls into the
  current maximize area. With the **When maximized: Auto-hide** option a fully
  maximized container's outer frame starts its title row's height above the
  maximize area, so the members fill the area and the row drops down over them
  while the pointer rests at the top of the screen
  ([ADR-0463](../adr/0463-auto-hide-maximized-title-bars.md)). A placement Begin supersedes a gesture whose end was
  lost, a refused Commit is delivered as Cancel, and a native move of a member
  that did not detach is cancelled so no member ever moves alone.
- The window-management modifier (the docking chord without Shift, Meta by
  default) acts on containers with a mouse or a pen: modifier + left drag moves
  the whole container, modifier + right drag resizes it from the nearest corner,
  and modifier + wheel rolls it up or down once per scroll gesture. Over an
  independent window the left chord stays KWin's move and the right chord starts
  KWin's resize. The pen has its own chords: modifier + tip moves, modifier +
  Ctrl + tip resizes and modifier + eraser docks; without the modifier the tip
  and eraser belong to the application. On a touchscreen a finger held still on a window's own title bar picks
  it up into the same dock drag. See
  [ADR-0282](../adr/0282-containers-never-lock-and-speak-modifier-chords.md).
- Whole-container minimize is session state, not derived page state: a
  topology mutation re-plans every container but never resurrects a minimized
  one, and only an explicit restore (task list, group menu, or chrome) brings
  it back. Without this rule a dropped window could target or raise a
  container the user had minimized away.
- A maximized container tracks KWin's current maximize area. A mapped,
  work-area-reserving panel reduces the group frame; releasing that reservation
  for an auto-hidden panel expands the group to the usable output. Revealing or
  changing the panel mode re-resolves the area again without replacing the
  container's independent restore frame. After KWin finishes any work-area
  rearrangement, the compositor also reconciles each owned member's requested
  frame with the container solver's stored target. This prevents KWin's
  ordinary-client constraint pass from moving one member independently when a
  restored floating group makes an auto-hidden panel reserve space again.
  Whole-container maximize, member focus presentation, and minimized groups
  remain under their existing placement or temporary native-frame authority
  until those modes restore the group.
- Closing a member removes only that client. Outer close offers **Close All**,
  **Ungroup**, or **Cancel**.
- A member maximize action temporarily focuses that tile without destroying the
  split tree. Member fullscreen temporarily occupies its output, then restores
  the container exactly. Alt-Tab or an outside panel may take focus while that
  native fullscreen remains active; leaving fullscreen preserves that outside
  focus. Focus presentation is owned per container: each container may present
  one member alone, and a request inside one container never rejects, restores,
  hides, or activates anything in another. Whole-container actions from the
  shared chrome, task list, or group menu (maximize, restore, minimize, shade,
  raise) leave only that container's own focus presentation; a topology
  mutation, which re-plans every group, restores every container first. If
  KWin reports a competing member maximize/fullscreen request while another
  member of the same container already owns temporary focus presentation, the
  compositor rejects that request and restores only the requesting member's
  committed frame/state.
  That one rejection also reactivates the accepted owner, because KWin may have
  activated the requester before reporting its native state change. This is not
  a focus lock: later Alt-Tab, panel, and outside-window focus remain unchanged;
  leaving fullscreen preserves that outside focus.
- Dialogs and other transients float above their owning member and follow the
  container. A crashed member is removed without destabilizing peers.
- Minimum and maximum client sizes constrain divider movement. If the available
  area cannot satisfy all members, the container enters an explicit recoverable
  overflow state rather than clipping silently or corrupting saved ratios.
- A grouped member's frame changes only through tile-border (divider)
  operations and container reflow (outer resize, work-area reconciliation,
  keyboard divider resize). Native interactive resize on a member — decoration
  edge drag, `Alt`+right-drag, or the keyboard resize shortcut — is vetoed at
  move/resize start, and grouped members carry no resize-only decoration
  borders, so no affordance advertises the blocked capability
  ([ADR-0117](../adr/0117-veto-native-resize-for-container-members.md)).
  Without the veto, the member's real geometry diverges from its tile until
  the next reflow snaps it back.
- Task lists and Alt-Tab expose exactly one primary active-page member as the
  native activation target. The dock, taskbar and bundled Alt-Tab show the
  container's own name and a dedicated icon depicting tabs and split panes
  within one frame. The icon uses the container's chosen color or its resolved
  theme accent. Every other member is suppressed while grouped;
  activating or unminimizing an inactive-page member activates that page before
  it can paint. Each member's independent task/switcher/minimized baseline is
  restored on detach, normalization, close recovery, rollback, or unload.
- Tabs have their own names: **Tab 1**, **Tab 2**, and so on until renamed.
  The group menu's **Rename Tab…** submenu selects a tab by its stable ID.
  Blank text resets its numbered name. Names and assigned numbers survive
  reorder and member-title changes; moving a page preserves its custom name
  and preserves its number unless that number is taken in the destination.
  Saved workspaces preserve both. Names are trimmed, limited to 255 characters,
  and reject control/format characters and invalid Unicode. See
  [ADR-0429](../adr/0429-container-and-tab-identity.md).
- Theme decoration tokens may place the outer controls on either side and lay
  tabs left-to-right or right-to-left. This presentation choice never changes
  page order, stable IDs, keyboard traversal, or persistence semantics.
- A container may pin its content-area aspect ratio through the group menu's
  Aspect Ratio submenu (unlock, lock the frame's current ratio, or a 16:9 /
  4:3 / 21:9 / 1:1 preset). While pinned, outer pointer and keyboard resizes
  derive the follower edge from the locked ratio — the rectangle grouped
  content (for example a windowed game) actually occupies — while minimum
  frame sizes still win and the follower stays anchored at the baseline edge
  the drag does not move. Maximize fills the work area and is deliberately
  unconstrained; restore returns the saved frame. The lock is process-local
  placement state like the maximize restore frame.
  See [ADR-0162](../adr/0162-container-aspect-ratio-lock.md).
- A container may be rolled up ("shaded") to a compact, still-visible,
  still-movable identity badge through the shared-row control or group menu,
  distinct from whole-container minimize/iconify: a shaded container is never
  sent to the dock as one collapsed entry (minimized and shaded are
  independent states), and no member's real frame is ever resized. Instead,
  every member's paint and pointer input is genuinely removed
  (`KWin::Window::setHidden`), while the shared-chrome anchor member is kept
  paintable through KWin's own force-visible scene API so the strip itself
  stays visible and draggable. Nothing but the strip may remain on screen or
  receive input: no stale member image, no transient of a member, and no
  hidden member revealed or focused by a KWin activation. The badge width is
  derived from chrome metrics and tab count, capped by the former container
  width, so roll-up genuinely shrinks the frame. It paints the container
  identity color and a label with the container's own name, the rename or
  "Container"
  ([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md),
  superseding the page-title label of
  [ADR-0168](../adr/0168-a-generated-name-never-displaces-a-real-title.md)).
  It keeps bounded page pills; clicking
  a pill activates that page and unrolls. Unroll restores the exact frames,
  content, and the member focus held at roll-up. See
  [ADR-0099](../adr/0099-shade-whole-containers-by-hiding-member-content.md)
  and [ADR-0139](../adr/0139-identity-borders-focus-and-rolled-up-badge.md).
- A container may be renamed and given a user-chosen accent color through the
  group menu. Both are process-local presentation overrides (not part of the
  persistence-neutral `Core::WindowContainer` model below). **A container is
  titled by its own name**: the rename, else the translated default
  "Container", never a member's application or window title, on every
  layout (classic row, split-deck title tab, rolled-up badge); a rename also
  replaces the collapsed dock/task entry's title. The color replaces the
  shared row's accent (active-tab underline, rename text, focus cue). The
  rename prompt keeps prefilling the raw override, not the default name
  ([ADR-0281](../adr/0281-split-deck-container-title-and-container-names.md);
  the `Container N` numbering of
  [ADR-0163](../adr/0163-generated-container-names-for-the-rolled-up-badge.md)
  is retired).
  An explicitly saved workspace persists both overrides with its layout and
  reapplies them when that layout is reopened. Unsaved live topology is not
  automatically restored across compositor restarts; see
  [Saved workspaces](workspaces.md) and
  [Hybrid container chrome](hybrid-chrome.md).
- The shared title row is either the classic full-width row or, for the
  Corner Bar themes, a split deck: the name and window buttons on a title tab
  at the left (at most 20% of the width), the page tabs and group controls on
  a deck at the right (at most 75%), an input-transparent gap between them,
  and a card carousel when the tabs overflow; a plain wheel over the deck
  steps tabs ([Hybrid container chrome](hybrid-chrome.md) "Split-deck row").
- The shared title row keeps a visible native-title toggle and group-management
  menu opposite the normal window buttons. `Meta+Shift+C` toggles the same
  active-group choice. Server-drawn member titles restore their exact prior
  border state on detach, release, and compositor shutdown; client-drawn title
  bars remain controlled by their applications.
- A visible server-drawn member handlebar has a 108-logical-pixel supported
  minimum for its four miniature controls, centered grip, and button-free
  native detach region. The shared decoration-painter layout owns those
  rectangles for both preview paint and live KDecoration; narrower tiles omit
  the grip and report an explicitly unsupported constraint-overflow case to
  the container sizing owner.

## Persistence

Snapshots version and persist container geometry, output/workspace identity,
page/tab order, tree topology, ratios, active selections, and application
restore tokens when supported. Output identities may be remapped after hotplug;
topology must remain valid even when geometry cannot be restored exactly.

Every mutation needs invariant tests plus serialize/restore round trips. Display
and interaction coverage belongs in the
[testing harness](../development/testing-harness.md).

## Current implementation

`src/core` currently implements the persistence-neutral layout tree and
container value model. It supports page creation and activation, recursive
split insertion, divider-ratio updates, detach/remove normalization,
cross-tree member swaps, page reordering, structural validation, singleton
detection for compositor unwrapping, and schema-versioned JSON round trips.

The model intentionally allows a validated singleton as transaction staging
state. The compositor bridge consumes `singleWindowId()` and, when a published
group would fall to one member, detaches the survivor in the same scene
transaction. Its atomic `DockWindows` entry point also keeps the initial
singleton private until a two-member split commits. The committed empty
snapshot is a terminal event and the container is then removed.

Two KWin paths now consume this model. The completed Compositor-MVP D-Bus
bridge remains per-container and development-only for mutation. The
process-local Hybrid runtime owns session-wide cross-container commands,
recursive size negotiation and overflow, full independent-window restore
values, active/inactive page state, focus selection, group placement, and
shared scene-resident chrome composed with the QindaQt KDecoration.

The production Hybrid graph implements pointer and keyboard docking/detach,
complete-page and one-member reorganization, divider and complete-group geometry
controls, member maximize/fullscreen focus mode, focus-safe minimize/close/native
detach, transient following, lifecycle focus/stack/output synchronization,
collapsed task/switcher identity, Close All/Ungroup/Cancel, virtual
accessibility trees, and readable process-local snapshots. Native minimize of
any visible grouped member minimizes the complete container; restoring exposes
only its active page. Nested workflows create and detach a group through the
real input paths, require live QindaQt decorations, and verify exact restoration
when a grouped plugin unloads. Final qualification evidence is maintained in
the [testing harness](../development/testing-harness.md).

### Dissolution, output removal, and focus

These rules keep the session-wide model coherent when the world changes under
it ([ADR-0384](../adr/0384-degrade-the-visibility-snapshot-per-window-and-rescue-stranded-windows.md)):

- **Every dissolution forgets its container.** A container dissolves when a
  member closes, a member is title-dragged or tab-dragged out, the context menu
  ungroups it, or keyboard detach/group/tile moves its second-to-last member
  away. The session reconciles a `ContainerLifetimeLedger` against every
  topology it publishes, and any vanished id has its placement (maximize and
  restore frames, rolled strip, aspect pin), shade, minimized, and appearance
  state forgotten exactly once. A dissolved container's leftover maximize record
  used to fail "no valid maximize area" on every work-area change.
- **Nothing is re-applied outside every output.** After an output is unplugged
  KWin evacuates ordinary windows; Hybrid then re-applies frames of its own. A
  window leaving a container gets its independent restore state, captured when
  it joined, with a vanished output name dropped and a frame that overlaps no
  remaining output moved into the nearest output's work area. Maximize restore
  frames, rolled strips, an iconified window's unroll frame and a fractional
  maximize's restore frame get the same rescue, ordinary stranded containers
  are moved by `refreshStrandedContainers()`, and a final pass after every
  output change brings back any independent window KWin left outside every
  output. Frames hanging off an edge are left alone; fullscreen, maximized and
  quick-tiled windows remain KWin's.
- **A hidden member never keeps focus.** If KWin activates a hidden member of
  a container that is neither rolled up nor in member focus mode, focus moves
  to that container's visible member (its chrome anchor first) one event-loop
  turn later, or on to the next window when the container shows none.

Persisted login-session restore, mixed-DPI output migration, and physical
hardware qualification remain later desktop work. Current and intended behavior
are separated in
[Hybrid topology](hybrid-topology.md), [Hybrid constraints](hybrid-constraints.md),
[Hybrid chrome](hybrid-chrome.md), and the
[testing harness](../development/testing-harness.md).

## Application-requested placement

An application may explicitly place its own new window as a container tab or
tile through the [native application window management API](application-window-management.md).
The application chooses its shortcuts and creates content; the compositor
authenticates both surfaces and publishes one complete topology/scene mutation.
Ordinary clients retain their behavior when they do not use this optional API.
