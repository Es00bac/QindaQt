# maximized-title-autohide claim

- Worker: Fable (Program Manager session), branch `feat/maximized-title-autohide`, base `2078dabdd`, worktree `container-wm.worktrees/maximized-title-autohide`, build root `.cache/small-team/build/maxtitle`
- Outcome: an Appearance option, for windows and for containers, that hides the title bar while maximized and drops it down over the content when the pointer rests at the top of the screen (ADR-0463)
- Paths: `src/compositor/kwin` (new title-reveal files; additive edits to the chrome manager, scene overlay, placement, interaction filter, session, chrome appearance), `src/decorations`, `src/decoration_painter` (preference model), `src/apps/settings/appearance`, `data/settings/schema-v2.json`, matching tests and wiki pages
