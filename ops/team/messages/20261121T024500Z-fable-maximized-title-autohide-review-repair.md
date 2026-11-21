# maximized-title-autohide review repair

- Reviewer: an independent Sonnet session read `c404a5082` read-only and returned accept-with-nits: no P0 or P1, two P2, seven P3
- Repaired in the commit that carries this file:
  - P2 member focus placed the lone member on the container's outer frame, 29 px above the work area when the title row is hidden; the baseline now starts at the visible frame, and the dock preview outlines it
  - P2 a drag begun elsewhere (a text selection reaching the top edge) could drop the bar and lose its motion to it; nothing arms while a button is down, and the dropped bar ignores motion and wheel under a button it did not press
  - P3 a shown bar whose window was minimized or left the desktop now resets at the next pointer motion; a replaced decoration drops the stale image; `dropPresentation()` clears its record before hiding; a release swallowed by a popup grab is recovered; with both options off the pointer path returns at once
- Left as recorded limits (ADR-0463): the dropped window bar does not run KWin's modifier-click window commands; a bar on another output does not arm while one is lingering; the published `outerFrame` of a hidden-row container is the plan's, above the work area
- Evidence after the repair: 32 focused unit rows pass; `compositor.title-autohide.window.single-1080p` (24 verdicts, with the new `clientDragToTheTopDropsNothing`), `window.single-1440p-125` and `container.single-1080p` pass; validate-docs and mkdocs strict pass
- Not covered by a test: the member-focus baseline (it needs a live KWin window)
