# maximized-title-autohide handoff

- Candidate: the commit on `feat/maximized-title-autohide` that carries this file
- Unit rows, Debug, strict warnings, build root `.cache/small-team/build/maxtitle`: 27 of 27 pass (`compositor.title-reveal-policy` 8 functions, `compositor.hybrid-container-title-autohide` 6, `compositor.chrome-title-reveal` 6, `qindaqt.maximized-title-options` 4, plus the placement, maximize, shade, rescue, chrome-manager, overlay-raster, plan-builder, decoration, settings-schema and Appearance rows); five neighbouring compositor rows pass
- Nested private-session rows on qindaqt-kwin 6.6.6_p1-r8 with a real Settings1: `compositor.title-autohide.window.single-1080p` 23 of 23 verdicts, `window.single-1440p-125` pass, `container.single-1080p` 18 of 18
- Docs: `tools/validate-docs` (653 documents) and `mkdocs build --strict` pass; `tools/check-source-shape` reports only the three existing `tools/install-checkpoint` findings
- Not proved: pixels. The fork is non-dumpable and its capture authority refuses `ScreenShot2` in a private session, so the nested rows judge input, geometry and `hybrid.titleReveal` (a 1920x24 window bar with `paintedInkFraction` 0.9988 in a visible scene item) and record `pixelCaptures: unavailable`. That the bar reaches the screen needs a look in a live session
- Not built: touch has no gesture for the bar; the cursor over a dropped bar is the client's
- Next: integrate, cut the desktop revision, and check the bar in a live session after the next login
