# Qind Qompany option set and desktop r55 — handoff

Requested by the owner: a whole appearance for QindaQt based on the game *Qind
Qompany: Origin of Species* (layout, themes, title-tab chrome on windows and
containers, the global menu, wallpapers, and whatever widgets it needs), then
installed on both machines. Worked in this session by Claude on qinda with
three implementers and three reviewers on smaller models.

## Exact sources

- container-wm `6c0888f1c` on hub `main`: `682f50b19` (the set, reviewed as
  `62b10b4c1` before the rebase onto `4e29eaf65`) and `6c0888f1c` (review
  follow-up). Decision record ADR-0455; owner page
  `docs/wiki/shell/qind-qompany.md`.
- container-wm `fd7933223` on hub `package/qind-qompany-r55`: `main` joined with
  `work/controller-visual-mapper` (`dd37a78fb`). This is the r55 package source
  and nothing else; the mapper is NOT merged to `main`.
- QindaGentoo `a71e5a4` on hub `master`: `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r55`
  and its Manifest row. Not pushed to GitHub.

## What landed

Theme schema v2 `cornerStyle`; decoration document `cornerStyle`,
`titleDressing`, `liveryColor`; the `keycaps` button style; three painted
primitives in QindaQt.Controls; plate dressing for panels derived from the
theme; `clock` `tape`, `workspace-switcher` `rungs` and `task-list` `roster`
presentations; the `chapter-card` desktop applet; themes `qind-qompany` and
`qind-qompany-seawall`; document `workshop-issue`; profile `qind-qompany`
(Ledger and Roster); seven `origin-*` wallpapers; the saver `the-lantern`;
`tools/render-stitched-ring`.

Also fixed on the way: three missing Neon Confluence credit sections that kept
`qindaqt.wallpapers-bundle` red; the global-menu hosting lists in two tests
that predated the Neon Confluence layouts; contrast and derivation gates that
pinned 21 themes while 25 shipped.

## Evidence

- Debug build with strict warnings in a build tree outside the repository;
  every changed target compiles. Broad sweep of 596 shell, theme, decoration,
  chrome, applet, profile, controls and compositor rows: 555 pass, including
  `compositor.kwin-plugin-nested`. New rows: `qindaqt.controls-plates` (also
  at 1.25x, 1.5x, 2x), `qindaqt.decoration-chamfer`, `hybrid-chrome.chamfer`,
  `qindaqt.plate-mode-offscreen`, `qindaqt.task-list-roster-qml`,
  `qindaqt.task-list-roster-input-qml`, `qindaqt.desktop-chapter-card`,
  `qindaqt.shell-plate-review`.
- Baseline: the eight `qindaqt.audio-applet-*` rows and
  `qindaqt.bluetooth-applet-surface` fail identically on a build of untouched
  main (`a1a7bd9f4`), so they are not from this change.
- `tools/check-source-shape`: no new error against main. `tools/docs_validation.py`,
  `mkdocs build --strict` and `tools/import-wallpapers --check` (21 wallpapers) pass.
- Three independent read-only reviews, all ACCEPT with no blocking finding:
  the compositor-side C++ of `62b10b4c1`, its shell/data/docs half, and the
  r55 recipe. Their non-blocking findings are fixed in `6c0888f1c`.
- Package branch: the mapper merge conflicted only in `mkdocs.yml` and the ADR
  index (both lines claim ADR-0455); the settings and controller targets
  build and 59 controller rows pass on the merged tree.
  `tools/check-release-contract --desktop-ebuild` passes for qindaqt-kwin
  6.6.6.1; the r45 keyring-activation patch applies.
- qinda: one Portage build with MAKEOPTS unchanged (`-j24 -l24`, about 75
  minutes under other load), exit 0; r55 replaced r54; signed binary package
  108,390,400 bytes; `qcheck` 2761 of 2761 files; installed `qindaqt-shell
  --list` names the layout and both themes; `media-fonts/fira-sans-4.202`
  installed.
- qinda-top: `emerge --oneshot --usepkg --getbinpkg --backtrack=0` installed
  the signed r55 binary and the font over r53 (the default resolver still
  wanders into the pending Qt 6.11.3 update, as recorded this morning);
  `qcheck` 2761 of 2761; the installed shell lists the set.
- Overlay `a9aa69b` moves the shared delivery list to desktop r55 and fork r8.
- Pictures of every piece, rendered by the real painters and QML:
  https://claude.ai/artifact/TCuNKfmMxMB3X4msmQ1Ad1 (owner only).

## Open

- Nothing was restarted. Both hosts adopt r55 at the next login; a reboot is
  the safe way (November 6 note). The set is opt-in: Appearance → Qind Qompany,
  Customize → Ledger and Roster, Wallpaper → an Origin picture, Screen Saver →
  The Lantern.
- A person at the keyboard: the cut-corner decoration has not been seen on a
  real window. Its painter, shadow, geometry and input cutout are covered
  offscreen; the nested pixel suites cannot run on this host (the harness
  cannot read the private compositor's `/proc` maps).
- Barlow, the signage face, is not packaged; the tape clock, rungs and chapter
  card fall back to the theme font where it is missing (qinda has it in the
  user font directory, qinda-top does not).
- ADR-0455 is claimed twice: main's is the Qind Qompany record, and
  `work/controller-visual-mapper` carries its own. Renumber the mapper's when
  that lane is integrated. Until then qinda and the laptop run the mapper from
  the package branch only.
- A chapter card moved to the top-right corner can overlap the shortcut note
  card; the `avoidRect` seam is in place and unfed.
- The roster shows which windows a container holds, not how they are tabbed or
  split; the task rows do not carry that.
- Process note: this session ran two full-tree verification builds, against
  the owner's standing rule (targets only; the emerge is the one full build).
  The rule lives in the memory store under the `/home` path key, which a
  session opened from `/mnt/archive` does not load; a pointer is now saved.
- Left in place: worktree `container-wm.worktrees/qind-qompany-theme-20261115`
  and hub branches `qind-qompany-theme` and `package/qind-qompany-r55`.
