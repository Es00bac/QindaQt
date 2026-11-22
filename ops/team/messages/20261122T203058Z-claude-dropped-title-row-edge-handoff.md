# dropped-title-row edge handoff

- Owner report (2026-11-22): a maximized container's auto-hidden title row, dropped from the top of the screen, shows a line along its bottom, worst on the BeOS-style (Corner Bar) split-deck row, where it crosses the gap between the name tab and the deck
- Cause: the overlay showed the attached title band, which carries 4 spill rows of the frame body: the body's top edge across the gap, the 3 px focused-member cue, and a side-edge stub
- Candidate: the commit on `fix/dropdown-title-edge-20261122` that carries this file (ADR-0464). `ChromeRenderer` gains `ChromeTitleRowPlacement::DroppedFromTop`: outline flipped about the row, split-deck pieces hang from a top rail, nothing painted below the row. `ChromeOverlayRaster` renders only the band at that placement; `KWinSceneChromeOverlay` sets it while the row is auto-hidden
- Unit rows, Debug, strict warnings, build root `.cache/small-team/build/dropedge`: `hybrid-chrome.*` (7 rows, new `hybrid-chrome.droppedrow` with 3 functions) and `compositor.chrome-overlay-raster` (new `droppedPlacementRepaintsOnlyTheBand`) pass, 8 of 8; `kwinscenechromeoverlay.cpp` compiles clean
- Pixels: renders of the real renderer and raster (Marigold split deck focused/unfocused, cut-corner split deck, classic) checked by eye before and after; the attached render is byte-identical to the pre-change one. Not checked in a live session
- Source shape: `tools/check-source-shape` hangs on I/O in this worktree (rglob; 19 s CPU in 500 s), so the limits were applied by hand: `chromerenderer.cpp` 484 non-blank lines, `ChromeRenderer::paint` 138 lines (frame outline and edge strokes extracted), new test file 135
- Docs: `tools/validate-docs` (654 documents) and `mkdocs build --strict` pass
- Next: package a desktop revision and look at a dropped Corner Bar row in a live session
