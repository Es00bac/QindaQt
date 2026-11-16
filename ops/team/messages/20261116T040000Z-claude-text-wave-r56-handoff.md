# Text wave and desktop r56 — handoff

Requested by the owner: QindaQt app text stayed small whatever the Settings
font size; more system options for how QindaQt apps look with the desktop; fix
the Qind Qompany theme and its layout; and a quick-launch hover where the
pinned application's name grows out of the bar as a tab while the icon grows
over its neighbours, made to look its best in Qind Qompany. Worked in this
session by Claude on qinda as manager, with five implementer lanes and one
reviewer on Sonnet, each in its own worktree under
`~/work_SPaC3/container-wm-workers/`.

## Exact sources

- container-wm `4e26c654d` on hub `main` (plus this record). Lane merges: `706dd1c58` text-chrome
  (ADR-0457), `43e94f5ac` tk-apps (ADR-0460), `7742e635d` appearance-sizing
  (ADR-0456), `b3718aef7` text-shell (ADR-0458), `f73eabefc` quicklaunch-hover.
  Manager commits: `2c08c8d87` (ADR-0459 SDK ABI sub-slot, token session
  `followDensity`), `2d41e1fa2` (stray fragment that broke the Settings
  compile), `bab7a251d` (no whole-strip hover plate under a quick-launch pin),
  `4e26c654d` (docs: r56 consumers and PDEPEND rule).
- container-wm `f2fa8d662` on hub `package/text-wave-r56`: `bab7a251d` joined
  with `package/qind-qompany-r55` so the controller picture mapper qinda runs
  is kept. The mapper is still NOT on `main` and still claims ADR-0455.
- QindaGentoo hub `master` `f6714a2` (`5e325a9` for the packages, then `7fa2e4f` and `f6714a2` below): `a8b6410` removable media
  `0.1.0_p20261115`; `cda4376` `:=` desktop deps for QindaOffice, QindaWeb,
  QindaStudio and removable media; `eb5d7c6` `media-fonts/barlow-1.408`;
  `3912201` desktop `0.1.0_pre20261002-r56` (`SLOT="0/1"`); `12b7c78` System
  Monitor `0.1.0_pre20261115`, QindaLink `0.1.0_pre20261115`, Android
  Applications `0.1.0_p20261115`, removable media `0.1.0_p20261115-r1`, all
  pinned to `f2fa8d662` with `>=…-r56:=`; `5e325a9` PDEPEND on the rebuilt
  removable media and the Settings1 restart note.

## What landed

- Chrome text (ADR-0457): window titles, hybrid chrome and handlebars use the
  interface family and point size times text scale; title height is the larger
  of the authored height and the line height; the handlebar follows the
  button style (no traffic-light dots under keycaps).
- QindaTK apps (ADR-0460): `ApplicationTokenSession`
  (`QindaQt::AppTokenSession`) publishes QST tokens from System Monitor,
  QindaLink, QindaLutris, Screenshot, Voice, Viewer and Android Applications,
  so they follow the desktop font, scale and colours.
- Appearance sizing (ADR-0456): `appearance.density`, Text and size presets,
  `Tokens.size`, `TokenFacade::setDensity`; frozen layouts pinned by
  `DensityTests::frozenLayoutsMatchBase`.
- Shell text (ADR-0458): every shell surface uses the type ramp; panels grow
  with text (`PanelTextGrowth`, 28/34/42 px at 10/12/15 pt); passive tray items
  hidden (the stray "X" was the Xwayland Video Bridge) with a fallback icon.
- SDK ABI (ADR-0459): the desktop carries `SLOT="0/<sdk-abi>"`, consumers use
  `:=`. Root cause of the removable-media exit-3 loop: r55 inserted
  `cornerStyle` mid-`ThemeSpec`.
- Quick launch: `QuickLaunchHover`, `NameTab`, `TabBody`, `Keycap`. Under Qind
  Qompany the tab is an enamel plate with Barlow caps label tape, stitches and
  the marigold/teal stripe, and the pin lifts onto a keycap; round themes get a
  plain tab.

## Verification

- 11 touched app and shell targets build on the combined tree; 22 focused rows
  pass; the plate-mode, quick-launch-hover and dock rows pass 4 of 4.
- `docs_validation` 651 documents; `mkdocs build --strict` passes on the
  package branch.
- Independent review of the recipes and ABI change: one blocking finding (an
  exact PDEPEND pin on the pre-r55 removable media) and one should-fix
  (Settings1 restart note), both repaired in `5e325a9`.

## Installed

- qinda, from source with MAKEOPTS unchanged: desktop r56 (exit 0 at 20:23
  MST, installed `SLOT` `0/1`, `qcheck -B` reports no bad file); removable
  media `0.1.0_p20261115-r1`, System Monitor `0.1.0_pre20261115` and QindaLink
  `0.1.0_pre20261115` (exit 0 each, binary packages built). Earlier the same
  day, against r55 headers (the same layout): removable media
  `0.1.0_p20261115`, QindaOffice `0.1.0_p20261111`, QindaWeb r6, QindaStudio
  0.2.0 and QindaTK r23.
- qinda-top, from qinda's signed binaries: desktop r56 (`0/1`, `qcheck` 2769 of 2769), Barlow 1.408,
  QindaTK r23 build 2, removable media `-r1`, System Monitor and QindaLink
  (`--usepkgonly --backtrack=0`, exit 0); then QindaOffice `p20261111` and
  QindaWeb r6 build 2 with `--nodeps`, after checking that every runtime atom
  of both is already installed: their binaries were bound `:=` to the r55
  sub-slot, which conflicts with r56 in a normal resolve.
- Settings1 restarted with `systemctl --user` (after `daemon-reload`) on both
  hosts; the r56 service owns `org.qindaqt.Settings1`. Four older
  `qindaqt-settings-service` processes on qinda belong to private test buses
  under `/tmp/dbus-*`, reparented to init by earlier runs, and were left alone.
  Nothing else was restarted. Removable media runs on both with no QST-1
  error since 20:20.
- Overlay `7fa2e4f` drops the Android Applications `0.1.0_p20261115` snapshot:
  its component build failed `src_configure` because the standalone Android
  component tree does not define `QindaQt::AppTokenSession`. The owner
  skipped it; `0.1.0_p20261009` (no tokens, so untouched by the ABI) stays
  installed, and its keyword lines were removed on both hosts. Overlay
  `f6714a2` moves the delivery list to desktop r56 and the three apps.

## Open

- Nobody has looked at the name tab on a live Wayland session; it reads panel
  facts by walking parents rather than through AppletChip.
- Container rows are a fixed 28 px (text fits to about 13 pt).
- `decoration_painter.cpp` is at 504 non-blank lines; decomposition review owed.
- Mapper merge to `main` and its ADR-0455 renumber.
- QindaOffice, QindaWeb and QindaStudio rebuild once on the next world
  update: they were rebuilt against r55, so their installed `:=` binding
  records the sub-slot from before r56 (the struct layout itself is unchanged).
  Run that update on qinda first so qinda-top finds `0/1` binaries instead of
  compiling QindaOffice (46 minutes on qinda).
- QindaStudio on qinda-top is still its pre-r55 build: qinda's binary needs
  libraw 0.22.1, libmypaint and other libraries the laptop does not have, so
  it needs a laptop source build or those libraries first.
- Android Applications needs `src/app_appearance` in its component tree
  before a new snapshot can configure.
- The 4K Samsung runs at scale 1.0; a scale change is the owner's call.

Requested next action: the owner logs out and back in (or reboots) on each
machine to adopt r56; the manager routes the open items above to the Shell
queue.
