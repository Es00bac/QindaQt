# QQ_Term cursor and rendering repair — source ready, installation needs authentication

- User outcome: repair the hidden startup cursor and sluggish terminal output.
- Application candidate: a431eb6d96792c1faa9b4df1af9700630560245f.
- Release/recipe: 016defd, tag v0.3.2; test-capture follow-up 8114162 changes no production code.
- Overlay: cb6edcf, exact =gui-apps/qqterm-0.3.2, existing QindaTK subslot 18.
- Application and overlay master checkouts and qinda hubs are in step.
- No delegated agents, external models or independent model reviews were launched.

## Changed paths and behavior

QindaQt_Apps: qml/TerminalView.qml, src/app/terminal_line.{h,cpp},
tests/tst_terminal_{viewport,render}.cpp, CMakeLists.txt, README.md,
docs/terminal-parity.md and packaging/gentoo/gui-apps/qqterm/qqterm-0.3.2.ebuild.
Overlay: new recipe, metadata/qinda-delivery and README.md. Desktop changes are
the terminal wiki, task/handoff summaries and this evidence thread.

Use exact fixed-row content geometry and flush pending delegate layout before
following. Respect a user scroll after a queued follow; preserve scrolled text
by its absolute history offset through eviction. Cache styled visible rows on
the GUI thread, avoid repainting unchanged rows, and batch only ASCII glyphs
whose advances/ink fit the existing cells. Unicode, fallback, styling and
selection retain independent cell rendering. PTY authority, toolkit code and
ABI, preferences and user shell processes are unchanged.

## Verification

- Actual configured MAKEOPTS: -j24 -l24, used for direct builds without overrides.
- RelWithDebInfo focused build: exit 0; no compiler warnings/errors.
- CTest application registry: 6/6, exit 0, 15.86 seconds. QtTest results:
  command_line 10, terminal_app 12, terminal_interaction 9, terminal_viewport 7,
  terminal_render 7; real process/D-Bus handoff fixture also passed.
- Additional actual resize-width check: viewport 7/7, exit 0, 6.29 seconds.
  Frame-capture wait: large-profile startup 3/3, exit 0, 0.895 seconds.
- Private PTYs/configuration/buses only; 50,000-line capped history, startup at
  small/default/large font scales, resize, zoom, screen clear and reader anchor.
- Independent-cell pixel comparisons: monospace, zoom and proportional fallback,
  with styles, concealment, selection, wide and combining glyphs; all pass.
- Real-window repaint check: another row changing does not repaint the static row;
  that row changing does repaint it.
- Render fixture, 300 identical 120-cell paints: 263 ms before, 10–12 ms after.
  This is a paint-path measurement, not an end-to-end application ratio.
- Startup/output PNGs inspected; the final 800x500 large-profile capture shows
  READY and cursor in the top row. Artifacts remain in the ignored application
  build/viewport/artifacts directory.
- Ebuild manifest: exit 0, no distfiles for git-r3. pkgcheck: exit 0 with inherited
  local maintainer-email metadata, Python-eclass and visible-VCS findings.
- Strict MkDocs: exit 0. Repository links/navigation: 640 documents, exit 0.
- No user's PTY input, clipboard, credential collection or running desktop was
  modified by tests. perf sampling was denied by the host; no privileged retry.

## Installation and next action

The exact authorized command was attempted from QindaGentoo:

```sh
python3 tools/qinda-sync packages '=gui-apps/qqterm-0.3.2'
```

It stopped at sudo -n with "a password is required", before applying the recipe
or building/merging a package. Installed QQ_Term remains 0.3.1. No signed build,
system installation or installed-binary smoke is claimed. The user was asked
to authenticate with sudo -v; retry only after that explicit readiness reply,
or run the command above in the user's authenticated terminal. Do not update the
whole delivery as a substitute.

After merge, old processes retain their loaded executable/QML. Use
qqterm --new-instance to open the repaired executable without ending an older
session. The separate engine reflow/logical-copy issues, native screen-reader
qualification and full terminal parity remain open.
