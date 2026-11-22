## November 22 — dropped container title rows hang from the top; desktop r60 installed on both hosts

The owner reported that a maximized container's auto-hidden title row looked
wrong when it dropped, most of all with the BeOS-style (Corner Bar) themes: a
line hung below the row across the gap between the name tab and the deck.

Cause: the overlay showed the attached title band, which carries four spill
rows of the frame body (the body's top edge across the gap, the 3 px
focused-member cue, a side-edge stub), and the row's corners were rounded
toward the screen edge.

What landed (`main` `175a82ba2`, merge of `fix/dropdown-title-edge-20261122`
`bd1db18e2`, [ADR-0464](wiki/adr/0464-dropped-title-rows-hang-from-the-top.md)):
`ChromeRenderer` paints a `DroppedFromTop` placement as the attached row turned
upside down. A split-deck row's pieces hang from a rail along the top, and
nothing is painted below the row. The overlay raster renders only its band that
way while the row is auto-hidden; the body, hit testing and the reveal timing
are unchanged.

Evidence: `hybrid-chrome.*` (7 rows, including the new
`hybrid-chrome.droppedrow`) and `compositor.chrome-overlay-raster` pass, 8 of 8;
renders of the real renderer and raster checked by eye (Marigold split deck
focused and unfocused, cut corners, classic), with the attached render
byte-identical to the pre-change one; `tools/validate-docs` and
`mkdocs build --strict` pass.

Package cut: `package/dropped-title-r60` `04647dc3d` = main joined with the r59
line (made with `git merge-tree`; no conflicts). Archive
`git archive --prefix=QindaQt/ 04647dc3d | gzip -n`, which reproduces the r59
Manifest row byte for byte with r59's commit. Overlay `7453e0a` (ebuild,
Manifest) and `18960ba` (delivery pin), hub only. qinda: `qinda-sync packages`
with the exact atom, exit 0; the prepare-only plan was the one package.
qinda-top: the `qinda-sync` plan wandered into the held Qt 6.11.3 update, so it
took qinda's signed binary with
`emerge --oneshot --noreplace --usepkgonly --getbinpkg --backtrack=0`, exit 0,
after a pretend that showed only this package. `qcheck` passes on both hosts
(2770 files), and both installed compositor plugins carry the new placement.

Not done: nobody has seen the dropped row on a screen yet. The running sessions
keep their current compositor plugin until the next login.

## November 20 — maximized title bars can auto-hide; desktop r59 installed on both hosts

The owner asked for an option, for windows and for containers, that hides the
title bar while maximized and drops it down from the top of the screen, over
the content rather than above it, when the pointer goes there.

What landed (`main` `215269488`, merge of `feat/maximized-title-autohide`,
[ADR-0463](wiki/adr/0463-auto-hide-maximized-title-bars.md)):

- Settings → Appearance has **When maximized** (Always show / Auto-hide) for
  windows and for containers. Keys `appearance.windowMaximizedTitleBar` and
  `appearance.containerMaximizedTitleBar`; both default to `shown`.
- A window in auto-hide mode reserves no decoration border; the compositor
  paints the decoration's own title bar over the client's top rows and
  forwards its input, so buttons, double-click, drag out of maximize, the
  window menu and wheel roll-up are the real ones.
- A fully maximized container's outer frame starts its title row's height
  above the work area; the row is painted and hit-tested lower while it drops.
- The bar drops after the pointer rests 140 ms at the top of the screen (the
  panel above the window, or the screen edge), stays while the pointer is on
  it, leaves 320 ms after, and never drops while a button is held.
- `c404a5082` was reviewed read-only by an independent session
  (accept-with-nits); `0cb59690e` repairs both P2 findings (member focus
  placement, a drag reaching the top edge) and five P3 ones.

Evidence: 32 focused unit rows; the nested `compositor.title-autohide.*`
rows with real GTK clients and a real Settings1 on the private bus (window
24 verdicts at 1080p, also 1440p at 125%; container 18 verdicts);
`tools/validate-docs` and `mkdocs build --strict`.

Package cut: `package/maximized-title-r59` `5b54a78a5` = main joined with
the r58 line, overlay `d2a8978`. qinda: `qinda-sync packages` with the exact
atom, source build exit 0 in about 33 minutes. qinda-top:
`emerge --oneshot --usepkg --getbinpkg --backtrack=0` exit 0 from qinda's
signed binary (`qinda-sync` there still wanders into the pending Qt 6.11.3
update). `qcheck` passes on both hosts (2770 files on qinda), both installed
plugins carry the new contract strings, the resident `qindaqt-settings-service`
was restarted on both and returns the two keys, and the installed Appearance
page loads offscreen without a QML error.

Not done: nobody has seen the dropped bar on a screen. Private sessions on
this fork cannot be captured (non-dumpable, and `ScreenShot2` is refused), so
the nested rows judge real input, geometry and the `hybrid.titleReveal`
diagnostics instead. The running sessions still use the r58 compositor and
decoration plugins: the option takes effect at the next login. Touch has no
gesture for the bar, the cursor over a dropped bar is the client's, and the
member-focus placement repair has no test. The overlay commits were pushed to
the local hub only, not to GitHub.

## November 20 — voice commands: scene listing, tab rename and Gabbee's interpreter installed on both hosts

The owner asked for the Gabbee command key to take ordinary phrasing: rename
the active container or tab, name and recall windows, place windows by
compass direction, put a window into a named container and tab, open and
switch applications, use application menus, open folders, change volume and
brightness.

What landed here (`main` `593ba9530`):

- `b19336b77` merges `work/voice-scene`: `DescribeScene` on
  `org.qindaqt.WindowManagement1` ([ADR-0462](wiki/adr/0462-describe-the-scene-to-the-voice-command-provider.md))
  and the `rename-tab` operation. Admission is the same as `BeginCommand`;
  the listing is bounded (64 windows, 32 containers, 60 KiB), lists the
  subject first, sanitises titles, and carries each window's exported menu
  address. An independent review returned accept-with-nits; `931731f52`
  repairs them. The private headless native probe passes 8 of 8 Qt checks at
  normal and actual 150% scale, including the new `describeSceneAndRenameTab`.
- `593ba9530` documents the provider-side interpreter in
  [Voice input](wiki/architecture/voice-input.md).

What landed in Gabbee (`2701fd4`, its own repository and `docs/voice-assistant.md`):
an offline grammar plus a model-backed interpreter (the signed-in Codex CLI
through a tool-less `codex app-server`, or the Claude API) that returns a
typed plan Gabbee validates against what was spoken and executes. 655 tests
pass there. An independent review rejected the first candidate (a model
reply could reach `busctl` as an option; the Codex thread inherited the
user's tools; the hotkey capture was spent after the broker replaced it) and
accepted the repair.

Package cut: `package/voice-assistant-r58` `2fecc50e4` = main joined with the
r57 line (which carries the controller picture mapper main does not), overlay
`1cc26c1`. qinda: `emerge --oneshot --buildpkg=y --usepkg=n` exit 0 for
desktop r58, `emerge --buildpkg=y` exit 0 for Gabbee and `dev-python/anthropic`.
qinda-top: `emerge --oneshot --usepkg --getbinpkg --backtrack=0` exit 0 for
both. `qcheck` passes on both hosts (2770 and 378 files) and the installed
plugin carries the new operation. `qinda-sync` without atoms stops on qinda-top because
`qindaqt-kwin-6.6.6_p1-r8.tar.gz` is not published in qinda's distfiles; that
predates this work and is still open. Both voice providers were restarted and
report `reasonCode ok`; `GABBEE_ASSISTANT=1` is set in the owner's Gabbee
environment file on both hosts (backups beside it).

Not done: no spoken command has been run end to end in an installed session
(the microphone was not opened); the compositor plugin with `DescribeScene`
is on disk and loads at the next login; the Claude API provider has not met
the real API; `place` cannot move a window to another output.

## November 16 — desktop r57 and System Monitor r1 installed on both hosts; Studio and Office paused

Second text wave, after the three defects below. Two lanes merged to main:

- `cf018ec39` System Monitor lays out in text units. Below about 90 by 48
  body units the dashboard becomes one scrolling column
  (`StackedDashboard.qml`); `tst_dashboard_large_text` covers it.
- `23a5e63c0` `NotificationCenterApplet.qml` imports `QindaQt.Tokens` (72
  "Tokens is not defined" errors per session, implicit size 0) and
  `TaskListRosterMember.qml` tolerates a null `host`. New ctest
  `qindaqt.shell-qml-singleton-imports`.

Packaged from `package/text-wave2-r57` `926fc84c9` (the r56 line plus main
`23a5e63c0`), overlay hub `master` `ccca177`, recipes accepted by a separate
reviewer: `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r57` and
`gui-apps/qindaqt-system-monitor-0.1.0_pre20261116-r1`. Installed on
2026-11-16: qinda from source through `qinda-sync packages` (exit 0, about
three hours under a load of 30 to 60), qinda-top from qinda's binaries with
`emerge --oneshot --usepkg --getbinpkg --backtrack=0` (exit 0). `qcheck`
passes on both (2769 and 14 files).

Evidence from the installed binaries: System Monitor grabs with the session
theme and large text on both hosts, docked at 1920x1080 and stacked at
1280x720 (qinda) and 1366x768 (qinda-top). Under gdb in a private session,
installed `qindaqt-viewer`, `qindaqt-voice` and `qindaqt-screenshot` each
reach `QindaTK::Theme::applyQst`, which no r56 desktop app did. The shell
and compositor parts take effect at the next login; running applications
keep the old library until restarted.

Known behaviour, not a regression: an app that starts before Settings1
answers shows the toolkit preset (small text, graphite colours) until the
answer arrives, then adopts the theme. One cold start on qinda-top under a
load of 33 grabbed at 2.5 s showed it; freezing a private Settings1 for 4 s
reproduces it and the 10 s grab is correct.

Paused at the owner's request, nothing merged, packaged or installed:

- QindaStudio literal text sizes: hub branch `work/desktop-text-20261116`
  `0875283` (WIP on `e57dcfa`), worktree
  `~/work_SPaC3/worktrees/QindaStudio-desktop-text`. Built; focused tests and
  18 pt recaptures have no result. Needs a new version, not a revision.
- QindaOffice token publication: hub branch `work/desktop-tokens-20261116`
  `7836811` on the installed commit `c3bfcbf`, worktree
  `~/work_SPaC3/worktrees/QindaOffice-desktop-tokens` (3.7 GB `build-tokens/`
  kept). The worker saw `TokenFacade::publish` and `Theme::applyQst` hit in
  `qindanote`; test run and grabs unfinished.

Open: System Monitor's docked side panels scroll, Layout > Reset does
nothing in stacked mode and the stacked boundary has no hysteresis; unwired
QindaTK apps follow the text but keep the toolkit's own colours.

## November 16 — why QindaTK apps stayed tiny after r56: three defects, installed on both hosts

The owner reported System Monitor still microscopic. Three separate defects:

1. **Unwired apps.** About twenty QindaTK apps never published tokens.
   QindaTK now sizes its ramp and picks its families from the platform theme
   font in every process (QindaTK `18201532`, D-364,
   [ADR-0461](wiki/adr/0461-qindatk-text-follows-the-platform-theme-font.md)).
2. **Wired apps.** `ApplicationTokenSession` never published in any installed
   app. Its registration `QQmlComponent` stayed Loading once the root QML
   imported the same module from the dynamic plugin (Qt 6.11), so System
   Monitor, QindaLink, QindaLutris, Screenshot, Voice and Viewer kept the
   toolkit preset. Main `6a4a8661b` resolves the singleton synchronously;
   `publishesBeforeTheApplicationLoadsItsRootQml` failed 3/3 before and the
   suite passes 8/8 after. Same commit: System Monitor's columns and meter
   labels grow with the text.
3. **Black status colours.** The QindaTK bridge took `status.*.foreground`
   (text on the hue, black on dark themes) for success/warning/info. Hidden
   until (2) worked. QindaTK `cda75b3a` (D-365) takes the hue.

Packaged on overlay hub `master` `0c3624a`, archives staged in qinda's
distfiles, delivery list updated: `dev-libs/qindatk-0.1.0-r25`,
`gui-apps/qindaqt-system-monitor-0.1.0_pre20261116` and
`gui-apps/qindalink-0.1.0_pre20261116` (both from
`package/token-session-r56a` `41e349177`, the r56 line plus the repair).
Installed on 2026-11-16: qinda built all three from source through
`qinda-sync packages` (exit 0); qinda-top took qinda's signed binaries with
`emerge --oneshot --usepkg --getbinpkg --backtrack=0` (without
`--backtrack=0` the resolver wandered into unrelated rebuilds and failed).
`qcheck` passes on both for the three packages. The installed System Monitor
grabs with the session theme and large text on both hosts (qinda: Manrope
13 pt; qinda-top: Fira Sans Medium 11 pt at text scale 1.15), and a probe in
qinda's live session reads `Tk.Theme.font.body` 17 with the installed
toolkit. Running applications keep the old library until restarted.

Evidence: System Monitor built from `6a4a8661b` against the r25 toolkit
source grabs with the session theme and 17 px text at a 13 pt setting; the
installed binary grabs with the 12 px preset. qindatk r25 alone gives every
QindaTK app the text size.

Open at the time (the desktop items below landed in r57, see above): Screenshot, Voice, Viewer and QindaLutris live in the desktop package
and get theme colours only with the next desktop revision (text size comes
with qindatk r25); the dashboard's fixed panel heights clip the last memory
row at large text; QindaStudio's roughly 290 literal `font.pixelSize` values;
`NotificationCenterApplet.qml` logs "Tokens is not defined" in the session
log; QindaOffice logs "no QindaQt tokens published".

## November 15 — text follows the interface font everywhere; desktop r56

Main `4e26c654d` makes shell, window chrome and QindaTK app text follow
Settings' font family, point size and text scale, and adds interface density
and Text and size presets
([ADR-0456](wiki/adr/0456-add-interface-density-and-text-size-presets.md),
[ADR-0457](wiki/adr/0457-chrome-typography-follows-the-interface-font.md),
[ADR-0458](wiki/adr/0458-make-shell-text-and-geometry-follow-the-font-preference.md),
[ADR-0460](wiki/adr/0460-publish-qst-tokens-from-every-qindatk-first-party-app.md)).
Quick launch grows a name tab out of the bar and lifts the hovered pin on a
keycap; Qind Qompany dresses the tab as an enamel plate with Barlow label
tape. The desktop now carries an SDK ABI sub-slot and its library consumers
depend with `:=`
([ADR-0459](wiki/adr/0459-version-the-desktop-sdk-abi-with-a-portage-sub-slot.md)),
after r55's `ThemeSpec` change left removable media in an exit-3 restart loop.

Desktop `r56` is one Portage build of `package/text-wave-r56` (`f2fa8d662`,
main plus the r55 mapper). qinda built it from source; qinda-top installed the signed binary. Both run it with System Monitor, QindaLink and removable media cut from the same commit, and with QindaOffice and QindaWeb rebuilt against the same layout; both report slot `0/1`, and `qcheck` passes 2769 of 2769 files on qinda-top with no bad file on qinda. Nothing was restarted except the
stale Settings1 service; both hosts adopt r56 at next login.

Open: a live look at the name tab; QindaStudio on qinda-top is still a pre-r55 build; Android Applications (skipped) needs the token library in its component build; container rows fixed at 28 px;
`decoration_painter.cpp` decomposition review; the mapper's merge and ADR
renumber.
[Exact handoff](../ops/team/messages/20261116T040000Z-claude-text-wave-r56-handoff.md).

## November 15 — Qind Qompany option set installed as desktop r55

Main `6c0888f1c` adds the Qind Qompany option set
([ADR-0455](wiki/adr/0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md),
[owner page](wiki/shell/qind-qompany.md)): two themes, the Workshop Issue
decoration, the Ledger and Roster layout, the roster, rungs and tape
presentations, the chapter card, seven wallpapers and The Lantern saver. It is
opt-in; defaults and every shipped look are unchanged.

Desktop `r55` is one Portage build of `package/qind-qompany-r55` (`fd7933223`):
main joined with `work/controller-visual-mapper` (`dd37a78fb`), because qinda
ran that mapper as the host-local r54 repack and a cut from main alone would
have dropped it. The mapper is not on main. qinda built r55 with MAKEOPTS
unchanged and replaced r54; qinda-top installed the signed binary over r53
with `--backtrack=0`. `qcheck` reports 2761 of 2761 files on both, and the
installed `qindaqt-shell --list` names the layout and both themes. The overlay
delivery list (`a9aa69b`) now names desktop r55 and fork r8. No desktop process
was restarted on either host; adoption is the next login, and a reboot is the
safe way.

Evidence: 555 of 596 rows in the broad sweep; the audio-applet and Bluetooth
surface rows fail identically on untouched main; the nested pixel suites cannot
run here. Three independent reviews (compositor-side C++, shell and data,
recipe) accepted with no blocking finding.

Open: nobody has looked at the cut-corner decoration on a real window; Barlow
is not packaged; both this record and the unmerged mapper claim ADR-0455, so
renumber the mapper's at its integration.
[Exact handoff](../ops/team/messages/20261115T234802Z-claude-qind-qompany-r55-handoff.md).

## November 12 — application-menu labels follow their content

Native global-menu popups now measure the full command, check column and
shortcut/submenu arrow instead of reserving a fixed 148px label column.
Their implicit and actual widths stay within the output; font changes resize
open menus, and constrained labels retain a full hover/accessible name.
Books' Read/Control company grants remain distinct and fully readable.

The compiled-module width, submenu and placement groups pass 31 checks;
the rendered grant labels were inspected. Strict MkDocs and the 641-document
link/navigation check pass. This isolated UI slice received direct diff and
evidence review; no delegated model workers were launched. Portage delivery
is pending administrator authentication, preserving the installed r54
controller changes. No desktop process has been restarted.

## November 10 — QQ_Term selection, clipboard and command assistance

QindaQt_Apps `95b484c` reached the qinda hub and checkout. It adds word,
displayed-line and rectangular selection, drag scrolling, a separate primary
clipboard path, and paged paste review. The Assist menu opens Plain English
and command completion for Codex, Claude Code, GLM and OpenRouter. A provider
returns editable text for Copy or Insert into the terminal prompt.

Seven application groups, the headless Wayland smoke and the X11 clipboard
fixture pass. The source build is ready for authenticated provider smoke.
The installed Portage package is 0.3.2. The engine probe still finds resize
cropping and physical line breaks in wrapped copies.
[Exact handoff](../ops/team/messages/20261110T231626Z-codex-qqterm-assistant-handoff.md).

## November 10 — QQ_Term cursor and speed repair

QindaQt_Apps source `a431eb6` and release `016defd`/`v0.3.2` are integrated
and published to qinda. Exact fixed-row viewport sizing, absolute reader
anchoring, cached visible-row snapshots and compatible ASCII paint runs pass
all six private application regression groups (45 QtTest results plus launch
handoff). Additional actual resize geometry, pixel checks and inspected captures
pass. The repeated-row paint measurement improves from 263 ms to 10–12 ms per
300 paints, without claiming an end-to-end speed ratio or resolving reflow.

Overlay `cb6edcf` publishes the exact new Portage recipe. After the user changed
sudo authentication, the focused retry built and installed only QQ_Term 0.3.2
on qinda with configured MAKEOPTS unchanged. The binary package's signatures
and checksums verify. The installed executable reports 0.3.2 and passes an
isolated 50,000-line output/clear/exit-status smoke in 1.823 seconds. Existing
terminal processes retain loaded code; `qqterm --new-instance` opens the
updated version without closing them. The [terminal contract](wiki/apps/terminal.md#november-10-cursor-and-responsiveness-repair)
and [task state](TASK_LIST.md)
record the bounded result. No delegated agents or model reviews were launched.
See the [source handoff](../ops/team/messages/20261110T192419Z-codex-qqterm-viewport-handoff.md)
and [installed receipt](../ops/team/messages/20261110T193717Z-codex-qqterm-installed.md).

## November 7: lock focus, System Monitor, file chooser, folder speed, bug hunt — RESUME HERE (Claude ⇄ Codex)

Owner reports:
- The lock screen flips between two monitors, so a password can't be typed;
  unplugging the second display was the only way in.
- System Monitor needs customizable charts, more sensor displays and a layout
  that fits 720p through 4K.
- The file chooser can't navigate (no Up, no Home, no places, no bookmarks, no
  preview).
- File Manager takes seconds to open a folder.
- A bug hunt was requested; the top five findings were fixed.

| Change | Where | Root cause / outcome |
| --- | --- | --- |
| Lock focus (ADR-0448) | qindaqt-kwin `ac4872d87d` | `SessionLockWindow::committed()` activated and raised on every commit; greeters commit every frame, so two outputs stole focus continuously. Now focus is taken on first map only, then on pointer entry |
| Shared credential entry (ADR-0448) | container-wm `b950150d9` | One `CredentialDraft` backs every output's password field |
| System Monitor charts (ADR-0449) | `698838f17` | Chart styles, value displays, Sensors panel, persisted options, responsive layout |
| File chooser (ADR-0450) | `8295194e6` | Navigation bar, places, File Manager and GTK bookmarks, preview |
| Launcher theme environment | `d3627411e` | The child allowlist dropped `QT_QPA_PLATFORMTHEME` and the style |
| Link duplicate session | `31eb641ce` | A refused or replaced session notified the router for the live device |
| Calendar load failure | `de9027415` | A failed calendar was registered empty and writable, so the next save overwrote the `.ics` |
| UPower coalescing | `202f263df` | Every PropertiesChanged ran a full refresh and an unconditional publish |
| Compositor1.Windows (ADR-0452) | `b7ea08fd4`, `4d9aa25fe` | Any peer read titles. Non-shell peers now get only `{applicationId, active}` of the focused window (QindaMouse profiles keep working) |
| File Manager latency (ADR-0451) | `7cbeb9adb` | Live QML property re-materialization, an uncached mime lookup, GUI-thread listing, Columns parent re-reads |

**Delivered:**
- Both hosts: `qindaqt-kwin-6.6.6_p1-r8`, `qindaqt-desktop-r51` and
  `qindaqt-system-monitor-0.1.0_pre20261107`. The laptop installed signed
  binpkgs from qinda, which also pulled `glibc-2.43-r4`.
- `qindaqt-desktop-r52` and `qindalink-0.1.0_pre20261107` are built on qinda
  from `7cbeb9adb`; the laptop install follows from the binhost.
- r50, the controller-only repack, is superseded by r51/r52, which carry
  ADR-0447 from source.
- Cuts were made by hand; the overlay was pushed to the hub only, not GitHub.
- Adoption needs a reboot, as for r49.

**After the reboot, check:**
- With two displays, the lock keeps focus on one output while typing, and
  moving the pointer hands it over.
- System Monitor at 720p and 4K.
- The file chooser's Up/Home/places/bookmarks/preview.
- Folder opens are instant.
- QindaMouse per-app profiles still switch.

**Ranks 6–10 fixed in r53** (`637fe2189`, with qindalink `pre20261107-r1`; installed on both hosts):
- Login Screen saves complete when pkexec cannot start.
- Link Unpair reports `StorageFailed`.
- The polkit agent drops dead queued requests and keeps the open dialog.
- Dock panels come only from the installed `qindaqt-shell` (ADR-0453; a
  test-build-only fixture admits the nested probe).
- The greeter treats `EAGAIN` as pending and exits for a relaunched greeter
  after a failed unlock.

**New open finding:** the nested `compositor.kwin-shell-window-actions` proof
deadlocks at compositor startup. `NightLightManager` calls KGlobalAccel through
`asyncCall`; that call is delivered in-process to the native shortcut service,
which makes a blocking `QDBusConnectionInterface::serviceUid()` call on the
main thread (eu-stack, libqindaqt-kwin). It reproduces on `da9548a38` without
the r53 changes and is intermittent (it passed earlier the same day). It could
in principle hang a real login; fix it in qindaqt-kwin's native shortcut
authorization (use the asynchronous, cached caller identity, or skip the check
for in-process calls).

**Remaining bug-hunt findings, not yet fixed (severity 0–99):**
- 28 each: the polkit requester name is spoofable by exe basename; an idle
  lease can leak on a race; Avahi uses blocking calls; the voice-name
  authority can be squatted.
- 22 each: keyring rekey `wasLocked` is hard-coded; Link send has no
  backpressure; mount-unit newline injection.
- 15: voice history drops a repeated phrase.
- 12: IPv6 SFTP `What=` lacks brackets.
- 10: network mount sync order.
- 8: the dev layer-surface list grows.

**Pre-existing test failures seen:**
- `qindaqt.launcher-contract-text`: `applet-runtime.md` lacks "registry
  contains thirty audited entry points" since `c394552ed`.
- Five file-manager UI rows fail identically on `8295194e6`.

## November 5: login and stability round

Owner report: the dock does not reveal in a new session until an app opens;
wired/Bluetooth gamepads stop working; dictation hotkeys die; the shortcut
approval dialog appears at every login; both hosts must run the newest
completed source, and crashed components must restore themselves. Specs and
lane table: `ops/team/specs/2026-11-05-login-stability/`.

Integrated on `integrate/login-stability-20261105` (fast-forwarded to hub main
at delivery):

| Fix | Commit | Root cause |
| --- | --- | --- |
| Dock reveal (ADR-0442) | `f92723957` | xwaylandvideobridge maps an opacity-0, fullscreen, focus-taking X11 window at login; the visibility policy treated it as an active window covering the output |
| Gamepads (ADR-0428 + node watch) | `970443162` | installed r46/r47 came from a delivery branch without ADR-0428, so any holder (browser, web view) paused desktop control; plus a stale node watch after reconnect |
| Delivery-line merge | `8d49574b2`..`cac9fdd9a` | installed line `2e00b187e` carried Harmony work main lacked; r49 from main alone would have dropped it |
| Dictation shortcuts + approvals (ADR-0446) | `4705d6745` | a lock ended bound GlobalShortcuts Sessions; approvals were never stored. Pairs with Gabbee r9 (`6c50876`) |
| Release gates | `f3ed4d587` | native lock header install path, phone icon catalog, stage-closure modules |
| Self-recovery (ADR-0445) | `1d119c1ae` | one restart per login for helpers, parkable units, no hang watchdog, exit 0 on bus loss, host crash ended the session, no hung-shell check |

QindaBorders `51af86c` (no joystick node for the virtual pointer) is on its
own hub main. Overlay commits prepared on qinda (unpushed until the cut):
Gabbee r9 `6e9ef81`, qindaborders p20261105 `9964db8`.

**Delivered 2026-11-06:** desktop r49 pins `0831fd09c` (overlay `5a7aed5`; only
the r45 keyring-activation patch applies). qinda built and installed r49, Gabbee r9,
QindaBorders p20261105 and QQ_Term 0.3.1 with Portage's configured MAKEOPTS and
published signed binaries. qinda-top then compiled the same eight-package set locally:
the four above plus QindaLink pre20261102, QindaOffice p20261105, QindaAnime Studio
p20261105 and QindaHear r1. The owner was streaming on qinda, so nothing was fetched from it.
The cut was manual, because `.cache/small-team/cut-package.sh` also pushes the overlay
to the public `github` remote. The fix-in-the-recipe tag `qqterm-0.3.1-recipe-source`
on qinda's QindaQt_Apps hub makes the pinned commit fetchable.

**Adoption needs a reboot, not a logout.** On both hosts a persistent SSH session
keeps the user manager alive across logout. Settings1, Power1, NightLight, Network1
and Bluetooth1 then keep running the old binaries and unit files, and
`NeedDaemonReload=yes` stays set. No daemon-reload or service restart was done in the
live sessions. A reload would apply `WatchdogSec=60s` to old binaries that never ping.
After the reboot, check:
- The dock reveals over an empty desktop.
- A pad keeps working while a browser holds it.
- Dictation hotkeys work after a lock or suspend.
- The shortcut approval prompt appears once, then not at the next login.
- `systemctl --user show -p WatchdogUSec qindaqt-settings-service` reads 1min.
- The October 16 post-reboot checks and s2idle wake test are still owed.

**Known gaps:** a compositor or `qindaqt-session` crash still ends the session
(restarting the compositor directly could bypass the lock); a shell whose event
loop runs but whose UI is frozen is not detected; the polkit agent and
removable-media watcher stay on a dead bus; `qindaqt.power-installed-package`
has failed on both lines since Oct 1; xwaylandvideobridge still receives
keyboard focus at login (KWin fork question).

## November 5 — Installed delivery line merged with main for r49

Integration branch `integrate/login-stability-20261105` now joins hub main
(`f6cd9f7d8`, plus the dock fix `f92723957` and the gamepad node-watch fix
`23ef713e8`) with the installed delivery line `2e00b187e`
(`package/firewall-applet-r47-20261031`; qinda runs r47 from it, the laptop r46
from its ancestor `f0f875f5c`). That line is the Harmony source (October 17–19,
through `89e341e46`) followed by copies of main candidates (`8ae1a235f`,
`b783f312a`, `166945927`, the Firewall applet) and delivery records.

- Every backported path takes main's newer version: ADR-0428 focused-application
  controller ownership with the reconnect-safe node watch, programmable input,
  Loader-owned input dialogs, QindaLink, the keyring request review and the
  battery decoder.
- Harmony content is kept: Neon Confluence and Tidal Observatory saver data,
  runtime and studio, saver settings and admission, native lock recovery and
  the shared idle lease (ADR-0398/0399), preferred sleep and native source power
  rules, Power applet Sleep with other sleep modes, retired legacy lid controls,
  Settings1 window-title-shape rejection, personal theme editing and the two
  Neon Confluence stock profiles (13 stock profiles in all).
- No ADR was renumbered: Harmony owns ADR-0398–0418, main skipped 0398–0425,
  and ADR-0426/0427/0429–0431 are identical on both lines.
- The delivery line had dropped Harmony's rows from
  [module boundaries](wiki/architecture/module-boundaries.md) when it copied
  `8ae1a235f`; they are restored.

**r49 recipe:** the merged source already contains the r40 shortcuts PIC, r42
dialog lifetime, r46 polkit session lifetime and r48 keyring request review
patches (each reverse-applies cleanly), so r49 must not apply them again. It
does **not** contain the r45 keyring activation patch that r46–r48 install. Its
source is `fix/keyring-activation-ownership-20261030` (`eee0a23c8`), which is
still review-blocked pending a real login, and its ADR-0430 number collides
with main's ADR-0430. Keep that patch in r49 or integrate the branch under a
new ADR number.

Verification on qinda used `build/merge-r49` (Release, strict warnings, the
release-page options, `-j10 -l30`). The full tree builds after two test-target
repairs for breaks that predate the merge on main (`fcc6bb620`). Two Harmony
counts that also fail on the installed line are reconciled (`8f0d63493`).
Focused offscreen groups pass:

- controllers 11
- input actions and shortcuts 6
- applet runtime, catalog and resolver 23
- shell runtime and QML 14
- shell panels and task list 29
- Settings Input 14
- Login Screen 4
- saver and animation 23
- lock and idle lease 23
- themes, appearance and schema 26
- desktop controls 32
- power, sleep and session actions: 60 of 61

`qindaqt.power-installed-package` has failed on both lines since `7f5dc6fbf`.
Its staged consumer does not link the SessionActions and SettingsClient
archives that `lid_policy.o` needs. `mkdocs build --strict` and
`tools/validate-docs` pass. Not run: the standalone controller-editor QML
fixture, nested compositor rows, a package build and a live login.

## November 2 — PlayStation battery report traced and coarse decoder corrected

The connected DualSense on qinda reports battery step 1 and charging code 1 in
five CRC-valid Bluetooth reports. Kernel sysfs, UPower and an owner/nonce-checked
Power1 peripheral receipt agree on 15% Charging. Linux represents the nominal
10–19% device band by its midpoint; this does not independently measure actual
battery charge. The user's comparison reading remains unspecified.

Source `cbde24b85` corrects a separate confirmed decoder bug: UPower's coarse
Normal level was presented as Full, and valid High/Full levels were rejected.
Supply and peripheral adapters now share the documented ordinal mapping and
keep explicit Unknown levels unknown even with a percentage placeholder. Numeric
percentages/charging states pass through unchanged. Two focused private groups
pass, 35 QtTest results in 1.33 seconds; strict docs and service-boundary checks pass.

No package build/install, controller write or live service restart was performed.
The installed r47 numeric reading is unchanged. See
[battery precision](wiki/architecture/power-service.md#battery-precision-and-upstream-enum-translation)
and [exact handoff](../ops/team/messages/20261102-controller-battery-handoff.md).

## November 2 — QQ_Term baseline audit and 0.3.1 repairs

QQ_Term 0.3.1 is integrated in QindaQt_Apps (`e8e998a`, tested source
`44088c4`) and published to qinda's hub. Regex search, explicit web/email links,
quoted file drops, multiline-paste review, window-local zoom and Qt accessible
output are implemented. Four private app regression groups pass (31 QtTest
results plus the D-Bus process fixture); narrow search and paste UI captures
were inspected. Overlay `dadd1aa` publishes the exact new recipe. The read-only
Portage resolver selects one upgrade and zero downloads.

**Full terminal parity is still open.** An independent engine probe reproduces
text cropping on narrow resize and newlines in soft-wrapped copies. Reflow
experiment `0a165c57` is preserved only on its QindaTK branch: a logical line
spanning history crashes libvterm (exit 134), so it is rejected and excluded
from the package. History, OSC 8, configurable shortcuts and native
screen-reader qualification remain gaps. No feature-completion credit changed.

**Not installed:** `qinda-sync --prepare-only` stopped at `sudo -n` because an
administrator password is required. No password dialog was opened, package
merged or live terminal restarted. From the QindaGentoo checkout, the user can
run `sudo -v`, then `python3 tools/qinda-sync packages '=gui-apps/qqterm-0.3.1'`.
[Current contract](wiki/apps/terminal.md) and
[exact handoff](../ops/team/messages/20261102-qqterm-audit-handoff.md).

## November 2 — Keyring request review before credentials

The native prompt now shows the bus/OS-derived executable and process identity,
observed parent context, requested operation, missing agent-reason truth and
shared unlock scope before password entry. Deny is focused initially; Continue
is required. Unknown requester identity cannot approve, and identity changes
invalidate queued/completed requests. Bounded QMP2 pairs daemon and helper.
[Contract and limits](wiki/architecture/keyring-daemon.md#request-identity-and-informed-approval).

Source `539aecf5a` is integrated on main and the qinda hub. Five focused CTest
groups and eight private protocol cases pass, including the real Wayland
two-prompt smoke. Portage revision 48 is prepared in overlay `9030897`; the
resolver selects one upgrade and zero downloads. Live installation, signed
package build and adoption remain pending administrator authentication.
The user must initiate administrator authentication for installation, then sign
out/in to adopt the paired daemon/helper. No real keyring was read or unlocked.

## October 29 — r44 Portage command ready

Revision `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r44` is published in the overlay
with verified source archives in both distfile caches. The laptop resolver selects
one upgrade and zero downloads. The actual source build/install remains for the
user-run command; no signed r44 binary or installed result is claimed.
[Exact command and preparation evidence](../ops/team/messages/audio-stability/20261029-r44-ready.md).

## October 29 — Audio stability source repairs verified

Source candidate `08dedc683` is integrated on qinda main.
[Exact handoff and verification](../ops/team/messages/audio-stability/20261029-handoff.md).

The investigation found that installed desktop r42/r43 omits the October 21
Audio1 rack/refusal, meter snapshot identity and coordinator revision repairs.
Those missing changes can cause growing memory use and disappearing/stale Audio
controls even while the service remains alive. No recent Audio1/shell coredump
was found; the latest Settings core instead shows its GUI blocked inside a
Wayland socket-notifier dispatch before external SIGABRT.

This source repair adds nonblocking display/clipboard dispatch, recovery for
removed virtual-strip sinks, exact owned-meter exclusion from the application
list, bounded F32 stereo buffers for meters/recording/VBAN, and safe Settings
focus registration during row creation/removal. The preserved October 21
endpoint draft was resumed without altering its original worktree.

Focused strict builds pass. Ten distinct CTest groups pass (79 QtTest results)
after isolating the existing service fixture from the user's presets. The
buffer regression also passes ASan/UBSan. Documentation and touched-source
shape checks pass, with the existing large transport files manually reviewed.
See the owning [Audio service](wiki/architecture/audio-service.md),
[Audio Settings](wiki/apps/audio-settings.md) and
[display writer](wiki/architecture/display-writer.md) pages.

**Not installed:** this is verified source, with no Portage transaction, live
service restart, logout or physical audio mutation. Delivery must include the
October 21 repairs as well as this change and retain the installed desktop's
other fixes. The saved EQ boost can become audible when the formerly refused
rack starts working; preserve the documented delivery notice.

## October 23 — Container identity and compact applets installed on qinda-top

Product source `133fb8211` is integrated on the qinda hub's main branch
(ADR-0429). Containers now use their own name and a dedicated tab-and-split
emblem in the resolved container color in the taskbar, dock and bundled Alt+Tab.
Tabs start as Tab 1, Tab 2, etc.; Rename Tab selects a stable page, and names
survive reorder, transfer and saved-workspace round trips.

Bluetooth, Audio, Network and Power have compact quick controls and direct
Settings routes. Audio opens with Input/Output expanded and optional mixer
bands collapsed. Bluetooth keeps secondary actions in its device menu and
recovers from an accepted operation whose readback never arrives. Power keeps
brightness gestures intact through popup forwarding and snapshot updates,
sends their final value once, and supports keyboards with discrete levels.

Verification: 30/30 focused CTest groups pass in 13.46 seconds; strict GCC builds
of the compositor and production shell pass on qinda. One isolated native
container lifecycle smoke passes. Strict MkDocs and repository link validation
pass. Details: [handoff](../ops/team/messages/container-identity/20261023-handoff.md).

Installed `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r43` on qinda-top through
Portage after the user's explicit install request. Delivery source `3ae099948`
adds the verified container/applet changes to the installed Harmony/input base
`645fb4dfc`, retaining the existing Settings patches and policy-aware Sleep.
The full signed package and isolated native smoke pass; all **2,422** installed
files/symlinks match its image. Desktop and service process identities stayed
unchanged. **Log out and back in to load the new shell and compositor.**

This targeted package preserves the installed Audio1/controller service code;
it does not activate the separate October 21 audio EQ repair or complete that
older delivery queue. The shared delivery catalog is unchanged. Details:
[installed handoff](../ops/team/messages/container-identity/20261023-installed.md).

## October 21: audio leak and controller ownership — RESUME HERE (Claude ⇄ Codex)

Both owner-reported daily-driving defects are fixed and integrated on hub main
`23e67e41b`. Nothing is built as a package or installed yet: per the
package-once rule, wait until the owner is ready to log out. Lane specs and
evidence: `ops/team/specs/2026-10-21-audio-controller/`.

| Lane | Integrated commits | Outcome |
| --- | --- | --- |
| Audio1 / panel applet | `cfecac73d`..`fa3b8a203` | Strip EQ racks now load (port names). Refused racks, sends, virtual buses and VBAN are tried once per declaration, which stops the ~310 kB-per-stream heap leak and the warning spam. Meter readings are no longer part of same-revision snapshot identity (AudioClient). Graph snapshots after console changes are no longer dropped (coordinator). `retry_backoff.h` is installed with the SDK. |
| Controller desktop input | `c5fcdd62b` (ADR-0428) | Only a non-web-engine holder that belongs to the focused application pauses a pad. Background apps and browser/QtWebEngine/Electron gamepad probes no longer disable it. |
| Default strict build repair | `d79ac9f25`, `ada426813`, `9f912b2e8`, `d88da83f8`, `23e67e41b` | Main had not built with `QINDAQT_ENABLE_STRICT_WARNINGS=ON` on GCC 15 since `be21286bd`/`8ae1a235f`. Fixes cover the macro timer cast, `Binding` default member initializers, Android fixture results, and the controller editor fixture (standalone-only, per ADR-0388). |

Gates on the integrated tree (qinda): full RelWithDebInfo build exit 0 with
no failures; 77/77 affected tests serial (`qindaqt.(audio|settings-audio|obs|controller|…)`,
`QT_QPA_PLATFORM=offscreen`); standalone controllers 15/15; mkdocs strict and
validate-docs pass. Known flake: under `ctest -j4/-j8` one applet QML row
fails per run (a different row each time); each passes alone.

Install notes for the owner and the package pass:
- The owner's `strip.virtual.1` equalizer (low shelf about +15 dB) has never
  loaded and will be audible after install. Warn the owner first.
- `media-plugins/obs-qindaqt` r2 pins `4f2eec0f2` (Audio1 schema 11) and polls
  `GetSnapshot` every 200 ms forever. Its GitHub archive source cannot reach
  hub-only commits; a new revision needs a fetch-restricted `git archive` of
  the desktop commit (same shape as qindaqt-desktop). Never push origin.
- New code takes effect only after re-login: the compositor plugin and shell,
  plus the Audio1 restart that `qindaqt-session` performs at login (ADR-0256).

Round 2 (owner: "Fix all"), started 2026-10-21 from `58f434b81`: four lanes now cover
every open item, plus Settings freezes diagnosed as KWin not-responding kills of a GUI
thread blocked in `wl_display_dispatch()`. See
`ops/team/specs/2026-10-21-audio-controller/round-2-open-items.md` for the branches and
scope. Package once after all four land.

## October 20 — Programmable controllers and shared macros installed

Product source `0c1e29fb3` is integrated on main (ADR-0427). Settings Input now
supports custom held key/mouse combinations, text blocks, named RGB profiles,
held modifier layers and shared typed macros with native keyboard and physical
mouse triggers. Fullscreen video alone keeps desktop control; lock/inactive,
Steam and genuine controller consumers retain their existing priority.

Signed `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r42` is Portage-installed on
qinda-top. Its controller remains `qindaqt_controllers_r40`; the original
compositor (1181) and shell (1318) remained alive. Five DualSense profiles have
the four-page preset, with five other profiles and saved motion speeds preserved.
Create cycles blue Desktop/purple Navigation; Options is Escape; R2 is Meta plus
left click with orange D-pad movement; touch contact enables gyro and touchpad
click is left click. Navigation's L2 selects green Ctrl editing. Both user config
files are owner-only (0600); Controllers1 and InputActions1 report ready.

All 14 focused groups pass (128 QtTest results, no failures/skips), including
warning-strict confirmation acceptance/cancellation lifetimes. Six complete
candidate application lifecycles and both final installed routes are clean.
Live macro assignment, delayed wait-only playback and removal pass without
typing/clicking into applications. All 2,420 installed files/symlinks match the
signed image. r40 retained 2,686 r39 base paths; r42 changes only four Settings
Input paths over r40, retaining 2,699 base paths. Final artifact: 87,674,880 bytes,
SHA-256 `2533aade6b725d94b50995a0519a68191a3dae524045ecd5de62b5bd4095e92c`.

The packaging source preserves installed Harmony baseline `645fb4dfc`, with
tracked PIC and QML lifetime patches; overlay `9f812bd` provides r42. The shared
r32 delivery catalog remains unchanged. No live voice utterance, physical button
press or browser-video playback was synthesized; source/SDL/private-bus fixtures
provide those behavior checks. No model workers or independent model review
were launched, following the direct quota preference. Detailed evidence is in
`ops/team/messages/controller-profiles/` and the owning controller/input-actions wiki pages.

## October 20 — Requested DualSense layout installed

Controller source `d4c85a4b5` is integrated on main. DualSense has separate family
defaults with all 19 requested bindings, held Voice1 command/dictation modes,
persistent gyro toggling and Meta+Shift mouse holds (ADR-0426). New voice holds
also recover from a previous provider Error without replaying an utterance.

Signed `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r39` is Portage-installed on
qinda-top. The running compositor loaded `qindaqt_controllers_r39`; the original
compositor and shell processes remained alive. Authoritative Controllers1
readback verifies 19 bindings on five profiles: one connected DualSense, three
remembered DualSense profiles and the DualSense defaults. Motion preferences and
all other controller profiles retain their values; the saved file is mode 0600.

The focused build and six CTest groups pass (43 QtTest results, zero failures or
skips), as does the real QML capability smoke. The installed Controllers route
reports `QINDAQT_ROUTE_CONSTRUCTED input ready`. Every one of the package's 2,411
installed files/symlinks matches its signed image. r38 replaced only five Settings
paths plus the controller plugin over the signed r35 image (2,688 base paths
unchanged); r39 changes only that plugin over r38 (2,693 base paths unchanged).
Final artifact: 87,296,000 bytes; SHA-256
`2edd3ee9a80a18b5c9a88b7101fc1d3132f09a47aa08eb3e6af39c19ff4f0f96`.

This is an explicit laptop repair over its installed r35 image. The shared
catalog's existing r32 baseline remains unchanged; use the r39 atom for this
layout until the next desktop delivery adopts it. No Desktop Harmony or animation
source was integrated here. No physical button presses or live voice utterances
were synthesized or recorded. All work and packaging are preserved on qinda;
no other model or worker was launched.

## Six-hour production checkpoint — in progress, 2026-10-19 UTC

The ordinary-preview crash is repaired: each shape owns its fill provider
through scene replacement. The new battery projection reads the existing
Power1 service and avoids a second firmware battery poll. On this laptop,
the required-telemetry 54s ordinary preview recorded3187 intervals,
max29.44ms, zero over50ms; the diagnostic firmware read reached65.91ms.
These bounded results supersede the failed ordinary preview below, without
claiming physical scanout or whole-edit acceptance. Source receipts and
ADR0418 record the authority/unknown-value contract.

The11s kitchen edit now has drawn head/arm changes, supported handover,
foreground collar occlusion and a lowering flesh hand. Rooftop tool strokes
and a skyline glance reuse a registered body. The first hourly Astra and
actual claude-opus-5-5 critiques accepted the improved method but rejected
the kitchen as final picture; subsequent attachment/hand repairs have native
still evidence only. Cook/receiver hand size remains a caveat. Twenty
settings exist, most still have held acting, and no finished animation,
installation or whole-desktop delivery is claimed. Hard stop12:27:44UTC;
next hourly critique08:27:44UTC.

## People-layer repair — frozen WIP, 2026-10-19 UTC

The main20 settings now use separate people/crowd selections over clean
environments;19 new environment plates and3 targeted corrections are preserved.
46 registered people/crowd masks retain the original character PNG pixels and
source canvas; shared textures avoid one full-image decode per person. Studio
adds composite/environment/people inspection and a24-view review score. The
unmatched Nao walk is confined to an explicit authoring layout, outside the main
edit. See [ADR-0417](wiki/adr/0417-separate-people-from-scene-environments.md).

15 focused CTests pass32.40s;603-document links and strict docs17.80s pass.
72 initial native inspection frames plus6 held-object correction frames exported.
An uncaptured Vulkan1920x1080 run across all24 review views records3012 frame
intervals through50.946s: p9517.310ms, max27.167ms, none over50ms. This is isolated
rendering evidence, not ordinary-session stability. The subsequent ordinary
preview exited139 (segmentation fault) without its pacing receipt and FAILED.

Most character acting is still held. Masks retain some scenery/prop fragments,
3D camera matching is unfinished, and no20-scene animation/artistic acceptance
or ordinary installation is claimed. The owner directed a production stop,
research and fresh Astra/Opus5.5 advice because elapsed time has not produced
adequate animation. This checkpoint is preserved for that critique, not accepted
for integration. Earlier walk claims below describe the superseded candidate.

## Mannequin reference and reusable walking cast — source candidate, 2026-10-19 UTC

The owner-directed local reference now blocks counter, terminal and walk actions
from three synchronized cameras and exports193 poses plus SVG guides. One
separated character sheet supplies editable SVGs and retained painted parts.
The laundry alley now projects the walk from fixed-length world joints; its
root continues across pose cycles and the existing live appliance monitor stays
in the setting. Original painted crops preserve detail and avoid costly runtime
contour work. See [ADR-0416](wiki/adr/0416-use-mannequin-blocking-for-reusable-screen-art.md)
and [authoring commands](wiki/development/screensaver-authoring.md).

Local affected consumers build and14 focused CTests pass (31.37s), including17
Python metadata cases,2978 construction assertions and15 native QML endpoint
checks. The isolated walk records906 native Vulkan1920x1080 intervals through
15.851s, max28.989ms, none over50ms. A separate main-edit cut-entry run covers
92–116.139s:1404 intervals,p9517.482ms,max29.171ms,none over50ms. The failed direct
vector/FBO approaches remain documented; they are not accepted performance.
Source/prompt hashes and bounded receipts are in `docs/art/neon-confluence/`.

This is one reusable rough performance. Counter/terminal art, alternate angles,
cloth/facial acting, twenty finished animated settings, artistic acceptance and
ordinary installation remain OPEN. Qinda preservation/verification is recorded
in the exact-candidate handoff; no new model worker or main integration is claimed.

## Kitchen attachment/camera repair — source candidate, 2026-10-18

The kitchen now holds its four camera compositions and replaces the cook's
whole-arm slide with a bounded registered forearm bend. Hand-only drawing
replacement preserves the canonical cuff/forearm ink and the live CRT remains
unobscured. [ADR-0415](wiki/adr/0415-bend-registered-limbs-with-canonical-attachment-art.md)
records the passive rendering/metadata contract and software fallback.
All affected consumers build;12 focused saver/animation/telemetry CTests pass
(29.04s), including10 authoring rejection/validity cases. Seven native GPU frames
pass readiness and two sleeve regions differ by at most one8-bit channel value
across release. A separate uncaptured Vulkan1920x1080 run covers0–23.901s:
1389 intervals, p9517.565ms, max28.796ms, none over50ms. Source hashes and bounded
receipts are in `docs/art/neon-confluence/kitchen-joint-preview-20261019.json`.
These are continuity/rendering repairs, not twenty finished animated settings,
whole-edit pacing, artistic acceptance, main integration or ordinary installation.

## Native layered animation study — source candidate, 2026-10-18

A separate six-second fixed-camera acknowledgement study reuses canonical art
with independent eye/mouth patches and parented neck/elbow/wrist motion. It
keeps real readings in the painted CRT. The new source method, limits and launch
command are in [screensaver authoring](wiki/development/screensaver-authoring.md)
and [ADR-0414](wiki/adr/0414-reuse-painted-parts-with-parented-joints-and-facial-exposures.md).
Five focused CTests pass (15.77s), including six Python metadata cases. Native
frame review repaired a neck seam; a separate20s interactive Vulkan1920x1080
preview measured1165 intervals, max24.60ms, none over50ms. The portable receipt is
`docs/art/neon-confluence/layered-preview-20261019.json` and names source hashes.
These are source/short-preview results: main35-cut artwork, artistic acceptance,
ordinary installation and the wider desktop repair/release gates remain open.
No new artwork generation or whole-character swaps were used for this study.

## October 17 power/session settings audit completed; repairs open

The [power, battery, screensaver, lock and login audit](wiki/development/power-session-audit-20261017.md)
records the 65 short sleep cycles, rejected automatic-lock latch, external
sleep/lock deadline mismatch, absent legacy policy consumers, disabled native
idle execution, unsupported inhibition and ineffective Wayland login Numlock.
It distinguishes current defects from the critical-battery ownership gap at
future native cutover. Battery telemetry looks healthy. Audit only: no runtime
settings or power transitions changed, and no repair or feature progress claimed.

## October 17 playback/saver compositor repair delivered

Source `b331c826c` removes the controller plugin's approximately 450 ms
once-per-second process scan from the compositor thread. One owned normal-priority
worker coalesces requests; invalidation releases controls and fences stale results.
Steam, pre-existing consumers and neutral resume remain covered. QindaGentoo
`10fd1bb` packages the bounded r32 repair over the authenticated signed r31 image.
The laptop is Portage-installed and running `qindaqt_controllers_r32`; compositor
and shell identities and controller-file bytes are preserved. Five controller
CTest groups/28 QtTest cases and all 2,374 installed file/symlink checks pass.
Strict docs/local links pass. The final trace has no half-second gaps, but its
controller was disconnected; retain that limit on connected-playback claims.
Exact artifact and timing evidence are in [Controller input](wiki/architecture/controller-input.md#october-17-frame-timing-acceptance).

## October 17 post-reboot incident

The [current boot audit](wiki/development/reboot-service-audit-20261017.md)
supersedes any assumption that reboot alone verified the stability release.
Bluetooth was soft-blocked and its helper sandbox could not reach the user
bus. Selected unblock restored power. Voice1 remained alive with Media Previous
and no active compositor bindings; saved Media Next and an idle-only restart
restored both actions. Gabbee r8 is Portage-installed and verified (262 objects,
zero mismatches); the watchdog verifies both portal Session endpoints. The
installed Bluetooth helper now runs with the reviewed scoped user override;
public enable succeeds and preserves the connected controller. The r31 default
package finished building on qinda and now supplies the base of the laptop's
installed r32 image. Its matching scoped helper override remains in place;
default-unit verification/override retirement is still a separate follow-up.
Residual sleep/memory findings and physical verification limits are in the audit.

## October 16 stability round: RESUME HERE (Claude ⇄ Codex, kept current)

The owner reported daily-driving instability and asked: "Fix the problems … I need a stable desktop." A
read-only audit of the laptop session found the causes. See `ops/team/specs/2026-10-16-stability/findings.md`.
Six of the last nine boots ended in a forced power-off:
- four were a flat battery: s2idle wakes immediately, the closed lid re-suspends roughly 900 times, and the
  hybrid-sleep image is discarded;
- two were suspend hangs: user-session freezing hit sshfs network locations.

The shared causes are:
1. Session-bus discipline: synchronous polling, 20 Hz broadcasts, and a stuck client that grew dbus-daemon to
   about 4 GB and filled swap.
2. Lifecycles that fail closed forever: lock attachment, capture broker, locker relaunch.
3. Blocking work on the compositor main thread: network-mount canonicalization and synchronous D-Bus.

Rules for this round:
- worker brief: `ops/team/specs/2026-10-16-stability/worker-brief.md`;
- no dependencies from other desktops; clean Qinda implementations only;
- independent review waived by the owner;
- package and install once, at the end.

| Lane | Owner | Branch / worktree | State |
| --- | --- | --- | --- |
| L1 session resilience + bus discipline | Claude (Opus) | `stability/l1-session-20261016` (`a16f91c41`) | integrated `b4d4a1e70` (+ consumer tests `5f955677d`; power fix `67efddb79`) |
| L2 compositor plugin efficiency + window model | Claude (Opus) | `stability/l2-compositor-20261016` (`d74f82423`) | integrated `978cc5927` |
| L3 shell, Settings, audio client | Claude (Sonnet) | `stability/l3-shell-20261016` (`7209b9cd1`) | integrated `c5e350695` |
| L4 qindaqt-kwin fork robustness + capture backend logging | Claude (Opus) | `stability/l4-fork-20261016` (`6e8a094a06`) + `stability/l4-capture-20261016` (`f9fd48b03`) | fork main fast-forwarded to `6e8a094a06`; capture half integrated `92fcdc738` |
| L5 lock greeter + lock PAM | Claude (Sonnet) | `stability/l5-greeter-20261016` (`4dbde3c2c`) | integrated `9ca08cde8` |
| L6 packaging + system power policy | Claude (manager) | container-wm `stability/l6-packaging-20261016` (3c2db419d); QindaGentoo `stability/power-defaults-20261016` (498a914); gabbee `stability/no-qindaqt-dropins-20261016` (ad9bd02 + r7 ebuild) | container-wm half integrated `8dae76534`; gabbee main fast-forwarded to `c6bd2af`; overlay half lands with the release |

Base: container-wm `fb1ca72e9` (the spec commit on `1e11e127e`); qindaqt-kwin main `24d0c6a6fe`. Worktrees live under
`~/work_SPaC3/container-wm.worktrees/stab-*` and `~/work_SPaC3/qindaqt-kwin.worktrees/stab-*`.

Released 2026-10-17 (installed on qinda and the laptop):
- `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r30`: one full build of main `4930c053f`, ending the
  R23/R25/R28/R29 patchwork. Archive 40,312,436 bytes, cut twice byte-identically. QindaGentoo `5161441` adds
  the recipe and moves the shared delivery list. The recipe leaves the Windows runner and the Android manager
  and collector to `gui-apps/qindaqt-windows-runner` and `gui-apps/qindaqt-android-applications`, which own
  those files on the laptop.
- `gui-wm/qindaqt-kwin-6.6.6_p1-r7` (fork `d3d54af3d8`, pinned in `88df138b2`), Gabbee r7 (gabbee main
  `c6bd2af`, no restart-limit drop-ins on QindaQt units) and `virtual/notification-daemon-0-r1[qindaqt]`.
  `x11-misc/notification-daemon` is depcleaned on the laptop.
- `sys-power/qindaqt-power-defaults-1` is on the laptop only (2026-10-16, applied without a reboot).
- Integrated gate on `4930c053f`: 81 of 82 power, session-actions, keyring, display-power, Settings
  screen-lock, shell session-menu, start-menu, power-applet, desktop-menu and tools rows pass, including
  `qindaqt.power-lid-runtime`, `qindaqt.power-critical-battery-runtime` and `qindaqt.header-isolation-guard`.
  `qindaqt.dev-harness` needs `xdg-desktop-portal-kde`, which qinda lacks. The Portage build compiled all
  5,342 edges with the guard on (805 guarded headers).
- On qinda, the R30 merge replaced nine unowned Settings QML files under
  `/usr/lib64/qt6/qml/QindaQt/SettingsApp/{Audio,Network}/qml/` (no package claimed them; probably an
  earlier hand copy). The laptop merge had no collisions.
- Rollback on the laptop, from a text console: `emerge --oneshot --usepkgonly
  =gui-wm/qindaqt-kwin-6.6.6_p1-r6 =gui-wm/qindaqt-desktop-0.1.0_pre20261002-r29
  =app-accessibility/gabbee-0.1.0_p20261002-r6` (r29 and Gabbee r6 saved with quickpkg before the install).
- Next: the owner reboots the laptop (clears the 4 GB session bus and frees swap so hibernate is available),
  then run the checks below.

Integrated on main during the round:
- `3367d7ce0`: merges `fix/keyring-prompts-20261009`, the R28-installed keyring prompt serialization that was
  missing from main. Keyring tests: 20/22 pass. `keyring_legacy_import` (importer InvalidInput on KWallet
  fixtures) and `keyring_native_ui_journey` (needs a live private compositor) fail in an environment-dependent
  way that the merged code doesn't touch.
- `978cc5927` L2: the compositor plugin built from main loads again. It no longer needs
  `KWin::WaylandWindow::staticMetaObject`, which the fork doesn't export, and
  `compositor.kwin-plugin-symbols-resolve` guards this at build time. Title churn is coalesced to 4 Hz and
  repaints only the title band. Visibility snapshots degrade per window. Stranded windows are rescued after an
  output is unplugged (ADR-0383/0384).
- `9ca08cde8` L5: lock authentication starts on user input, and the field is ready in every state. The greeter
  survives 0×0 configures and output failures. Keyring PAM calls systemd with interface
  `org.freedesktop.systemd1.Manager` (ADR-0382).
- `92fcdc738` L4 capture half: the capture backend logs every exit reason; ADR-0385/0386/0387 record the fork
  decisions. qindaqt-kwin main fast-forwarded to `6e8a094a06` (see the L4 row).
- `41c503078`: `tests/CMakeLists.txt` finds `QINDAQT_KWIN_WAYLAND` before any test subdirectory, so a fresh
  tree no longer registers `compositor.kwin-shell-window-actions` with an empty compositor path.
- `b4d4a1e70` L1: session liveness is event-driven and self-healing (ADR-0379; the timer audit is in
  `architecture/session-resilience.md`). Compositor attachment, keyring authority, session actions and lock state
  follow bus owner changes, and a lost compositor re-attaches without a new login. `Sleep1.Changed` fires once
  per real change. The idle keyring daemon makes 0 bus calls instead of 318 per 10 s. Settings1 and NightLight
  run as their own user units.
- `5f955677d`: the clipboard, shell lock-observer and keyring prompt-display rows wait for owner-watcher
  delivery, one event-loop turn (L1 handoff patch).
- qindaqt-kwin main `d3d54af3d8`: the private-greeter scenarios send the greeter's `input` command first
  (ADR-0382). With the integrated greeter:
  - `nativeQtCrashPendingWorker` passes;
  - `nativeQtAuthentication` passes in full at 100% and 150% scale when its Circuit Reef saver step is
    skipped. That step's scene doesn't reach `Loader.Ready` within 10 s under software GL (follow-up);
  - `rename-identity --check` passes.
- `03e218941`: `uri_relay.cpp` builds under strict warnings; its best-effort failure report ignored
  `write()`'s result.
- `c5e350695` L3:
  - a title change publishes one task-list row: about 82 ms and 16 rows per update before, about 0.45 ms and
    1 row after (ADR-0390..0392);
  - catalogs merge every XDG data directory (ADR-0393);
  - Audio Levels flow only under a lease held while a meter is visible (ADR-0394). This removes the stream
    that most likely wedged Settings' QtDBus connection and grew the session bus to 4 GB;
  - Settings tears down its scene before its models (ADR-0395);
  - tile menus and dock tooltips are created on demand (ADR-0396);
  - the field Settings aborts did not reproduce, so the 20-cycle loop is a regression guard only.
- `8dae76534` L6 (container-wm half): a `dbus.service` drop-in with `OOMPolicy=continue` (ADR-0377), ADR-0378
  for the per-machine power defaults, and `tools/diagnose-s2idle-wake`.
- Integrated gate on `8dae76534` (all six lanes, `build/release`):
  - full build: every production target builds. Four pre-existing test files fail strict GCC 15: three
    `tests/services/android_runtime` fixtures ignore `read()`/`write()` results, and
    `tst_login_screen_settings_model.cpp` hits a `maybe-uninitialized` false positive;
  - full ctest, serial: 1404 of 1486 pass. Rerun with `QT_QPA_PLATFORM=offscreen`, the session lifetime rows
    pass too. The remaining failures:
    - 28 nested pixel rows blocked by the non-dumpable fork;
    - 12 shell QML rows without an `AgentUsageApplet` double;
    - 4 Not Run (the strict-build files above);
    - 2 libobs rows;
    - installed/staged-tree rows;
    - rows skipped for missing prerequisites;
    - rows that fail the same way on a build of `fb1ca72e9` (worktree `stab-base-check`): portal
      native-frontend, print-conversion, remote-screencast and remote-legacy-input; network-radio-outcomes;
      Settings customize-window-lifecycle and color-navigation-page (their harness never links the Keyring QML
      plugin that `Main.qml` imports); file-manager browsing-ui, remote-copy-guard, file-actions-mutation and
      file-actions-ui.
  - The power regression found here is fixed. `qindaqt.power-lid-runtime` and
    `qindaqt.power-critical-battery-runtime` passed at `fb1ca72e9` and failed after the L1 merge.
    `qindaqt_power_service` linked `QindaQt::SessionActions` PRIVATE, so `app/main.cpp` compiled
    `session_actions_client.h` from the installed r13 copy in `/usr/include/qindaqt` and disagreed with the new
    library about class layout. The keyring daemon and two test targets had the same fallback. The R30 package
    is built on qinda, so it would have shipped them mismatched. `67efddb79` merges the link fixes (`6c77df2d3`)
    and the ADR-0388 header-isolation guard (`7558c9691`): an unlinked `<qindaqt/...>` include now fails to
    compile. Branch evidence: no object depends on `/usr/include/qindaqt`; power_service 21/21, session_actions
    4/4, keyring 19/19, shell session menu, start menu, power applet and desktop menu rows pass. The shell was
    never affected.
- Integration tree: `build/release` (release preset + ebuild install dirs + ccache). `build/dev` is stale:
  it links a removed fork stage (`qindaqt-kwin.worktrees/native-night-light-integrated-gates/stage`) whose
  `libKGlobalAccelD` no longer resolves.
- Gates on the integrated tree (main with L2, L4, L5):
  - 147 of 171 compositor, hybrid, hybrid-chrome, shell-visibility, lock, keyring PAM and portal-capture rows
    pass;
  - the other 24 are nested pixel/touch rows that cannot run on qinda. Their harness proves plugin load by
    reading `/proc/<pid>/maps`, and the fork is deliberately non-dumpable (ADR-0385). This needs a harness
    follow-up with a non-maps load proof;
  - validate-docs and `mkdocs build --strict` pass.

After install, check live. On the laptop, `~/.cache/qindaqt-stability-20261016/post-reboot-check.sh` runs
the read-only checks; compare with `pre-install-snapshot.txt` there (before: ScreenCast source types 0,
session bus 4.2 GB virtual, Gabbee drop-ins present, CanHibernate `na` with swap 14 of 15 GiB used):
- `qindaqt-keyring@1000.service` is active after login, and the keyring opens without its own prompt. The login
  PAM path used the same wrong systemd interface, so the PAM keyring hand-off has never worked.
- ScreenCast `AvailableSourceTypes` is nonzero, and OBS PipeWire capture works, including after lock cycles.
- Killing the locker while locked relaunches it.
- The lock prompt appears on the first key press, and Enter works after a timeout.
- Idle CPU of the shell and compositor and the bus message rate: the baseline before install was about 26%,
  26% and 514 msg/s.
- Owner decision: nothing turns the display off when idle. `ScreenPower1` (the idle policy) exists only with
  `QINDAQT_NATIVE_POWER_EXCLUSIVE=ON`, which is the whole native power cutover, and PowerDevil is gone.
- Owner-assisted, consented for after the reboot: `sudo ~/.cache/qindaqt-stability-20261016/diagnose-s2idle-wake`
  (a copy of `tools/diagnose-s2idle-wake`). Then align QindaQt Settings `power.lid.*` with the installed logind
  behaviour.

Follow-ups outside this round:
- The nested pixel-row harness needs a load proof that doesn't read `/proc/<pid>/maps`.
- Fork:
  - `src/utils/executable_path_proc.cpp` still stats the client executable through `symLinkTarget()`;
    `readlink()` would avoid touching FUSE;
  - capture setup keeps a few synchronous calls, each capped at 1 s;
  - the broker's own 50 ms poll in container-wm is unchanged.
- Gabbee r7 still runs `gabbee-voice-watchdog.timer` every 30 s. It checks seven QindaQt units and Settings1 and
  restarts a unit whose bus name has no owner. Now that QindaQt services heal themselves (ADR-0379), measure
  whether it still helps or only competes with systemd's own restarts.
- The laptop's deep update skips KDE Frameworks 6.29 (`kdbusaddons-6.29` is `~amd64`-masked and qqterm pins
  `kwindowsystem` subslot 6.27). This predates the release, which installed against 6.27.
- Keyring: `keyring_resident_policy` is flaky at `fb1ca72e9` and after (4 of 10 runs failed on the L1 tree).
  `test_native_screen_privacy_ignores_disabled_collection_lock_policy` drops the display at 0.7 s expecting
  the delayed reveal in flight, but the reveal prompt carries the collection label ("Synthetic login"), so
  `native_scripted_prompt.py` never applies its delay and answers at about 0.6 s. Fix in the test: create the
  late item in a collection labelled `delayed-reveal-fixture`.
- L3 leftovers:
  - Audio1 still meters internally until `AcquireMeters`/`ReleaseMeters` (ADR-0174) exist;
  - other once-per-surface `Popup.Window` users keep their windows;
  - ten shell QML rows lack an `AgentUsageApplet` test double;
  - `audio_settings_model.h` reached the size-review threshold.
- Stale pre-existing rows:
  - `session.gabbee-interop-unit` expects the KDE-only portal line that `ae33a9f6f` replaced;
  - `session.daily-controls-runner-unit` is registered without the runner's required arguments.
- L1 leftovers:
  - the shell and clipboard notification observers check Session1 admission with a blocking call and change
    a shared 250 ms timeout; they should watch Session1 (shell area);
  - manual native lock requests still make two blocking 250 ms calls;
  - the display writer port file is 586 non-blank lines and is due a decomposition review.
- L2: changes other than titles still trigger a full chrome sync, which now costs nothing when the plan is
  unchanged; `kwinhybridsession.h` is 421 lines and `tests/compositor/CMakeLists.txt` 791.

Owner decisions (2026-10-16):
- lid closed on battery: suspend, then hibernate;
- short power-button press: suspend;
- the s2idle wake-source test runs later, after `sys-power/qindaqt-power-defaults` is installed (use
  `tools/diagnose-s2idle-wake`);
- GitHub main was rolled back to 47d2bb1f1 after an accidental public push. In qinda's container-wm checkout
  `origin` is PUBLIC GitHub; push only to `hub`.

Disk: on 2026-10-16 qinda had only 22 GB free. Thirty CMake build trees nine or more days old in stale
worktrees were removed (source and commits untouched), leaving 46 GB free.

## Non-game publication complete — 2026-10-12T20:06:06Z

All eleven new public repositories are published. QindaLLM's creation cooldown cleared, and its public main is verified at `91a294cd967f0331bbef13f95b74920a27cd2d7e`, matching the licensed source on qinda. The catalog and release procedure now link it. This closes the remaining repository-publication gate in the 19:45 record below; its verified package archive and overlay recipe are unchanged.

Existing non-game repositories are reconciled, overlay `c16790ee51a3998688f189f279fe3164bafb155b` is published and synced on both machines, and the owner confirmed readable QindaWrite output through the qinda-hosted Samsung queue. Original Boot/LLM/Deck code is GPL-3.0-or-later with third-party terms preserved. No model test or inference/service operation was run. Source publication and optional package availability do not claim new runtime qualification or application completion.

## Non-game source publication and shared Samsung printing — 2026-10-12T19:45:10+00:00

Existing non-game GitHub repositories were reconciled with qinda; QindaThemes retains both public SDDM and native desktop histories. New open-source companion publication and the owner-approved original-code GPL grants are documented in the release procedure. Exact overlay c16790ee51a3998688f189f279fe3164bafb155b is independently accepted, integrated on qinda and GitHub, and synced into both Portage trees. Four optional companions plus licensed Boot/LLM/Deck revisions preserve earlier recipes, delivery defaults, third-party rights and concurrent Trellis work. All seven source archives are verified in qinda's cache. Model tests, runtime/dependency builds and service operations were explicitly deferred.

The Samsung is now USB-attached to qinda and shared through CUPS on the local subnet. The laptop keeps ML-2160-Series as its IPP default. Production Write fixture job11 and server job1 share one UUID and each report one sheet; the owner confirmed readable paper. qinda's printing target is enabled and active. No desktop restart or open-document change was required. IconArt's large source upload completed and its exact public ref is verified. GitHub's temporary QindaLLM repository-creation throttle is the only remaining publication gate; its exact licensed source and verified package archive are preserved on qinda.

## Samsung printing and default-stack delivery — 2026-10-12T17:10:06Z

QindaOffice source `d47c4d9` and QindaGentoo `422c024` are integrated on qinda.
The laptop now has Portage printing defaults `1-r1`, SpliX `2.0.2`, CUPS
conversion/discovery/setup tools and Office `0.1.0_p20261010-r3`. The target is
enabled and active; existing CUPS configuration/queues and open documents are
preserved. First-install EAPI 8 empty-root activation is regression-tested.

The owner cleared an overfilled paper tray, confirmed the internal test page
and green LED, then replied “Got it” to production QindaWrite fixture job 8.
CUPS recorded one completed sheet. Held-job cancellation also passed. Write
now refreshes printers, refuses a missing selection, reports submission errors
and honors page ranges/section paper. Exact source, recipe and signed artifact
received separate review; owning CTests pass 2/2, twelve activation cases and
17 ipp-usb tests pass, 68 installed Office files match and isolated installed
startup passes. The broad legacy sections test hit 60 seconds in its final
screenshot case; its focused PDF-section replacement passed. No broader Office,
network-printer or scanner qualification, full ED-11 completion or feature-weight
advance follows. See [printing details](wiki/apps/printers-scanners-settings.md).

## Overview selection input repair installed — 2026-10-10T18:27:37Z

The three Gather tile handlers now take an exclusive mouse/touch tap, preventing the same selection from also dismissing through the background scrim. Exact source `2d99ca7a0` and focused deployment `42ec5bfa8` have independent review. All six old-QML cases failed the no-background-dismiss assertion; the repair passed at 100%, 125% and 150%. Ten owning Gather/profile CTests and strict docs/link checks passed on the accepted source.

Signed Portage desktop R29 uses reviewed QindaGentoo `faa1f4c`; full signature, embedded recipe and the 2,622-path image ledger pass on both machines. Only `/usr/bin/qindaqt-shell` changes from signed R28. The exact artifact focuses and raises two ordinary fixture windows with mouse and touch in a private 1280×720 compositor, opening Gather through its production KGlobalAccel action. Normal laptop Portage installed only R29, and supervised shell replacement preserved KWin, all 19 other tracked process lifetimes, world and profile.

The old installed shell also passes those native ordinary selections, so this is not a native reproduction of the owner's no-raise report. The synthetic hot-corner replay did not qualify the trigger; actual upper-left/touch-edge selection remains owner verification. The existing external panel-geometry QML runner cannot load its static AgentUsageApplet plugin. No renderer change or full-desktop/milestone completion is claimed.

## Display Apply native lock repair — 2026-10-09T17:55:48+00:00

Exact independently accepted source `927039197` changes only the private Display1 safety adapter from the legacy ScreenSaver owner quorum to the existing native compositor receipt monitor, authenticated by the writer's kernel peer PID. The laptop baseline accepted Stage but rejected Preview as `locked` while Lock1 reported unlocked. Focused build and CTest pass 8/8; wiki links/navigation (551 documents) and strict MkDocs pass. A private two-output native compositor applies position, 125% scale and 90° rotation, keeps the layout on Confirm and restores it on Cancel. Cold fixture startup must finish before invoking the existing 1.5-second native receipt request. Signed Portage R25 retains all 2,622 R23/R24 image paths and changes only Display1 plus its private runtime archive; full signature and image parity pass. Normal laptop Portage installed R25 with no unrelated update. Restarting only Display1 preserved the original two-monitor layout. A live 8-pixel DP-1 preview reached AwaitingConfirmation and Cancel restored the exact original layout. The owner explicitly approved main integration; qinda main now contains exact candidate `927039197` through `2c0f21698`. Fresh affected build and all eight focused integration tests pass (2.39 seconds). The installed repair and original user layout are unchanged.

## Owner-confirmed Android setup entry and signed rollback cache — 2026-10-09T05:46:00+00:00

The owner reports Android Applications appears in the installed menu and opens its setup/status window. The fixed QindaPortage setup action is dependency-qualified; no Android guest app, window, tile/tab or audio is represented as running. Full SHA-256-verified signed gpkg artifacts for desktop R24, Removable Media R3, WindowsRunner-r1 and Android Applications-r0 are preserved in ignored everyday-20261009-binpkgs caches on both machines, with JSON checksum receipts; Portage VDB remains the installation authority. This avoids relying on temporary DISTDIR/PKGDIR after reboot.

## Android setup manager and private collector installed — 2026-10-09T05:39:00+00:00

Exact source fcea859 (integrated fe01fd6), focused QindaGentoo a30007f and immutable commit archive SHA-256 3a561a46… produced Android Applications gpkg SHA-256 323bb922…. First 2CPU/3GiB Portage build stopped at79/85 on its120s cap under external load; one noclean warm continuation finished in6.470s, without a desktop rebuild. Manager independently verified full package signature, embedded a300 recipe, source pin and image restricted to manager, libexec collector, visible setup entry, fixed root-owned collector.json and docs. The owner's Sol/max review found no ebuild blocker. Laptop normal Portage installed one signed binary exit0/11.763s with QindaPortage-r4/QindaTK-r15/R24 dependencies satisfied; four product file hashes, VDB/world/profile and visible menu flag pass. Installed --smoke offscreen exit0. The helper's sealed private channel admits only a fixed native process but publishes Unavailable/no app rows; it does not launch Waydroid or prove package/task/surface identity. Actual Android app launch, mixed native tile/tab, file/input/clipboard and Audio1 remain open. Menu interaction awaits owner observation.

## Owner-confirmed File Manager PE dispatch — 2026-10-09T05:08:00+00:00

The owner double-clicked Portage-installed Wine Notepad.exe in File Manager and saw WindowsRunner's setup window. Separately, the owner pressed Run in an installed WindowsRunner temporary-profile fixture and saw Notepad's window; the capped unit exited successfully and left no test process. These observations close the basic File Manager-to-handler-to-program path. Document save/relaunch, installer flow, managed app identity/tile/tab, Audio1 routing and standard HMENU Global Menu remain unqualified. No external executable or unowned profile was used.

## Android split renderer/source boundary — 2026-10-09T04:57:00+00:00

Exact Android source candidate 29de757 (author handoff pending) is integrated as 952c318 after independent manager review. ADR0374 distinguishes a held native renderer pidfd/executable lifetime from the authenticated collector and joins both only for the current runtime attachment. The compositor-only native peer extractor reads a live managed WaylandWindow internalId/kernel wl_client PID, never title/app_id/X11 client claims. Existing registry/publisher/supervisor files remain untouched, and the result carries no Android package/task/surface or app-control authority. Owner focused native KWin-header compile0/31.930s,3/3 suites/23 Qt methods0/1.16s and strict docs5500 passed. No installed runtime, guest app, QindaQt tile/tab or Audio1 proof follows from this source. Trusted bootstrap/renderer admission and guest collector remain the next product gates.

## User-observed USB sidebar and Windows Notepad — 2026-10-09T04:52:00+00:00

The installed R3 service observed the reconnected mounted USB disk: a decoded read-only live snapshot returned Ready/one row, Mounted, Open enabled and Eject enabled. The owner independently reported File Manager now automatically shows the drive and its Eject button. This qualifies hot-plug/sidebar presentation, not an actual Eject/removal transaction. For Windows, one capped live user-session WindowsRunner-r1 invocation used Wine's Portage-installed Notepad PE and temporary XDG_DATA_HOME. The owner pressed Run in the setup window and reported a visible Notepad window. The unit settled with exit0 after38.658 s/904.6 MiB peak; no broad Wine loop or global process kill. This establishes a real program startup through the handler, but File Manager double-click and normal document/audio/window-management journeys remain unverified. Audio1 stream binding and same-process HMENU Global Menu still require separate evidence.

## Android renderer-evidence seam integration — 2026-10-09T04:48:00+00:00

Exact candidate 6d1cb60 (author handoff9682805) is integrated as 998e606 after independent manager source review. ADR0373 separates live compositor wl_client kernel PID and renderer incarnation from guest package/task identity. New AndroidRendererEvidenceSource/AdmittedRendererDescriptor and a QtCore-only compositor target bind only a provisioned in-process native renderer to a held authenticated runtime; generic broker/collector metadata cannot lend that identity. PacketChannel::live now observes socket HUP before queued Qt notifications, and the owned-fork test proves immediate withdrawal. Owner focused build0/24.180s, causal warm compile0/8.391s, 2/2 CTests/15 Qt methods0 and strict docs5480. No registry/publisher integration, guest collector, trusted bootstrap, real Android app/window or Audio1 proof; no installed desktop image includes this source yet.

## Portal owner-lifecycle source integration — 2026-10-09T04:45:00+00:00

Exact portal source 78aabd4/8336272 (reviewed branch bbcf8d/3e2f4f5) is integrated after independent Sol/max review. The sole blocking review finding was a test holding the selected QDBusConnection and pending reply across disconnect; 833627 scopes them before owner-loss assertion. On that exact repaired source, one warm target build passed seven actions and the cleared-address private-bus owner-lifetime test passed 3/3 Qt in 153 ms, unit8.513 s/708 MiB; the changed activation source compiled directly with strict C++20/PIC/QtCore+DBus in 2.314 s. No live portal restart or installed package change occurred. D-Bus broker Started/AlreadyRunning/error outcomes, supervisor full link, and installed fresh-login backend exit/restart remain unqualified. ADR0367 stays Proposed for that installed gate. Current live appearance portal continues to own its standard bus names and no failed user/system unit is present.

## Installed focused WindowsRunner-r1 — 2026-10-09T04:32:00+00:00

QindaGentoo master a146d82 provides a focused standalone WindowsRunner-r1 ebuild pinning source99b731 and an immutable archive; it avoids any desktop rebuild or file ownership collision. One 4CPU/5GiB signed build produced gpkg SHA-256 964d8a21… in about 34 s. Its driver's post-build staging-image assertion failed only because Portage had removed that temp directory; manager independently verified the finished gpkg full signature, embedded a146 recipe, and exact four-file image. Laptop Portage installed the signed component normally, exit0/10.993 s, with exact package keyword acceptance and R24 dependency satisfied. Three installed runtime/config hashes and VDB/world/profile are correct; xdg-mime defaults for portable-executable, x-ms-dos-executable and x-msdownload resolve the handler. File Manager R23/R24 generic QDesktopServices and IncludeNoDisplay Open With routes can dispatch it. No visible Wine window or end-to-end Windows user journey was observed; earlier private attempts failed unsupported old bwrap option then private fixture readiness. Desktop Audio1 and same-process HMENU remain open.

## Android kernel-lifetime producer integration — 2026-10-09T03:24:00+00:00

Exact private producer source c88c1ee/2c0415f (author3522/7a1, handoff4910cc) is integrated after independent manager review. QtCore-only AndroidRuntimeProtocol owns RuntimePort and copied values; app aliases preserve source compatibility. An unnamed seqpacket channel checks SCM_CREDENTIALS PID/UID against a held pidfd and unchanged executable, rejects untrusted FDs/truncation/replay, and copies bounded snapshots/launch intents without claiming Running. Owner focused build0/42.155s, three CTests/30 Qt cases0, clean fixture-only descriptor rerun8Qt0 and strict docs5460 passed. No guest/helper/bootstrap/GUI process ran. Trusted supervisor executable/session/recipe admission, guest package/task/surface collector and compositor window proof remain separate. New additive renderer evidence work is assigned under src/compositor/kwin/android_*; per-app association stays unknown until authenticated guest evidence. No ED Android completion or installed app is claimed.

## Windows handler bwrap option correction — 2026-10-09T03:20:00+00:00

Source c7da959 is integrated after independent manager review of installed bwrap 0.11.2 help. It mounts pinned image/preloader/loader/server by --ro-bind-fd and holds the profile lock by --sync-fd 8; one changed-target compile9.034 s and focused source test pass. The first private native attempt exited because --preserve-fds is unsupported; the single causal retry ended at private display readiness before helper/backend launch. All fixture units settled; no visible Wine window, ordinary FM journey or installed component is claimed. Component -r1 must pin this corrected source and install only its own executable, desktop entry and system PE defaults, preserving user MIME preference.

## Installed R24/R3 USB service boundary — 2026-10-09T03:12:00+00:00

Portage installed the fully signed R24 desktop image and R3 Removable Media together, exit 0/25.358 s under 4CPU/5GiB. QindaGentoo master ce9b6ab uses an exact signed R23-image checkpoint for R24, preserving 2,622 image paths and changing only the R3 post-dependency; R3 artifact SHA-256 71c19400… exports the missing Devices endpoint. R24 artifact SHA-256 0d699eb3… passed full signature, embedded reviewed recipe and original image-ledger parity; the laptop copies of both gpkg files passed full signature/recipe checks. VDB versions and post-dependency are correct, world/profile unchanged. The installed R3 private-bus synthetic Devices check passed. Session supervisor replaced only its deleted R2 child; its new process owns org.qindaqt.RemovableMedia1 and live /Devices Version1, GetSnapshot, RequestAction, and snapshot signals. A read-only live GetSnapshot succeeded. No USB storage is currently attached, so physical sidebar row/Eject and safe-removal outcome remain pending user hardware observation. No drive action was taken.

## Windows handler source integration — 2026-10-09T02:39:00+00:00

Exact source c981526/98844ce (author candidate 0f459/7dbead, handoff f105add) is integrated after independent manager review. Fixed Wine/Portage payload pins, checked-FD bwrap dispatch, user-file/profile receipt and serialized first-run UI passed the owner's short strict target builds and one CTest/seven Qt checks. The smoke injects submission and never runs Wine; desktop/MIME files are source-only. R23 File Manager already delegates ordinary double-click to QDesktopServices and scans NoDisplay MIME handlers for Open With. Standalone source route 4e85cb1 compiled and staged only its executable and desktop entry in 33.005 s. A separately owned WindowsRunner Portage component may provide executable plus /etc/xdg/qindaqt-mimeapps.list PE defaults without replacing R23 files; qualify one ordinary launch before claiming installed .exe support. Blue live window association, Global Menu and Audio1 remain open.

## Android setup and Removable Media release dependency — 2026-10-09T02:18:00+00:00

Android menu gate 71ef7a6 and fixed QindaPortage setup handoff 01e2fca are integrated after independent manager source review. The app remains NoDisplay with a null runtime port: native package selection is planning only. An admitted runtime producer, QindaQt window association and Audio1 remain. Removable Media R3 source and signed gpkg SHA-256 71c19400… pass full signature and embedded-recipe checks on qinda and laptop. Binary-only Portage pretend exposes desktop R23's exact R2 PDEPEND, so the manager rejected a forced install. Reviewed QindaGentoo R24 overlay 54edaba changes only that dependency, preserving R23 source bytes. A bounded signed R24 build and normal paired Portage adoption follow. The mounted USB drive has not been operated on.

## Windows .exe File Manager source boundary — 2026-10-09T00:58:00+00:00

Windows PE/File Manager source4e622 and handoff199ce are integrated after independent review. Bounded file/header admission and double-click/Open With public routing compile and focused tests pass. The default production Windows port is null, so the installed File Manager still has no new .exe behavior; real first-run setup, profile/receipt, process adapter, desktop handler and GUI-thread-safe inspection remain the next code outcome. No Wine app/Global Menu/Audio1 claim follows.

## File Manager USB package mismatch — 2026-10-09T00:54:00+00:00

R23 File Manager contains the device sidebar/Eject UI, but separately installed Removable Media r2 pins pre-exporter source and presents only Activate, so the live /Devices endpoint is absent. Source5266 and overlay r3 recipe4b586 are accepted for one component Portage build. Reduced production compile and synthetic unique-owner /Devices smoke passed; optional standalone test compilation timed out with four steps left. No installed R3, fresh-login sidebar or physical Eject result is claimed.

## QindaTK Android manager source boundary — 2026-10-09T00:48:00+00:00

Exact QindaTK Android manager source cfd13c and author handoff952956 are integrated after independent manager review. Borrowed runtime status/launch is copied, revision-fenced and honest when absent; the app cannot start Waydroid or claim Running by itself. Focused app/controller/UI and strict docs passed, including the repaired compact synthetic row. Do not ship its visible desktop entry with the null production port; compose a usable setup/runtime port or gate the entry first. An admitted Android producer, actual window/container tile-tab behavior and Audio1 remain open.

## Audio1 guarded source boundary — 2026-10-09T00:37:00+00:00

Source1184 plus10258 is integrated as a default-OFF Audio1 send-gain and output-routing path after manager review; the previous e000 prerequisite's audio product/test bytes match1184 exactly. Owner strict focused compile and50 Qt checks passed; fixed PipeWire package/image, real PCM and installed user controls remain open. ADR0361 is Proposed. The optional long experiment is OFF and is not a coding gate.

## WindowsRunner source integration boundary — 2026-10-09T00:28:00+00:00

WindowsRunner candidate67a8 and Windows-only docs successor983 are integrated as source-only public ports after independent manager review. Owner focused build0/13.166s,2/2 CTests/44Qt and docs535 passed; manager resolved additive ADR/nav/module rows with the Android catalog. A future process adapter must make Refused side-effect-free, map uncertain dispatch to OutcomeUnknown and hold a current registration/profile transaction lease at actual spawn. No real Windows launch, blue window identity, Global Menu or Audio1 is claimed.

## Shared catalog integration boundary — 2026-10-09T00:24:00+00:00

Exact managed catalog source 07f798 and author handoff c5507f are integrated after independent source review. It provides canonical Android/Windows registration IDs and pure launch bindings; it does not authenticate a runtime producer or produce live app/window/audio behavior. The owner focused compile, 12/12 CTests/145 Qt cases and docs538 passed. Two legacy enum consumers are source-inspected but await release compilation. QindaTK manager, WindowsRunner and Audio1 slices are active; no long VM/package rerun is planned.

## Current product-first execution boundary — 2026-10-09T00:15:00+00:00

The owner stopped Astra/ultra work and long repeated private tests. Sol/max
workers now implement shared Android/Windows registration, a public Windows
runner, and guarded Audio1 routing in isolated qinda worktrees. The approved
Android VM has exited; the Windows private diagnostic was stopped after nine
seconds and will not be repeated as a coding prerequisite. R23/R6 remains
installed but has no normal Android application support. The current
verification policy in AGENTS.md is short focused checks during development,
one contained user journey and one signed Portage build at a releasable
milestone; retain truthful gaps and the half-system reserve.

## Installed R23/R6 and current acceptance boundary — 2026-10-08T23:50:00+00:00

The signed desktop R23 package (SHA256 5e04a27e…) and Gabbee R6 package
(SHA256 25fc928a…) passed independent full signature, source/recipe and
installed-image review. Paired laptop Portage adoption exited 0 in 35.78 s:
2343 desktop files and four symlinks, 269 provider files and one symlink
match the reviewed image ledgers. World, saved profile and recipes are
unchanged. The packages are installed, but the live shell and provider were
not restarted; fresh-login UI and real ElevenLabs authentication remain open.
R21/R22 archives remain immutable and unbuilt.

Current Audio1, PipeWire, WirePlumber, Bluetooth1, Network1, Power1 and
keyring processes are running. The session-owned appearance portal owns its
standard D-Bus names; an older independently activated, disabled systemd
portal unit failed from duplicate native composition. A user-unit reload
and reset-failed cleared the stale unit state; the session portal retained
its D-Bus names. Diagnose the lifecycle conflict before relying on restart.
No physical audio, Bluetooth or power-device journey is inferred from service
presence.

An eleventh isolated stock Android guest passed simultaneous Calculator and
Clock windows with distinct IDs and strict cleanup; rendered input,
resize/close/relaunch, authenticated app identity and Audio1 are still open.
Windows has shown two Wine app windows, but target focus was lost before
the first guarded key; ordinary typing/save/resize/close/relaunch and public
runner remain open. The Windows Global Menu HMENU adapter is a feasibility
candidate only and must preserve exact same-process menu authority and local
fallback. The full mixer, ED-01–24 and newcomer scope stay active. Worker
branches and source-only work add no product progress until integrated.

Keep one qinda 8CPU/12GiB heavy and at most one 2CPU/2GiB small unit,
and one laptop 4CPU/5GiB heavy plus at most one 1CPU/1GiB small unit.
Next gates: fresh R23 login checks; Windows ordinary input, Android private
rendered interaction, old-only Audio1 diagnostic, and the remaining ED flows.

## Current integration boundary — 2026-10-08T22:37:29.388848+00:00

QindaQt hub main is 2f1c7f47d and QindaGentoo hub master is fe462009b.
Reviewed R23 source combines Files/Trash, secure Voice configuration and
peripheral Power inventory; its private signed Portage build is active, with
image gates still ahead. Gabbee-r6 package25fc928a passed full signature and
305-entry image checks on the laptop, but paired installation has not started.
Laptop remains on desktopR20/providerR5. Preserve R21/R22 source archives;
neither was built or installed.

Six isolated stock Android guest boots reached LXC container setup, then
stopped because stock Waydroid needs a private Pulse socket. A package-owned
guest PipeWire/Pulse endpoint is being prepared; no Android app window has
passed. Windows previously produced two actual Wine app windows, but typing
failed peer-focus admission; later startup diagnostics found a second-child
executable identity mismatch before input. No normal Windows application
journey or public runner has passed.

The owner explicitly requires Android and Windows playback through the Audio1
observed PipeWire graph with app identity, per-app control and configured
mixer buses/outputs. The [foreign-app plan](wiki/development/foreign-app-integration-plan.md#audio1-acceptance-for-foreign-applications)
now defines that ED-24 acceptance. Private guest startup audio and silent
Calculator/Clock or Notepad/WordPad fixtures do not meet it. Continue the
full ED-01–24, mixer, AI usage, administration and newcomer scope; no feature
weight is advanced from this handoff.

The immediate release gate is signed R23 artifact, installed-image/SDK/QML
verification, independent artifact review and paired laptop Portage adoption.
Keep qinda one8CPU/12GiB heavy plus at most one2CPU/2GiB small unit; keep the
laptop one4CPU/5GiB heavy plus at most one1CPU/1GiB small unit. No global build
setting changes.

## Current Power source milestone and combined release — 2026-10-08T21:58:07+00:00

Peripheral Power source276151/candidatec12 is integrated with source/test parity38/38 and independent source/native acceptancebc722/5e6b. Manager strict Release19targets build0/60.89s; owning22/22 CTest/193Qt pass with zero failed/skipped/blacklisted. The applet keeps its declared fatal-QML-warning gate. Earlier manager configuration failure and an added global-fatal abort on the existing disconnected-bus QFileSystemWatcher warning are retained; the supported owning registry passes. New independent64-row battery inventory/nonce receipts and compact scrollable popup preserve old Power1 wire, laptop aggregation and critical actions. Shell composition/full production package and actual installed peripheral readings remain next. Voice/Files are already accepted; combine in newR23 with signed Gabbee-r6. R20/providerR5 remain installed. R21/R22 archives stay immutable and unbuilt; full original remaining scope remains open.

## Current Voice delivery boundary — 2026-10-08T21:27:35+00:00

Accepted Voice desktop e86b77f667a1beb8a9f4f116e246fda92c2d1d38 and Gabbee b4462610de605490336b0c1e702f15b7a45f4b4b are integrated in source. Independent final review c819cd6e3 accepted the exact pair. Manager source/test parity28/28, strict Release build0 and owning4/4 CTest (39Qt, zero failure/skip/blacklist) pass; provider manager98pytest plus2subtests pass1.47s. Root inspected compact normal/2x masked-entry and truthful fallback captures. Gabbee hub and clean normal checkout are fast-forwarded. Signed Gabbee-r6 and desktopR22 package/image/installed credential recovery remain next; R20 is still installed. No real ElevenLabs account authentication or dictation is claimed.

Peripheral Power inventory is a new required outcome, assigned in isolated base373fa539 worktree/ADR0365. Actual UPower exposes speaker50percent and DualSense5percent; implementation is not installed. Android stage/archive passed, guest remains unrun. Windows745 reached two genuine ordinary app windows but failed its focus/input gate; compatibility remains unqualified. Full original ED-01–24 scope stays active. Earlier sections below are historical.

## Integrated Trash and active delivery — 2026-10-08T20:25:44+00:00

Exact Trash candidate0273a7189 received independent source/native acceptance
7b02284cf. All38 source/test paths match that candidate on the manager tree;
the shared documentation append conflict preserved both ED05 and ED06 records.
The manager then built the production File Manager and affected tests with strict
Release warnings, and ran the actual22-row Trash/move-recovery selector:22/22
passed,298Qt checks plus12pure controls, zero failures/skips/blacklists.
Configure/build/tests exited0 in39.284/175.743/3.871seconds. Live witnesses confirm
eight-CPU quota,12GiB/no swap/tasks256,half physical affinity and nice10; the unit
settled successfully in219.029seconds with3.5GiB peak memory. Accepted ADR0363
records the integrated contract. Author Debug composed evidence and its original
failures remain preserved separately. This is source integration, not installed
ED06 completion. Package delivery, physical journeys and symlink Copy remain open.

Voice investigation found an unlocked saved ElevenLabs key but stale provider
availability. A single idle graceful refresh briefly exposed ElevenLabs; the
watchdog later replaced the process and the keyring reported that item locked.
The keyring's active policy is screen-lock plus ten-minute idle locking, with
screen/idle observation healthy. No policy was weakened. Source inspection found
Gabbee also misreads SecretStorage's boolean unlock result as a tuple, preventing
locked-key recovery. The paired Settings/provider fix is underway; no lasting
online-transcription success is claimed and no secret, microphone or paid API
was accessed during investigation.

Implementation remains active under the full existing scope and resource reserve; earlier paused sections are historical. R20 is still the installed build.

## Resumed delivery boundary — 2026-10-08T20:16:00+00:00

Implementation resumed after the owner's login test and explicit active delivery goal.
R20 shell/session hashes match the installed package. The owner confirmed that
the Audio popup fits and scrolls. Public Audio1 is Ready, and a real default-output
volume change from 1.0 to 0.98 and back to 1.0 passed with unchanged default and mute.
Bluetooth is powered on; the owner confirmed the speaker is off/unavailable.
Physical keys, audible routing, microphone and the full mixer remain open.

Files per-volume Trash candidate 0273a7189 has a strict production build and
composed native evidence: eleven passing rows from the full run plus the repaired
lister row passing separately. Exact Astra evidence review and manager integration
are next; this is not an installed or whole ED06 completion claim. ED05 remains
integrated and will be delivered with compatible accepted work.

Windows is repairing the real typing/save/close journey before its bounded native
run. Android is preparing a four-vCPU laptop fixture from existing Portage-owned
runtime files, which may avoid installing eight prerequisites on qinda. No Android
guest boot or complete Windows application journey has passed yet.

A newly reported Voice defect is confirmed: ElevenLabs is selected but unavailable
to the running provider, while Whisper is available. Settings lacks credential
entry, startup key state is cached, and configured-provider labels hide fallback.
Files now owns an isolated desktop/provider credential and status fix; secrets
must remain in the provider's secure store, not Settings1 or logs.

Codex usage is current; the retained Claude report was stale at the latest read.
Other provider feeds remain unavailable. The complete ED01–24, AI usage and mixer
scope, today's target and half-system resource reserve remain unchanged. No feature
weights advance from this checkpoint.

## Planning checkpoint — October 8, 13:06 MDT

Product implementation and runtime/package work remain paused for the owner's
logout/backtest. R20 is installed; product source dd98fed is newer and includes
qualified Files cross-volume recovery. No successor package is near completion.

The [reassessed delivery order](wiki/development/everyday-desktop-plan.md#reassessed-delivery-order-october-8-1306-mdt)
is the current plan: verify existing installed controls; deliver accepted Files
work; complete Windows real app/input/public registration and stock Android
multiwindow; run the full mixer as its own outcome; retain all other ED-01–24
commitments. It records delivered versus source-only work, remaining flows,
resource limits and conditional near-term targets. Prior timestamped sections
below are historical. EOD remains the target; full completion is not currently
evidence-backed. This review does not resume execution or advance feature weights.

## Current implementation boundary — 2026-10-08T18:39:21.869979+00:00

Files cross-volume recovery5bfd is integrated after independentcc44 acceptance.
Manager strict Release11/11,183Qt plus12pure and fake recovery QML4/4 pass;
retained source, journal barriers and explicit conflict-safe restore are wired.
Installed GUI/physical ED05 journeys remain open. ED06 per-volume Trash is now
being implemented in an isolated dependent worktree; no completion claim.

R20 remains the latest installed laptop package. Public installed SDK observation
confirms fresh ClaudeReady with two quota/reset windows, context token metrics
and session cost, plus CodexReady quota/reset and lifetime tokens. Other feeds
are unavailable. Its new13-member/12-payload evidence archive is preserved on
qinda, SHA2565e65d5dd235e8a7d4b5ba2115ce37e6b949df5ba627b9c7630fb1854cf4f5366.
Audio inventory/default Bluetooth/control availability remains qualified; full
mixer, keys and audible/physical routing journeys remain separate.

Android signed stock data02f97185 and complete two-image ledger8c9b9f85 pass
root review. New postpackage owning15/15 tests pass0; the original Portage
src_test count remains unobserved. Runtime input9d/b39 and permission-corrected
eight-prerequisite proposal8601/02ce are source accepted; no merge/boot/app
window success yet. Windows985 source046 is accepted; its corrected bounded
controls now pass21 methods after a retained pre-module cwd launchfailure.
Live resource/outer-start observation missed that rapid unit; configured caps
are disclosed. Wine app windows/cleanup/identity remain next.

Fresh Audio diagnostic rootunit settles1/409.745seconds after compile0/test1;
all51 rows are retained45OK/5FAIL/1TIMEOUT but session-bus isolation evidence
refuses, so no image/package/lifecycle follows. Exact Portage incremental
ENV_UNSET mechanism7135 is diagnosed; narrow source repaire000 is under review.
All historical failed labs remain unchanged. Full ED/foreign/hardware/newcomer
scope stays open. EOD today (October8,America/Denver) remains the deadline, with
one heavy8jobs/load8/12GiB/half-core/nice10 cohort and global settings unchanged.

## Earlier installed R20 delivery boundary — 2026-10-08T17:19:42+00:00

R20 is installed on the laptop through Portage. Independent final artifact
acceptance8557ae and root installed verification match all2332 regular files and
four symlinks to signed package75e37f24. The installed proof archive is preserved
on qinda (SHA2566dc1d7f1f5e6ee2567526772f7ff871cc9fd59a1417aabaf8bdd9bf9955983bc).
No desktop restart was performed; the next login loads the new shell. After
installation all seven inspected core services are active. A read-only public
Audio1 observation has a Ready snapshot, Bluetooth default output, ten outputs,
seven inputs and32 streams with volume control. This is inventory/control
availability evidence; current UI, keys, audible output and the complete mixer
remain separate acceptance gates.

Android stock-first architecture da559 is integrated from independently
accepted99b92233. Image recipe486 fixes Portage's generated-DISTDIR symlink
boundary without changing the final no-follow/full-hash verifier. Its15 synthetic
controls pass independent reviewfbcca. Fresh exact package inputs were rehashed
by root; a real package remains pending. Both prior launcher/unpack failures
are retained. Astra's minimal KVM candidatef676 is under separate independent
source review; guest boot and two ordinary app windows remain unrun. Windows
635's first attempt stopped before its window steps on adopted-child accounting;
server retirement alone passed. The bounded ownership repair remains next.

Files source9bec is independently accepted18d0ae. First native preparation
failed before compilation because systemd-run expanded the shell PID argument.
The smallest corrected launcher plan d6daa disables that expansion and awaits
renewed exact admission. Audio gain resource8 source5eb is independently
accepted184d13; fresh old-ASan package, loaded-module/lifetime/PCM and production
gain remain open. Claude and other-provider fresh usage feeds, the full audio
mixer and remaining ED/foreign/hardware/newcomer journeys remain required.

Only one heavy cohort runs at a time: qinda8jobs/load8, CPUquota8,12GiB/no swap,
half physical cores0-5,12-17 and nice10; laptop4jobs/load4 with half-core affinity.
Other projects and global build settings are untouched. Today's deadline and
full scope remain. No whole ED milestone or feature weight advances from these
bounded source, package or installed checks. Historical entries below retain
the state and limitations observed at their timestamps.

## Current package/source gates — 2026-10-08T16:19:23+00:00

R20 signed package75e37f24 and all seven bounded package-image gates pass;
root inspected Devices/Mixer captures at normal/2x. Final independent artifact
acceptance and Portage adoption remain next; R18 is still installed. Android
paired-source da559/29cbc is independently accepted99b92233: fixed-image data
recipe, twelve synthetic controls and stock-runtime-first plan. Actual image
package, guest and two ordinary app windows remain unrun. Files9bec runner/
barrier repair needs same-Astra admission before native qualification. Media
sourcef6ae needs resource8-only refreeze and genuine package/Core/UAF/PCM/gain.
One heavy cohort reserves the other project’s capacity: qinda8jobs/load8,
eight-CPU quota,12GiB, no swap, half-core taskset/nice10; laptop4jobs/load4.
No ED milestone or feature weight advances from these source/package gates.

## Owner deadline: finish today — 2026-10-08T14:42:05+00:00

The owner requires completion today,2026-10-08 America/Denver. The prior50-day
and revised3–7-day forecasts are superseded. Preserve the full requested scope;
organize parallel implementation and integration around today's deadline.
R20 compact Audio is the immediate installation. Existing components remain
the foundation. Report actual completed outcomes and concrete blockers; never
replace a required real journey with a fixture or count unintegrated work.

## Corrected scope and elapsed-time estimate — 2026-10-08T14:37:10+00:00

The manager withdraws the earlier50-working-day/10-week estimate: it mixed
integration, verification and human scheduling and was not grounded in actual
throughput. The task is completing the existing QindaQt components and the
audit/delivery/foreign-app plans, plus useful AI usage and the owner's integrated
audio requirements. Existing runtimes, file/package tools and service boundaries
remain the foundation. Scope is not reduced by this estimate correction.

The provisional planning range is3–7 elapsed days of sustained parallel work.
Android runtime/window integration and the complete audio mixer are the greatest
remaining uncertainties; private acceptance does not qualify physical/newcomer
journeys. Compact Audio is the immediate release, estimated about1–2 hours if
the corrected build and package gates pass. This is a forecast, not acceptance
evidence, a feature-weight advance or a promise that unresolved gates pass.

## Current R20 delivery and remaining work — 2026-10-08T14:27:06+00:00

R20 source/recipe0ae/322 is independently accepted7baf59ac; runtime98342
and the39,571,486-byte archivee7fc remain exact. Complete Audio installation
passes root strict7/Qt28/probes30 and independent integrated evidenceb049.
Root rechecked all9,837 archive blobs/modes and imports only the additive
release paths and immutable replies. Private signed build, image-only Audio
Devices/Mixer and other package gates, artifact review and Portage adoption
remain next. R18 is installed; immutable R19 is rejected/uninstalled.

Windows635's first native attempt failed1 in4.306s before window steps.
Both owned Wine servers retired qualified0; unknown adopted-child refusal
leaves app/child cleanup unqualified. Astra diagnoses the preserved failure;
no retry or compatibility completion. Media c10 package plan needs the
same implementer's cooperative cancellation/deadline repair after Astra084;
repair is source-only. Actual Qt-only36 acceptancee85 remains bounded.
Full mixer, provider feeds, Android/Windows and remaining ED journeys stay open.

## Integrated complete Audio installation gates — 2026-10-08T13:49:37+00:00

Manager source7993df5f passes strict four-target build0/14.221s, owning7/7
CTest0/21.334s, Qt28/0/0/0 and all30 installed-module probes. All23 staged
QML files (11 console) match source, original metadata is restored and no
withheld file remains. Source/tests stay byte-equal accepted72bf. Independent
source/native review63b274/9c5feb and root raw/capture checks are preserved.
Links534, strict MkDocs and diff checks passed; final annotation checks follow.
The compiler/private-QML lease is released. Corrected R20 source/recipe/archive
preparation and signed package inspection precede installation. R18 remains
installed; immutable R19ef002 remains rejected. Full mixer, provider, foreign,
hardware and all remaining ED journeys stay open.

## Reviewed complete Audio installation repair — 2026-10-08T13:44:10+00:00

Exact72bf0c28 is independently accepted by source63b274 and native9c5feb.
The paired old install passes compiled normal/2× construction then fails on
the missing declared disk path. Fixed owning checks pass7/7 CTests,28 Qt
cases and30 probes; all23 QML files/11 console inputs install at Qt-declared
paths and disk/compiled restoration succeeds. Root rehashed all99 indexed
payloads/100 archive members and inspected the full raw logs and four unique
Devices/Mixer captures. Manager integrated reruns are next. R19ef002 stays
immutable NeedsFix/uninstalled; R18 remains installed. A corrected release
still requires fresh source/recipe/archive/package and installed qualification.

Astra independently accepts Media strict Qt-only actual36/0/0/0 (e85d435e),
closing its synthetic parser prerequisite. Original old51 remains failed and
unadmitted; fresh package/image/Core/UAF/PCM and production gain gates remain
open. Windows native is ungranted and no whole ED/foreign/hardware milestone
or feature weight advances.

## R19 package failure and current successor gates — 2026-10-08T13:06:49+00:00

The private full-source Portage build passed in829.92s and produced the signed
61,542,400-byte R19 package SHA256ef002bae. Root and the independent reviewer
verified sourcee884, recipe3309, signatures and the full2321-file/four-symlink
image. SDK16, Network12, Preview3 and corrected Viewer7 package checks pass.
Original Viewer verifier failure and the correction remain preserved.

R19 is **not accepted or installed**. The Audio forced-disk probe found an
inherited real packaging defect: all23 generated qmldir paths start with
qml/, but the install rule flattened12 files and omitted11 console files.
Independent artifact verdicta4b3a211 confirms the causal missing-file failure,
first-failure stop and restored metadata. Compiled normal/2x imports pass;
their standalone warnings/stretching do not qualify full-page appearance.
Accepted d050/ed325 compact layout and57-case source proof remain intact.

Platform's fresh Audio install-rule candidate72bf0c28 and old controla8ff66fe
are source-only, pending the same independent reviewer. They preserve Qt's
queried deployment paths and add actual installed-module regressions. Native
qualification and a corrected immutable release precede laptop installation;
R18 remains installed and the owner's session is preserved.

Astra accepted the four-source QtCore/Test-only receipt harnesscdd7065a.
Root separately granted its one bounded native fixture; actual results and
evidence review remain pending. No native-old image/Core or production gain
is admitted. Windows635 has80 actual synthetic passes and separately accepted
fresh preflight2d4; its native two-app/lifecycle attempt is still ungranted.
Android/provider/hardware and all full ED journeys remain open. No weighted
milestone advances from package preparation, assignments or these candidates.

## Prepared R19 source and recipe — 2026-10-08T11:54:06+00:00

New additive desktop/overlay recipe pins qualified runtime e884c310d. The
39,521,461-byte reproducible archive a7158408 matches both cuts and all9,803
Git blobs/modes. Dependencies/build/install match r18. Focused release tests
7/7, syntax and source contract pass. Independent recipe/archive review and
private signed Portage build/image/installation remain next; R18 stays current.
No whole milestone or physical acceptance is inferred.

## Integrated Audio Settings gates — 2026-10-08T11:49:34+00:00

Manager integration ed325f6 passes seven strict owning targets (0/0.264s),
nine CTests (0/17.085s) and full seven Qt summaries 57/0/0/0. Source/tests
remain byte-equal to accepted d050. Links pass 534 documents; strict MkDocs
passes0/8.377s. Independent integrated source review3af103b also accepts the
ADR metadata and limits. The integrated raw archive b62990aa is preserved and
all six indexed payloads verified on both hosts. Portage R19 preparation is
next; R18 remains installed. Physical audio and all full-plan gates stay open.

## Reviewed compact Audio Settings integration — 2026-10-08T11:42:35+00:00

Exact d050c1f3d3ee017db9e535be642c121131e45ba5 is integrated after
independent source/private-native acceptance 1a75d62. Common device controls
use two lines; Details reveals latency and channels. The unchanged-source
control measures 74 logical pixels and fails the new 64-pixel gate; candidate
seven strict targets, nine CTests and full Qt summaries 57/0/0/0 pass. Four
wide/compact normal/2× captures show readable controls without overlap.
ADR-0362 is Accepted and supersedes only ADR-0288 device presentation.
Manager integrated reruns and a new Portage release remain next; this change
is not yet installed. R18 remains current. Whole ED outcomes, live device
usability, the full mixer and multi-provider feeds remain open.

## Current integration and verification boundary — 2026-10-08T10:23:03+00:00

R18 remains the last installed and byte-verified desktop; owner device inventory
is confirmed, while current-session compact layout and full mixer acceptance
remain open. Viewer exact559 text/find/display source is integrated after
independent09136 source/native-evidence/pixel acceptance. Candidate and integrated strict7/
owning8 gates pass44 Qt checks; packaging remains next. The Viewer
packet is ED-10; earlier root849/reviewer091 references to ED06 were mistaken
identifiers, with no whole-milestone completion claimed.

Android signed private verifier6f6837 has bounded artifact acceptancee79edabc,
actual packaged10/image6 and authentic unsupported-only refusal. It is not
installed; original phase stdout gap, image licensing/source, guest and trusted
producer remain open. The Java21 API inference was retracted. Windowsv9 has
real private two-window/resize/close observations but correctly fails complete
prefix cleanupbb732; owned-server repair is next, not overall compatibility.

Audio e704 helpers pass31 actual tests/AST6; root's fresh unpatched-ASan cohort
settled exit1/350.815s at the upstream test phase:45/51 pass, five leak reports
and one timeout. Input snapshots/final checks and world/profile remain intact;
no package image/native module-UAF/PCM/production-gain result is claimed. Full ED01–24, providers,
hardware and newcomer gates remain required. Remaining planning estimate stays
50workingdays, plausible30–80, crediting the source/native work already done.

## Current installed build and actual native progress — 2026-10-08T09:15:31+00:00

R18 remains Portage-installed and byte-verified; compact Audio is in that image
but ordinary layout/physical use after login remains open. Public devices and
Bluetooth volume change/restoration are proven. Viewer exacta892 strict7 build0/
6.217s and actual8/8 owning rows0/11.377s (44Qt zero fail/skip/blacklist) pass;
normal/2x separate captures pass. Final independent exact source/pixel acceptance
and integration remain. Native failed/fixed proof258097bytes/46members/SHA256
cd7719ed95737d3e37d608c195da08733d6f67c06d2961a02dbc9fad0d45f9b5
indexes45 payloads; source/parser/key predecessors remain retained.

Android pairc05d9c16/23ab470 is independently SOURCE ACCEPTd97ea819; Java/
signature/package/image-license/guest/producer gates remain. Windows v8 exact03
is independently SOURCE ACCEPTf98936ec; fresh preflight and separate150sec
attempt remain. Actual v7 native XKB failure and ASan Meson preload-order
failure are retained; neither is a passing app/lifetime journey. Media owns the
narrow private ASan feature/immutable-input versus mutable-cache source repair.
All full-plan/AI-feed/mixer/physical/newcomer scope stays required. Best remaining
estimate50workingdays, plausible30–80, immediate core/UI1–3; no ED percentage
or weighted milestone advances from candidate activity.

## Installed R18 delivery checkpoint — 2026-10-08T08:22:04+00:00

Laptop Portage has now installed the independently accepted signed R18 package
cd9e36329c5f13c97d510d71aec1f6ebd991c77cca79b90eafe354dfb24f6c2d.
Actual binary-only single-package transaction exits0/20.36s. All2321 regular
files and four symlinks match the signed image and VDB; world/world_sets and
the saved macOS profile are byte-unchanged. Full required gpkg signature,
actual direct GPG VALIDSIG and exact repaired ea14088 recipe are root-verified.
Root's first image checker mismatch was only its extra symlink mode field;
author-ledger schema correction and all four actual0777 modes are preserved.
Unprivileged protected-overlay fetch failed before update; sudo fast-forward
succeeds with no source or profile loss.

Installed evidence110,125bytes/22members/SHA256
e95ffcaf11f00daed647283e0b56394984f34a687832e3f21d5f06b19ca8d8d8
is preserved on both hosts; all21 indexed payloads are rehashed on qinda.
R18 contains the compact popup and denser Settings plus integrated core fixes.
The current shell was not restarted: next login loads the new shell binary.
Ordinary startup, effective helper sandbox, radio/volume keys and actual owner
usability remain unqualified. User space complaint stays open until installed
use confirms the result; this package checkpoint does not close it.

Exact251 Viewer strict native seven-target build now passes0/7.875s, while the
actual eight owning CTests exit8/3.237s with3pass/5fail. Text cap fixture extracts
50002 chars rather than its expected262144. UI/CLI fail before QML because
edit.text has an empty shortcut rejected by public AppShell action policy.
Focused button keys are therefore still unexecuted. Raw first-native proof
5226bytes/11members/SHA256
e30009a0e01cfe489b9df992c8482a7ca2496122877099c5b5d8c9b972914ebb
is preserved on both hosts/all10 indexed payloads verified. Media source-only
causal diagnosis is next; public AppShell validation must not be weakened.

Full remaining manager estimate stays50workingdays, plausible30–80. Immediate
core usability1–3workingdays; Media estimates full mixer3–6weeks and Astra
supported foreign workflows15–30workingdays with overlapping implementation
lanes and review/native availability. These scope estimates credit existing
unmarked source/test progress, not completed journeys or a percentage.

## Installed R17 and verified core repairs — 2026-10-08

R17 remains installed through Portage on the laptop. Its independently verified
signed artifact is 61,296,640 bytes, SHA256
82aac2e81f8683fe9dc25bb645c91fd6405ce5c02ed40bff601c91d7e25c1f49.
All 2313 installed objects and four symlinks match; world intent and the saved
profile are preserved. Restarting only Audio1 produced Ready schema 14 with
eight outputs, five inputs, 24 streams, eight strips and eight buses at probe
time. A real Bluetooth volume change and guarded restoration both succeeded
with matching readback. The owner confirms devices appear in Audio Settings
and the AI usage icon opens. Acoustic output, physical volume keys and a full
mixer journey remain separate gates. Installed proof: 81,920 bytes, 25 members,
SHA256 2862f5bdcdbb29ede9f13607ac7e2efa13926d67aa6450b30c8602e65586f3d0.
R17 runtime source remains 5b7f5b5910; later source is outside that image.

Clipboard afa345/Accepted ADR0358 passes the integrated strict 22/22 CTests and
172 Qt checks. Power c7e2/Accepted ADR0360 passes the integrated strict 6/6
CTests and 56 Qt checks. Bluetooth 3040022/7686226 is integrated at
3b4275aced8be71b5d24db77ed9766ad3188b494 after independent source and raw-evidence
acceptance. The manager's strict 33-target build exits zero and all 40 owning
CTests pass, including the staged production applet; 28 Qt Totals report
282/0/0/0. Both actual missing-public-header poisons and restored SDK consumers
were independently checked. Accepted ADR0359 records the selected-radio,
sender-preserving transport and partial-initialization contracts. Private
fixtures do not qualify the installed helper sandbox or physical radio.
These three repairs still require signed delivery and ordinary installed use.

The owner reports oversized, non-scrolling Audio controls and wasted Settings
space. Exact compact b0210bd/receipt-only 00c427f is accepted after independent
Astra source review, paired valid old/fixed regressions and root fresh pixel
review. The old 168 control fails only both header rows (12 Qt pass, two fail);
known outer bounds and unknown-state cases pass. Fixed source passes 33/33
CTests and 185 Qt checks. Root independently verifies all 45 indexed payloads
on both hosts and the 701,389-byte, 47-member archive, SHA256
9e0ebf1324fec971725192cea3e6e588f49b12a45a16bbfdbc2bd94821c1b512.
The fresh 1536×864 logical screen at 1.25 scale produces a 360×480 popup with
single-line names and separate fader/readout/mute; the Settings page is denser.
Prior 915/435 and failed unknown-fixture evidence remain separate.

The compact repair is integrated at 5858bccdf82808a74a6bab358d8e6f08c7ac256a.
The manager strict28-target build, actual owning33/185 and profile-resolution4/88
gates all pass. Exact runtime remains the R18 freeze. The initial dependency
resolver failure4fe2a58ac on nonexistent dev-libs/dbus is preserved; corrected
ea14088c/overlaya829b04f and same-reviewer7c2f acceptance are integrated59a1.
Platform's exact850af828 handoff and independent Astra fd93c266 acceptance now
establish the privately signed R18 artifact:61,491,200bytes,
SHA256 cd9e36329c5f13c97d510d71aec1f6ebd991c77cca79b90eafe354dfb24f6c2d.
Actual required-signature verification, all2321regular files/four links,
SDK closure/poison/restoration, Network12, eleven profiles and normal/2x package
preview gates pass. Root independently rehashes the788,716-byte113-payload proof
bundle on the laptop. R18 is not installed; R17 remains current. Laptop Portage
adoption, effective installed helper sandbox, ordinary startup and physical
controls remain separate. Native-lock source cross-checkd9 establishes no
equivalent Bluetooth reply-sender defect: lock state comes from a genuine-owner
nonce-bound signal, while a void reply alone cannot supply state.
No compact UI or newer core repair is installed yet. The generic Settings
action does not claim an Audio-specific route.

Root Viewer repair is isolated at exactbase59a1. Same Media reviewer accepted
65742ddc and tests-onlyf971d884 source. Full-project native configure succeeds
with the documented /usr/lib64/libexec layout. The first strict seven-target
build stops on two QString loop-copy warnings; minimal tests-only successor
25123fd24 uses const references, preserving all production and assertions.
Its exact review, incremental strict build and eight owning CTest rows are
next; no native keyboard or installed Viewer pass is claimed.

Media's c17fd9 fixture repair, de491fa stage/decomposition declaration and
Portage overlay b489a5f8 loopback cleanup have independent source acceptance.
Image/lifecycle diagnostic ec1cef36 has source-only acceptance after the
literal-newline test repair; production guard/gain remains unwired. The
pre-load package/image guard, private lifecycle/ASan qualification,
Portage build and actual loaded-module identity remain open. Production
borrowed-Core gain is disabled. Full strip/send/bus gain, Mono/trim, processing
truth, routing UI and the other normative Voicemeeter-class capabilities remain
required; a declared stage does not implement processing.

Bluetooth raw proof is preserved on both hosts: 604,160 bytes, 42 members,
SHA256 a600daac5012f63a2a08f42ed5e3442c45e8973d27f711d42f5e4b933d40cd30;
all 41 payload byte counts/digests match. Manager execution lives under ignored
.cache/manager-bluetooth-integrated-20261008. Earlier failed candidates and
driver failures remain preserved. Root owns live devices, services and adoption.

All ED01–24, Android/Windows, actual provider feeds, scoped agents and newcomer
journeys remain required. Neither Android nor Windows has a complete real-app
journey. Planning estimate: best 10 working weeks, range 6–16 weeks for the full
requested scope; immediate core/presentation work 1–3 working days. These are
manager estimates with runtime/hardware uncertainty, not acceptance evidence
or a percentage. Candidate activity adds no feature-ledger credit.

The read-only Display observation shows split Compositor/ScreenSaver owners
while a legacy Preview monitor expects one owner. Astra source finding cb8b502 confirms the legacy private fixture also masks
this topology. A private native-positive reproduction remains required; no display transaction, lock or sleep was
attempted. The zero-byte rfkill RW-open probe proves transient access only.
Observation proof: 10,240 bytes, four members, SHA256
d6674c655588f1f3fd7e223b3cd207244a83ff08728188700b9e5351a5042e32.

## Urgent Audio release and live speaker — 2026-10-08T02:56:58+00:00

The exact tested runtime freeze remains5b7f5b5910e262a4bf2be2326bc92fc97af4e2ac. Integrated strict Printing18/18 and copier8/8 CTests now pass; direct raw LastTest has157Qt passed and zero fail/skip/blacklist across18 Totals rows. Scale2 copied-output banner and real File Manager UI contract/actions each exit0. Evidence: ignored .cache/printing-copy-integrated. These close the pending integrated gates, not full physical printing or all ED05.

Root independently accepts additive R17 desktop98f34df7690f937610cc7b3754ee703d941727bc / overlayb128176c5e2771be7719e9f72cd4a1f270bc4b7b source/recipe. Rechecked39,276,265 bytes/SHA256bbb3bc4715d2dd4ac5df5f47648f8d6ab2a60d79dae0b1b558f7be3a379e2709,9626Git blobs/modes, exact new recipe/DIST mirror and historical Manifest prefix preservation, unchanged r16 build body/deps, release contract and7/7 tests. First root archive verifier rejected the valid prefix root directory without slash; corrected reviewer rule and failed driver receipt are preserved, with no artifact discrepancy. The signed private Portage build started at02:53:03Z with reported owned PID1949773/starttime43985052; signature, image, SDK, artifact review and laptop installation remain required. R16 remains installed and immutable.

Bluetooth's selected software unblock was followed by a failed native power reply, then later Powered=true. The user confirms the popup on and connected a speaker. Root selected the sole Bluetooth AAC sink as default and verified native defaultID156, retaining volume0.44/unmuted. No sound rendering or working volume-key claim: installed R16 Audio1 still rejects the real graph. The fixed read-only observer accepts the current10outputs/7inputs/8streams graph. Root restarted only proven stale Power via installed user unit; newPID248093 matches installed bytes/no deleted marker, with no brightness/profile/preferences write. Permanent conditional upgrade retirement and selected Bluetooth recovery are separate unintegrated reviewed/test queues.

Sanitized follow-up proof archives are preserved on qinda: core-health-followup30720bytes/SHA25619d331da103865a11d11b548df8406ab65b9c954aa651d8c459b1c6112550b6a, speaker-audio20480bytes/SHA256ddff8fb150e2a8ab99661a38e4fdeace5605654833502c4c8257bb5372ea4fa4. No device names/addresses, clipboard contents or audio content are collected. Clipboard history remains closed in the installed login; repaired source and22 focused native rows await exact final evidence review and integration. Goal ED01–24/foreign integration/usage remains active and incomplete.

Fresh r16 AI popup opening is owner-confirmed; Claude actual metrics remain
required. Audio mapper source e053 is independently accepted by Media cc318.
Root exact old/fixed read-only observers reproduce invalid-device then accepted
on the same laptop graph: 9 outputs/6 inputs, ambiguous channel values withheld,
aggregate controls retained. Installed Audio1 is still the old rejected state
until a new Portage payload is installed and the service refreshed.

Integrated manager ed3 strict Audio build exits0; all24 owning CTests/221 Qt
cases pass with zero failure, skip or blacklist. The actual public SDK closure
gate passes real installation/export/linked consumer, required header deletion
failure and restoration. Source022's missing audio_console.h export is accepted.
Original manager test-driver KeyError occurred before build/test dispatch and
is preserved as a driver failure, not a product failure.

Installed typed clients return Ready/current inventory for Bluetooth, network,
power, display, settings and voice. Notifications and appearance portal respond;
sleep capability queries return supported. These read-only results do not
qualify physical controls, suspend or user journeys. Clipboard history is
explicitly enabled but privacy remains closed in an unlocked native session:
legacy same-owner/PID ScreenSaver assumptions conflict with split native owners.
Media owns isolated native authenticated clipboard composition and synchronous
privacy checks; Astra independently reviews the trust boundary. ADR0358 reserved.

The owner confirms Bluetooth devices appear while its On toggle does nothing.
Root reproduces native Power-on Failed/bluez-error. hci0 was software blocked;
selected-only ID2 unblock succeeds/readback unblocked, but native power still
fails. Direct BlueZ error is org.bluez.Error.Failed; no sole-cause or restored
radio claim follows. Root alone owns further host diagnosis; Astra's isolated
rfkill helper/diagnostic proposal remains unimplemented/unqualified.

Power1's running executable differs from installed bytes after login; Network1
and Bluetooth1 running hashes match installed files. Platform's service-refresh
source packet is next. Root owns pending Printing/copy integrated gates and
future Portage delivery. Full everyday, foreign-app, Viewer, ED05, toolkit,
hardware and newcomer outcomes remain required and active.

## Core desktop recovery after installed r16 login — 2026-10-08

The owner confirms the AI usage icon appears and its popup opens in the fresh
r16 session. Claude's actual report remains insufficient and is still required.
The owner reports unavailable volume/default-device controls and Bluetooth.

Actual laptop Audio1 and PipeWire/WirePlumber are running on the same public
user bus. Audio1 publishes Degraded/backend-malformed with zero inputs/outputs,
although the upstream graph has devices. The strict backend rejection is the
confirmed failure boundary; its exact invalid field awaits a reviewed read-only
graph observer. Bluetooth2 raw inventory is Ready with one powered-off adapter;
typed-client and actual control readiness remain to be verified. No radio,
routing, volume, pairing, or desktop restart has been performed.

An installed public-client build separately fails because AudioProtocol's
exported audio_types.h includes an unexported audio_console.h. This is an SDK
packaging defect, not established as the audio GUI failure cause.

Astra owns isolated Audio producer/coordinator diagnostics and meaningful
old/fixed regressions at base a462, with the sole qinda compiler/private-fixture
lease. Media independently reviews exact observer2a361 and the eventual Audio
candidate. Platform owns an isolated Core SDK header-closure repair/audit at
base a462, source-only until the Audio lease is released. Root alone performs
sanitized read-only laptop core-service probes and integrates accepted changes.
Windows v6 failed before Wine because the private X11 socket directory was
absent; source-only v7 remains ungranted. Toolkit, Printing integrated rerun,
Viewer, ED05, Android/Windows and all ED01–24 required journeys remain open.
Core usability recovery takes priority; no milestone credit follows from this
diagnosis or staffing.

## Full-plan work resumed after fresh login

User returned. Actual laptop shell matches installed desktopr16/source2188 bytes; AI popup click/contents await the user observation. qinda hubmain contains reviewed Printing checkpointdd631. Source/native/package/hardware qualifications remain distinct.

Current resources: Platform owns one bounded150-second isolated Windowsv6 application attempt, no automatic retry or toolkit build; Astra owns ED05 source only, Media read-only exact411 review, root owns isolated Viewer repair/laptop focused build. After Windows lease release, signed toolkit build-only and ED05/integrated Printing/copy gates require explicit collision-free routing. All ED01–24 required work continues.

## Owner-requested logout/login checkpoint — 2026-10-08

Work is paused at the owner request. Laptop Portage has desktop r16/source2188 installed and verified; the saved top bar includes agent-usage after Power. The running shell is the replaced old executable, not the installed r16 bytes; a fresh login loads r16. No session action or new package transaction is performed by this checkpoint.

Printing source55113184 is independently accepted (ADR0356): actual author18/18 CTests/87Qt and public SDK1/1/11Qt plus corrupt-header/restoration gates pass. Its integrated-tree native rerun, future package and hardware journeys remain open. Viewer source15eec7 needs keyboard capability repairs and fails strict compilation on two partially initialized search-result aggregates; original failures are retained. ED05 collaborator41165258 review/native gates are incomplete, manifest c3989529 is preserved unfinished WIP. Windows v6 b516 passes isolated preflight bound to receipt a3baa; no application test grant/run follows. Android image licensing/trusted producer and signed toolkit artifact remain open. All ED01–24 outcomes and required real journeys remain incomplete.

Workers preserve their own paused records and release resources. Resume from exact candidates and their receipts, rerun affected integrated gates, then create a new immutable desktop release; r16 is unchanged.

## October 7 copier source acceptance and foreign-runtime queue — 2026-10-07T23:52:31+00:00

Independently reviewed copier223c8a7ae preserves output after failed exclusive creation, cancellation and source/destination replacement. Exact author gates pass: focused7/7 (73Qt), actual project8/8 (70Qt), normal/2x banner, real File Manager UI and boundary poison/restoration. ADR0357 is Accepted; explicit Delete/Trash policy is unchanged. Manager integrated native rerun and future installed/physical qualification remain open.

Media currently owns the compiler/private fixture lease. ED11 production83e builds and all five new Printing gates pass; existing metadata assertions were repaired only in tests4887bfa and their full18 rerun/SDK gates remain pending. This candidate awaits final exact independent acceptance. Platform prepares the two packaged Wine-app proof in disposable prefixes and a private desktop; it runs next after Media release, ahead of the signed toolkit703 artifact build. Android has no initialized guest or trusted window producer yet; the concrete Portage/guest producer helpdf366 identifies the missing boundary. Neither Android nor Windows has passed the full compatibility journey.

Root isolated Viewer text/find source and fresh ED05 whole cross-volume recovery remain in progress. Installed desktopr16 and its profile/plugin are unchanged. All ED01–24 required journeys, including physical and newcomer gates, remain active; no entire milestone advances from these source slices.

## October 7 integrated source acceptance — 2026-10-07T23:32:35+00:00

Source b77d254c55af228cec1e15e81f9b868f31e61c44 integrates independently reviewed ordinary removable-media actions64dc, hidden personal Wi-Fi14b (Accepted ADR0354), bounded native captureec10 and lock startup65. Manager strict Debug build68 requested targets/1114 actions exits0. Owning Media29/29 (339Qt), Network39/39 (254Qt), capture2/2 (57Qt), native-lock2/2 (28Qt), and actual remote context menu1/1 (7Qt) all pass with zero Qt failure/skip/blacklist. Public media staged SDK1/1 passes, missing-header compile correctly fails, restoration1/1 passes.

QindaTK scoped SDK4fb is integrated; exact source native3/3 (43Qt) rerun passes with plain build and private fixtures. Independently verified immutable toolkit recipe703 and overlay24 are integrated on their hubs; archivea729 matches2919 Git blobs/modes and an independent cut. Signed toolkit package/image/installed gates are next. This is distinct from the installed desktop r16/source2188 and does not recut it.

Installed laptop Codex reader reports real remaining/reset/token availability (cost absent). Claude statusline is connected to the Portage-owned publisher; first real Claude report and current-session popup click remain unobserved. Existing shell and saved user profile are preserved.

Current compiler/private-fixture lease: Astra exact223 copier preservation owning/full-app gates, then Media exact83e printer/scanner Settings, then Platform signed toolkit build-only; root Viewer text/find source authoring continues. ED05 whole cross-volume recovery and all required package, hardware, authentication and newcomer gates remain open. No entire ED milestone or weighted feature step advances from these source slices.

## October 7 installed AI usage and integrated device inventory — 2026-10-07T22:24:07+00:00

Laptop Portage installed signed r16/source2188d8e0 successfully:2299objects and
4symlinks match VDB, world intent is unchanged. The existing saved MacOS top
bar now includes agent-usage after Power with all prior layout semantics
preserved. Installed catalog validation passes; current shell was not restarted,
so next login loads the new binary and profile. Actual popup and physical
journeys remain separate gates. Non-Codex metrics require provider reports.

Readonly device client/exporter823738 is independently accepted and integrated;
manager strict build and4/4(37Qt) pass. ED07 actual registry1/1 passes. Ordinary
mount/eject/File Manager/chooser2f831 gate and Astra old/new recheck remain open.
Full ED01–24 delivery continues; no entire milestone is closed by these slices.

## October 7 accepted AI usage binary — 2026-10-07T22:08:55+00:00

The exact signed r16 artifact is independently accepted: source2188d8e0,
SHA256433728dc,61,009,920bytes. Required-signature/payload/recipe/image,
actual package catalogs, normal preview and ELF report publisher pass. Portage
resolves one binary r13-to-r16 upgrade; actual adoption is next. The scale2
preview CLI has a bounded preexisting geometry failure under separate repair;
no actual popup/physical qualification is inferred. Preserve the saved user
profile by adding the applet beside hardware controls after installation.
All ED01–24 work and physical/user gates remain active; r15 stays held.

## Full-plan completion resumed — 2026-10-07T21:15:27+00:00

The owner explicitly requires the entire everyday desktop plan, Android/Windows
integration and a working installed AI usage plugin. The earlier stop after a
reviewed source wave did not satisfy that request. r15 installation is held;
no installation transaction had begun. A newer plugin-containing release,
ED04 client/exporter and consumers, and ED20 foreign-runtime architecture are
active in isolated qinda worktrees. Astra handles the hardest architecture,
authority and data-loss work as explicitly requested. Implementation continues
through review, package, installed and required physical/user acceptance;
source delivery alone is not the stopping boundary.

## October 7 reviewed source and artifact integration (2026-10-07T20:31:45+00:00)

Network disk-fallback source is manager-verified: nine owning CTest rows pass.
ED-01–03 source and immutable r15 recipe are reviewed. The private signed r15
artifact is independently ACCEPTED (fba4a5e59): 60,866,560 bytes, SHA256
a6bff0aae6693664c2cdaa8441a623ff06039863d85f47ae04378c3abf538c47.
Required signatures, ABI/dependencies and 11/11 package-image Network probes
pass. Runtime freeze remains bef80e861680f6d7bd53a556c39e13d97ff9e742.
Installed desktop remains r13; publication/physical-session gates stay open.

[ADR-0350](wiki/adr/0350-share-removable-media-with-file-consumers.md) is Accepted.
Typed protocol f88974a5f passed independent Debug/Release review a2e8631d4 and
is integrated at9bcbcb7ba; manager3/3 focused rows pass. Public client/exporter,
device sidebar and chooser are next. Android/Windows ED-20–24 remain queued.

AI usage plugin source `5b503b51ea99cb7b8d9681044a006120874ff3c0` is independently
ACCEPTED by `d3651bbd3e7134d49ac8e5d61ed18f98c87b5ac8`: backend, popup and
stock-profile gates pass 13/13; compact DPI2 and partial/freshness/publisher
probes pass. [Accepted ADR-0351](wiki/adr/0351-collect-agent-usage-through-bounded-metadata-sources.md)
defines collection/report separation. Both quotas/reset times and available
token/reported-cost figures retain their own scope and observation time.
Codex reads local CLI metadata; other providers use normalized reports, with an
optional Claude statusline publisher. Manager full native shell, integrated 13/13, DPI2 1/1 and staged public
SDK/publisher round-trip gates pass; staged-header poison and recovery pass.
A sanitized live Codex probe observes remaining/reset/token availability,
with reported cost absent. Active desktop remains r13; a later immutable package is required
for this applet and the new media boundary. Existing r15 remains frozen.

# October 7 — Everyday desktop implementation started

The owner now explicitly authorizes implementation with Codex as orchestrator.
The earlier audit remains evidence provenance. Current source base is
`f152d6c9ee04f99c01d4ca07c4dcb46701a42800`; overlay base
`e62153bc6b1ed54fbda97e63c70bc918e8588bb7`. Isolated qinda manager and
worker worktrees preserve existing dirty checkouts.

First dispatch: Everyday Platform Sol prepares one coherent reliability delivery
for ED-01–03; Everyday Files Sol repairs the already documented Network disk
fallback package prerequisite. Everyday Review Sol reviews exact candidates
independently. Shared full-package compiler/private-runtime fixtures serialize.
Packets and timestamped receipts live under
`ops/team/messages/everyday-desktop-implementation-20261007/`.

No completion or installed adoption is claimed by dispatch. Physical
unlock/suspend/login and owner-entered authentication remain separate gates;
implementation authority does not require disrupting the owner's open desktop.

# October 7 — Everyday desktop audit and proposed usability queue

The owner requested **audit, review and documentation only**, with coding by
later workers. The [everyday audit](wiki/development/everyday-desktop-audit.md)
separates current capabilities, confirmed limits, user reports and qualification
gaps. Its [delivery plan](wiki/development/everyday-desktop-plan.md) defines
ED-01–24, bounded dispatch/acceptance rules and model allocation: **Sol 6.1 by
default, Sonnet as a parallel option, Opus before Astra for difficult work**.
Luna handles narrowly specified work; Astra/Fable are exceptional escalation.
No product code, installed state or feature-ledger progress changes in this pass.
The [Android/Windows plan](wiki/development/foreign-app-integration-plan.md) adds
resizable integrated Android apps marked green and Wine/Proton apps marked blue,
with normal Applications/dock/container behavior.

Independent Sol review accepts documentation candidate `f9328db0` after the
archive-description correction; exact receipt `59b384bd` records passing strict
MkDocs and 514-document links/navigation. This acceptance qualifies the plan,
not the proposed features.

First delivery priorities are the existing lock/power/keyring incident gates,
then integrated USB discovery/eject and safe cross-device file operations.
Reuse existing Removable Media, QindaPortage, terminal and QindaTK agent support.
Future assignments remain unclaimed and require a fresh exact hub base, isolated
worktree, path ownership and independent review. The two Claude reset windows
are separate owner-reported accounts; no automatic launches are scheduled.

# October 7 — Restore the unlock prompt and laptop battery reporting

The fixed native worker names `qindaqt-lock`, but both installed Gentoo
hosts lacked that PAM service. The fallback `other` policy denied without
requesting a password, and the greeter only exposes a response field for an
actual conversation. The independent private regression reproduces that
denial/no-prompt and a configured synthetic service prompts and authenticates.

Accepted overlay `e62153b` now delivers `sys-auth/qindaqt-lock-pam-1`, using
mandatory site `system-auth` authentication/account checks and optional native
keyring notification, without creating another login/logind session
([ADR-0349](wiki/adr/0349-package-native-lock-authentication-policy.md)).
Only this policy package was installed from the independently accepted signed
artifact `5eeb37db` on qinda and qinda-top. Both installations exit zero; the
one installed file is source-identical, root:root 0644, and world/world_sets,
existing login PAM stacks and all prior installed packages are unchanged.
The laptop's desktop remains open and unlocked/unprotected. The next worker
attempt reads the installed policy; no logout, physical lock or owner password
authentication was performed for verification.

UPower was installed but dormant while Power1 was already running. Normal
D-Bus activation restored live ready battery truth; the laptop reported 28%
charging initially and 46% during installed checks. Its installed system unit
is now enabled at graphical boot. The separately accepted source repair
`6921f4c` adds bounded asynchronous UPower activation, fresh unique-owner
resolution and existing generation/refresh fencing, with private activation,
failure, timeout, owner and lifetime regressions. It is integrated source for
a future desktop delivery; the installed r13 Power1 binary was not replaced.

Independent required gates pass: locker 3/3 CTests, 37 Qt checks; Power1 9/9
CTests, 96 Qt checks. The manager combined tree configures and builds all
11 focused targets; Power1 9/9 and fatal-warning lock 3/3 CTests pass, totaling
133 Qt checks with no failures/skips. Strict MkDocs and 511-document links pass.
No physical prompt/focus/password-unlock or new desktop package claim is made.
Future desktop recipes must require the PAM policy package; the profile and
exact current delivery already select it. Earlier unrelated recovery work
remains preserved at its prior boundary.

# October 4 desktop incident

The owner's authorized SDDM restart replaced the failed laptop tty7 compositor;
the new process reports native Lock1 unlocked and unprotected. The previous
process reported locked/protected without a `qindaqt-lock` process. An installed
KF6 KService diagnostic reproduced the custom permission-list value as the
single literal `ext_session_lock_manager_v1;`, so private launcher admission
failed while the compositor retained its protected black fallback.

Accepted fork `24d0c6a6` decodes the selected desktop file's custom XDG lists
while preserving native-only admission and executable, path, PID and launcher
trust checks. It builds on installed r5 source `dd74a6c1`, preserving deployed
shortcut release/introspection repairs. Desktop source `ab7fc8f3` preserves
installed r12 source `2b5db406` and pins that exact fork/tree. Independent review
and the manager rerun pass 3/3 focused CTests (32 Qt checks). Both full Portage
builds pass; the r13 CMake cache proves it uses the staged r6 SDK. Exact overlay
recipes `c5cf38f0` are accepted and integrated; both signed artifact checks pass.

The contained production greeter gate passes on a QPainter virtual output:
RequestLock succeeds, the real greeter child acknowledges its lock-surface
configuration, commits a non-null buffer and receives a frame callback. The
repaired r6 core library is hash-pinned; cleanup leaves zero owned processes.
One repeat against the newly installed r13 greeter also passes with its exact
new hash. PAM authentication and physical presentation are not qualified by
these tests. Both-host exact binary Portage installs exit zero. Installed
CONTENTS verification passes 456 fork and 2,291 desktop files/links per host,
with no mismatches; world/world_sets are unchanged. Independent installed
recipe, native metadata, trusted-file and exact 6.6.6.1 ABI checks pass on both.

The owner explicitly chose to keep the current desktop open after installation.
Fresh-login adoption is deferred to the owner's next login; the current laptop
compositor remains unlocked/unprotected. Do not restart SDDM or lock the physical
session for this incident without new owner instruction. Lock package compiler
and private runtime leases are released.

The independent r13 review accepts the incident pair while preserving one
bounded existing package-contract gap: Network's disk-only authenticator fails
on five nested QML fallback paths. Flat copies and all six preferred resource
aliases/compiled-cache symbols exist in the actual library, with the correct
plugin registration. Static closure passes (90 ELF files, 694 dependencies,
43 QML imports), but the full disk-fallback package contract is not claimed.
Align the Network install destination with qmldir before closing that separate
packaging outcome; see the exact incident reviewer handoff.

QtKeychain 0.17.0 was installed without `keyring` on both hosts. Both scoped
Portage rebuilds exit zero and install the feature. A laptop synthetic absent
entry lookup loads libsecret, returns EntryNotFound and keeps insecure fallback
disabled. Accepted profile `9ee1aa3c` is integrated and synced on both hosts,
enabling the same tracked default; no credentials are migrated or deleted.

The owner then reports Mail signed out and its sign-in button doing nothing.
Four saved account configurations remain intact. Three imported Password records
retain serialized QString values and original attributes. Reciprocal exact
reviews accept UI `02c5b4b2` and native adapter `a0cfae24`; manager integration
`f1f3492b` is preserved on the Office hub main. The integrated configure/build
exits zero and all 12 Mail CTests/246 Qt checks pass without failures/skips.
The source archive is reproducible on both hosts. Recipe `6ac9a022` and signed
artifact `7b5aadf1` pass independent provenance/signature/static closure review.
Full Portage build and exact only-Office binary installs exit zero; all 68 files
per host, accepted Mail ELF `23a8136a`, native keyring USE and unchanged world
selections verify. Overlay delivery `a810eeb` advances only Office to p20261004.
The window-scoped sign-in dialog and typed read-only credential adapter are
installed; actual mailbox authentication remains an adoption gate.

Mail is currently not running; owner-authorized reopening will adopt the new
code after native unlock. A reviewed metadata-only one-request helper passes 11/11
private cases. Live selection finds all three imports in one locked Login
collection. A normal nondismissed prompt completion leaves them locked: the
native policy reports unavailable idle/screen observers and ScreenLocked=true,
while the actual compositor reports unlocked/unprotected. Running keyring bytes
match installed r13. Source shows that its later daemon restart lost the
startup-only supervisor display attachment, so policy immediately relocks.
Root restored this session's supported display attachment with reviewed helper
`f5316a3a` (13/13 qinda-only private checks) in a transient non-autostart unit.
Actual policy now reports available idle/screen observers and ScreenLocked=false,
with protections unchanged. Retain that exact caller for the current desktop's
lifetime; installed supervisor files cannot take over its admission live.
One subsequent unlock ended cancelled with zero unlocked; owner prompt
visibility/readiness remains pending. Permanent supervisor candidate `f2f2d392`
is independently accepted and integrated in `bae1f8fd`, preserving D-067.
Manager qinda configure/build and affected 5/5 CTests, 37 Qt checks plus two real
resident observer cases pass; strict MkDocs and 510-document links pass.
The per-owner watcher distinguishes metadata uncertainty from confirmed absence,
fences pending generations and Shutdown, and preserves existing admission/policy.
Signed only-Desktop r14 packaging remains the next delivery boundary.
Do not disable lock policy or restart the desktop. The owner requires all
further builds/tests/heavy work on qinda because laptop game development is live.
No credential values have been read, changed or spoken by the incident tools.

Google browser sign-in is selected. The recent downloaded desktop-client JSON
matches the owner's file, but its reported consent identity is OpenClaw. That
client has been removed from per-user Mail configuration with a private backup;
account settings and downloads remain unchanged. Proper Google project/client
identity and actual durable browser sign-in remain pending. Speaker is 90%.

## Plasma packages retired — October 3 login checkpoint

The native final five packages are now installed through mandatory-signed,
binary-only Portage on both hosts: Desktop `0.1.0_pre20261002-r3`, native Claude,
Pinentry, Secret Service virtual and SDDM. The desktop uses frozen source
`29f7174a` with reviewed install metadata correction `8a622b4b` and the bounded
KWallet folder compatibility fix `62acb69b`. Its signed package SHA256 is
`bd279969c0f70bc5cb64dcb0d9d89c7676699c8b619ca76e0fd96dc2f5123b56`.
Existing signed native compositor `6.6.6_p1-r3` (source `55d1f273`, ABI `6.6.6.1`)
and Gabbee remain installed. No laptop source build or GPU test was performed.

Actual production import has sealed three collections/twelve items on the
laptop and three collections/sixty-seven items on qinda. One complete exact
full-source retry on each host authenticated and compared every preserved
record, returning zero additions and three unchanged collections. Catalog and
encrypted-file hashes remained byte-identical. Original stores and private
sealed backups are retained; passwords and source values never appear in
operation evidence. Procedure reviews are `a3213a6b` and `0b1db802`.

Independent installed verification `647b871a` checks the five exact CPVs,
source/archive/signed metadata, 5,709 regular files and seven links per host.
All three SDDM PAM hashes match the approved native package and critical
login blocks are preserved. The laptop custom SDDM configuration remains
active and unchanged; its pending packaged-default CONFIG_PROTECT candidate
is not adopted. Installed two-root PF25 passes with zero forbidden packages:
586 runtime packages on qinda and 573 on the laptop.

The legacy GNOME package is removed; its pinned original process was retained
through the package file transition and then released gracefully. The native
provider now owns Secret Service on both hosts. Ordinary libsecret store/read/
delete passes with a temporary persistent-default item on the laptop and a
temporary volatile-session item on qinda. The qinda check deliberately does
not claim that its persistent Login collection unlocked: the normal unanswered
dialog timed out after 30 seconds. The temporary
nested native session must use the real data home, production lock policy and
actual supervisor/display attachment. It preserves current physical apps and
must remain alive while its native provider is serving them. This does not
qualify a fresh physical login, native PAM automatic unlock, physical power,
suspend or live legacy Xwayland sharing.

Scoped earlier cleanup removed 34 retired Plasma packages on qinda and four
on the laptop. Final guarded normal depclean removed the remaining 26 on each
host: zero retired Plasma packages remain. Only the explicitly shared
`kwayland` and `layer-shell-qt` libraries remain in that category. All 1,541
other installed packages on qinda and 1,359 on the laptop were preserved;
world and world_sets stayed byte-identical during final cleanup. Signed
target-local snapshots preserve every one
of those packages plus the six old provider/desktop targets; both complete
32-binary restoration graphs pass without extras. Actual rollback must release
native Desktop alias ownership before GNOME restoration. All non-retired
packages and the seven promoted KDE applications remain protected.

All fourteen native application artifacts and TrashCLI are delivered; nine
application updates are installed on qinda and six on the laptop. The private
legacy-sharing helper is installed and all 106 files/six links match. Existing
private runtime gates cover native capture/input/clipboard, shell profiles,
shortcuts, Alt-Tab and virtual display power. Both debranded icon families are
complete and installed; no icon or game work is assigned.

Remaining: retire the temporary check sessions at the deliberate fresh native
physical login boundary, then verify PAM automatic Login unlock, physical
Alt-Tab/dock behavior, and the physical power/suspend and live legacy-sharing
journeys. Qinda's persistent Login unlock remains pending. Installation and
retired-package cleanup are complete; current applications are preserved.
Evidence: `ops/audits/native-plasma-retirement-checkpoint-20261003.json`.
See the [plan](plans/2026-09-28-plasma-free-qindaqt.md),
[import contract](wiki/architecture/keyring-import.md) and
[install checkpoint](wiki/development/install-checkpoint.md).

## Previous October 1 recovery evidence

Complete hand-rendered artwork is frozen at QindaIconArt `6cdcfecc`: 7,172 named
icons and 3,261 distinct drawings, with no missing entries and preserved raster
generation/crop/review provenance. Exact QindaGentoo recipe `07ab05d` is
independently accepted and integrated in its authoritative hub. Actual Portage
installation on both hosts passes all 7,213 file checks per host, exact icon bytes, forced
binary signature verification, twelve native Qt samples and production theme
discovery. Version `1.0.0_p20261001`, build ID 1, has binary SHA256
`fd9bee16c877ac65f0cce15175b3f123c4163d8b4e5bbe9219e74969a6a0684a`.
Saved icon preferences remain unchanged. The laptop used this same signed
binary after its test lock disappeared; its install exited zero in 41.013
seconds without a source build or GPU test. Builds and GPU tests use qinda
while Claude tests the game on the laptop.
The supplied painted theme and live working gallery are already delivered.

Native supported source-profile policy `ce84b0a5` and independent exact review
`5fc7910be` are integrated at `ac689f42`. Manager integrated build and five CTests
pass 65 Qt cases, and the 485-document validator plus strict MkDocs pass.
Automatic balanced base policy is deferred; production defaults off until
explicit native-exclusive cutover. Critical-battery source `f951bffc` and exact
independent ACCEPT `bcb8cac6` are integrated at `594a981a`. The manager's affected
six-target configure/build pass in 42.010/24.007 seconds. Its integrated nine
private CTests pass 101 Qt checks in 119.792 seconds with zero failures/skips,
89 observed descendants gone, stable artifact hashes and no scoped cores.
Default-off behavior, public configured actions and cancellation fences remain;
whole PF2, the full lid/shared idle policy and installed/hardware PowerDevil retirement
remain open.

Exact bounded lid candidate `6ca86388` has independent ACCEPT `ef21c651` after
the reviewer's own strict seven-target build, first genuine close, owned duplicate
descriptor EOF and ten private CTests with 137 Qt passes and zero failures/skips.
The reviewer restores its temporary ignored CTest wrapper and verifies source,
thirteen outputs and all owned process groups/temporary roots unchanged or gone.
The shutdown EOF row proves cleanup after process exit; separate owner-loss rows
cover cleanup with the resident alive. Product and review are integrated at
`38076ae1`/`37b6b098`. The manager's exact combined seven-target configure/build
passes in 42.307/18.784 seconds, with both owned groups gone and production fork
prefix hashes unchanged. Manager private replay remains next. Native exclusivity
defaults off, ScreenOff stays deferred, and full PF2/lid/installed/hardware
qualification is not claimed.

Native configured sleep candidate `50fb9c11` and exact independent ACCEPT
`1d397416` are preserved on the recovery integration branch at `8b471794`.
The source audit and genuine independent replay qualify eight private rows and
143 Qt checks; the final reviewer inspected that replay and did not claim another.
On integrated source `6d449d98`, the affected seven-target strict build passes
and the unchanged eight-row namespace gate passes in 60.64 seconds, with
143 Qt checks and no failures or skips. The actual namespace and process-group
PIDs are gone, the source remains exact, and installed session.conf hashes match.
Initial namespace failures and two exact task-generated core artifacts remain
disclosed in the immutable handoff, with opaque copies preserved and only the
verified originals removed. No host sleep or PF2 completion follows.

Capture-only compositor authority fork `447eed96` is independently accepted
by exact review `3a1429bd`, including real owner-loss, wire, launch, filtering
and the constructor-watch negative reproduction. Consumer fixture repair
`ca29910d` gives the real pixel producer a valid desktop identity and resolves
offered PipeWire node IDs to their actual object serials. The first unchanged
native group passes seven Qt cases with actual pixels, decoded changing frames
and revocation. Fresh native lock then exposes a synchronous scene-view lifetime
defect: immediate stream source destruction invalidates a snapshotted view.
Narrow fork candidate `68c4d74f` (production code `42604a8f`) preserves immediate
closed/privacy fences and defers source destruction until the event loop.
Its unchanged monitored lock test passes three Qt cases and compositor survival;
independent exact review accepts it after an own first unmonitored lock replay.
Manager complete production build passes 1,418 actions in 393.132 seconds,
test authorization off, followed by a 455-path collision-free stage and identity
check. Startup amendment `24fa776c` is independently accepted after seven actual
startup checks, thirteen unchanged channel checks, and an eager-start negative
control. It waits for the current NativeLock owner's receipt and initial reply
before publishing the broker name and channel readiness; this does not establish
the cause of historical initial refusals. The unchanged native matrix driver
requires capture test-authorization APIs, absent from the production build.
A separate coherent, noninstallable exact-fork authorization-enabled test build
passes 1,228 actions in 301.101 seconds; the production image/stage remain
authorization-disabled. The manager's unchanged existing native matrix passes
all seven behaviors / thirteen Qt checks in 16.002 seconds on the actual AMD
renderer, with all 50 observed descendants gone and artifact hashes stable.
Four focused fork CTests pass 28 Qt checks in 5.748 seconds, all 23 observed
descendants gone. The first focused attempt ran no Qt row because its CTest log
directory was readonly; only the owned writable Testing mount was corrected.
Independent decoder review accepts exact `d6002623` in `3278ce24` after its own
five-check fixed actual graph and byte-identical `ca29910d` causal negative:
the retired offered target falls back to unrelated blue frames in the original
decoder and fails the preserved assertion. The original rejection remains.
The broader consumer foundation is independently accepted in `85b0b285` after
87 own focused Qt checks and merged with startup/decoder review records at
`b4404273`. Independently accepted development pin `cb0877f4`/`61123c4b` selects
the exact accepted fork tree; its authoritative hub and clean checkout match
`68c4d74f`. On exact integration `92f6888ad`, the manager's strict configure and
29-target affected consumer/plugin build pass in 42.053/193.489 seconds against
the production authorization-disabled fork prefix. The integrated 22 private
CTests pass 200 Qt checks in 128.620 seconds with zero failures/skips,
119 observed descendants gone, stable input hashes and no scoped cores.
This combines the focused capture/Screenshot, startup/actual decoder graph and
power/action gates; it does not add another native GPU matrix. Dynamic package
and plugin gates remain next. Prior failures are retained; installed routing,
additional privacy coverage and full PF19 remain open.

The read-only local icon gallery candidate `d93a6c99`, independently accepted
by `8f348f61`, is integrated on this recovery branch. It lists current working
PNG files and refreshes every five seconds; it does not count unreviewed files
as delivered artwork. See [Icon themes](wiki/shell/icon-theme.md).

PF25 guard source `c78ac162a28f23039d117df37046b25465619a9a` is independently
accepted and integrated in the authoritative QindaGentoo hub and checkout.
Independent and integrated resolver tests each pass 28/28. This installs no
runtime payload and removes no package. Both installed diagnostic closures
still contain 28 forbidden packages; missing final fork recipes fail closed.

Native display-idle source `891092f66029fdffa50258e98b6d52d3ed61007b`
passes an independent 22/22 scoped run and is merged on the recovery integration
branch. Native portal foundation/routing source `9c3d0489` is independently
accepted with 21/21 manager gates and merged there. These do not advertise full
power/inhibition or the later portal families. Fork source
`690c0112d13ca7d861e070865c9054d657946b75` is independently accepted, production
built with test authorization OFF, privately staged with 453 paths and zero
stock-package collisions, and integrated into its hub and clean checkout. The
consumer manifest now pins its exact tree `b507de4f9b0deba11eb9ecee1980f0d593e4a4df`.

Shell privacy source `5487e108` was rejected because queued owner-loss handling
left the notification consumer's cached admission true. Descendant `1e2ab3ef`
closed that read boundary but lost the popup-only retirement signal. Exact
`a8b20b06cd944ca3e8d6f66c89306f3bd0222c10` is independently accepted: all immediate
policy/model/operation reads deny, queued denial retires popup-only windows through
both count and privacy signals, and nine independent focused tests plus the
unchanged failure reproduction pass. Its source is merged on the recovery branch.
Actual native window mapping remains in the combined gate. Combined exact-fork ABI
and native gates remain before recovery-branch integration to main. Native
logind sleep candidate `e6072eb1d736fa017ae3d9de0aa5385da42dd34c` is independently
accepted and merged at `fc54afd8`: seven private gates pass with 71 Qt checks.
It joins the selected logind session to supervisor identity, retains a delay
descriptor until a current native ProtectedLocked receipt, and fences stop,
owner loss and resume. Combined plugin/native gates and hardware remain open.
After storage recovery, the combined build found an inherited abstract keyring
idle fake. Exact fixture repair `f1d7b89b` independently passes its own strict
build and two focused tests and is integrated at `32bf9f77`. On that combined
source the 229-target production/plugin/affected-module build passes against the
exact `690c0112` fork stage. The Ninja graph dynamically changes its action count;
the retained log is the evidence, not an inferred total. Combined CTests and
native mapping remain pending; this is not an all-target or installed pass.
Native FileChooser/AppChooser source `684ca904b3b997d293795abb413cb1e2f94aa666`
is independently accepted and merged at `4b946ad1`, with review evidence included
at `01d9e50b`. Its actual frontend, native input, routing and staged gates pass
24/24 independently; installed/sandbox and combined-tree gates remain open.

The expanded combined build on `f5f8db6a` passes all 248 requested production,
plugin and affected-module targets, including choosers, Screenshot and adjacent
Secret portal fixtures. This remains a scoped build, not an all-target pass.

The earlier combined runtime/privacy/sleep run on `32bf9f77` passes 32/33 rows, with
`qindaqt.kwayland-dpms-controller` failing the retained final-On teardown count
(4 observed, 5 required). Exact repair `d08e49d13747cb0b71c3f13abfc8ecf058c46a4c`
is independently accepted and merged with review records at `3dfe915b`. A dedicated
retained-display queue acknowledges the final On or expires after 250 ms before
teardown; ordinary requests after revocation remain forbidden and no connection
is reopened. Independent DPMS/idle gates pass 2/2 with 18 Qt checks, zero failures
or skips, and the original count/last-On assertions unchanged. Root owns the
affected combined rebuild, original suites and native/plugin/key-store gates.
The native notification mapping harness has its own isolated source-only lane.

The repaired combined `faaaf746` then passes its 248-target affected build,
runtime/privacy/sleep 33/33, fatal privacy 9/9, portal/chooser 24/24 and Screenshot
6/6. Exact-fork ABI pin and rejection pass. Seven private native plugin/output
rows pass at 1080p, WUXGA, 1440p and actual 125% scaling, including plugin load,
unload restoration and read-only production controls. The initial native run
omitted the staged fork binary directory from PATH; its failures are preserved,
and the corrected exact-stage environment passes all seven without source edits.
The native synthetic key-store UI journey passes with seven Qt cases, zero
failures/skips and fourteen visible production-prompt approvals; actual creation,
unlock, reveal, copy, rekey, deletion and page/owner/native-lock clipboard
withdrawal use private fixture storage, not owner credentials or installed names.

The remaining existing `compositor.kwin-plugin-dependency-contract` configuration
gate exposed an unconditional native frontend fixture reference while the
production shell was disabled. Isolated repair `37347fe4` passes the unchanged
four-branch configure gate and full-production target/test-presence checks and
is independently accepted and merged with review at `61e07eb8`. Its integrated
configuration rerun passes on integrated `addccb7a` (exit0; all four unchanged
configure branches). Its staged runner, positive/poison assertions and production
behavior are unchanged. Native popup `6181566a` is independently accepted by exact review `6cfd7453`
and merged at `e21c1757`. The integrated strict helper build and original focused
CTest pass (1/1, four Qt passes, zero failures/skips); both actual mapped popup
rows retire on owner loss/current native protection. Direct integrated cleanup
audit finds no recorded PID or exact runtime-root survivor; four limited process
reads are disclosed. Earlier failed fixture isolation and its zero-survivor audit
remain preserved.

Native sleep-mode source `052697d3` passes its strict seven-target build and
corrected private eight-row gate (143 Qt passes, zero failures/skips); exact
different-worker review is pending. The first namespace run failed before bus
setup because the read-only mount made `/dev/null` unavailable. It created two
verified test coredumps; compressed failure bytes and hashes were preserved,
then only those exact originals were removed. The corrected null-only device
bind, zero activation directories, unchanged installed configuration hash and
core-storage limit are evidenced. This is no host power/PAM qualification.
Capture source `e78bf9f4` compiles its eleven-target scope; protected Screenshot
and ScreenCast permission probes remain before its actual native/frontend
qualification. Both family routes stay KDE. Consolidated Portage delivery
remains open.

The supplied painted icon family is independently delivered on both hosts as
Portage package `x11-themes/qinda-breeze-painted-1.0.0_p20260929`, using overlay
`54eb7964` and the identical signed binary SHA256
`4347ca34051d97943e20f63ff0e713e16b7c876c7126d1c5cd4d999b7aed09ea`.
All 7,172 original named PNGs and editable source match, all 7,231 package files
verify, and twelve Qt render samples pass on each host. The saved icon choice
stays unchanged. Full hand-rendered sibling artwork remains active in QindaIconArt
and requires complete matching coverage before its own package can be delivered.

# Graphical removable-media delivery — 2026-09-30

Integrated source `25628a65`. Independent exact source ACCEPT: `5bff539edd232b3b23c62b0301aaab2f1c25ff21`;
review records `55b5b79a27be6e85b704c373184731fde2aae70a` are incorporated here.
The review first rejected four executable late-reply/notification races; the
unchanged external reproductions and three immediate identity-revocation rows
pass on the repaired candidate. Candidate media CTests pass 4/4. The manager
preserved qinda's newer source `ab47a4b3`, combined both optional media/night-light
starts, and reran the affected build, 9/9 media/session/profile CTests,
25/25 wrapper tests, strict MkDocs, 475-document links and focused source shape.

Shared overlay `d2fe9adf6469a396f6417c1864b8a01fd31f2851` provides
`gui-apps/qindaqt-removable-media-0.1.0_p20260930-r2`, exact source `5bff539e`.
Portage built and merged the component on both hosts. Revision r2 retains the
same source bytes and lowers only the desktop dependency floor to the shared
pre20260927-r7 checkpoint. The public Controls/Tokens runtime is unchanged;
AppAppearance is static in the component. Installed fixture-only QML construction,
13/13 package integrity and runtime library resolution pass on both hosts,
including the older r7 desktop on qinda. The initial laptop r1 delivery remains
preserved in the overlay; the shared delivery pin now names r2.
The public session endpoint exposes only Activate and a second watcher exits
successfully on qinda-top. The installed watcher is active in qinda-top's current desktop via a
transient user service; no desktop restart was performed. The packaged XDG
compatibility entry owns future installed-session startup; new source supervisors
own the helper and stop it before notifications. Qinda's compatibility entry is
installed for its next login; no ambiguous remote graphical session was selected.
Future full-desktop recipes must
set `QINDAQT_BUILD_REMOVABLE_MEDIA=OFF` while the component package owns its files.

At the owner's explicit request, the existing external NTFS data volume was
mounted through UDisks. Writable mounting failed for reported NTFS errors;
read-only mounting succeeded and `findmnt` confirms `ro,nosuid,nodev` at its
normal per-user media path. The ignored Windows recovery partition stays hidden.
No repair, formatting or forced write was performed. Physical insertion/ejection,
audio/blank optical discs and disposable-media destructive formatting remain
separate qualification; the broader preexisting source-shape violations are not
changed or represented as a repository-wide pass.

# Combined Plasma-free source qualification — 2026-09-30

The consumer source through `a55e542d` integrates the full synthetic GNOME
Secret Service/KWallet acquisition, planning and atomic native collection import.
The exact importer candidate is `939f33a9d7d9b78ffed2aaaf60a8f4f7f1dc9f35`.
Manager configure/build and all five collection/planner/actual CLI/native Lock1
service CTests pass. Password input uses an owned native prompt or anonymous FD;
no real owner wallet, password, provider name switch or installed migration ran.

The combined fork `6ab6c01ede8143a7ddb477d6f0040e9b2f3753e4` builds in
production mode with test authorization OFF. Its private stage has 453 paths
and zero collisions with the 1,059 stock package paths. The affected consumer
build completes 1,706 Ninja actions. All 52 selected manager rows are qualified:
51 passed initially; the input-adapter row passes after supplying the staged
fork library path. Additional importer/service gates above pass 5/5 on the
newer source. Broad upstream tests remain unavailable because testMaximized
lacks its private KDecoration header dependency; this is not a full-suite pass.
Logs are in `build/dev/manager-production-gates` and `build/dev/manager-importer`.

SDK first-frame and registry-publication readiness candidate `a845e9ea49730407a6cb0cdcea9459d9f387b4c6`
is integrated as `46e94e4d4cbd9a151f8bf54bd78c010e668fa2cd`. Candidate focused SDK tests pass 2/2;
normal and actual-150% native scenes each pass 77 protocol responses with live
model/geometry/focus evidence and the exact successful Qt plugin load trace.
The producer's dump protection remains enabled. Manager integrated build
completes 349 Ninja actions; both native scenarios repeat 77 responses and
60 live snapshots with all checks passing, and focused SDK CTest passes 2/2.
Strict MkDocs and the 469-document link/navigation validator pass on this
combined source. Logs are in `build/dev/manager-sdk-readiness`.

Remaining delivery boundaries include the actual native key-store UI journey,
real legacy acquisition, production power consumers and hardware, native
shortcuts/portals, night-light integration and consolidated Portage delivery.
No product progress weight or installed-completion claim advances here.

# Native Secret portal and exact synthetic legacy preservation — 2026-09-30

Exact3736799e870c3a78ddd75c8539dd7e627faa6a9b (including PK5493 and qualified native/public receipt dependencies) is source admitted. Its six Secret CTests pass with46 Qt checks and native7/import3 fixture cases; twenty adjacent key-store/platform/lock rows pass. Strict MkDocs and463-document link validation pass. Source review preserves standard Secret Service wire, actual owner/nonce policy/secret/prompt receipts, atomic same-collection batch persistence and exact legacy opaque64 bytes alongside fresh native32 records.

Combined manager gates run against the newly pinned fork stage next. Complete one-time GNOME/KWallet collection acquisition/import remains actively assigned; this checkpoint neither copies real stores nor closes PK6. Native Settings bytes come from actual-owner, owned-path Prompt.Completed signals followed by a fresh policy receipt; a focused forgery fixture will establish additional executable evidence. Metadata RPC source authenticity remains a separate bounded audit. No host password, system bus, package installation or name switch occurred.

# Plasma-free compositor dependencies integrated source — 2026-09-30

Reviewed fork3bb6d170 (including actual nonfocus/click-through OSD7 Qt checks) and consumer1a51751e are source integrated. The exact combined fork source is6ab6c01ede8143a7ddb477d6f0040e9b2f3753e4, including Activities capability removal and actual targeted native lock receipts. The consumer pin moves to that combined tree; manager private production/native stage and combined gates are now next.

Candidate affected consumer14/14 and production staged manifests455/453 pass. A broad candidate build exposed a missing pager-router link, now repaired by integrated696fc9ad after exact standalone48-action build and focused2/2; no unrelated test results are inferred. Native night light, global shortcut dependency retirement and final Portage delivery remain open.

# Activities-free compositor consumer source — 2026-09-30

Accepted `a33d33c430c71ac63062d1def44c61e7a3c00ce5` consumes the fork Activities capability, preserves workspaces/outputs and refuses unavailable activity mutations. Candidate production consumer and seven focused gates pass; strict MkDocs and455-document links pass. Exact fork source79fa351f disables Activities by default and exports that capability; PF11 removes the discovery entirely.

Combined manager ABI/build/native gates and consolidated source pin follow the repaired PF11 candidate. No package deployment or installed completion is claimed.

# Native lock receipts and service source — 2026-09-30

Admitted consumer `d38bd59289a716132b3411482edd1252baf562d1` adds same-thread manual request transport, Lock1/ScreenSaver facades and authoritative read-only state receipts. Candidate build and seven focused CTests pass; strict MkDocs and457-document links pass. Exact producer `43256d90040ab64713a775d29ccd54ec2d11d40f` passes its private native27-check matrix without the external Qt probe. Receipt ADR is0314, preserving PF10 Activities allocation0309.

Manager combined gates/source pin remain next. Admission does not claim physical protection; unsupported ScreenSaver inhibition stays unavailable. Native auto-idle/grace/resume/suspend policy and Settings production composition remain in the PF8 worker lane. No live lock/sleep or installed acceptance occurred.

# Atomic grouping source integration — 2026-09-30

Exact candidate `46150c5d16747c7b507820b9fb4c3d4dab927fc2` includes the pure grouping planner, one-candidate tab/tile mutations and exact-leaf focus. Candidate focused9/9, native7/7 at normal and actual DPR1.50, strict MkDocs and453-document links pass. The prior candidate commit body incorrectly printed451;453 is the actual validator result. The UI integration below similarly corrects its earlier461 count to462. No source gate changed.

Manager combined integration gates are pending while qualified lock/dependency sources are assembled; no installed or full-program completion is claimed. Correlated app launching and the shared interactive chooser remain open.

## October 2 — QindaQt debranded icon delivery complete

Both families are installed on qinda and qinda-top through Portage as
`1.0.0_p20261002`, using accepted QindaIconArt source `2efd8795` and
independently accepted overlay recipes `12b5e862` integrated at `8f23e1e`.
Each family preserves all 7,172 original names and adds 138 native aliases:
7,310 PNGs and 3,291 distinct drawings. The 72 branded original groups and
30 new native application subjects now represent QindaQt; legacy lookup names
remain compatibility aliases and original legal credits are retained.
Both hosts verify identical signed binaries, full installed payload ownership
and hashes, production catalog discovery and twelve native Qt samples per style.
Saved theme choice and world remain unchanged. The existing browser gallery is
open on the installed hand-rendered pack and reports 7,310/7,310 icons and
3,291 drawings, with its automatic refresh retained. Exact delivery receipt is
QindaGentoo `9b0421b7`. This completes the requested icon delivery; full
Plasma-free desktop service integration remains open.
See [Icon themes](wiki/shell/icon-theme.md).

## 2026-09-30 — Passwords & Keys presentation source integration

Exact integration candidate `297d6fbfc45a751a0d3464f80d3cfc4d86040bab` incorporates UI `07d1d182` with current public native privacy state. Reveal/Copy affordances require `secretsAllowed`, and the route owns a dedicated bus, model, gateway and sensitive clipboard; authority loss, secret invalidation and teardown clear copying state. Revealed text remains non-selectable and copying explicit.

Manager integrated Settings build, strict MkDocs and 462-document link validation pass. Five fatal-warning route/model/clipboard CTests pass, plus the complete Settings page-construction row (all 22 active Loader witnesses) passes 1/1. These source fixtures do not qualify a real wallet, installed-prefix relocation, physical clipboard or a complete native prompt/UI journey. Native authenticated policy receipt qualification remains an active backend dependency before final delivery; no host secrets or installation occurred.

## 2026-09-30 — Keyring public boundary consumption and Gabbee integration

Exact consumer candidate `070c0799a2e3e75072c2c2dd182553861627836d` rewires the resident keyring to the shared ordinary compositor attachment and real Wayland idle modules. The wrapper retains its selected-owner admission and permanent legacy display-2 retirement; duplicate private socket/idle implementations are removed. Manager targeted build and twenty focused fatal-warning CTests pass, covering eighteen keyring rows and both public platform modules. The separate existing keyring-check parser regression also passes 1/1; strict MkDocs and 461-document link validation pass.

Gabbee exact candidate `31147a55021aec1f65fac62d979b229f79cf37cc` is integrated in its qinda main hub as `eadb8995ac8ffab99e35526e960118d1c11de232`. Manager private-bus/offscreen tests pass 88 tests plus 20 subtests with one existing PyGI deprecation warning. Command mode uses one-shot contexts and consumes recognized refused operations; late replies and owner replacement cannot reopen capture. No microphone, host window operations or installation occurred. Grouping and correlated application launch remain open compositor capabilities.

## 2026-09-30 — Shared ordinary compositor and idle boundaries

Exact candidate `8c409f2cb506fc4e375ff6a5f2dc42027c891977` incorporates the public attachment/idle extraction and the first-owner lifetime repair. Selected session admission, actual unique bus owner/kernel peer/PIDFD and the same actual D-Bus daemon bind ordinary connections; this identity/lifetime proof does not grant locker authority or executable attestation. A queued initial owner advertisement preserves an already admitted live owner, while actual retained-owner loss/reclaim revokes it. Public idle observation consumes the validated descriptor with a single owner and uses real ext-idle-notify events.

Manager integrated targeted build, five fatal-warning CTests, strict MkDocs and 461-document link validation pass, covering public attachment, actual Wayland idle, native monitor and both read-only transports. Candidate attachment repair passes 12 Qt checks without failure/skip. Keyring and native lock consumers, production lock policy and consolidated installation remain separate outcomes. No host display, lock or sleep operation occurred.

## 2026-09-30 — Native lock preferences and bounded migration

Exact candidate `c5d0b7cac85d29b01745fbeb1e691c34cd9e1dd2` adds Settings1-native automatic lock, timeout, resume and grace preferences, with a read-only bounded legacy snapshot and atomic marker/value import. Explicit native choices win. The integrated schema retains both published Keyring domain 10 and appended Lock domain 11; the domain coverage fixture includes both.

The candidate passes 11 fatal-warning CTests/109 Qt checks. Manager integrated targeted build passes; ten unaffected focused rows pass and the repaired combined-domain schema plus keyring preference regression pass 2/2. Strict MkDocs and 458-document links pass for this boundary. Native Settings UI and runtime idle/manual/resume/sleep policy remain separate active outcomes; no real configuration import, lock, sleep or installation occurred.

## 2026-09-30 — Resident key-store privacy and native client checkpoint

Exact checkpoint `d881529861e5cd05b63f20375bb8b112f6788918` includes the typed keyring preferences, Passwords & Keys model, public native prompt/client contract, true ordinary-display idle observation, and read-only authenticated native lock/protection monitor. Reveal and copy require observed Unlocked independently of the optional collection-lock preference; uncertainty, lock, owner replacement, page departure and late replies retire visible/pending bytes. Clipboard clearing is composition-owned and remains part of UI qualification. Ordinary display admission proves selected identity/lifetime, not executable/supervisor attestation.

Manager targeted build, strict MkDocs/457-document links and 22/22 focused CTests pass, including native/standard Secret Service, PAM/display binding, actual Wayland idle, native lock monitor/private D-Bus transport, resident policy, model and clipboard cases. Candidate 19/19 plus final client/model and failure-path idle/resident gates pass. The libwayland consumed-FD failure path has a single owner. Shared public attachment/idle extraction, fully rendered native UI, Secret portal, import and consolidated installed delivery remain open. No real credentials, wallet, host PAM change or live lock occurred.

## 2026-09-30 — Gathered minimized windows and application identity

Exact candidate `21809c5615c1fe423cafd1be5853dbfc23b879e5` is integrated with the semantic fractional-maximize branch. Rolled containers and iconified windows use the overview column convention in the usable upper-left work area, preserve restore positions, and expose finite overflow pages. Desktop-entry/StartupWMClass resolution supplies real application icons and labels; ambiguous metadata stays unresolved. Hover captions use the owned scene overlay and retire with their chip.

Manager integrated target build of 390 actions and eleven focused CTests pass. The actual 640×480 mixed native fixture passes 17/17 verdicts with a reserved 40-pixel top bar, metadata icon, identity fallback, fullscreen origin, and overflow paging. The exact integrated plugin SHA256 `da451a4a1b2e51fe9601006461368fb434e14cbb631e9609e7e5e3ce5fe5abf2` passes the combined native lock matrix 33/33, zero failure/skip, using fork test addon `cd32a863` integrated as `2446a748`. Private fork-library lookup was supplied explicitly to the runner. Semantic native regression passes six Qt checks at normal and actual 150% scale (58/59 read-only snapshots). Strict MkDocs and repository documentation-link validation pass. Physical input/output qualification and consolidated Portage deployment remain open; no live session was replaced.

## 2026-09-30 — Authenticated semantic window commands source boundary

Exact candidate `e4ed1520` implements the Voice1-owner/confirmed-consent production `WindowManagement1` endpoint and20 capabilities. Captured foreground contexts are single-use, expire, and revoke on lock, owner/consent change or stale subject state. Rename/color, tabs/splits, regional geometry and 90% maximize/restore use model/native APIs. Wayland provider popups are joined to the actual kernel peer PID. Ordinary floating restore geometry survives actual fractional-scale acknowledgement rounding and repeated fullscreen/inset cycles.

Candidate focused fatal-warning tests10/10, private native command6/6 at normal and actual DPR1.50 (59 read-only scene snapshots each), strengthened native application SDK77-result rows at both actual scales, strict MkDocs and450-document links pass. Manager integrated build361 actions, focused fatal-warning10/10, native command6/6 with59 snapshots, strict MkDocs and453-document links pass. This is an uninstalled compositor source boundary; Gabbee hotkey/parser, atomic group-tab/group-tile, correlated installed-app launches, the interactive placement chooser and final deployed-session acceptance remain open. Capability replies omit all three unimplemented group/launch operations.

## 2026-09-30 — Native compositor-launched locker and PAM (PF7)

Exact fork candidate `dca1e5b3` and consumer `37ebb332` are integrated. The compositor creates the only privileged private locker connection; the fixed protected greeter delegates authentication to a disposable PAM worker. Only authentication plus account approval for the current controller epoch can unlock. Cancellation, late replies, owner death and hostile self-launch remain fail closed.

Manager exact native CTest passes 1/1; the candidate matrix records 33/33 Qt checks without failures/skips, including real per-output greeter roles, actual DPR 1.50, keyboard layout, Patrol/Reef, OSK credential entry, PAM failures/cancellation/success and capture/input fencing. Manager integrated build229 actions and four fatal-warning authentication/worker rows pass; strict MkDocs and451-document link validation pass. Production artifacts have no KScreenLocker linkage or private authorization/PAM-confdir symbols. Reef source prerequisite `8583c74a` remains preserved in its hub for final Portage packaging.

The combined native fence now covers the integrated identity/hover plugin as recorded in the gathered boundary above. PF8 native lock services, trusted installed executable/PAM binding, real owner credentials, physical DRM/input, real PipeWire consumers and final consolidated Portage deployment remain open. No live lock or installation occurred.

## 2026-09-29 — Native Secret Service integrated (PK2)

Exact candidate `6e2832d2` adds the native Secret Service/Keyring1 daemon,
collection catalog, encrypted client sessions, same-UID control socket, native
prompt, and supervisor-bound wipe/exit. Secret-tool/libsecret and SecretStorage
exercise actual encrypted exchange on private buses. Distribution keyring
autostart suppression is conditional on the native selection. The shared
pre-show keyboard-exclusive authentication overlay also serves native polkit.

Manager native daemon/prompt/session/polkit build passes; the integrated focused
suite passes 9/9, including all 20 protocol/lifetime cases. Strict docs and
repository validation pass before this integration commit. PK1 was already
verified on both hosts. PAM/trusted login-token delivery, full Settings UI,
Secret portal, import, physical multi-output prompts and final package retirement
remain open. No live wallet, system unit, PAM configuration or installation was
used. Native PAM work continues in a new isolated worktree based on `6e2832d2`.

## 2026-09-29 — Native lock server and capture/input fence (PF5–PF6)

Fork main/hub is `cf6cce99`; consumer docs candidate `9a943c41` is preserved
in the qinda hub and integrated here. KScreenLocker discovery/linkage is
removed from the fork. Native session-lock acknowledgement waits for actual
physical output presentation; crash, output changes, input roles, effects,
and screenshot/screencast entry points stay fenced. The metadata source pin
now names this exact fork commit and tree.

Manager exact native CTest passed 1/1; the worker inspected 23/23 Qt checks,
zero failure/skip. Production compositor, screenshot and screencast built
with test authorization OFF and KScreenLocker discovery disabled; direct
KScreenLocker NEEDED and exported test authorization counts are both zero.
PF7 private compositor-launched locker/PAM trust, PF8 Lock1/ScreenSaver,
installed trusted-greeter qualification, physical DRM and real PipeWire
consumer revocation remain open. No desktop package or live lock was used.

## 2026-09-29 — Native power preferences integrated (PF1)

PF1 source candidate `151dce49` plus manager preservation repair `c29a285c`
adds Settings1-native per-source power preferences and one-time bounded
PowerDevil import. Second-resolution durations, disabled critical action,
shutdown-on-lid, sleep variants, and explicit native override precedence are
preserved. Import and marker commit atomically after service-name ownership;
malformed/missing sources and persistence failures remain retryable. No power
actions execute yet. PF2–PF4 runtime, presentation, and retirement remain open.

Candidate evidence: native five-target build and four focused CTests passed,
strict MkDocs and 436-document repository validation passed. Manager reruns
the same focused gates on the integrated tree before committing this boundary.
No desktop package was installed. Only qinda-top needs interactive reserve;
qinda may use all 24 CPU threads, with memory monitoring against OOM.

# Integration handoff

## September 28: RESUME HERE (Claude ⇄ Codex program handoff, kept current)

**Last updated:** 2026-09-29T21:28:56+00:00 by Codex recovery manager. **Hub `main`:** `see git log -1 hub/main`.

Whoever resumes (Claude or Codex) reads, in order:
1. this section;
2. the plan `docs/plans/2026-09-28-plasma-free-qindaqt.md`: its §4 slice table, the "Guiding principle" and the "Owner decisions";
3. the lane spec being picked up, in `ops/team/specs/2026-09-28/`. Every worker follows `round-brief.md` there.

**Update this section whenever a lane starts, lands or changes state.**

### Standing owner rules

- **Native, QindaQt-first replacements** (the plan's guiding principle). No KDE or Plasma fallback. The compositor is the co-installable `qindaqt-kwin` fork, and QindaQt has its own key store.
- **Never interrupt running work:** agents, builds or the live session. New requirements go into follow-up lanes.
- **No interim packages or installs.** Merge finished lanes into hub `main`. Build the binpkgs and install **once**, when all work is done and the owner is ready to log out.
- **Token economy:** use the cheapest model that does the job well.
  - Claude: Sonnet for spec'd work with defined tests, Opus for hard work, at most 2 Opus workers at once.
  - Codex: GPT Luna, sparingly; the owner's weekly GPT budget is small.
- **Builds:** qinda is dedicated to this program and may use `-j24 -l24` with at least 4 GiB available memory. Only qinda-top needs browsing/video reserve (`-j3 -l8`, low CPU/I/O priority). Lanes run targeted tests; the manager runs one full suite at the end.
- **Commits** use the owner's personal identity configured in the repos, never the FSCC address. Install software through Portage only.
- **Review:** the owner waived independent reviewer agents. The implementer's tests plus the manager's integration gates are the verification.

### Lanes

A lane whose worker stopped (for example, Claude usage ran out):
1. Check `git -C <worktree> status` and `git log hub/<branch>`.
2. Preserve and commit any uncommitted work; never discard it.
3. Continue from the spec.

A lane is done when its handoff is posted (exact commits, files, tests with counts) and the manager merges it into `main`, reruns its focused tests on the integrated tree, and updates this table. All worktrees are under `~/work_SPaC3/container-wm.worktrees/` on qinda.

| Lane | Spec | Branch / worktree | State |
|---|---|---|---|
| F: `qindaqt-kwin` fork, M1 (F1–F8 plus the native root-window kill helper) | `laneF-fork-m1.md` | fork hub `~/git/qindaqt-kwin.git`, checkout `~/work_SPaC3/qindaqt-kwin`; container-wm `feature/qindaqt-kwin`; overlay `gui-wm/qindaqt-kwin` branch | source integrated: fork 0dd2fdb8, consumer 6623b7d6; manager 16/16 + adjacent 6/6 and strict docs pass; final packaging deferred |
| S: `qindaqt-screenshot` with OBS record mode (PF16, ADR-0289) | `laneS-screenshot.md` | `feature/qindaqt-screenshot` / `screenshot` | integrated at `607c1f60`; laptop native build and 6/6 focused gates pass |
| PK: native polkit agent, one agent only (PF15, ADR-0290) | `lanePK-polkit-agent.md` | `feature/qindaqt-polkit-agent` / `polkit-agent` | source integrated candidate 72191b76; native build, manager 9/9 and strict docs pass; live multi-output/authentication gates deferred |
| P: four caveats (container names on restart, Corner Bar double-click, portal twin accent, touch lift) | `laneP-polish.md` | `fix/round-caveats` / `polish` | integrated candidate 5e8d73d7; manager 6/6 gates pass |
| K: key store PK1–PK3 (plan §3.8) | `laneK-keyring.md` | `feature/qindaqt-keyring` / `keyring` | PK1 storage source integrated candidate 720a503e; manager and laptop each 4/4 plus strict docs pass; PK2–PK6 remain queued |
| D: mixer bus delay (ADR-0288 addendum) | `laneD-mixer-delay.md` | merged `32ed1f42` | done |

### September 29 recovery resource boundary

The owner requests both qinda and qinda-top for builds, with browsing and streaming usable.
Source edits remain in isolated qinda worktrees and reach the hub. The laptop uses a separate
build worktree of exact pushed commits. Builds run at lower CPU/I/O priority; start with
qinda fork `-j8 -l20`, focused workers `-j4 -l16`, and laptop `-j3 -l8`, and reduce when
interactive load or available memory requires it. This supersedes the qinda-only build rule.

The later interrupted fork work is preserved at `362d69b9` in its M1 worktree.
Screenshot is already integrated; polkit and polish candidates are being checked against
their saved acceptance specifications. Assignments and candidates claim no completed milestone.

### Current continuation (2026-09-29T19:27:29+00:00)

The owner explicitly confirmed **complete the full Plasma-free program**. Native power-policy
schema/import (PF1, ADR-0293), keyring storage (PK1, ADR-0292), and fork session-lock
server/matrix (PF5–PF6, ADR-0294) run as bounded isolated lanes. Candidates carry no milestone credit.

Polish candidate `5e8d73d7` passes the manager's merged-tree six focused CTests,
targeted compositor/appearance/workspace builds, and 433-page link/navigation validation.
Names persist through explicit Saved Workspaces capture/load/adoption under a fresh ID.
Unsaved live topology has no automatic restart restoration. The unsafe transient-ID ledger
was removed; touch lift visuals still require hardware qualification.

Screenshot's laptop build and six focused CTests pass at integrated `607c1f60`.
Fork main is preserved/pushed at `0dd2fdb8`; consumer `6623b7d6` passes this manager's 16/16 focused gates plus the
adjacent six polish gates. Strict MkDocs and 434-page link/navigation validation pass. Native polkit repaired `72191b76` passes manager native build, nine focused CTests
(including supervisor and autostart lifetime), strict MkDocs and 436-page link/navigation
validation. Pointer-output placement remains best effort until its native output contract
is qualified; actual authentication/focus tests belong to final isolated/live delivery gates.
Strict MkDocs remains a final gate; developer-tool recipes are being validated through Portage.

### Next, in order (plan §4)

1. Merge each running lane as it hands off.
2. Key store: K (PK1–PK3), then PK4–PK6. PK6's import of the real keyrings and wallets is run by the manager.
3. Services: PF1–PF4 (Power1 v2, idle engine and brightness; retire PowerDevil), then PF8 (Lock1) once PF7 lands.
4. Compositor, after M1: PF5–PF7 (session lock and the `qindaqt-lock` greeter), PF10–PF12, then PF22–PF23.
5. Portals PF17–PF21 and shortcuts PF24.
6. Manager: PF9 (Plasma leaves SDDM), PF14 and PF25. Optionally G1 (a Wayland SDDM greeter).

### Delivery, once, when the owner is ready to log out

1. **Overlay:** `~/work_SPaC3/QindaGentoo`, hub `~/git/QindaGentoo.git`.
   - Add a new `gui-wm/qindaqt-desktop` revision with `QINDAQT_COMMIT` set to the final `main`.
   - In RDEPEND, drop `kde-plasma/spectacle` and `kde-plasma/polkit-kde-agent`, and add what the lane reports name, such as `sys-auth/polkit-qt`.
   - Keep `kde-plasma/kwin-6.6.6-r2` (patch 0002) until `gui-wm/qindaqt-kwin` replaces it (F5/F8).
   - Commit and push. On each machine, run `sudo git -C /var/db/repos/qindaqt pull --ff-only origin master`; `emaint sync` did not pull.
2. **Build and install:**
   - Build the binpkgs on qinda with `emerge --buildpkgonly` into the signed gpkg binhost.
   - Fast-forward the laptop's `~/git/*.git` mirrors.
   - Install on the laptop from the binhost (QindaGentoo `tools/qinda-sync packages`).
3. **Verify:** run the full suite once on the final `main` and record it here. The last full run, at `e86325ce`, passed 1207 of 1214. The known environmental or flaky failures are touch-osk ×2 and obs-bridge ×2 (qinda environment), notification-live.scale-150 (pre-existing Display1 WriterStartFailed) and the shade-visibility electron test (flaky under load).
4. **Qinda:** once the owner confirms, add the revision to `metadata/qinda-delivery` and install it on qinda.

### Open owner items outside the lanes

See `ops/team/specs/2026-09-28/owner-todo.md`:
- PipeWire root cause (1a);
- a Gabbee watchdog for silent capture (1c);
- notification-live.scale-150;
- SDDM falling back to X11 (G1);
- `metadata/qinda-delivery` after owner confirmation.

### Landed on `main` since 2026-09-28 00:00 (first-parent)

- `02838356` Merge the Plasma-free program plan (M1–M8) into main
- `32ed1f42` Add a real per-bus delay stage to the mixer (ADR-0288 addendum)
- `103a1ded` Let each audio device carry its own latency offset, on a compact Audio page
- `e86325ce` Merge VBAN network access and console snapshot fixes (lane A1)
- `5f9d1cfb` Merge tablet orientation, pen-display awareness and area mapping (lane T)
- `7f5a8f95` Merge per-display and per-desktop wallpapers (lane W)
- `7945b58b` Let applications hear a pen that enters range over a title bar
- `409d234e` Fix crashes, dead keys, noisy routes and stuck audio found in the audit
- `190e49ba` Keep one device per gesture and never leak half a touch to clients
- `562cffb6` Keep Corner Bar container title rows attached to their containers
- `8f4d26c0` Keep the replaced-owner link read free of signed size conversions
- `008d00d3` Give the pen its own chords and retire replaced settings services
- `3128f066` Aim shade scenarios at the rolled-up badge's title after ADR-0281
- `e57dcdd6` Expect the redrawn QindaQt folder body in the file-manager icon test
- `60d8a1bb` Pick a window up by a long press on its title bar
- `ad3e8931` Merge container rescue: maximize, gesture endings, Meta/pen/wheel chords, desktop places
- `7869a29d` Merge Corner Bar split-deck containers, dark twins and icon pairing
- `d4f3ab0a` Merge QindaQt icon places, file types and Qinda app marks


## September 27 — Corner shape, light palettes and complete icon choices

Desktop `0.1.0_pre20260927-r6` (source `4c704e12`), patched KWin
`6.6.6-r1`, and `qinda-icons-1.0.0_p20260927` (QindaThemes `e530b03`)
are installed on both qinda and qinda-top through overlay `c9afe6b`. Qinda
built signed packages; the laptop consumed those binaries. Each host verifies
1,643/1,643 desktop files, 647/647 compositor files and 10,302/10,302 icon-package
files. Six key installed binaries/libraries/QML artifacts match between hosts.
The running shells match the installed executable; Settings1 was reactivated
and exposes the new icon key. Physical compositor/supervisor identities remain
unchanged; the patched compositor and new decoration plugin activate at the next
normal login. No user application was forcibly closed.

Reviewed repairs include contour-aware Corner Bar shadows, caption contrast,
File Manager inherited-palette refresh, and independent icon choice with live
shell/File Manager cache invalidation. File Manager now adopts the current
palette on real application-level changes; fresh installed windows were visually
inspected in the workstation's light and laptop's dark themes. All 216 effective
caption combinations and the seven external palette packs pass contrast checks.
See [ADR-0280](wiki/adr/0280-independent-installed-icon-theme-choice.md).

Six icon families—Kith, Facet, Contour, Copperplate, Arcade and Orbit—each contain
316 canonical designs and 537 aliases, with color and symbolic variants. Coverage
includes observed desktop names on both hosts, Qinda projects, common Linux and
creative applications, folders, file formats and action/status/device icons.
Independent generation/render/install review passes; installed Qt resolves and
renders all six families in a 432-render size check on each host. Choose them in
Settings → Appearance → Themes → Icons, then Apply. Follow theme remains default.

The integrated native appearance/platform suite passes 20/20 rows. All 21 actual
installed Settings routes and the Wallpaper destination construct on both hosts;
actual installed launcher/compositor/decoration private boots pass on both. An
initial workstation boot probe pointed to a missing helper and timed out; its
private compositor was identity-fenced and stopped, the helper was supplied,
and the real probe passed. Native pointer delivery passes 3/3 with patched KWin;
the same fixture with the original exact-ABI library fails the cutout assertion.
All nine resident endpoints are present, watchdog timers active and pending
report queues empty on both machines. Strict MkDocs and link validation pass.

The screenshot-reported Settings preview repair is now installed on **both hosts**
as desktop `0.1.0_pre20260927-r7`, source `6a9ca787`, overlay `3ffb419`.
The client backdrop leaves the Corner Bar cutout transparent, the preview shares
the live contour-shadow texture, and decoration painting excludes the client
rectangle so rounded titles stop at the client seam. Independent source/archive
review, six rendered-pixel cases, four native integrated CTest rows, strict docs
and link validation pass. The installed workstation preview was visually checked.
Both hosts verify 1,643/1,643 desktop package files; six installed artifacts match.
All 21 installed Settings routes plus Wallpaper, private installed session boots,
nine resident endpoints, active watchdog timers and empty pending report queues
pass on both hosts. Reopen Settings to load r7. Existing sessions remain intact;
the earlier compositor/decoration fixes activate at the next normal login.

## September 27 — User-folder wallpaper gallery

Source `26ea670bf6892c456758c0e4845b9f86c57fb85f` integrates independently
reviewed candidate `4d229a8d` (production from `fa90f55e`). QindaGentoo
`3fc245c` pins this source as desktop `0.1.0_pre20260927-r5`; source and overlay
are pushed to qinda hubs and public remotes. Both hosts installed r5 through
Portage: workstation built the signed binary; laptop consumed it. Both verify
1,642/1,642 package files. Installed Settings executable, compiled Appearance
library and both changed QML files match byte for byte; Settings SHA256 is
`08c73bdabb947080b7210804585e247051fcf6f3eec842b58679704cf949ffdf`.
All 21 actual installed Settings routes plus the explicit Wallpaper destination
construct without QML warnings under isolated buses on both hosts. All nine
checked resident service endpoints remain present, watchdog timers active,
and report queues empty. No session or existing application was restarted.
Reopen Settings to load the updated chooser; a logout is unnecessary.

The native FileDialog accepted handler previously called `toLocalFile()` on a
QML URL, preventing selection. It now passes the QUrl to a small Appearance-owned
catalog, copies validated images without overwriting source/collisions, selects
the copied absolute path in the shared draft, and exposes **Set wallpaper**.
The gallery combines bundled choices with a configurable Pictures/Wallpapers
folder. Directory notifications and Refresh reflect external changes; the folder
preference is local, and Apply/Revert still owns the actual wallpaper setting.
See [ADR-0279](wiki/adr/0279-keep-custom-wallpapers-in-a-user-folder.md).

Verification: native Settings and all affected Appearance targets build; all
12 selected Appearance, shell preference/controller and installed Settings route
CTest rows have passing evidence. The new dialog test exercises a URL with
spaces, # and Unicode, import, custom-card reselection and rejected-image draft
preservation. Two test-only fixture corrections use the actual visual delegate
tree and a selectable malformed file (Qt refuses nonexistent dialog selections).
The final page rerun passes in 0.82 seconds. Catalog tests independently pass
5/5; 418-document validation and strict MkDocs pass. No shell/compositor product
code changes or physical session restart are part of this delivery.

## September 27 — Delivered long-session performance and recovery repair

The user reports progressively degraded dock animations (worst on the older
laptop session), visible reloads on ordinary window changes, and a broken
workstation login. Physical sessions were preserved for baseline measurements.

- Laptop: 6 seconds of metadata-only bus tracing saw 6,333 task invalidations
  and 6,308 active-identity invalidations against 25 `WindowsChanged` signals.
  A separate 10-second sample recorded 3,962.76 ms combined shell/compositor CPU,
  53,772 page faults and zero major faults, with no current memory pressure.
- Workstation: shell profiling attributed 75.89% of sampled cycles to
  `realpath`; live stacks ran through Qt canonical-file lookup and QV4 sequence
  length access. Its 5-second bus trace saw 285 task and 280 identity hints.
- Source investigation finds ownership invalidation on every panel surface
  commit and task getters rebuilding all row/icon metadata for every QML read.
  These are confirmed amplification paths, not proof of an unbounded memory leak
  or a complete explanation of the session-age curve.

Reviewed task-row candidate `7d2a1601` and compositor candidate `152ab42d`
are integrated. Manager row-cache gates pass 3/3 and integrated compositor gates pass 4/4
(including the private native repaint/authority proof). Reviewed retained-delegate
candidate `8414e435` is integrated with ADR-0278. Its five compiled test rows
pass 51 QtTest cases, including 64 delegates across 1,000 updates and successful
save continuity. The combined manager suite initially passed 84/87: the direct-file
installed consumer exposed a missing explicit QML module import, the offscreen
keyboard fixture retained focus on a hidden popup, and the native action proof
timed out once. Independently accepted repairs `e37f01f9` and `292cd361`
fix the import and restore the fixture's real closed/focus preconditions without
changing product focus behavior. The native proof passed its isolated retry
in 3.72 seconds; the staged and relocated installed consumer passed in 35.28
seconds. The four offscreen task-applet phase/arrow/keyboard/grouping rows then
passed together (4/4); all initially failing rows are resolved. The full native build
passed, as did the release contract, pinned KWin source gate, 417-document
link checker and strict MkDocs build. Production surfaces at 1080p, WUXGA
and 1440p and the session-supervisor lifecycle are among the passing rows.

Gabbee repair `141e044` passed independent review and 84 focused tests, is on
the hub's main branch, and ships as `0.1.0_p20260927` via QindaGentoo `feb1753`.
Both hosts installed the same signed package through Portage; installed module
SHA256 is `583f6723cb00838ba73163e8319320b21c98739e8a7985078a2f0d5906c1aebe`.
Both user managers reloaded the pin-free drop-ins. Workstation pending reports
fell from two to zero and reached its local maintenance inbox; laptop Clipboard
was explicitly reset/started once after the source repair and is active.

Controlled installed recovery: one power-service process kill on each host
recovered automatically with a new PID, `NRestarts` 0 -> 1, active/success state,
and a delivered `systemd automatic restart observed` maintenance incident.
Both report queues drained to zero. This verifies one representative real
crash on each host; other covered services use tested owner-loss policies,
and hangs retaining their bus name and Settings GUI processes are not covered.
Final QindaQt `0.1.0_pre20260927-r4` is installed through Portage on both
hosts, pinned to source `c25c680f0d452b4e2e06e9e8f2ab8152c21f7522` by
QindaGentoo `ad13d76b9bddc63028db0cc0d33516771827f51e`. The workstation
built the signed binary and the laptop consumed that binary. Both verify
1,642/1,642 package files; shell, supervisor, launcher and both plugin hashes
match. Both running shell executables match the installed SHA256
`f11f8ac1ed5b609584521d74092975e4bf655799640cb019f1f4319167582f7d`.
Both actual installed launchers passed private native boots (the laptop's
missing `xdpyinfo` test prerequisite was installed through Portage).
The reviewed installed-stage repair `b50a4278` contains absolute configuration
destinations with DESTDIR; its real-CMake checks and native installed discovery
pass. Seven additional ABI/Viewer gates pass. Source and overlay revisions are
preserved on qinda's hubs and published repositories; the archive review
confirmed byte-for-byte source provenance and immutable prior revisions.

The first shell-only adoption removed the signal amplification and reduced
laptop shell CPU from 45.5% to 2.2% in separate ten-second samples. Its six-second
trace fell from 6,333 task / 6,308 identity hints to 7 / 1. The workstation
still used 80.9% shell CPU despite eliminating owner-change feedback; live
profiling attributed 73.66% of samples to realpath, including a missing
Wine-fallback icon under hicolor. Reviewed repair `7f5b8431` rejects missing
candidates before canonicalizing paths, retaining fresh confinement checks for
existing files. Its 649-directory/1,000-miss benchmark reduces canonicalization
calls from 3,900,003 to 3 and elapsed time from 35.5 to 3.2 seconds. Four
integrated icon gates pass, covering missing/create/remove/escape transitions.

After final r4 shell adoption and completion of compilation, ten-second CPU
samples measured laptop shell **4.6%** / compositor **9.3%**, workstation shell
**10.9%** / compositor **27.8%** (percent of one core). Separate six-second
traces saw laptop 61 task / 1 identity / 60 window updates and workstation
62 task / 2 identity / 60 window updates. The feedback amplification remains
absent despite actual window activity. These are workload-dependent snapshots,
not a controlled FPS benchmark or a multi-day trend. The user independently
confirmed that both the laptop and workstation now feel noticeably smoother.

Final shell PIDs are laptop 2029080 and workstation 3044134. Each physical
compositor, supervisor and notification host retained its identity across both
shell reloads; all captured application identities survived the final reload
(9/9 laptop, 5/5 workstation). Final checks find all nine Settings, Voice,
Audio, Clipboard, Display, Network, Bluetooth, Power and appearance-portal bus
owners present on each machine, active watchdog timers and zero queued reports.
Three redundant workstation user-unit overrides were backed up and retired;
effective unit settings before and after are identical to the packaged policy.

**Activation and observation boundary:** installed compositor and supervisor
fixes take effect at the next normal physical login. No physical logout/login
was forced or verified; both current processes predate these repairs. Private
installed boots passed on both hosts. Multi-day performance, real physical
login/logout qualification and hangs retaining a bus name remain unproven.
The previous repair session's claim that shell CPU alone proved a supervisor
problem is superseded by the measured icon-lookup diagnosis above.

After these measurements, 18 laptop KDE portal processes from ended private
website captures were terminated using boot/PID/start/executable/dead-bus
fences. All three host portal PIDs were preserved. Their measured PSS was
25 MiB plus 101 MiB swapped; summed RSS overcounted shared pages and is not
proof of the reported slowdown. The separate dirty website lane owns the
remaining capture-child lifecycle gap; its files were preserved. See the
[orphan audit](../ops/team/messages/20260927T112600-shell-performance-orphan-audit.md).

## September 27 — Physical-session repair and FormRow live-loop fix

The qinda physical session exposed a shared `FormRow` polish loop: its
one/two-column breakpoint read the row's own layout-dependent width, alternating
between 358×49 and 492×89, consuming one CPU core and preventing Settings from
answering compositor pings. Live Qt layout logging and debugger stacks pinned
the loop to `FormRow`'s `contentItem`. Integrated commit `e39909ba` derives the
breakpoint from the stable visual container, adds an explicit mismatched-width
regression row, and updates the Controls contract. Focused Controls behavior is
1/1 and `tools/validate-docs` validates 416 documents/navigation; MkDocs was not
installed on the host.

The same repair session installed QindaQt `0.1.0_pre20260927` at source
`90e6b331`, QindaTK r12, and Gabbee `0.1.0_p20260926`; restarted every resident
QindaQt service, reactivated Settings1/Voice1, reloaded the QindaQt decoration
through Breeze, and restarted the shell under its supervisor. This restored the
saved wallpaper/applets and loaded the duplicate-button fix. Overlay commit
`07bf266` packages Gabbee's bounded watchdog system-wide instead of leaving it
as laptop-only user configuration. QindaQt `0.1.0_pre20260927-r1` and Gabbee
`0.1.0_p20260926` are installed on both hosts from the same signed binaries;
both report 1,641/1,641 and 271/271 good files, and their key executable/plugin
hashes match. A fresh Voice Settings process emitted no layout warning and used
1.78 CPU seconds over its first 12 wall seconds, then only 0.09 additional CPU
seconds over the next ten. This physical session's pre-repair supervisor still
owns the process graph and a replacement shell continues resolving paths in a
tight loop; a logout/login is required to start the corrected supervisor.

## September 26 — Private session isolation and live dictation recovery

Candidate `58d1e338` was independently accepted by reviewer `223e926f` and
integrated as `8bcfa9fa`, `c63db7a0`, and review record `768bbb01`. The candidate
was based on unrelated website work; only the reviewed isolation changes were
cherry-picked onto main. Production session and focused test sources match the
accepted candidate byte for byte. ADR-0276 and the session/harness wiki changes
are included. Manager rerun: rebuilt the supervisor and three focused test
executables on the integrated tree; all 3/3 CTest gates pass. Strict MkDocs,
415-document/navigation validation, and diff whitespace checks pass.

The staged executable was installed atomically on qinda-top with its installed
RUNPATH preserved, rollback binary retained, and its commit/hash receipt under
`/var/lib/qindaqt/recovery`. The current physical KWin and supervisor were left
running; isolation applies to future supervisor startups. Dictation's Voice1
state is enabled/idle/ok and its hotkey portal is connected. A post-repair
successful utterance delivery was observed through metadata without reading
transcript content. Gabbee watchdog commit `794ed46` is already on qinda and
installed. Existing incident reports remain available to maintainers on qinda.

## September 24 — code-first round (W7, W9–W20) integration

Main carries the code-first round branch `round/code-first-20260924`: W7 desktop menu (ADR-0260), W9
Applications place (ADR-0262), W17 Mac-style default layout (ADR-0263), W18 gear icon and Nest mark, W19
window button styles (ADR-0264), W13 dock drag, groups, pinning and Trash (ADR-0265), W14 edit mode
(ADR-0266), W15 layout presets (ADR-0267), W20 familiar desktop experiences (ADR-0268), W10 right-click set,
Open With and archives (ADR-0269), W11 views on QindaTK (ADR-0270), W11s Finder/Explorer/Commander styles
(ADR-0271), W16 Quick Look, type-to-select and Recents (ADR-0272), W12 FileManager1 and Keep in Dock
(ADR-0273). The first full run found defects the code-first process had hidden; the repairs are
`c62e3f0c`, `85df6cca`, `140344fe`, `87112de3` (edit-mode drag handle swallowed applet clicks, Explorer tree
lost keyboard focus, dock focus through rebuilds and stack close, staged tests and fixtures pinned to their
profile after the W17 default change). Gates on the round tree: full build; full ctest 1120/1155, and every
remaining row is the main baseline (design-tokens consumer, installed-plugin discovery, touch OSK gtk-entry
x2, OBS bridge x2), the known privileged-autostart notification-live x6, a Wayland socket path over 108
bytes in the deep merge worktree (kwin-shell-window-actions), or load (rerun green: desktop.virtual
package contract and dependents, audio/bluetooth installed packages, runtime closure, secret service,
electron shade, WirePlumber runtime). File Manager 77/77 three times at -j12. Caveat:
`qindaqt.file-manager-mutation-ui-actions-offscreen` segfaulted twice under full-suite load and did not
reproduce in eight focused runs. mkdocs strict and validate-docs pass. Next: desktop package
0.1.0_pre20260924-r3 (adds `kde-frameworks/karchive:6`), installed on qinda-top through Portage.

## September 24 — W1, W2/W3, W4, W5, W8 integration batch

Main carries W1 (`11ecca24` + reviews `32deef08`), W8 (`212af0a8`), W2/W3 (`20c278d5`), W4
(`4e3cf916`), W5 (`e4505fd5`) and a test-only wait fix for the screen saver preview failure cases. Only the
ADR index and `mkdocs.yml` conflicted (resolved in number order: 0257, 0258, 0259, 0261). Gates: full
build, Settings 136/136, desktop surface 12/12, applet/network-applet 16/16, network 44/44, validate-docs;
shell 199/205 with the known privileged-autostart staging limitation and skipped virtual-desktop rows.
Next: desktop package 0.1.0_pre20260924-r2 requiring `>=dev-libs/qindatk-0.1.0-r5`, installed on
qinda-top through Portage, then live checks.

## September 24 — W6 screen saver preview integration

Integrated `1f26b4da` (candidate `08a2b990`, accepted by luna-review-w6 on
recheck) plus review records `aaa2c7ef`, on top of the W0 integration. The
integrated tree builds in full; Settings (133/133), screensaver (6/6) and
secret-agent (9/9) selections and validate-docs pass. Next: desktop package
0.1.0_pre20260924-r1 (W0 + W6) on qinda-top through Portage, then a live
Preview check (each saver and Blank; no lock screen; auto-lock still works
afterwards).

## September 24 — W0 Wi-Fi secret agent integration

Integrated `f02c5a0b` (candidate `35af19a6`, accepted by luna-review-w0 on the
second recheck) plus the review records in `c04baab9`. The integrated tree
builds in full, and the secret-agent (9/9) and network plus Settings Network
(39/39) CTest selections pass, as does validate-docs. The manager ruled that
the shared-storage write-through wipe is the pre-existing, intended scrubbing
contract; the candidate documents it and proves every admission wipe site
touches only freshly decoded locals. Next: a desktop package pinned to this
integration, installed on qinda-top through Portage, then a live secured-join
check.

## September 23 — qinda-top r4 Settings checkpoint

QindaQt source `d492ee808a5b5b2ea565f1a77966d7867d34770b` and QindaGentoo
recipe `b0120a7dbd62976f4b198a7572b2f52f15d67c6b` produced the signed
`gui-wm/qindaqt-desktop-0.1.0_pre20260923-r4` package. The native
`--buildpkgonly` build and binary-only Portage upgrade passed; `qcheck` reports
1,624/1,624 installed files good. The r3 binary remains available for rollback.
The package contains Settings, Audio1, session, shell, Viewer, File Manager,
Editor, KWin compositor/KDecoration plugins, and the OBS autostart entry.

The integrated full build, 10/10 session-supervisor rows, 3/3 static KWin
contract rows, source release contract, nested compositor-plugin boot, strict
MkDocs and the 388-document link/navigation validator pass. The 138-row
Settings run passed 137/138 at four-way parallelism; its installed Customize
route timed out constructing Notifications, then passed 1/1 alone. The
installed-plugin discovery test cannot stage the pre-existing absolute
`/etc/xdg/autostart/qindaqt-obs-login.desktop` destination without privilege;
Portage staged that file under its image and the installed package contains it.
This test limitation remains open. After the package merge, Audio1 and
Settings1 were restarted or reactivated and answered D-Bus; Settings1 exposes
the new per-app notification key. The graphical session was not logged out.
A fresh-login Audio and other Settings page check remains open.

## September 23 — Settings repair integration on qinda

Per-app notification mute and sound policy is integrated from independently
accepted `8f0ca030` and narrow unavailable-model repair `341060fb`. The
initial candidate retired an Applied save on below-floor readback and skipped
virtualized app rows with Backtab; the descendant waits for exact revision
readback or bounded uncertainty and traverses a 30-app list. A first merged
broad Settings run passed 135/138; three navigation/lifecycle rows aborted on
an undefined-to-Boolean QML warning when the policy model was absent. The
same worker repaired all three bindings and a separate reviewer accepted the
exact repair after 10/10 focused rows and the 30-app probe passed. The broad
suite was not repeated for this narrow fix at the user's trial-release
priority. This source is included in qinda-top r4; live notification and
speaker behavior have not yet been checked after login.

The independently reviewed install checkpoint helper is integrated at
`8ed0e55c`. Its focused Python tests pass 32/32, strict MkDocs and the
386-document validator pass, and the existing generated CMake install tree
passes the 340-script/1,549-rule destination audit. No CMake stage or live
service/package operation has run through this helper. The qinda-top r4
Portage transaction is recorded above and includes notification policy.

The qinda source branch integrates Default Applications (`e02cd663`), Input
(`5bb5fb73`, `0c41a5e3`), Touch (`e3602974`), Notifications (`3785d58f`), first-day-of-week (`2b885b6c`), Appearance monospace (`fdbc50f4`), Voice (`6a2d9e2d`, `58ca80c7`), Startup
(`1d5de5e3`, `79a037c8`), audio wheel controls (`35392d6b`,
`40768275`, `8f384cb4`), Streaming (`351a497f`), manual LAN/tabbed audio (`c99ef063` plus reviewed tab-aware wheel
test `4abb0306`), and per-application audio routing (`5c8aae4b`).
Every slice had an independent exact-commit review. Initial Input, Voice,
Startup and Streaming candidates, two wheel candidates, two Touch
candidates, and the first monospace candidate were rejected and repaired
before acceptance. Their source is now installed in qinda-top r4; live
page and hardware behavior still require a fresh-session check.

The combined Settings build and 122/122 Settings rows passed after Default
Applications. Input then passed a combined build and 14/14 Input/route rows.
Touch passed independent exact-commit review including immediate owner
replacement and post-Applied final-slider probes. Its merged-source build,
17/17 affected client/Input rows and broad Settings 126/126 rows pass.
Idle Display now separates runtime fallback from confirmed Settings1 policy,
fences Applied readback by owner and revision, and keeps refusal/conflict/
uncertainty visible without replay. Independent exact review accepted real
mouse and keyboard refusal probes. The merged Power set passes 10/10 and broad
Settings 131/131; physical blanking remains to qualify.
Screen saver Settings now separates runtime fallback from confirmed policy
and reports admission, refusal, conflict, and uncertainty on its own saver
and delay controls. The first candidate stalled after a stale post-Applied
readback; the same independent reviewer accepted its bounded refetch/deadline
repair using the original no-manual-refresh reproduction. Merged affected
rows pass 8/8 and broad Settings 131/131; live activation remains to qualify.
Notifications now withdraw DND and schedule editability while a same-owner
Settings1 read occupies the client, restore confirmed Switch values after
interaction, and retain the initiating refusal through unchanged readback.
An actual-page false-On candidate was rejected and repaired; the same
reviewer accepted the exact descendant with that probe. Two independently
reviewed fixture-only descendants (c91209e4, 865fb40d) supply the complete
Customize schedule model; merged lifecycle 1/1, broad Settings 131/131, and
strict documentation/381 pass.
The Settings Center now requires a Loader witness for all 21 registry
routes, accepting a constructed page or explicit unavailable diagnostic and
rejecting silent fallthrough, missing witnesses, and QML warnings under
poisoned-bus and relocated-install probes. The independent reviewer accepted
the exact docs-repaired candidate; merged focused 11/11 and broad Settings
133/133 pass. This is construction coverage, not live hardware qualification.
Network radio Settings now keys switch state and outcome text to Network1
admission and observed owner/revision. A first candidate gave a false "Wi-Fi
is off" success after an external On and owner replacement; independent
review rejected it, then accepted exact repaired `05612ac3` with the stale
banner regression and ADR-0055 supersession pointer. On the staged integrated
tree, combined build, focused Network/navigation 9/9, and strict docs/383
pass. Broad Settings passed 132/133 under parallel load; its one 12-second
route-construction timeout passed alone on rerun (1/1, 35.69 seconds).
No live radio operation or install
has occurred during phone tethering.
The Settings completeness/catalog documentation now matches the 21-route
registry and all 85 Settings1 keys from exact independently accepted
`f1b81087`. Historical route-order claims in five primary pages were corrected.
The classifications identify remaining editor/backend gaps without claiming
hardware completion. Strict docs and repository link validation pass on the
integrated tree, most recently 384 pages after guided Audio and panel timing.
The Date & Time Week Start control now reads confirmed Settings1 state
through a shared exact write-admission preview and retains refusal/conflict/
uncertainty. Independent exact-commit review exercised the actual QML picker
under a refused keyboard write; it returned to the confirmed value. Retry
refreshes without replay. The merged build, focused 5/5 client/DateTime
rows and broad Settings 127/127 rows pass.
The Appearance monospace picker now validates the installed fixed-width
family separately from the UI family; its rejected first candidate omitted
the shipped Noto Sans Mono on qinda Qt 6.11. Independent review accepted the
resolved-family glyph fallback and missing-family behavior. The merged
Settings build, 11/11 Appearance/font-consumer rows and broad Settings
126/126 rows pass.
Voice passed the combined shell, Settings and console build, 9/9 focused,
route and private-bus interop rows, and the broader Settings suite (123/123).
Startup passed the combined Settings/session build, 9/9 core
Startup/route/supervisor rows and 6/6 navigation/private-wrapper rows. Audio
wheel passed the combined Settings/shell build and 16/16 Audio
Settings/applet rows, including its installed-package check. Streaming
passes a combined production Settings/shell/helper build, 13/13 affected
Settings, OBS, SettingsClient and session-autostart rows, and a staged
`StreamingRuntime` install containing `qindaqt-obs-login` and its single
QindaQt-only system XDG entry. Strict MkDocs and the repository link
validator pass for this integrated tree (378 pages after Streaming). Manual
LAN audio passes a combined Settings/shell and affected service build, 36/36
Audio/Settings rows, the installed audio applet package and installed
Settings-route rows (2/2), and strict docs/link validation (380 pages).
Guided two-computer stereo setup is merged from exact independently accepted
Audio product `3724bb7e` and narrow navigation-test link repair `a7e203aa`.
A versioned code carries a saved outgoing stream's name, port and selected
local IPv4 source. The receiver explicitly chooses a physical speaker and
acknowledges the trusted-LAN warning; Save requests a disabled incoming
stream, and Enable remains an explicit Audio1 action. The same reviewer
rejected compact overflow, implicit first-speaker selection and stale codes
after sender/owner change before accepting real-model and actual-page probes.
Integrated Audio/VBAN/navigation gates pass 17/17 and broad Settings 135/135;
strict docs validate 384 pages. qinda-top still runs Audio1 schema 11, so this
schema-12 source is not live. No physical speaker playback or synchronized surround is
claimed.
Panel auto-hide reveal and hide delays are now editable in Customize Settings
through the existing shell visibility policy. The first candidate committed
a held arrow key on an auto-repeat release; independent review rejected it,
and accepted exact repaired `6476e40d` after the held-key probe passed.
The candidate's affected suite passed 20/20. On the integrated tree, the
combined build, 23/23 focused rows (after rebuilding a stale pointer test
executable), broad Settings 136/136, strict MkDocs and 384-document link
validation pass. No live panel timing has been changed on qinda-top.

Windows Settings now separates the Settings1-confirmed saved preference from
the session's KWin apply status. The session-owned WindowManagement1 service
reports Applied only after kwinrc write/readback, exact KWin-owner reconfigure,
and a matching second readback; failure, owner loss and retry are visible.
Independent review rejected a direct apply-service A-to-B replacement that
briefly retained the old Applied status, then accepted exact repaired
`5290e12d` with immediate revocation and delayed-reply regression. The
integrated build and 9/9 focused Windows/private-bus/nested/installed-route
rows pass. Broad Settings passed 136/137 under parallel load; the global
installed-route wrapper timed out during Notifications construction, then
passed alone 1/1 (27.86 seconds). Live qinda-top effects remain unqualified.

Per-application stream moves now use the live Audio1 MoveStream authority
from the Devices tab. A rejected first candidate let one confirmed stream
erase a sibling failed move; the same reviewer accepted the per-stream repair
after reproducing both two-move permutations. The merged build, 9/9
focused Audio Settings rows and broad Settings 129/129 pass.
Private qinda/qinda-top runtimes carried nonzero stereo PCM both ways; the
selected-route graph and stale-evidence regression pass. No live physical
speaker playback, peer authentication, encryption, discovery, pairing or
synchronized surround is claimed.

Remaining live qualifications are physical touch input and KWin hotplug, file-open/watcher
timing, microphone and nested-shell Voice, a disposable nested once-per-login
and logout Startup run, real-device wheel use, real OBS login/reconnect,
and physical LAN-audio speaker playback. Synchronized multichannel playback needs later latency
and channel-mapping proof. See the
[task list](TASK_LIST.md) and `ops/team/queues/first-party.md` for current
status.

## September 21 — voice input reviewed in source, not yet installed

The voice slice is complete in source and unbuilt on either host. Nothing in
this section is installed, and no desktop has been restarted.

**Reviewed source.** `QindaQt::VoiceProtocol`, `QindaQt::VoiceClient`, the
Voice panel applet and its shell composition, the Settings Voice route, and
`qindaqt-voice`. `data/applets/voice.json`, the `voice.read`/`voice.control`
policy grants, the stock profile placement, two `services.*` schema keys, and
six microphone icons. [ADR-0233](wiki/adr/0233-own-voice-input-as-a-contract-not-an-implementation.md)
and four wiki pages; the documentation validator covers 342 pages.

**Verified runtime behaviour.** Strict Debug build of the whole tree on
qinda-top. `qindaqt.voice-protocol`, `qindaqt.voice-client`,
`qindaqt.voice-applet` and `session.sessionenvironment` pass. `qindaqt-voice` starts offscreen with no
provider present, loads its QindaTK QML without error, and reports the absence
rather than hanging.

Cross-implementation evidence: Gabbee's real provider was published on a
private session bus and queried by an independent client. Introspection
reports `a{sv}` on every member of `org.qindaqt.Voice1`; `GetSnapshot`
returned a payload that passes QindaQt's validation unchanged (that exact
payload is now a fixture in `qindaqt.voice-protocol`); and `StartDictation`
against a live recording was refused with `already-capturing`. That run found
two real defects, both fixed and covered by rows: a `pyqtSignal(object)` on
the exported provider class was being offered on the bus and rejected by Qt on
every registration, and `VoiceClient` stayed in `Starting` indefinitely when
no provider was installed, because an empty owner was collapsed as
"unchanged". `QtVoiceTransport` now reports an empty owner when D-Bus
activation is refused.

**The one session-wide change, and why it needs a live check first.**
`SessionEnvironment` now points `QT_IM_MODULE`, `GTK_IM_MODULE` and
`XMODIFIERS` at IBus when an `ibus-daemon` is installed and the user has set
none of the three. That is what gives a Qt or GTK application an input-method
context, and without it voice input's primary delivery route cannot reach any
window — it is the difference between "works anywhere a keyboard works" and
"works where an accessibility node happens to exist". It is also the only
change here that affects text input for the whole session rather than only
voice, and two offscreen rows are the limit of what can be proven without a
seat: that the variables are offered exactly when `ibus-daemon` exists, and
that one user-set variable suppresses all three. Type into a terminal, a
browser and a Qt application in a real session before this revision is
installed anywhere.

**Not verified.** No microphone, no speech provider, no transcription, and no
text insertion into a real window. The panel applet has not been rendered in a
live session, and the Settings Voice route has not been opened in one.

**Run on qinda, and it found a real defect.** `session.voice-interop` now
passes there against Gabbee `122e7b9` on a private bus: 31 checks, every one
green, driven by the production `VoiceClient`. Getting there cost two fixes,
both in QindaQt's own code:

1. *The probe killed its own provider.* The publisher ended on stdin EOF, and
   under CTest stdin is already closed, so it released the bus name before the
   client connected. The run failed as `service-unavailable` against a
   provider that had published correctly. The publisher now holds the name
   until the driver kills it, with a timer only so an orphan cannot outlive
   the run.
2. *A mistyped array was a memory bomb.* PyQt6 marshals a Python list of `str`
   as `av`, not `as`. `readStringList` hand-walked the array expecting string
   elements; `QDBusArgument` does not advance when the element is not the type
   being extracted, so the loop never ended. Against the real provider the
   client allocated 26GB and was killed by the kernel before printing a single
   check. The decoder now dispatches on the element signature, lets Qt walk
   the array, accepts both `as` and `av` with per-element strictness, and
   bounds the array before anything is built from it.

The second one matters beyond the probe: the applet runs in the shell process,
and the provider is replaceable by design, so any provider holding that bus
name could have taken the shell down. Three rows in `qindaqt.voice-protocol`
pin the decode and the bound; the spin itself can only be reproduced over a
real bus, which is what `session.voice-interop` is for.

The same unbounded `while (!argument.atEnd())` shape exists in other services
that were not touched here — `audio_dbus.cpp`, `bluetooth_dbus.cpp`,
`qt_shortcut_port.cpp`, `polkit_authority_probe.cpp` and
`upstream_dbus_util.cpp` among them. Those talk to system services rather than
to a replaceable third-party provider, so the exposure is different, but
`bluez_transport.cpp` and `logind_backlight_writer.cpp` already bound their
loops and are the idiom the rest should follow. Left for their owners.

**Provider side.** Gabbee `5cbc0b4a07effa9689bbf032da5f1125bc8d4c26` on `main`,
pushed to `qinda:~/git/gabbee.git` and to `github.com/Es00bac/gabbee`. The
first of its three commits also lands the whole previously uncommitted
realtime stack; the suite is 221/221.
`app-accessibility/gabbee-0.1.0_p20260921` pins it.

**Suite state.** 1000 rows, 514s wall at `-j4`. Every row this change adds or
touches passes. The closing run's failures break down as follows.

*Caused here, and fixed:* `compositor.kwin-plugin-dependency-contract`
configures the tree with the shell switched off, and the new
`tests/shell/voice_applet` row was registered outside `QINDAQT_BUILD_SHELL`,
so that configure could not resolve `QindaQt::ShellVoiceAppletRuntime`. The row
now sits inside the guard with the other applet rows.

*Repaired because it blocked verifying this change.*
`desktop.virtual.stage-closure` was already red on `QindaQt.SettingsApp.
StreamingBackend has no qmldir`: StreamingBackend is the fourth static backend
module with no install rule, and the exemption list that already names
PowerBackend, ColorBackend and InputBackend had missed it.

The row now also takes `AddedRouteComponents.qml` as an input. Main.qml
instantiates that file but does not import the route modules, so every route
appended after the original ten — Date & time, Default applications, About this
computer, Startup applications, Screen saver, Login screen and Voice — was
staged unchecked. With it checked, the row immediately found that **Screen
saver, Login screen and Voice are absent from
`tests/session/DesktopSessionRouteStaging.cmake`**, the list that stages route
modules into the private `DesktopVirtual` component. That file's own note says
what a missing entry costs: the staged Settings Center cannot load the module,
the nested desktop rows time out, and this row reports the module as having no
qmldir. Two of the three omissions predate this change and were latent on
`main`; all three are now listed. `QindaQt.Shell.VoiceApplet` is likewise added
to `tests/session/DesktopVirtualAppletModules.cmake`, the equivalent list for
shell applet modules.

The row is still red, and deliberately left there. Each repair uncovers the
next module the closure had never reached: it now stops at
`QindaQt.Shell.ClipboardApplet`, and `QindaQt.Shell.GatherOverview` is also
absent from the applet staging list. Neither is voice's, both predate this
change, and both belong to the lanes that own those applets. What this change
owes the row — the StreamingBackend exemption, the three route modules and the
Voice applet module — is done; chasing the rest would be editing another
lane's pending work.

*Load-dependent, not defects:* `qindaqt.settings-customize-installed-route` and
`qindaqt.settings-app-route-construction` time out under `-j4` and pass in
isolation at ~40s each.

*Pre-existing and untouched:* `qindaqt.file-manager-viewport` and
`qindaqt.file-manager-browsing-ui` fail in `test_bookmarkOverflow` with "Cannot
read property 'visible' of null" — File Manager, another lane's ownership.
`qindaqt.secret-service-provider` and `-wrong-password` need a real Secret
Service on the session bus. The fourteen `controls-visual-125/150` rows compare
against baselines at fractional scaling; nothing under `src/controls` or
`tests/controls` was touched here.

**Next boundary.** Build and install the desktop revision and the provider on
qinda, then qualify the applet, the route and the console in a live session
with a real microphone.

## September 20 — panel popups, start panel, terminal, layouts and applets

Integration boundary: main `4fd1372e897ae34d33f11155d4a30a1d7ef3526f`, packaged
as `gui-wm/qindaqt-desktop-0.1.0_pre20260920` pinning that exact commit.

Exact commits:

| Commit | Outcome | ADR |
| --- | --- | --- |
| `9d199663` | One owner for panel popup placement | 0221 |
| `8cc89b85` | The start panel builds only the rows it can show | — |
| `2f266c1a` | QQ_Term is the desktop terminal; `qindaqt-terminal` removed | 0222 |
| `3c79dd56` | Two pre-existing System Monitor `-Werror` breaks fixed | — |
| `f75dddd7` | Nine stock layouts, one per distinct feel | 0223 |
| `72372645` | The three missing applets and the start-menu variants | 0224 |
| `4fd1372e` | Gate and record follow-through for the two removals | — |

Cross-repository: `QindaQt_Apps` `b6df3d2` (the `qqterm -e PROGRAM ARG...`
form) and `a543a31` (its packaging); `QindaGentoo` `64c84a8`
(`gui-apps/qqterm-0.1.0_p20260920`) and `a390fe4` (this desktop revision).
All three repositories are pushed to their bare hubs and to GitHub.

### Cross-repository contract

The terminal is no longer built here, so six values are now a contract with
`QindaQt_Apps`: the executable `qqterm`, the desktop entry
`org.qindaqt.QQTerm.desktop`, `StartupWMClass=qqterm`, the icon name `qqterm`,
the single-instance bus name `org.qindaqt.QQTerm`, and the
`qqterm -e PROGRAM [ARG...]` form the launch policy appends to. Changing any
of them on either side is a breaking change. `gui-apps/qqterm` is a **PDEPEND**
of the desktop package, not an RDEPEND: qqterm build-depends on this package's
installed libraries, so an RDEPEND would be a cycle.

### Verified gates

- Full build clean under the strict warning set, on the complete tree.
- 193 focused rows green: profiles, applets, task list, start menu, panel QML,
  global menu, launcher, controls, desktop controls, session defaults.
- Broad safe suite over 976 rows.
- `mkdocs build --strict` and the repository link checker pass; 345 documents.
- Portage resolves `=gui-wm/qindaqt-desktop-0.1.0_pre20260920` and
  `=gui-apps/qqterm-0.1.0_p20260920` with no dependency cycle.

### Measured, not asserted

- Start panel program rows instantiated on open: **336 of 336 before, 16 of
  336 after**, over a 364 px viewport. The regression row fails above 120 rows
  and below 8, so neither eager instantiation nor an empty list can pass it.

### Pre-existing failures, reproduced on the base commit

- `qindaqt.file-manager-mutation-ui-actions-offscreen` ("sort changed selected
  identities") fails identically at base `d2c78564` in a fresh worktree. No
  file under `src/apps/file_manager`, `tests/apps/file_manager` or
  `src/application_catalog` changed in this wave.
- `desktop.virtual.stage-closure` — `QindaQt.SettingsApp.StreamingBackend` has
  no `qmldir`; belongs to the audio/OBS lane.
- `shell.notification-live.{scale-125,scale-150,race-10x}` exercise the
  **installed** r9 package in a nested session and fail on a sandbox without
  PipeWire/RTKit and without a cursor theme.

### Bounded caveats

- The gather overview requested during this wave is **not** delivered. KWin's
  top-left hot corner is released for it and the session default is seeded
  missing-only, but the surface needs live window previews and the compositor
  texture readback for those is recorded as not yet implemented in
  [ADR-0119](wiki/adr/0119-authenticated-window-preview-channel.md) — the same
  blocker as dock hover thumbnails.
- `docs/wiki/handbook/catalog/assets.md` still records eleven profiles and
  older applet counts; it is an explicit snapshot at a named commit.
- `tools/check-source-shape` was not re-verified on the final tree (it exceeded
  a 300-second budget here). This wave removes about 15k lines and adds no file
  near the decomposition threshold.

## September 19 — shell owner-loss heap corruption repaired without ending the session

Main repair `999d5d65cf6776ef43568a4180b5260c5f78208a` is integrated. Exact
installed source `db088c55f02042f5a007bccde48a9c8beb579375` cherry-picks the
same patch onto r8 base `c99d39c4`; independent review verified patch and
whole-menu-tree equivalence. qinda now has
`gui-wm/qindaqt-desktop-0.1.0_pre20260919-r9` through Portage. qinda-top was
not modified. This bounded deployment preserves the installed runtime ABI;
newer unrelated main-branch application changes are outside the r9 archive.

Saved shell SIGABRT cores and the allocator's unaligned-tcache error led to
`AppMenuRegistrarObject::WindowUnregistered`. `retireOwner` passed a hash-owned
registration by reference into `eraseRegistration`, which removed that entry
before reading its owner for cleanup and signals. The regression reproduced
a heap-use-after-free write to the QString reference count under AddressSanitizer
(exit 134). The erase boundary now owns a value through cleanup and synchronous
signal delivery; generation fencing, ownership and D-Bus signatures are unchanged.

Verified gates:

- Thirteen focused menu CTest rows pass with AddressSanitizer, including
  registrar, owner loss, full capacity, dbusmenu and transport churn. Two
  registrar rows also pass after rebuilding against the integrated tree.
- The signed 36,853,760-byte package image signature verifies. Portage inherited
  configured `MAKEOPTS=-j24 -l24`; buildpkgonly and binary-only merge exit 0.
  Its source pin was read back from the installed VDB; package integrity
  verifies 1,522 of 1,522 installed files.
- The exact packaged shell passes isolated production-surface tests at
  1920x1080, 1920x1200 and 2560x1440 before installation.
- Shell PID 2942135 alone received SIGTERM. Supervisor PID 1930636 replaced it
  with verified r9 shell PID 3007976; KWin PID 1930560 and all 20 tracked
  application/session process identities survived. No logout or application
  restart was used.
- After registrar readiness, 64 disposable private D-Bus peers registered and
  retired 256 unmapped menu records against the live shell. Every record was
  removed and the registrar/shell identity stayed constant. No shell coredump
  appeared during the live qualification window.

The executable SHA256 is
`77e99535ba1a6ed002303b1f3a5b35cc2fefa21ae2c81877fca8542f8209836c`;
package SHA256 is
`9fb13cd44b66322407ce92f2d228f665bbbcabc2d83e6b0face35fe6c4410dc8`.
Detailed local evidence is in the ignored `.cache/shell-crash-20260920/`;
cores and session output are not published. Source-shape still reports the
17 previously recorded errors, with no finding in the changed registrar paths.
Package QA reports systemd dependency restrictions on non-systemd/musl profiles;
the actual host's one-package dependency plan succeeds. These do not qualify
other crash causes or future compositor changes.

## September 19 — keyboard and file-browsing audit verified in the build tree

Source candidate `cbed67b0` is integrated and independently source-reviewed.
Launcher search Enter activates immediately, accepted launches dismiss the
popup, and keyboard focus stays in view. Command search skips disabled rows.
File Manager restores location focus after network listings, cancels stale
recursive filtering, preserves additive selection and distinct hard-link
paths, leaves special routes on folder navigation, and disables folder actions
while those routes hide their selection. Remote New Folder follows controller
availability; removing the final bookmark collapses the sidebar's empty list.

The shell, File Manager and affected existing test targets compile with the
actual configured `MAKEOPTS` (`-j24 -l24`). All product edits preceded the first
compilation; focused verification then required a filter construction-order
guard and the one-line empty-bookmark repair. Twelve distinct focused CTest
rows are green across the initial run and affected reruns: launcher offscreen
and panel dispatcher, command-menu offscreen, and nine File Manager rows.
Browsing UI covers compact/light, desktop/dark and 1080p/dark sizes. The wiki
link checker and strict MkDocs build pass. The source-shape gate retains 17
pre-existing failing path/rule pairs, verified against exact base `c85ec2b7`.

This evidence covers the build tree and isolated fixtures. Package installation
and live-session adoption are separate. The requested Desktop bug ledger also
records pre-existing local/network history routing, rejected remote-location
admission reporting, and synchronous filesystem/search cancellation findings.
## September 19 — overflow, Audio/OBS and matching login themes installed

Both qinda and qinda-top have desktop
`0.1.0_pre20260919-r8`, exact product source
`c99d39c4f8397f23e484b03cd7af290e01f03a4f`, and QindaTK `0.1.0-r2`, source
`d59b080c5b47fbfe35d3984f13be40bf81a0144a`, installed through Portage.
The installed VDB pins match on both hosts. Package integrity is clean on
each: desktop 1522/1522 files and toolkit 114/114. qinda-top received qinda's
signed binary packages with signature verification retained. Configured build
limits were preserved: qinda `-j24 -l24`; qinda-top `-j16 -l16`. No limit was
reduced or overridden.

The [source diagnostics](diagnostics/2026-09-19-ui-overflow.md) were written
before implementation. Long global menus now keep their native popup within
the output and accept wheel scrolling; folded top-level menus are reachable
through the overflow button. Settings and File Manager scroll their complete
left navigation columns. The same audit repaired tray and toolkit menus,
toolkit dialog bodies, compact Settings navigation, Welcome navigation,
Customize's nested scroller, File Manager preferences, and its
Network-to-Applications route switch. These are bounded presentation repairs.

The separately assigned Astra Max worker's reviewed audio/OBS candidate
`3d44d74e` is included. Console faders retain their gesture across snapshots,
console operation failures reach feedback, virtual-bus modules use the
existing exact-pointer lifetime bookkeeping, and OBS controls retain the
server's state while commands are pending. Authentication rejection,
paused recording and reconnecting streams are distinguished. The OBS chip
shows its state and opens Streaming settings; its long popup scrolls.
Transient Audio1 loss silences managed capture children while preserving
OBS source identities, scenes and filters.

All product changes were completed before the first build. The post-build
warning-fatal menu check exposed a `MenuItem.menu` name collision during
submenu construction. That finding was documented, the root id was renamed
unambiguously, reviewed, and the final correction built as r8. Acceptance
keeps `QT_FATAL_WARNINGS=1`; warnings were not suppressed to obtain a pass.

Final bounded verification:

- Installed-QML global-menu popup placement/wheel: 15/15; overflow: 14/14.
- Settings navigation layout/interaction and File Manager browsing: 3/3
  existing CTest rows.
- Installed toolkit Menu/Dialog checks: 4/4 including fixture setup/cleanup.
- Audio/OBS: all eight assigned existing rows passed. Seven passed together;
  libobs required access to the actual graphical Xwayland display and then
  passed its single-row retry. No source change was required for that display
  prerequisite. See the worker's final results record under
  `ops/team/messages/20260919T182712Z-astra-audio-obs-final-results.md`.
- Documentation link/navigation validation: 337 Markdown documents; strict
  MkDocs build passed. An out-of-site diagnostic link was corrected before
  the successful strict build.

The shell and Audio1 service were restarted on both hosts, and Settings and
File Manager reopened against the new installed executables. Each existing
saved top bar now has OBS beside Audio; its previous profile is backed up as
`qindaqt.json.before-obs-20260919`. OBS was opened on both hosts and loads the
desktop-owned `obs-qindaqt.so`. Authenticated, read-only live requests report
bridge version 1, Audio1 `ready`, eight buses and eight strips on each machine.
The running shell on each maintains its loopback OBS connection. Neither
recording nor streaming was active; neither was started by this work.

The laptop's existing webcam source incorrectly selected the virtual-camera
output at `/dev/video0`. Its scene collection was backed up and only the
source's device selection changed through OBS's API and persisted in the saved
collection to the integrated camera's stable udev capture path. OBS now
initializes that source at 1280×720, MJPG,
30 fps. One initial frame timeout was logged; upstream's capture loop continues
after it, and no repeated timeout was observed. Image quality and physical
audio hardware are not certified by these checks.

Both hosts now group the existing ecosystem checkouts through `~/QindaQt`
links, including `SDDM-Themes`. Physical repository locations, active
worktrees and build caches remain valid. qinda's newer Office source and the
laptop's uncommitted player edits were preserved. Clean committed desktop,
toolkit and overlay sources are exchanged through the existing qinda Git hub.

All nine installed SDDM theme directories from qinda are present on qinda-top;
129 files match exactly. Both hosts select `qinda-reclaimed` in
`zz-qindaqt-theme.conf`. The laptop's previous assets/configuration are backed
up under `~/.cache/qinda-sync/sddm-before-IfXydG3p`. The selection applies to
the login greeter; no full display-manager restart was needed to reload the
desktop components.

Evidence lives under `.cache/ui-diagnostics-20260919/` in the main checkout;
fresh application logs are under `~/.cache/qinda-ui-reload-20260919/` on each
host. The existing ADR-0208 policy exposes buses and raw strips together in
OBS: selecting both paths for the same signal can duplicate audio, and raw
strip capture precedes its rack. This repair preserves that documented policy
and does not claim every hardware, broadcast or fault-injection scenario has
been exercised. The broader ecosystem roadmap remains open.

## September 19 — Viewer, defaults, screensavers and shared delivery installed

Both qinda and qinda-top now have `gui-wm/qindaqt-desktop-0.1.0_pre20260919-r6`
and `media-video/qqmpv-0.1.0_p20260919` installed through Portage. The exact
installed desktop pin, read back from both VDB ebuilds, is
`41c9a2fdfb1741c1482dc5679513162b1eda06ce`; the player pin is
`6bfde6644d927989fcd157471873543c75b5b05b`.

This delivers the GPL-3.0-or-later C++/QindaTK image/PDF Viewer using Poppler,
eight common default-app categories, and QindaMPV media defaults. It combines
Opus's original screensaver/locker work and five-saver update `dcdec4e1` with
the reviewed Viewer/defaults. Opus's r5 recipe/history is preserved; our earlier,
uninstalled r5 artifact was superseded by r6. The withdrawn focus experiment
`500b1de5` remains reverted.

The five saver packages also match on both hosts: Qinda Patrol 0.2.0, Circuit
Reef 1.1.0, Prism Circuit 1.1.0, Prism Brawl 1.1.0 and Starward Reimagined 2.1.0.
qinda-top obtained these and the final desktop/player packages from qinda's
existing signed binary server. Its native desktop compilation completed, but
`--buildpkg=y` produced an unsigned package that its signature policy correctly
rejected. The subsequent `--getbinpkgonly` installation passed; no signature
checking, compiler settings, or global build policy was weakened. Portage also
adopted the previously unowned `PowerScreensaverSection.qml`; an ownership query
now reports the desktop package as its sole owner.

Verification on **each** machine: `qcheck` reports desktop 1522/1522, player 14/14,
Patrol 24/24, Reef 31/31, Circuit 22/22, Brawl 22/22 and Starward 17/17 good files.
Installed Viewer help and QindaMPV version run successfully. Desktop-scoped
`xdg-mime` queries resolve PNG/PDF to `org.qindaqt.Viewer.desktop` and MP4/Ogg to
`org.qindaqt.QQMpv.desktop`, with no user MIME preference rewrite. Both final
Portage transactions returned 0. The prior independent Viewer 4/4/defaults 21/21
and initial combined 47-row evidence remains recorded in the earlier delivery;
no new test campaign was added. Documentation links (336 pages) and strict
MkDocs pass. The existing 16 source-shape errors remain unrelated baseline debt.

The user chose an explicit command to keep the machines synchronized.
`/usr/local/bin/qinda-sync` is installed on both hosts; its implementation is
QindaGentoo commit `536baf1`. With no arguments it installs the overlay's exact
`metadata/qinda-delivery`, fetching missing archives and pinned shared Git
sources through qinda. `qinda-sync code CHECKOUT` exchanges clean committed
branches; `qinda-sync publish ARCHIVE` verifies and publishes an archive.
Actual no-op updates on both hosts returned 0, archive publication passed, and
source synchronization correctly refused a concurrent divergent branch before
we integrated Opus's change explicitly. There is no background timer or world
update. See [shared delivery](wiki/development/releases.md#sharing-a-delivery-between-qinda-and-qinda-top)
and [ADR-0219](wiki/adr/0219-share-completed-work-through-qinda.md).

Local installation evidence is in `.cache/viewer-defaults/install/`; qinda's
Portage and sync logs are in the isolated combined checkout's `.cache/evidence/`.
The original complete Release stage remains in `.cache/full-stage/` there.
No desktop/session restart was requested; the new shell/lock behavior is picked
up by a new session. Existing active worktrees and unrelated work are preserved.
The [Viewer contract](wiki/apps/viewer.md) and
[default-app contract](wiki/apps/default-applications.md) remain the behavior
boundaries; the broader first-party roadmap is still incomplete.

## September 17-18 wave — final state: `pre20260917-r11`

`gui-wm/qindaqt-desktop-0.1.0_pre20260917-r11` pins `70d28f52` and is installed
on **both machines**, verified by reading `QINDAQT_COMMIT` back out of each
installed ebuild rather than from a version string. The laptop reports
`1501 out of 1501 files are good`.

Main has since moved to `7b172233` with two test-only merges. They ship no
different software, so they deliberately did not get a revision number of their
own — a revision name is a promise about exactly one tree, and six identical
numbers were cut by mistake earlier in the day precisely because that promise
was treated loosely.

### What you need to do by hand

**On the laptop, log out and back in.** Its session predates the install, and
nothing in a package can restart a session you are sitting in.

After any future install that adds settings keys, on each machine:

1. Kill the resident `qindaqt-settings-service`. Settings1 is D-Bus-activated,
   not a systemd unit, so an install never restarts it, and a service that
   predates a schema addition rejects the whole snapshot — a route then reads
   "unavailable" for no visible reason.
2. `SIGTERM` the `qindaqt-shell` PID to pick up new panel QML. By PID; never by
   name.
3. Check the shell log for `Setting initial properties failed`. An unknown
   initial property is a warning, not an error — the panel still renders and
   nothing on screen says an applet lost its access object. That is exactly how
   a dead OBS applet shipped in r9.
4. For the virtual camera, `modprobe v4l2loopback` — it is not loaded at boot.

### What is new since Checkpoint L (r6, `65babc42`)

Forty-six commits, thirty-three merges. The user-visible part:

- **Customize the desktop in place** with Meta+right-click — the live editor
  hosted in the shell, the chord seeded so KWin does not eat it (O9).
- **Three more Settings routes**: Default applications, About this computer and
  Startup applications, plus Windows & workspaces over the four live
  `windowManagement.*` keys, which the session now bridges into `kwinrc` while
  it runs rather than at login.
- **OBS**: the console's buses and strips appear in OBS as named audio sources,
  the applet sits on the panel, and it now connects when OBS first appears
  instead of only at shell startup.
- **Theming v2**: a theme authors surfaces, radii and motion, not only colours,
  and a decoration theme is its own document.
- **An ordinary window rolls up to its icon chip.**
- **The audio panel is laid out as desk equipment**, and the Settings console's
  cards line up across a row.

### What is not done

- **O9's live editor has not been exercised on a real desktop by hand.** Its
  rows pass and the nested boot row passes; a person has not yet used
  Meta+right-click to move a panel and log back in to see it stay.
- `shell.notification-live.*` beyond the 1080p row, `workspace-reopen` beyond
  `two-session`, and the `compositor.kwin-*` families the safe suite excludes
  were not run in this wave's final passes.
- **`org.qindaqt.Settings1` activation fails on the desktop roughly every five
  seconds, and has since `Sep 16 13:00:22`.** `xdg-desktop-portal-qindaqt`
  requests it, the activated process exits 3 at the first guard in
  `src/services/settings_service/src/main.cpp:44` — the disconnect-observer
  check, *not* the settings-override poison path at line 68 — and the cycle
  repeats. A healthy service owns the name on `session-28.scope` at the same
  time, so the likeliest reading is two session buses; that is **unproven** and
  needs someone with the live session to confirm. It is not caused by anything
  in this wave.
- `tools/validate-docs` does not detect duplicate ADR numbers. Three collisions
  landed in one day (0200, 0201, 0193) and all three passed the checker with
  both files present. Renumbered to 0211, 0212 and 0214; the checker is
  unchanged.
- The route modules added this wave are `STATIC` while the eleven older ones are
  `SHARED`. That difference is why every new route has to be linked by hand into
  three in-process `Main.qml` hosts and added to two session lists, and why the
  same class of breakage caught four routes in a single day. Making them
  `SHARED` would retire the class.

### How this wave was verified, and one correction worth keeping

Reviews were dropped partway through by direction; from that point the gate was
merge + build + the rows each handoff named + the nested boot row for
compositor, decoration, hybrid-chrome and session paths + a strict docs build.

Two candidates were wrongly blamed on evidence that looked conclusive:

- **O9 was parked for most of an afternoon** on a baseline experiment that
  controlled for the commit and not for the build. The nested boot row was
  failing because the staged `qindaqt-shell` in that root was stale, not because
  of O9. The experiment was rerun with a shell rebuilt one minute before the
  row, and it passed in 2.33 s.
- The same trap reappeared eight hours later on
  `shell.notification-live.1080p` and was caught in twenty minutes, because by
  then the staged binary's mtime was pasted beside every nested row.

**A nested red whose stage predates the tree is not evidence.** Paste the staged
binary's mtime next to the row, every time.


## September 17-18 wave — Checkpoint L, "usable on the laptop"

`gui-wm/qindaqt-desktop-0.1.0_pre20260917-r6` pins `65babc42` and is installed
on both machines. It is **r6, not r5**: r5 was taken by an interim cut while
Checkpoint L's candidates were still in review, and two revisions must never
share a name — that mistake at r1 left the two machines running different
software under one version string for twenty minutes.

Every lane below was independently reviewed at its exact SHA before merging.
Four of them were rejected first and merged only after repair, and in three
cases the rejection was the thing that made the feature real rather than
apparently-real.

### What is new for you on the laptop

- **The touchpad's tap settings are visible at all.** The Settings section read
  three KWin properties (`supportsTapToClick`, `supportsTapAndDrag`,
  `defaultTapToClick`) that KWin's `InputDevice` interface has never exposed,
  so the section was hidden on every machine regardless of hardware.
- **Low and critical battery notify once per crossing**, from UPower's own
  warning levels, and the power profile now follows the power source —
  `[AC]`, `[Battery]` and `[LowBattery]` each get their own profile through
  PowerDevil's own key. That key was nearly not written at all: it was first
  reported not to exist, from a `strings` read of the wrong binary.
- **A pen display maps to its own screen and stays mapped across a re-plug.**
  The first attempt keyed the mapping on KWin's `deviceGroupId`, which is a
  hash of a libinput pointer address and cannot survive unplugging anything;
  the review caught it against KWin's source. It now keys on
  vendor/product/name, which is KWin's own persistence key.
- **A finger drives container chrome**: tap is a click, a held finger opens the
  menu a right-click would, and a second finger's swipe rolls a container up or
  down. The first attempt used a long-press component that six of its seven
  consumers never imported — an unresolved QML type is a load error, so the
  desktop and the file manager had no long press at all.
- **Audio controls stop fighting you.** In the applet a drag is no longer
  killed by the control destroying itself on its own dispatch; in Settings the
  console fader no longer disables itself mid-drag on a global busy flag.
- **Network locations**: Connect to server, saved `sftp://` locations that
  survive a restart, browsing and opening in place, and copying both ways
  through a transfer queue.
- **The Wiz smart-lights control-port fix is back.** It was on the laptop under
  r1, and my own Checkpoint A cut dropped it by pinning a commit that predated
  it; the laptop ran a pre-fix applet until r3.

### Still open, and not claimed as done

- **AC-versus-battery profile switching is proven in tests, not on hardware.**
  The remaining proof is a Settings write read back from
  `~/.config/powerdevilrc` and one AC-unplug transition on `qinda-top`.
- **Row 11's "fresh session" half.** The repeated-warnings count can only be
  measured against a session started after this install. The portal drop-in's
  invalid `BusName=` line is fixed; the coredumps that were attributed to
  QindaQt turned out to be another checkout's test binaries, so that half of
  the row was never the problem it looked like.
- **The O14 remainder — on-screen keyboard, touch edges, the Touch page — is
  rejected and not in this package.** Its Touchscreen switch wrote a preference
  nothing read, while the page reported "The touchscreen is off" and the
  touchscreen kept working.
- **The Settings audio route refuses rapid same-target requests where the
  applet coalesces them.** Both are honest; they are not the same behaviour
  under a fast drag. Making them match is a decision, not a bug fix.
- **Five `windowManagement.*` Settings1 keys have no consumer at all.** Focus
  policy, docking modifier, snap distance, session restore, close-container
  policy are fully specified in the schema and read by nothing, so a "Windows
  and workspaces" page would today be controls that write keys nobody obeys.

### What was verified on the laptop over ssh, and what it did not reach

Probed 2026-09-18 10:42 against a session that started at **10:39:32**, after
r6 was installed at 10:22:59 — so this is a genuinely fresh session, not the
one that predates the package.

- **Services (row 8).** All six QindaQt user units — audio, bluetooth,
  clipboard-host, display, network, power — are `active running`. The Audio1
  unit in particular starts and stays up at login, which is what row 8 asks.
- **Touchpad properties (row 3).** KWin reports `tapFingerCount 3`,
  `tapToClick true`, `tapToClickEnabledByDefault true`, `tapAndDrag true`.
  These are exactly the property names O8's repair reads, so the Settings
  section now asks KWin for things KWin actually publishes, and tap-to-click is
  on by default on this machine.
- **Journal hygiene (row 11).** In this session: **zero** `Invalid bus name`
  lines — the portal drop-in repair holds — and **zero** QindaQt coredumps. No
  repeated QindaQt warning of any kind. The ten `pipewire … Failed to connect
  to session bus … /tmp/qin…` lines from the previous session are gone. What
  remains is third-party: `xdg-desktop-portal` RealtimeKit (3),
  `plasma-xdg-desktop-portal-kde` dumping core once, `plasma-kactivitymanagerd`,
  a WirePlumber BlueZ MIDI registration failure, and the keyring's usual
  `discover_other_daemon`.

What ssh could **not** reach, and why:

- **The power profile (row 5) has not been written yet.** `powerdevilrc` has
  `[AC][Display]`, `[Battery][Display]` and their `SuspendAndShutdown`
  siblings, but no `[AC][Performance] PowerProfile=`. That is correct for a key
  nothing has set — it proves the group naming this lane targets is real, and
  it proves nothing about the switching working. Setting a profile in Settings
  and re-reading the file is the next step, then one AC unplug.
- **No tablet is connected**, so row 6 cannot be checked from here at all.
- **No saved network locations exist yet** (`~/.local/state/qindaqt-file-manager`
  holds none), so row 9 needs a location saved before the copy test means
  anything.
- **Settings is still running from 09:29**, before this package. `qindaqt-shell`
  restarted at 10:39 and is on r6, but the Settings window predates it —
  **close and reopen Settings** before judging any Settings page below, or you
  will be looking at r5's.

### What we need you to confirm by hand, on the laptop

Everything below was proved as far as a test or an `ssh` probe can prove it.
These five are the parts only a person at the machine can answer, and each one
says what "working" looks like so a "no" is as useful as a "yes".

Do them after the one logout/login that this package needs (the KWin plugin
and the decoration adopt only at the next login).

1. **Brightness** — the slider in Settings and the `Fn` brightness keys both
   move the panel, and the panel actually changes. This shipped in r2; we are
   asking because the r2 install happened without anyone confirming it, and
   the underlying write path changed (it now goes through logind rather than
   sysfs, which is why it works on this machine at all).
2. **Lid and lock** — close the lid, wait for it to settle, open it. Expected:
   it suspends, and on wake you get the lock screen rather than the desktop.
   The policy is verified (`lidAction=Sleep`, `triggersLidAction=true`, and
   KScreenLocker's `LockOnResume` default); what we cannot test is the hardware
   actually suspending and resuming.
3. **Pen display** — plug the Wacom in. Expected: one notification, once, not
   repeated; the pen draws where the tip is, on the Wacom and not on the
   built-in panel; the Pen & tablet page offers map/area/calibration/pressure.
   Then unplug and re-plug: the mapping must survive, not reset.
4. **Touch** — on a touchscreen surface: a tap is a click; a long press opens
   the same context menu a right-click would, on the desktop, on a panel, and
   in the file manager. Tell us if a long press does nothing, opens the wrong
   menu, or needs an unnatural hold.
5. **The r2 repairs, now that you can see them** — the global menu takes the
   width it needs instead of a third of the panel; a rolled-up container shows
   its title on the badge (this one has never been visible before: the label
   was being painted outside the frame and clipped away); a rotated or mirrored
   display says so on its card in Display settings.

If any of these is wrong, the exact wording of what you saw is more useful to
us than a diagnosis — several defects this wave were misdiagnosed from a
plausible-sounding summary and only found from the literal symptom.

## September 17 wave — Checkpoint A

Integrated on `main` so far, each with an independent exact-SHA review by
GLM 5.3 flash (Codex is out of credits until 2026-09-19 02:30):

- **The rolled-up container badge finally shows its title.**
  `localizeChromeRenderPlan()` translates a chrome plan from global logical
  coordinates into the scene item's image-local space, and it never translated
  `badgeLabelRect` or `indexBadgeRect`. The badge label was therefore drawn at
  screen coordinates inside a frame-local image and clipped away entirely — a
  rolled-up container painted its controls and pills and nothing else. This is
  the defect behind "the name shows on the container window, disappears when
  rolled up"; [ADR-0163](wiki/adr/0163-generated-container-names-for-the-rolled-up-badge.md)
  and [ADR-0168](wiki/adr/0168-a-generated-name-never-displaces-a-real-title.md)
  both rewrote the label *text* rule and neither could have changed what the
  user saw. The label is also now measured rather than fitted into a fixed
  48–140 px rect, and the strip grows and shrinks with the foremost page title
  while the container stays rolled up
  ([ADR-0189](wiki/adr/0189-size-the-rolled-up-badge-to-its-label.md)).
  A nested capture shows 603 ink pixels in the label band where there were 0.
- **Internal-panel brightness writes through logind.** On `qinda-top` the only
  backlight device's `brightness` attribute is `0644 root:root`, so
  [ADR-0148](wiki/adr/0148-admit-internal-panel-brightness-through-power1.md)'s
  direct sysfs write could never succeed and the panel was published
  `Unavailable`/`backlight-read-only` — the Settings slider and the brightness
  keys were both dead. Power1 now delegates the write to
  `org.freedesktop.login1.Session.SetBrightness` on the user's own seat session
  through an abstract `BacklightWriter` seam; sysfs stays the observation
  source and nothing escalates privileges
  ([ADR-0186](wiki/adr/0186-write-internal-brightness-through-logind.md)).
- **The global menu takes the width it needs.** A horizontal, non-dock panel
  allocates its zones in reading order — start, then end, then center — with
  each yielding zone keeping the sum of its applets' declared
  `sizing.mainAxis.minimum`. The start zone's ceiling on the stock top panel
  rises from `extent / 3` to `extent − 332 − 48`: 978 px at 1366, 1532 px at
  1920, 2172 px at 2560. The applet's entry cap is now the protocol's own
  per-item child limit rather than 8, so width pressure alone folds entries
  ([ADR-0188](wiki/adr/0188-serve-the-panel-start-zone-first.md)).
- **Two displays can mirror, and a rotated display says so on its card.**
  The Display1 wire has always carried `replicationSourceStableId` and nothing
  in Settings ever wrote it, so mirroring was unreachable from the UI. A new
  mirror row offers Extend plus every eligible source, and the output card now
  states a non-default orientation and a mirror in its label and its accessible
  description
  ([ADR-0190](wiki/adr/0190-mirroring-is-one-field-on-the-mirrored-output.md)).
  The reported "there is no rotation control" on the laptop was
  **discoverability, not a dead gate**: Display1 is Ready, `eDP-1` is enabled
  with `transform=0`, and the Orientation section was simply the fifth section
  on a long page. Deferred with reasons: mirrored-tile collapsing in the
  arrangement diagram, a separate refresh-rate picker (every advertised rate is
  already selectable in the mode combo), `Meta+P`, and VRR.
- **The Wiz smart-lights applet** authored on the laptop is integrated rather
  than parked, so the laptop's next upgrade keeps it
  ([ADR-0187](wiki/adr/0187-smart-lights-speak-to-luminaires-from-the-shell-process.md)).
- **`qindaqt.controls-font-pinning` is deterministic again.** It probed font
  substitution by requesting the real family "Inter", which the user has since
  installed, so the row was permanently red and would have masked every real
  regression in this wave.

`ops/team/features.json` is unchanged. Every row it carries is a milestone at
`QUALIFIED` or `EXECUTABLE` already; these are defect fixes and increments
inside those milestones, not new milestone completions, and the ledger's rule
is that weighted steps advance only from evidence that closes a stopping point.

### What still needs a human, and when

Checkpoint A is `gui-wm/qindaqt-desktop-0.1.0_pre20260917-r2`, pinned to
`b23b2ca3`, installed on both machines.

- **Both machines need one logout/login.** The KWin plugin and the
  KDecoration plugin adopt only at the next login, and the badge-label fix
  (`localizeChromeRenderPlan`) lives in the compositor plugin, so **the rolled-up
  badge cannot be judged before that logout** — the running compositor still
  paints the label at global coordinates into a frame-local image and clips it
  away. Same for the decoration.
- **Shell, Settings and the resident services adopt on a restart of those
  processes**, with no login needed. That covers the global-menu width, the
  display mirror row and the rotation summary on the card, and the brightness
  slider.
- **The laptop brightness check can only be done on the laptop**, after its
  login: read the panel value, `SetInternalBrightness` the same value, then one
  step down and restore, through `busctl --user call org.qindaqt.Power1 …`,
  then confirm the Settings slider and the Fn brightness keys by hand.

### A package-revision hazard worth knowing about

`pre20260917-r1` was cut twice from two different commits. One lane cut it from
`ab853c68` and installed it on the laptop at 13:28; a later cut rewrote the same
ebuild to `b23b2ca3` and installed that here. For about twenty minutes the two
machines ran different software under one version string, and `qlist` on the
laptop said it was up to date. It was caught by reading the laptop's ebuild
instead of trusting the version. `cut-package.sh` now refuses a revision whose
ebuild already pins a different commit, and Checkpoint A was re-cut as `r2` for
both machines.

### Verification standard this wave changed

Every gate short of pixels was green for the entire time the badge label was
invisible, including a compositor diagnostic that reported the label text and
its measured rect. Two assertions written during the fix were themselves
vacuous — an ink probe that accepted any non-zero alpha, which the strip's own
opaque surface satisfies, and a nested verdict pinning one member's title when
which member leads a split page differs by window backend. Anything the
compositor *paints* now needs a pixel oracle; a plan-level assertion is not
evidence that the user can see it.

### Decisions needed

- **Who owns container-identity persistence?** A user-set container name still
  does not survive a compositor restart, and this wave deliberately did not
  invent a place to put it. `HybridContainerAppearanceStore` is documented
  process-local; nothing saves or restores live container topology at
  compositor start; and the explicit saved-workspace path adopts with a fresh
  container ID, so a per-container name has nothing stable to attach to.
  Making names durable means giving container identity a persistence owner —
  either extending the workspaces store to cover live topology, or a new
  session-scoped store — which is a scope decision rather than a defect fix.
  Recorded as a gap in
  [the request checklist](wiki/reference/qindaqt-request-checklist.md) §5.

## September 14 manager-routing and Settings module-integrity repairs

Exact feature source `a3312f53` is installed as
`gui-wm/qindaqt-desktop-0.1.0_pre20260913-r7`; packaging commit `8e1051c0`
adds the pinned ebuild and Manifest. Two follow-up defects from the r6
adoption are repaired. First, the session supervisor's `SetEnvironment` and
`RestartUnit` calls targeted `org.freedesktop.systemd1` on the session bus,
which a private dbus-run-session bus does not host — the name activated a
second, failing user manager, so the manager kept a stale bus address across
logins and systemd-managed resident-service restarts silently failed. The
calls now route to the manager's private control endpoint through sd-bus (the
endpoint is not a message bus and never answers Hello, which is why a QtDBus
connection deadlocked) whenever that socket exists, and use the session-bus
name only when a manager actually owns it. libsystemd is a link-only
addition; sys-apps/systemd was already a declared runtime dependency. Second,
the Settings Center executable preflights its own QML root for every
directory-resolved route module and exits 3 with a typed diagnostic when one
is missing, because the QML engine's default import path otherwise resolves
a same-named module from the system Qt install — the condition that let
relocated copies silently borrow modules and defeated every
settings-*-installed-route poison once the package was installed.

Focused evidence: session label 49/49 (new sd-bus lanes against a fake
manager plus forced-deterministic session-bus fallback lanes), settings label
80/80 (all seven installed-route poisons plus settings-app-installed-routes),
desktop.virtual.stage-closure passes with the embedded-module exemption, the
documentation validator over all 261 pages. Portage inherited
`MAKEOPTS=-j24 -l24` and completed the exact r7 upgrade; `qcheck` reports
1,340/1,340 files good, qindaqt-session links libsystemd, and
qindaqt-settings has complete shared-library closure. The running session's
manager environment was corrected live through the repaired mechanism; the
supervisor fix takes effect at the next login. A remaining related item:
the Power1 session-bound activation is an unimplemented PB-2 design contract
(power-service.md) whose text prescribed the same session-bus
`org.freedesktop.systemd1.Manager.SetEnvironment` pattern the supervisor
repair replaced; the contract text is corrected in this change so the future
implementation routes through sd-bus like the supervisor does.

## September 14 external-monitor brightness repair

Exact feature source `5de74c81221bb1aa2df2306b3659e20745f145e5` is installed
as `gui-wm/qindaqt-desktop-0.1.0_pre20260913-r6`; packaging commit `e4cf50b2`
adds the pinned ebuild and Manifest. The display transaction port dropped
compositor brightness device frames published before the resident service
bound as observer (session-safety readiness gates that bind), and never
replayed them, so every external output stayed incapable in production. The
port now records the latest accepted frame and replays it, queued, on a late
bind, and drops frames published with no observer bound at publication time
so the replay is the late binder's only copy. Proven live against the running
compositor under production startup order: both outputs publish capable and
observed with their current brightness multiplier.

Focused evidence: display-writer rows 8/8 including the two new late-bind
regression rows, the full display label 68/68, power label 50/51 (the
settings-power-installed-route row fails identically on the base tree — an
environment-dependent relocation timeout outside this change), the
documentation validator over all 261 pages. Portage inherited
`MAKEOPTS=-j24 -l24` and completed the exact r6 upgrade; `qcheck` reports
1,340/1,340 files good and the display service has complete shared-library
closure. The live Display1 service was respawned manually with the session
environment (the session log records "Could not update the user service
activation environment", which leaves the user manager with a stale bus
address and breaks systemd-managed resident-service restarts until relogin —
a session-side defect for the platform queue, not a product regression from
this change). The running session now publishes both external outputs as
brightness-capable.

## September 13 marquee selection and multi-file operations

Exact feature source `0937baaa3c2cd08a3864f565c1bf68d0d9ce59b4` is
installed as `gui-wm/qindaqt-desktop-0.1.0_pre20260913-r5`; packaging commit
`d64c2518` adds the pinned ebuild and Manifest. Desktop icons now support
rubber-band marquee selection (Shift unions, Control toggles, empty click
clears), Ctrl/Shift-click ranges, Ctrl+A, group drag with per-icon persisted
placement, Delete-to-Trash, and a selection-scoped icon menu (Cut/Copy/
Delete) with a clipboard-gated Paste on the desktop menu. DesktopContents
Controller composes a ClipboardController through the existing FileBoundary
seam, so desktop cut/copy/paste is byte-identical to File Manager's policy,
and batch Trash rides the identity-fenced mutation batch contract. File
Manager gains the same marquee gesture in both views through a shared
SelectionBand, alternating Details-row backgrounds, and a 16-128 logical
pixel zoom ladder (desktop icon size widened to the same range).

Focused evidence: desktop-surface rows 8/8 (marquee, modifier gestures, group
drag persistence, delete-to-trash through the menu, clipboard round-trip,
icon clamp), the full file-manager label 45/45 (marquee/zebra viewport rows,
zoom ladder), applet manifest/catalog rows, and the documentation validator
over all 261 pages; strict MkDocs remains unavailable because no `mkdocs`
executable is installed. Portage inherited `MAKEOPTS=-j24 -l24` and completed
the exact r5 upgrade; `qcheck` reports 1,340/1,340 files good, and
qindaqt-file-manager plus qindaqt-shell have complete shared-library closure.
Only the supervised shell child was restarted: PID 3804762 maps the same
inode as installed `/usr/bin/qindaqt-shell`; compositor 3106023 and session
3106115 stayed up. Physical marquee/drag/paste acceptance remains with the
user because production input injection correctly remains disabled.

## September 13 cursor-positioned menus and movable Desktop icons

Exact feature source `4a593fd971f560964a8958db753af8bc51ceaccc` is
installed as `gui-wm/qindaqt-desktop-0.1.0_pre20260913-r4`; packaging commit
`8eddf713` adds the pinned ebuild and Manifest. Both the empty-desktop context
menu and middle-click Applications menu now use pointer-positioned one-pixel
parents, matching Wayland's xdg popup anchor semantics instead of assigning
ignored `Popup.x`/`Popup.y` values.

Desktop tiles now support bounded drag placement, persisted atomically per
output and device/inode identity. Each tile consumes right-click itself and
opens an Open/Rename menu under the cursor. Rename uses the complete identity
from the last Desktop listing through File Manager's existing asynchronous
mutation controller, then refreshes on commit; no filesystem authority moved
into QML or the shell presentation. ADR-0161 records the contract.

The five focused desktop-surface rows pass, including real temporary-directory
rename, malformed layout rejection, pointer menus, a multi-event drag and
stored-position inspection. `tools/validate-docs` validates 261 documents and
navigation; strict MkDocs is unavailable because no `mkdocs` executable is
installed. Portage inherited `MAKEOPTS=-j24 -l24`, completed the exact r4
upgrade, and `qcheck` reports 1,339/1,339 files good. Only the supervised shell
child was restarted: PID 3356594 maps the same inode as installed
`/usr/bin/qindaqt-shell`; compositor 3106023 and session 3106115 stayed up.
Physical cursor/drag/rename acceptance remains with the user because production
input injection correctly remains disabled.

## September 13 Appearance/Customize deployment and desktop-menu recovery

Exact source `33504d61f0bcb573c3f7ded20beab5858a254d0c` is installed as
`gui-wm/qindaqt-desktop-0.1.0_pre20260913-r3`. Revision r2 delivered the real
KWin decoration catalog and primary-output Customize canvas from `4161e6a7`;
r3 adds the desktop right-click recovery after physical-session evidence showed
two shell exits. In each exit, KWin logged `width and height must be positive
and non-zero`, Qt ended the Wayland connection with a protocol error, and the
session supervisor replaced the shell. The explicitly styled desktop
`Templates.Menu` had no style-provided implicit size despite reporting itself
opened in the offscreen test.

The menu now owns its content-model view and positive dimensions before the
first Wayland commit. The new regression failed against the old zero-width
menu, then the complete desktop-surface selector passed 5/5 after repair. The
Appearance/Customize selector remains 16/16, Settings identity/route
construction passes 2/2, and the dependency-free documentation validator
passes all 260 entries. Strict MkDocs is unavailable on this host.

Portage inherited `MAKEOPTS=-j24 -l24`, planned exactly one r2-to-r3 upgrade
with no downloads or dependency changes, refreshed the signed r2 rollback,
built a 31,877,120-byte signed r3 gpkg, and completed a binary-only merge.
The VDB ebuild pins the exact source commit and `qcheck` reports 1,337/1,337
files good. The installed desktop-menu QML is byte-identical to the committed
source and the installed shell has complete shared-library closure. Only the
supervised shell child was replaced afterward; PID 3272359 maps the installed
r3 inode while the compositor and session remain running. Installed Settings
was also relaunched on the live session bus at the Appearance route so the new
decoration and Customize work is visible now. A post-r3 physical right-click
still requires the user's gesture because the production compositor correctly
rejects unauthenticated test-input injection.

## September 13 decoration catalog and Customize projection repair

Appearance now treats KWin's actual application-window decoration as a
separate platform preference. Its Windows destination inventories installed
native and Aurorae decorations, marks the configured choice, and applies only
the exact `[org.kde.kdecoration2]` `library`/`theme` keys before requiring a
successful bounded `org.kde.KWin.reconfigure` reply. QindaQt's painter and
button controls appear only when QindaQt is selected; a foreign decoration is
previewed truthfully by the Settings window's real frame after apply. The
accepted ownership contract is in ADR-0160.

The Customize canvas now selects the primary output, preserves its logical
aspect ratio, translates globally solved panel rectangles into output-local
coordinates, and hides other-output panels from that one-monitor canvas while
retaining them in the Outline. This restores visible/clickable top-bar, dock,
and applet targets on tall displays and desktops whose primary output has a
non-zero origin.

The affected targets build with the configured `MAKEOPTS=-j24 -l24`. The exact
combined Appearance/Customize selector passes 16/16, including the new KWin
configuration preservation test, non-zero-origin/tall-output projection test,
pointer interactions, lifecycle, accessibility, boundary poison, and staged
installed-route isolation. The repository documentation validator passes all
260 Markdown/navigation entries. Strict MkDocs is unavailable on this host
because the `mkdocs` executable is not installed. The later deployment section
records installed and live-shell adoption evidence.

The broader Settings desktop-identity and route-construction rows pass 2/2.
Its installed-routes row reaches the deliberately withheld Network-module
subcase, then loads the already installed system Network module and remains
running instead of returning the expected missing-module status. The stage's
own Network directory was verified withheld for 12 seconds; this is host
package contamination in that isolation gate, not an observed failure to load
the complete staged Appearance or Customize routes.

## September 13 desktop-integration repair deployment

Exact repair source `287f126559c58e466c7e55d832f4e00a17d729e6` is
installed as `gui-wm/qindaqt-desktop-0.1.0_pre20260913-r1`. It restores one
session bus across KWin, the shell, services, KGlobalAccel and Global Menu;
repairs safe implicit Display state activation; localizes the three live
decoration controls; exposes all six selectable themes and their decoration
geometry; permits Desktop applet mutation and Desktop Icons; restores Dock task
operations; and restores compact colored container roll-up strips. The Desktop
surface now links a narrow static File Manager boundary instead of pulling the
full application shell and KIO runtime into `qindaqt-shell`.

Portage inherited the configured `MAKEOPTS=-j24 -l24`, built a 31,825,920-byte
gpkg, and merged exactly one package upgrade. A fresh rollback package was made
before the merge. The exact local `~amd64` exception is recorded in
`/etc/portage/package.accept_keywords/qindaqt-repair-r1`; no broader keyword or
world configuration changed. The VDB ebuild contains the exact source pin and `qcheck`
reports 1,335/1,335 files good. The installed KWin 6.6.6 release contract passes;
the installed compositor and decoration plugins and both main executables have
no unresolved shared libraries; `qindaqt-shell` no longer has an AppShell
runtime dependency. An isolated launch of the installed `qindaqt-wm` loaded the
installed compositor plugin, bootstrapped a private D-Bus session, and
propagated that exact address to its child session. The installed shell lists 12
profiles, six themes, and 26 applets, including Desktop Icons, Task List, and
Global Menu.

Before packaging, the integrated development tree passed 49/49 focused
session/display/theme/customize/decoration/roll-up checks, 38/38 Global Menu
checks, 6/6 Desktop boundary checks, and a 171/171 broad affected suite. The
private virtual Desktop boot passed 2/2, including its package fixture. The
repository documentation validator and release-contract checks pass. Strict
MkDocs could not be executed on this host because the `mkdocs` executable is
not installed; the existing source-shape gate still reports older oversized
production files outside this repair, while this change adds no new hard shape
failure.

The user's `qindaqt` profile now includes the `desktop-icons` applet and remains
valid JSON. Its pre-change copy is preserved at
`~/.local/share/qindaqt/profiles/qindaqt.json.before-desktop-icons-20260913T1020`.
No running physical-desktop process was forcibly restarted or logged out. The
old session was originally created without a bus in KWin and cannot be repaired
in place, so the installed bus, service, shortcut, Task List, and Global Menu
repairs become live at the next logout/login boundary.

## September 13 full-desktop Portage deployment

The reviewed product source at exact commit
`b7d4667657fa299adf0d9a480976ce0294f5d17a` is installed as
`gui-wm/qindaqt-desktop-0.1.0_pre20260913`. Packaging commits `928e6aa1` and
`0e19fba3` add the immutable ebuild, direct `kde-misc/kio-fuse` runtime
dependency, release-contract pin, documentation, and exact Manifest entry.
The host plan contained one package upgrade and no world update. Portage built
a signed 31,907,840-byte gpkg under the user's completed one-time j12 exception
and then performed a binary-only merge. The previous
`0.1.0_pre20260912` signed gpkg remains in `PKGDIR`; a fresh `quickpkg` copy was
created before the merge. A subsequent manager-launched validation `src/all`
build incorrectly reused j12 after that exception had ended. Root interrupted
only that Ninja process and resumed the preserved warm build with the configured
`MAKEOPTS=-j24 -l24`; the continuation completed successfully. Global agent
policy now forbids overriding configured `MAKEOPTS` or using alternate
parallelism throttles. Future Portage builds inherit it unchanged, and direct
builds use the equivalent job/load limits unless the user explicitly approves
an exception.

The installed VDB ebuild records the exact source pin, `qcheck` reports
1,333/1,333 files good, and sampled compositor, KDecoration, shell and bundled
application paths resolve to the new Portage owner. Both native plugins have no
unresolved shared libraries. The exact KWin 6.6.6 release contract, all three
static ABI/dependency rows, the private nested plugin boot, and staged installed
plugin discovery pass. A private invocation of the actual `/usr/bin/qindaqt-shell`
enumerates all installed profiles, themes and applets; the focused installed
Editor, File Manager, Calendar and Terminal smokes also pass.

Four additional shell component-staging tests and the Settings ambient-module
poison test remain red in the developer harness: the former omit the newly
required AppShell shared object from their partial install components, while
the latter times out after constructing from the host module instead of
observing its historical exit-3 sentinel. The actual installed shell links and
enumerates correctly, so these are recorded harness-closure defects rather
than package-integrity failures; they are not represented as passing release
evidence.

The running compositor, shell and Settings service PIDs and start times match
the pre-merge snapshot. Nothing was restarted or logged out, so installed-file
delivery is complete but live adoption and a fresh-login installed-session
check are deliberately unavailable until the user chooses a later session
boundary.

## Active Application top-bar popup alignment (September 13)

Exact three-path candidate
`7815189b1c5ec0c5619ca4d963f0ca4299022afa` received independent Sol/high
ACCEPT and is integrated as `904e79f0`. The Wayland popup request now preserves
the widget's placement origin instead of recentering against the full panel:
the private nested stock-top-bar evidence places the control at `(82,2)` and
the popup at `(82,32)`, directly beneath its left edge.

The warning-enabled shell and nine focused desktop-control test targets built
with two jobs. The exact integrated `^qindaqt\.desktop-controls-` selector
passes 10/10; documentation validates 255 pages, strict MkDocs and the exact
lineage diff check pass. This is source and private nested-compositor evidence;
no installed package, live session, side-panel behavior, or short-panel
behavior is claimed.

## Global Menu vertical-panel admission (September 13)

Exact five-path candidate `14f0339a3efddc6a42fab96243d96400f75a7004`
received independent Sol/high ACCEPT after a clean detached review. It is
integrated as `588c399a`. The manifest now admits the existing compiled Global
Menu applet at start, center, and fill on left/right user-authored panels while
retaining exact `global-menu.read` authority and the invalid edge/zone and
panel-end rejection controls. Profiles, applet policy, resolver implementation,
and Global Menu implementation are unchanged.

The manager rebuilt the catalog, resolver, runtime-composition and Global Menu
QML-plugin targets with two jobs. The exact integrated selector passes 4/4
(catalog 6/0, resolver 17/0, runtime composition 8/0, vertical QML 3/0);
documentation validates 254 pages, strict MkDocs and the lineage diff check
pass. This is source integration, not installed/live-panel adoption.

## Dock terminal-bell attention surface (September 13)

Original attention candidate `88ffc3460eab0b451788dbe41f903a26f196db13`
connected the already-integrated Terminal bell request to a restrained Dock and
panel opacity pulse, but independent review rejected it because reduced-motion
Dock tiles became pixel-identical after urgency cleared. Exact same-author
repair `ac06ddd065bf9ca9ac12205248904392764f6057` adds a static, text-based
urgency mark while retaining the motion enhancement. The same reviewer accepted
the repair after the unchanged former-red pixel probe distinguished urgent from
cleared output and measured 10.31:1 contrast on the production Dock surface.

The lineage is integrated as `8ff215bc` plus `34cbf438`. On the integrated tree,
the focused warning-enabled build succeeded and the task-list applet/boundary
selector passes 14/14, including attention, Dock, keyboard, accessibility,
private-bus composition and panel dispatch. Documentation validates 250 pages,
strict MkDocs and the integration diff check pass. The changed attention test is
451 non-blank lines and the pulse component 65; the bounded shape check reports
only the pre-existing TaskListApplet/controller errors and existing review
warnings. No installed package, live bell, or running desktop was mutated.

## Authenticated File Manager network browsing (September 12)

Exact Kimi candidate `28e5c160df1399b78f57653b25f0b3bef852b6f1`
was independently rejected for superseded-job lifetime and a contradictory
public authentication contract. The same reviewer accepted exact four-path
repair `45b08b30768f3e56bf714b9a63d57351d1ab704c`; the lineage is integrated as
`32d7a8c2` plus `b9a6311f`. File Manager now leaves ordinary SMB/SFTP
credential prompting to KIO's standard UI delegate without reading, storing,
logging, or accepting credentials itself, rejects URL userinfo, and cancels a
superseded listing before refresh or remote-to-remote replacement. On the
integrated tree, the two focused network rows pass 2/2, documentation validates
250 documents, strict MkDocs passes, and the diff check is clean.

The independently accepted remote-open lineage `2b37f9c1` → `bc51cf1b` →
`9e3fea96` is integrated as `f9b9d931` → `3e6dea68` → `39c061b6`.
Remote regular files now use KIO's standard desktop handler and Open With path;
the File Manager composes a QWidget-capable application so that standard dialog
path does not abort. The integrated affected selector passes 10/10, including
the hermetic Open With regression and font-bootstrap wiring row; documentation
validates 251 pages, strict MkDocs and the integration diff check pass.
Installed/live network access and real credentials were not exercised.

The remote-Rename delta was independently accepted after exact-parent rebase as
`28b109a0` and is integrated as `133d5f54`. File Manager now renames one listed
SMB/SFTP child within its current remote folder through KIO's standard rename
facility, with generation fencing and no optimistic display. The integrated
eight-row File Manager/bootstrap selector passes 8/8 with the action-binding
row's required offscreen platform; docs validate 252 pages, strict MkDocs and
the integration diff check pass.

Remote New Folder candidate `504dd87a` was independently rejected only because
its combined navigation test exceeded the repository's 600-line hard limit.
Exact same-author, test-only split `12e4ef49` received bounded same-reviewer
ACCEPT after conserving all 34 functions and returning both test sources below
500 non-blank lines. The lineage is integrated as `9f5cce93` plus `8ddf96af`.
One validated folder in the active SMB/SFTP location is now created through
KIO's standard `mkdir` facility with generation fencing, cancellation and no
optimistic display. The strict affected build and exact integrated-tree
nine-row selector pass 9/9, including the newly split
`qindaqt.file-manager-navigation-controller-network-mutation` row; documentation
validates 253 pages, strict MkDocs and the integration diff check pass.

Remote Copy To lineage `07becad3` → `b8a8cc02` received independent
same-reviewer ACCEPT after the repair made multi-selection fail closed and
routed the shared Cancel action to an active remote copy. It is integrated as
`bf0ac7ed` plus `70f2df8c`: one selected listed SMB/SFTP child can be copied to
a validated same-authority remote destination through KIO's standard copy
facility, with generation fencing and no credential handling in QindaQt. The
strict affected build and exact integrated selector pass 11/11, including the
split network-mutation, browsing UI, and former-red copy-guard rows. Remote
Move To lineage `e88d2e35` → `ad8ca232` then received same-reviewer ACCEPT
after replacing the reused listing-generation request token with a monotonic
operation identity. It is integrated as `c858d724` plus `a54476ac`: one listed
SMB/SFTP child can be moved to a validated same-authority destination through
KIO, and Cancel followed by an immediate same-listing retry cannot let the old
move's late failure or success retire, fail, or refresh its replacement. The
warning-enabled affected build and exact two-row integrated selector pass 2/2;
documentation validates 255 pages, strict MkDocs and the integration diff check
pass. Remote write-in-place lineage `2ca8b9e4` → `1d2a28f` then received
same-reviewer ACCEPT and is integrated as `71e8f787` plus `261b8d66`.
Regular remote files resolve through the session KIOFuse service to a local
write-back path; when that facility is unavailable, the existing direct-KIO
desktop-handler path remains the fallback. The warm integrated build and exact
KIOFuse row pass 1/1; documentation validates 256 pages, strict MkDocs and diff
checks pass. Installed/live credential validation remains a separate boundary.

Worker and reviewer terminals used the existing direct-TTY, independent
user-systemd lifetime rule, and long integration gates use the existing
bounded asynchronous-checkpoint rule in the
[flow-team workflow](wiki/contributing/flow-team-workflow.md). A terminal title
or queued assignment is not execution evidence; routing records the observed
provider process, session, first product tools, and exact candidate transition.

## Small-team usable-fix wave (September 12)

The Customize route's configured-wallpaper canvas preview (Kimi worker,
branch `worker/small-customize-wallpaper-preview-20260912`, descendant of the
preserved `6d05caa2` applet-settings candidate) replaces the decorative
gradient-only backdrop with a truthful preview of the Settings1
`appearance.wallpaper` identity and `appearance.wallpaperMode` pair. A
route-owned read-only `CustomizeWallpaperPreview` collaborator subscribes to
exactly the two wallpaper keys through an independent transport, decodes the
mode with the public Settings Appearance codec, resolves `qindaqt:<basename>`
identities through the public bundled-wallpaper catalog (first readable root,
same contract as the shell), and paints the shell's scaled/centered/tiled
mapping on the canvas; the token gradient remains the explicit fallback for
no wallpaper, invalid/unresolvable input, or unavailable Settings1 truth. No
service, framework, duplicate resolver, or shell-internal import was added;
the Customize boundary allowlist gained the one new public prefix with the
wiki updated in the same change. The shell's private wallpaper resolver, the
live desktop, and the `CustomizeWindowMock` (still a mock, per the dispatch)
are untouched. Red-before evidence: the new page row failed on the exact base
with `'wallpaper != nullptr' returned FALSE` — the base canvas rendered only
the gradient despite configured wallpaper truth.

The wallpaper candidate `96d361ad` received independent ACCEPT, and exact
descendant `b542ad2a` repaired all three applet-settings review findings:
integer narrowing, malformed integer/enum schemas, and compact/wide keyboard
interaction proof. The stack is integrated as `9594bb7f`, `dd405f81`, and
`cf939e69`. The integrated warning-fatal build completed and all eight
non-installed Customize rows pass 8/8; docs 250, strict MkDocs, and diff checks
pass. Exact independently accepted test-isolation candidate `94ee62e8` is
integrated as `65ef555b`: the installed-route harness now hides only an ambient
host QindaQt module inside a private mount namespace while retaining the staged
package proof. The integrated exact Customize selector passes 10/10, including
the installed route; no installed package or live Settings session was mutated.

The truthful contained-window preview lineage `eee34543` → `0448e9eb` →
`5a647721` is independently accepted and integrated as `eefa25e8` →
`df8a2679` → `5fba7edb`. Customize now uses the shared compositor decoration
resolver/painter, subscribes to both required appearance theme keys, and proves
non-fallback and independent-key adoption. The integrated non-installed
Customize selector passes 9/9; docs 251, strict MkDocs, rendered-literal, shape,
and diff checks pass. Live Settings adoption remains unclaimed.

The File Manager worker's exact candidate
`ae9865d5feed9c20264bbf1ff00e519937082462` received independent Z.AI GLM
ACCEPT and is integrated as `7067f509`. The manager configured a fresh strict
build with production shell disabled, built the File Manager plus the six
focused boundary/dependency tests, and observed 7/7 selected rows pass,
including `qindaqt.file-manager-installed-runtime`. This is a narrow public
composition boundary for local listing, mutation, Trash and launch intent; it
does not add remote access or duplicate policy.

File Manager's visible background/selection context-menu slice is integrated
as `b12a02d6`. The same Sol reviewer rejected `6f0b77f1` and `ae74a0d1`, then
accepted exact descendant `fec87fa5`: background Paste targets the browsed
folder while crossing `ApplicationCoordinator` exactly once, selection and
background actions are applicable in both views, and mutation actions follow
authoritative busy-state truth. Independent former-red functions passed 5/5,
browsing/installed rows 2/2, and the mutation-action preservation row 1/1.
The manager-tree rebuild passed the three affected registered rows; docs 246,
strict MkDocs, and diff checks pass. Installed/live adoption remains separate.

Dock candidate `aef75d2230d3bc08cea5b777bd3468ae96191a9c` received independent
Z.AI GLM ACCEPT and is integrated as `8d4e3142`. The accepted delta keeps
persisted logical icon/gap preferences immutable, derives bounded effective
tile geometry for constrained panels, and preserves input overscan outside the
visual tile. The manager's fresh strict production-shell closure built, and
the exact launcher, task-list dock, desktop-controls composition, and panel
geometry rows passed 4/4. An initial manager regex selected 17 registered rows
after only four targets were built; its missing-executable results were an
invalid test invocation, were not counted, and the corrected exact selector
passed. Installed/live-desktop adoption and physical input/display evidence
remain separate. The container roll-up lane remains active and makes no
completion claim yet.

Desktop-contents candidate
`ec4f1d738d945a346f04970adb15e90370e8ec79` received independent Sol/high
ACCEPT with no P0-P2 findings and is integrated as `6ee11e14`. The dedicated
desktop surface now lists real files and folders from the user's Desktop
through File Manager's public boundary, filters hidden entries, refreshes
boundedly, and dispatches regular-file launches without importing File Manager
internals. Folder-tile opening remains a separate future public operation. The
manager-tree five-row Desktop/boundary selector passes 5/5; no installed or
live desktop was changed.

Container-shade candidate `ca7b0eb2` was rejected only because its clean
checkout recorded the session driver as non-executable. Exact mode-only
descendant `0dcefa425b2f0a4ccfd5bd22f70154198f7acb2e` received same-reviewer
ACCEPT after all four former-red Wayland CSD, XWayland CSD, Electron, and
lifecycle rows passed serially. The product and repair are integrated as
`a117c109` and `86c9eb36`; manager-tree controller/unit rows pass 2/2 and the
serialized nested replay passes 3/4. The remaining Wayland-CSD cycle stopped
before any product verdict because A mapped entirely beneath B and the fixture
could not find an uncovered dock gesture, exactly reproducing the disclosed
placement-sensitive fixture defect. A test-only fixture fallback now drags B
onto A in exactly that ungrouped case. On the integrated plugin that row passed
five of five fresh sessions, three of them at the former-stop geometry through
the fallback. Lifecycle, XWayland CSD, and Electron then passed serially with
full verdict counts and zero ghost pixels. After integration as `6a873081`,
the manager's exact former-stop GTK Wayland CSD cycle also completed with
22/22 verdicts and session exit 0 using the integrated source scripts and the
source-identical reviewed compositor artifacts. Timeout-log retention, socket-path
guarding, and count wording remain nonblocking follow-ups; no unchanged long
retry was run.

Terminal audible-attention candidate
`53402c13b72d96273b6b0a3bdd5902893d4b5875` received independent GLM ACCEPT
with P0/P1/P2/P3 `0/0/0/2` and is integrated as `4a39d5bb`. Audible parsed
bells retain the existing beep and issue exactly one standard Qt attention
request to the owning visible top-level Terminal window; silent profiles issue
neither, and a hidden audible window still beeps without retaining an alert.
The manager rebuilt the four changed Terminal targets plus the two affected
Terminal regression and two read-only Task List targets, then passed the exact
six-row selector 6/6 on the integrated tree under display/session-bus
isolation. No live bell, installation, or live-session mutation was performed.

Settings Customize display-scope candidate
`2f6e31ebf57790d3874f6a73899825720b1e2950` received independent Sonnet/high
ACCEPT and is integrated as `fc7be200`. The route now distinguishes a truthful
Primary display from All displays through revisioned output inventory and
fails closed when primary identity is absent, ambiguous, or changes. The
retained manager build completed and the exact model, page, pointer, window
lifecycle, and boundary rows pass 5/5 on the integrated tree. Installed/live
Settings adoption and physical multi-display qualification remain separate.

Global Menu evidence descendant `12f2044467ab8b28b32d8195f962e896fa1acf9f`
received same-reviewer Opus ACCEPT after every named retirement function killed
the delayed-removal mutant and the Down case killed the stale-callback reopen
mutant. Its exact two-path patch is integrated as `cc8bf4cf`; the manager-tree
native-switch row passes 9/9. This strengthens executable evidence only and
does not claim that the user's intermittent live-popup issue is resolved.

This checkpoint also applies the bounded delivery rules recorded in
[Flow team workflow](wiki/contributing/flow-team-workflow.md): all fresh
handoffs are serviced before long gates, each accepted exact SHA moves directly
to integration, a reviewer rotates to its pre-authorized compatible successor,
and only demonstrated product defects, consequential contract violations, or
invalid required verification block. Optional refactors, unrelated coverage,
and pre-existing findings remain nonblocking; an unchanged long retry requires
a changed hypothesis or input. Direct worker terminals keep an independent
lifetime and routing records name observed worker/terminal PIDs and provider
sessions rather than retired launchers.

## Desktop gap wave: lock screen, portals, input and shortcuts, keyring, night light (September 11, r11)

After r10 the user named five desktop gaps and asked for five GLM 5.3 Flash
workers. Each lane worked in its own worktree from `7dad9e78`, serialized its
builds on one lock, and reported through a lane handoff. Four lanes finished.
The input lane was stopped with most of its work done, and the program manager
completed it. The integration branch merges `411d276b` (keyring, ADR-0135),
`cd5ed2c4` (portals, ADR-0133), `247b6460` (lock screen, ADR-0132), `3bae1d52`
(night light, ADR-0136), and `17ed2413` (the input checkpoint, ADR-0134).
`0ebc2d15` carries the input completion and the integration repairs, and
`e059ad87` pins `0.1.0_pre20260910-r11`.

### What each lane delivers

- **Lock screen (ADR-0132).** Settings → Power gains lock after waking
  (`LockOnResume`) and an unlock grace ladder beside the idle lock, PowerDevil
  lid and power-button actions through the new `src/session/powerdevil_lid`
  adapter (lid rows appear only for a proven lid), and one Meta+L owner:
  KWin's ksmserver "Lock Session". The shell's dead registration is gone, and
  the runtime boundary fails if it returns.
- **Portals (ADR-0133).** Every family that the installed kde, gtk, lxqt, and
  gnome-keyring portal metadata advertises has an explicit routing row. Secret
  routes to gnome-keyring, and Wallpaper and Background stay unexported. A
  private-bus proof drives the real `xdg-desktop-portal` frontend with fake
  backends.
- **Input and shortcuts (ADR-0134).** Settings gains an Input route. It shows
  pointer and touchpad rows from KWin's input devices, with unsupported
  capabilities hidden. It also covers key repeat, NumLock, keyboard layouts
  from xkeyboard-config, and every kglobalaccel shortcut, with capture,
  conflict naming, reset, clear, and custom command shortcuts.
- **Keyring (ADR-0135).** gnome-keyring's secrets component is the only Secret
  Service provider. D-Bus activation starts it, and PAM unlocks it at login.
  `tools/keyring-check` reports the provider, the collection state, the PAM
  line, and the portal route. The ADR records which Chromium and Electron
  engines need `--password-store=gnome-libsecret`.
- **Night light (ADR-0136).** Settings → Display gains a Night light section
  over KWin's night light and `knighttimed`: a schedule by location,
  coordinates, or times; temperatures with a live preview; a transition
  length; and a status line. The section fails closed when either authority is
  absent.

### Completing the input lane, and integration repairs

Headless probes settled the mechanisms. Each ran a virtual `kwin_wayland` on a
private bus with private XDG directories, and the testing-harness page records
the results.

- KWin applies `kcminputrc`, `kxkbrc`, and `kwinrc` changes only after an
  `org.kde.kconfig.notify` `ConfigChanged` announcement. KConfig never
  announces a file opened by absolute path. The keyboard, layout, and night
  light ports now announce exactly the keys they wrote, and a layout write also
  sets `Use=true`. A store reports `StoredButReloadFailed` unless the
  announcement went out and KWin is present.
- kglobalaccel's `setForeignShortcutKeys` reads four ints per key sequence,
  and a shorter sequence aborts KWin. The shortcut port now follows the
  daemon's wire format. It lists components through `getComponent` and
  `allShortcutInfos`, and it reads every assignment back so a refused key is
  reported. A command shortcut is a `kglobalaccel/<id>.desktop` file plus a
  registered `_launch` action, removed with `unregister`. The port checks
  every reply's signature before decoding it.
- "Assign anyway" first releases the key from its other holders.
  Re-capturing an action's own key is no longer a conflict.
- Several QML defects broke the route. An unqualified `ItemDelegate` failed
  route construction. `ShortcutCaptureButton` called `int()`, so every
  captured key threw. The custom command Add button called `.trimmed()` and
  never enabled. The pointer section's first-focus chain named three ids it
  never declared. The shortcut list collapsed to zero height inside the page's
  scroll view. Editor description bindings threw before `FormRow` bound them.
- Test fixes: Input and Display rows now set their own offscreen platform. The
  Input page test waits for its module to load, publishes the dark theme, and
  searches list delegates through the item tree. The installed-routes poison
  keeps its runtime directory under `/tmp`.

### Verification

The manager build at `-j24` completed with no failed steps. Before the
repairs, the broad safe suite ran 815 rows. After them, every row the wave
touches passes: the eight Input rows, 140 Settings, Display, night light, and
lid rows, and `desktop.virtual.stage-closure`. `validate-docs` (246
documents), `mkdocs build --strict`, and `git diff --check` pass. The
source-shape checker reports no errors in files changed since r10.
`emerge --pretend` resolves only `qindaqt-desktop-0.1.0_pre20260910-r11` over
r10, because the new RDEPEND atoms are already installed.

The remaining failures on this host are environmental and involve no code the
wave changed:

- Eleven rows (fonts, clipboard applet, chrome palette) abort because the
  gate ran on a VT without a display and those rows set no platform. With
  `QT_QPA_PLATFORM=offscreen`, all 26 rows in that selector pass.
- Six installed-route rows fail because QindaQt is installed under `/usr`.
  `QML_IMPORT_TRACE=1` shows the withheld module resolving from
  `/usr/lib64/qt6/qml`.
- Ten `qindaqt.controls-visual-*-ordinary` rows report baseline drift (56
  pixels, maximum channel delta 82) in controls and themes the wave did not
  touch.
- `session.parent-wayland.weston-headless` (Weston exits with status 127) and
  the six `shell.notification-live.*` rows need a nested live session.

### Packaging and adoption

`-r11` adds `app-crypt/gcr:4` (for `gcr-prompter`), `gnome-base/gnome-keyring`,
`~kde-plasma/knighttime-6.6.6`, and `x11-misc/xkeyboard-config` to RDEPEND.
The compositor, decoration plugin, and Settings1 schema are unchanged. To
adopt the revision without a new login, restart `qindaqt-shell` (for the Meta+L
owner and the power applet), `qindaqt-settings` (for Power, Input, and Display),
and the user `xdg-desktop-portal` service (for the new routing).

The emerge finished in under eight minutes, and the running session adopted
the revision without a new login:

- The shell respawned on the new binary, and the settings service was stopped
  so D-Bus reactivates it.
- The restarted portal frontend exports Secret, FileChooser, Screenshot, and
  ScreenCast, but not Wallpaper or Background.
- `tools/keyring-check` passes against the live keyring once it reads the
  variant reply that `Properties.Get` returns for `Locked`; a fixture case now
  pins that reply.
- KWin night light reports available, and `org.kde.NightTime` is on the
  session bus.
- kglobalaccel still listed the shell's removed `qindaqt_lock_session` action
  with a default of Meta+L. After it was unregistered, ksmserver's Lock
  Session is the only action that holds Meta+L.

### Follow-ups

- The launcher overrides for sync-era Electron applications (claude-desktop,
  ZCode, sloom-studio) are user-level and were not applied. ADR-0135 lists the
  flags and Exec lines.
- Interactive checks remain on the installed desktop:
  - Settings → Power shows the lock and lid rows.
  - Meta+L locks the session.
  - Night light previews and survives a re-login.
  - Input layouts and shortcuts apply live.
- Night light has no shell quick toggle yet.
- `qindaqt.settings-power-installed-route` and
  `qindaqt.settings-app-installed-routes` fail only on hosts with a system
  QindaQt install. `QML_IMPORT_TRACE` shows that the withheld module resolves
  from `/usr/lib64/qt6/qml`.

## Window and container chrome, contained-window handlebars, the Luna taskbar, and window-attached menus (September 11, r10)

After the Appearance overhaul the user asked for configuration of both
decoration sets (application windows and containers), menus attached to
windows when a layout has no global menu, an Active Application popup that
opens under its widget and names the application properly, and a repaired
Bliss taskbar; then, that contained windows shrink to a docked-dialog
handlebar with miniature controls and that the mouse wheel rolls chrome up.
Commits `9b12cc28` (ADR-0129), `7dad9e78` (ADR-0131), and `6bce96c3`
(ADR-0124 amendment and ADR-0130) carry the product work, and `64964838` pins
`0.1.0_pre20260910-r10`.

### Window and container chrome settings (ADR-0129)

Appearance gains a Windows tab. It holds two live previews, each drawn by the
real renderer, and four choice rows under each:

- **Application windows** preview through `AppearanceWindowPreview` (the shared
  decoration painter). Rows: button style (theme, lights, flat, glyphs), side
  (theme, left, right), visible buttons (all, minimize and close, close), and
  title alignment (center, left).
- **Containers** preview through the new `AppearanceContainerPreview`, which
  lays out a two-member container with the compositor's `ChromeLayoutEngine`,
  paints it with `ChromeRenderer`, and paints each member's native title bar
  with the shared painter. Rows: button style (theme, lights, flat), side,
  tab order, and symbol visibility (theme, always, on hover).

Eight `appearance.*` schema v2 keys carry the choices. Every default reproduces
the shipped chrome; `qindaqt.decoration-painter` pins that for every theme in
`data/themes`. Container chrome previously ignored the theme and always used the
Qinda macOS style. It now follows an authored `decoration` block
(`DecorationSpec::authored`), so Bliss containers match Bliss windows while
unauthored themes are unchanged. The compositor reads the keys on a
purpose-scoped Settings1 client, emits `containerStyleChanged`, and
`KWinHybridSession::setChromeStyle` replaces the fixed macOS style. Window
arrangement reaches the KDecoration plugin through the published chrome map
(`buttonSide`, `buttons`, `titleAlignment`, each omitted at its default), and
the plugin rebuilds its button group when the arrangement changes.

Operational notes: the compositor and decoration changes load at the next
login. Restart the resident `qindaqt-settings-service` before launching the new
Settings application, because the Appearance route now scopes the eight keys
and an older service rejects the whole scoped snapshot.

### Contained-window handlebar and wheel roll-up (ADR-0131)

Container members draw a 14 px handlebar instead of a full native title bar:
title color, a centered grip, miniature stoplights in 12 px hit cells on the
effective button side, and a "more" control (a KDecoration `Custom` button)
that opens the QindaQt window menu. The compositor's `memberTitleHeight`
equals the handlebar height. A modifier-free vertical wheel over a container's
title row, tabs, controls, or a member handlebar rolls the container up (away)
or down (toward) through `HybridChromePointerRouter::pointerWheel` and the
existing shade path; over an ordinary title bar the decoration rolls that
window. Both load in the compositor, so they need the next login.

The handlebar is responsive down to a documented 108-logical-pixel supported
minimum. `layoutMemberHandle` now returns the miniature button targets,
centered grip, and button-free native drag rectangle as one value consumed by
both `paintMemberHandle` and live `QindaDecoration` geometry. At that minimum
the grip contracts to 8 px without entering the left- or right-side controls;
at roomy widths it remains 36 px. Smaller geometry reports an incomplete
layout and omits the grip instead of drawing over an action. The focused
`qindaqt.member-handle-layout` row covers both chrome styles, frame states,
geometry invariants, and handle-only pixels without touching a live compositor.
Exact candidate `1e9a6b43` received independent GLM acceptance and is integrated
as `ca32dd1a`; the manager's warning-fatal affected build and all eight focused
decoration/hybrid-chrome rows pass on the integrated tree. Installed/live
compositor adoption remains a separate release action.

### Bliss Luna taskbar repair (ADR-0124 amendment)

The Luna bar no longer paints cream chips: `lunaMode` reaches every applet
chip, which turns transparent with a translucent hover. The start button sizes
to its bold italic label. A lighter blue tray well holds the end zone, the
clock is plain white Tahoma, and the notification button shows the real
`notifications` glyph in white. The task list honors `grouping: "never"` for
the first time: member windows of a container get their own buttons, and
clicking or closing a member button acts on that window only.

### Window-attached menus and Active Application popups (ADR-0130)

The shell owns `com.canonical.AppMenu.Registrar` only while the adopted layout
contains a global-menu applet that actually renders; a side-edge instance or a
policy denial does not count. Startup and `adoptLayoutProfile` run the same
check, and re-adopting the same layout keeps the owner. `qindaqt`,
`macos-inspired`, and `unity-inspired` host the registrar; the other eight
stock layouts keep menus inside their windows. Qt does not export
`QDBusMenuBar`, so the platform theme checks for a live registrar owner each
time a menubar is created and only then defers to Qt's generic theme, whose
once-per-process cache is therefore filled only while a registrar exists. A
menubar keeps its mode until its application recreates it or restarts.
First-party applications show their in-window menu again when the registrar
owner disappears. Clamping stale top-level indices removed a TypeError flood
when focus moved to an application with fewer menus.

Every `ControlPopupFrame` popup opens flush against its widget: below it with
left edges aligned on a top panel, above it on a bottom panel, beside it on a
side panel, sliding along the panel to stay on the output. A Wayland panel
never learns its screen position, so on an offset dock the clamp can lag; the
compositor still keeps the popup on screen. Task rows resolve names through
the desktop-entry resolver (exact id, case-insensitive id, `StartupWMClass`,
reverse-DNS tail, reported class, then the last id segment), so the Active
Application label and heading, task buttons, tooltips, and command search show
"Terminal" instead of `org.qindaqt.Terminal`.

Open question: in `minimal`, the command palette lists no menu actions because
no applet hosts global-menu data. Whether the palette should count as a host
is undecided.

### Verification and installation

Gates on the combined tree before packaging: a full `sys-dev` build at
`-j24` finished with no failed steps; 158 focused shell, task-list,
global-menu, app-shell, platform-theme, desktop-controls, launcher, and
start-menu rows passed together; 10 decoration, theme, and Appearance rows
passed again; and `tools/validate-docs`, strict MkDocs, and `git diff --check`
passed. `check-source-shape` reports only pre-existing errors in touched files:
`shellruntimeapplication.cpp` (693 non-blank lines, one more than before;
`initializeRuntime` unchanged at 186 lines) and `TaskListApplet.qml` (478,
up from 469).

`-r10` merged at 10:29 in about eight and a half minutes, serialized behind
the wave build lock. The live shell respawned on it without a logout, and the
settings service and portal were stopped so D-Bus reactivated them. On the
installed desktop the r10 shell owns the AppMenu registrar for the `qindaqt`
layout, Settings1 answers from the new service, and the shell has logged no
TypeError or ReferenceError since the respawn; the 723
`GlobalMenuApplet.qml:262` TypeErrors in the session log all came from the r9
shell. Offscreen renders of the installed layouts through
`qindaqt-shell-preview` show the Bliss bar with transparent chips, the tray
well, and white glyphs, while the `qindaqt` render is byte-identical to r9. A
capture of the live desktop shows the global menu, docks, and wallpaper intact
on both outputs. The compositor-side work (container handlebars, wheel
roll-up, window button arrangement) loads at the next login and has not been
seen on the installed desktop yet. Active Application popup placement and
naming are covered by the offscreen desktop-controls rows rather than a live
check, because a live check would switch the user's layout.

Operational notes: `safe-visible output fallback: output 'HDMI-A-1' scale
differs` keeps logging at its pre-r10 rate. During verification a manager
ctest run leaked an offscreen `qindaqt-terminal` on a private bus that held the
first wave lock file; the wave helpers now close the lock descriptor for every
payload and use `lanes/gap-wave/build-v2.lock`. The auto-mode classifier
refused to kill the leaked process, so it stays until the user ends it.

### Gap wave: five GLM 5.3 Flash lanes

After this checkpoint the user started five parallel GLM 5.3 Flash lanes in
kimi-code. Each works in its own worktree under
`~/work_SPaC3/container-wm-workers/gap-*` on a `gap/*` branch based
on `7dad9e78`:

| Lane | ADR | Outcome |
|---|---|---|
| `gap-lock-screen` | 0132 | Lock on wake, unlock grace, lid and power-button actions, one Meta+L owner, private lock proof |
| `gap-portals` | 0133 | Every portal family routed and pinned, Secret to gnome-keyring, private frontend routing proof |
| `gap-input-shortcuts` | 0134 | Settings Input route: pointer and touchpad, keyboard and layouts, global shortcut editor |
| `gap-keyring` | 0135 | gnome-keyring adopted as the Secret Service provider, password-store selection fix, provider contract test |
| `gap-night-light` | 0136 | Night light section in Display over KWin's nightlight plugin and knighttimed |

The prompts are `builds/qindaqt/lanes/gap-*/PROMPT.md`, and the shared rules
are `builds/qindaqt/lanes/gap-wave/WAVE.md`. Every lane lists its owned paths
and exact additive anchors; the ADR index and nav rows collide on purpose.
Builds and tests go through `lanes/gap-wave/bin/qq-*`, which serialize every
compile, test run, and emerge on `lanes/gap-wave/build-v2.lock` at `-j24` and
run tests without the live display, session bus, or XDG homes. Each lane ends
by writing `lanes/<lane>/RESULT` (`HANDOFF <sha>` or `BLOCKED <reason>`) and
`lanes/<lane>/HANDOFF.md`; `lanes/gap-wave/status` prints one line per lane.
Integration merges all five, applies their packaging requests (gnome-keyring,
gcr, and knighttime in RDEPEND are expected), and cuts the next revision.

## Desktop outage repaired; Bliss Luna installed (September 11)

The user reported a dark desktop on the night of September 10: green
wallpaper, a dock with only the launcher, no Appearance route, and no way to
select the new Bliss Luna set. The session journal held the cause: every
activation of `org.qindaqt.Settings1` ended with
`corrupt-user-overrides: ~/.config/qindaqt/settings-v2.json:
services.terminalRestoreTabs: setting is not defined by schema version 2` and
exit status 3. That key is defined only by the terminal lane's worker trees
and reached the shared user file at 19:36; the installed `-r4` service then
refused to start, and because the shell, the KWin plugin, the appearance
portal, the Settings application, and every bundled app activate Settings1 on
demand, one entry took the whole desktop down. The file was backed up as
`settings-v2.json.bak-20260910-terminalRestoreTabs`, the key removed, and the
running shell recovered within seconds without a logout.

Four package revisions followed, all merged with the user's passwordless
sudo and adopted live:

- `-r5` (pin `60b1b5e1`) ships the Bliss Luna option set (ADR-0124,
  ADR-0125) and ADR-0126: Settings1 now loads the user document with
  `DocumentValuePolicy::DropInvalidValues`, ignoring and logging entries its
  schema cannot normalize (`ignored-user-override`) instead of exiting.
  Structural corruption, the profile document, and transactions stay
  strict. Seven settings suites cover both policies; the rebuilt binary
  stays up on the exact host file that `-r4` rejected.
- `-r6` (pin `e1afc941`) installs the `QindaQt.Shell.DesktopSurface` files,
  which `-r5` compiled but never staged; the nested DesktopVirtual harness
  inventory stages the same module.
- `-r7` (pin `cd7b7b3b`) links the module's static plugin into the
  production shell. Qt links a static QML module's plugin only when its
  import scan sees an `import` in the target's QML files; the desktop
  surface is reached solely from C++ (`QQmlComponent::loadFromModule`), so
  neither the installed nor the build-tree shell ever carried the plugin
  instance and adopting `qinda-bliss` logged `No module named
  "QindaQt.Shell.DesktopSurface" found` on every output. The shell capture
  matrix could not catch either defect: `qindaqt-shell-preview` is a
  panel-only renderer that never links the desktop surface, so the
  `qinda-bliss-1080p` row renders the Luna taskbar without desktop icons.
  Covering desktop icons in a gate is open work.

Live refresh followed the September 10 contract: only the shell PID received
`SIGTERM` and the session supervisor (PID 2197351) replaced it (`-r5` shell
2224953, `-r6` shell 2247624, `-r7` shell 2270066); the resident settings service and the
appearance portal were killed so D-Bus reactivated them on the new binaries;
the Settings application was relaunched with the session environment.
Compositor 2197229 and every application kept their identities. A D-Bus
transaction selecting `qinda-bliss` for theme, wallpaper, and layout was
adopted live: the Luna taskbar with start button, quick launch, task buttons,
tray, and clock replaced the dock without a restart. The user's own
selection (`qindaqt` layout, `qinda-dusk`, `compile-club`) was restored
afterwards.

Two facts for whoever picks this up next. First, the appearance resolver only
honors the chosen theme when it matches the preferred color scheme
(`appearance_resolver.cpp`), so Bliss, a light theme, needs the scheme set to
Light or System; with Dark selected a compatible dark theme is used silently.
Second, the Luna window chrome lives in the KDecoration and KWin plugins and
takes effect on the next session login, not through a shell-only refresh.
What wrote `services.terminalRestoreTabs` at 19:36 was not identified; the
ADR-0126 guard makes a recurrence harmless. The host stays on `-r7`; the
follow-up that silences the desktop applications menu's startup
`TypeError` (one line per application row per output) is committed on
`main` and rides the next checkpoint.

## Appearance overhaul: one painter, real previews, real tabs, and the Accessibility route (September 11)

The interrupted September 11 session's Settings work was completed,
verified, and committed in this section's state. Two ADRs govern it.
[ADR-0127](wiki/adr/0127-preview-window-chrome-and-toolkit-through-one-painter.md)
extracts `src/decoration_painter` (`QindaQt::DecorationPainter`), the
KDecoration-free painter that now renders the live compositor chrome, the
KWin plugin, and the new `AppearanceWindowPreview` item in the Appearance
route — the preview paints the previewed theme through the same functions
the compositor uses, plus the real Fusion `QStyle` over the projected
palette, so theme cards show the window and toolkit before Apply. Settings
therefore hosts the widgets application class without creating any widget
window. [ADR-0128](wiki/adr/0128-accessibility-settings-route.md) adds the
eleventh built-in route, `accessibility`, scoped to the four consumed keys
(`highContrast`, `reducedMotion`, `reducedTransparency`, `textScale`) on
its own Settings1 transport, with draft/per-key Apply and a boundary scan
that rejects any source naming the unconsumed `accessibility.screenReader`
key. The Appearance destinations are now a real
`QindaQt.Controls` `TabBar`/`TabButton` strip (glyphs, accent indicator,
tooltips; public Controls count guarded at nineteen), the sidebar exposes
glyph-first navigation, and visible explanatory paragraphs moved into
accessible descriptions and tooltips.

Source-shape compliance was finished in this pass: the preview's
`paintToolkitSample` was decomposed into per-row painters behind a shared
`ToolkitSampleContext`, the page test's stub model moved to
`stub_appearance_model.h`, and `settings_center` `main()`/`Main.qml` were
brought back under the file/function limits that the route additions had
pushed over. The compositor chrome-palette test target needed the painter
linked (it compiles `chromeappearancepalette.cpp` directly).

Gates on the committed tree. Full dev build green after two environment
repairs (below). Affected ctest rows: 53 of 55 pass — decoration-painter,
appearance values/preview/model/page, all five accessibility rows
(model, page, boundary, boundary-poison, installed-route), route registry
and navigation (eleven-route assertions), app-route-construction,
chrome-appearance-palette, controls behavior + source policy +
installed-import + 26 visual baselines, app-appearance resolver and
controller, portal-appearance-policy, and the hybrid decoration rows. The
two failures are pre-existing and unrelated to this change:

- `qindaqt.controls-font-pinning`: fontconfig substitution resolves
  QindaQt Sans to a host-installed Inter (20 Inter files present on this
  host). The test is pure QtGui substitution and untouched by this change.
- `qindaqt.settings-app-installed-routes`: this row has never passed in
  this checkout (recorded below since September 10). This pass repaired
  one real harness defect inside it — the poison sandbox's
  `XDG_RUNTIME_DIR` sat under the deep build prefix, so binding
  `wayland-0` overflowed `sun_path`'s 108 bytes and crashed the staged
  executable before it could report anything; the runtime dir now lives at
  a short binary-tree root. That surfaced the actual remaining premise
  defect: the poison phase expects exit 3 from withholding the installed
  Appearance module, but the staged executable links
  `qindaqt_settings_appearance_qml` (unchanged since before this program's
  September lanes) so the route's QML resolves from embedded `qrc:`
  resources and the import cannot fail. The phase that can work this way —
  the Accessibility module, which is not embedded — passes its new poison
  cycle. Making the embedded-module phases meaningful again belongs to the
  settings/release lane.

Environment repairs for whoever builds next. First, `build` in this
checkout is a symlink to `work_SPaC3/builds/qindaqt/container-wm`; the
current Qt 6.11/CMake AUTOMOC computes moc includes lexically through the
symlink, so any freshly regenerated autogen (display_writer was the first
victim) emits `../..` paths that resolve through the physical layout and
fail. Reconfiguring with the binary directory spelled physically
(`cmake -S <source> -B ~/work_SPaC3/builds/qindaqt/container-wm/dev`)
makes generated includes resolve; the dev tree is now configured that way,
so plain `cmake --build ~/work_SPaC3/builds/qindaqt/container-wm/dev`
is the working invocation. Second, `mkdocs` lives in
`work_SPaC3/builds/qindaqt-docs-venv/bin/mkdocs`; `mkdocs build --strict`,
`tools/docs_validation.py`, and `tools/validate-docs` (235 documents) all
pass on this tree. `tools/check-source-shape` reports no violations in any
file this program touched; the remaining file/function-line errors
(audio service, shell runtime, task list, bluetooth applet, panel
geometry, kwin hybrid session) belong to untouched lanes.

The new work is not yet packaged: the host still runs
`0.1.0_pre20260910-r7`, and the next checkpoint (r8) should pin the commit
recorded here. Nothing is pushed.

## Bundled applications on stock Qt 6 (September 10)

[ADR-0116](wiki/adr/0116-build-bundled-applications-on-stock-qt6.md) retired
the custom token UI for bundled applications and scoped QST-1/`QindaQt.Controls`
to system surfaces (shell, panels, Settings, Settings Center, Welcome). All
four bundled apps now render with stock Qt 6: the QML apps (Calendar, File
Manager) use stock QtQuick.Controls over the platform-theme palette; the
widget apps (Terminal, Text Editor) take palette/fonts from the Qt platform
theme (ADR-0115) with no token projection or application QSS. AppShell
lifecycle, action catalogs, and the fail-closed global-menu export are
unchanged seams.

Commits on `main`, each verified at its own tree:

| Lane | Commits | Content | Focused rows |
| --- | --- | --- | --- |
| Decision record | `40bd202c` | ADR-0116 + re-scoped coding-practices, module boundaries, controls gate docs | docs gates only |
| Calendar | `737ebf27`, `34013338` | untracked app stabilized and committed; stock-Controls conversion; real event editing (RFC 5545 revision, stable UID) + details pane; orphaned tests registered; wiki page; ebuild component + kcalendarcore | 12/12 |
| File Manager | `337edf3a`, `5d54c653` | stock-Controls conversion; clipboard cut/copy/paste, drag-and-drop, properties dialog, bounded recursive search through the identity-checked mutation layer | 31/31 |
| Text Editor | `504ff587`, `942b13e3` | chrome de-projection (platform theme + Fusion); printing (dialog-free PDF seam for tests); bounded crash-recovery autosave with explicit Restore/Discard consent | 27/27 |
| Terminal | `b8cfa02a`, `92cd4575` | chrome de-projection; opt-in session restore (profile id + cwd only, consume-on-launch); OSC-8 pinned unsupported with qtermwidget 2.4.0 header evidence | 24/24 |
| Gate fix-ups | `dc992d63` | font-bootstrap wiring gate re-scoped to ADR-0116 call set; Terminal `main()` decomposed under the source-shape limit | 25/25 (terminal + font wiring) |

Full Debug build passes under `-Werror`. `mkdocs build --strict`,
`tools/docs_validation.py` (221 documents), and `check-source-shape` pass with
no findings in the program's paths.

### Coverage limits at handoff

- Full-suite close-out (804 rows, `WAYLAND_DISPLAY=qindaqt-0`): 789 pass.
  The 15 failures decompose as: one stale harness expectation in
  `qindaqt.apps-native-material-matrix` caused by the editor capture rename —
  **fixed and passing in `931d2ddd`** — and 14 rows outside the program's
  ownership, all environmental:
- The five `qindaqt.settings-*-installed-route` package rows fail in this
  checkout for an environmental reason that predates the program: the
  system-wide Portage installs (September 8/9) placed `QindaQt/SettingsApp`
  modules in `/usr/lib64/qt6/qml`, so the relocation-poison stage borrows the
  host-installed module instead of failing closed on the staged prefix
  (proven by `QML_IMPORT_TRACE`: `locateLocalQmldir ... found at
  "/usr/lib64/qt6/qml/QindaQt/SettingsApp/Color/qmldir"`). The staged package
  itself is unchanged; the harness assumption "only the staged prefix can
  provide the module" no longer holds on this host. Release/settings lane
  should run these rows in a host-unset environment or teach the check to
  mask the system QML root.
- `compositor.kwin-shell-window-actions`, `compositor.kwin-plugin-dependency-contract`,
  and `session.parent-wayland.weston-headless` need a live installed
  compositor D-Bus service or a full nested stack on this host — the same
  environmental class commit `e0c7ff78` documented for the compositor lane.
- The seven `shell.notification-live.*` rows fail inside the nested session
  harness (`org.qindaqt.Display1` exits status 3, `org.freedesktop.systemd1`
  activation unavailable); the program touched no notification, shell, or
  display-service code. Routed to the shell lane with this evidence.
- Display-dependent rows (fonts coordinator, display-settings-model,
  clipboard-applet) require the session socket (`WAYLAND_DISPLAY=qindaqt-0`)
  and pass with it set.
- Editor printing claims the dialog-free PDF seam and offscreen rows only;
  physical printers are unqualified. Terminal restore persists profile id and
  working directory only — never scrollback or command content. Calendar
  reminders fire only while the app runs; no CalDAV/tasks/attendees. File
  Manager per-volume Trash, mounts, network locations, preview pane, and
  open-with remain open (S4–S5).
- The r1/r3 desktop ebuilds pin pre-program commits.
  `packaging/gentoo/gui-wm/qindaqt-desktop/qindaqt-desktop-0.1.0_pre20260910.ebuild`
  pins `80760ece` (`0e44c65b` plus the installed-calendar RPATH repair) and
  is installed on the host: emerged 2026-09-10 after the operator
  archive/digest flow; the first pin (`0e44c65b`) surfaced and fixed the
  calendar's missing AppShell RUNPATH. The calendar lane already updated the
  apps ebuild component set and the ADR-0096 component list.

## Bundled-apps installation and live shell refresh (September 10)

`gui-wm/qindaqt-desktop-0.1.0_pre20260910` was emerged twice on the host with
the user's sudo authority. The first merge (pin `0e44c65b`) installed the four
stock-Qt6 apps, but the offscreen smoke probe caught `qindaqt-calendar`
failing to resolve `libqindaqt_app_shell.so`: the calendar target carried the
default `$ORIGIN:$ORIGIN/../lib64` RUNPATH, which cannot reach the AppShell
backing library under the QML module directory. `80760ece` repaired the
RPATH and backing-library component repeats and added the missing staged
`qindaqt.calendar-installed-runtime` probe (calendar rows 13/13). The ebuild
was re-pinned (`3534c12c`) and the second merge completed cleanly; all four
installed binaries then printed usage and resolved their libraries
offscreen, with the calendar's RUNPATH reaching
`/usr/lib64/qt6/qml/QindaQt/AppShell`.

With the package on disk, the running session was refreshed without logout:
a PID-fenced SIGTERM to shell `1061879` (old deleted executable, parent
supervisor `483526`) let the paced supervisor contract replace it with shell
`1326414` on the new package about one second later. Compositor `483462` and
supervisor `483526` retained their identities, all 15 terminal processes
survived, and the stale file-manager instance `492310` was closed; new
application launches pick up the installed binaries. The old "one recovery
per session" constraint does not apply: the installed supervisor source
(verified at `0eda78ef` and current `main`) schedules paced replacements
with a backoff that resets after 30 stable seconds, with no per-session cap.

Two environment-only test artifacts remain, both pre-existing and unrelated
to the product payload: the `qindaqt.settings-*-installed-route` rows now
fail in their staging harness on a >108-byte unix socket path under this
checkout's build prefix (the relocation-poison borrowing that motivated
their earlier failure is gone with the matching install), and the nested
compositor/notification rows still need their live harness.

## Live shell refresh without logout (September 8)

After the verified r1 installation, the user requested a refresh while keeping
the current desktop, terminals and another Codex session alive. The running
supervisor was first matched byte-for-byte to the retained signed prior package;
its source includes the paced shell recovery contract. A PID-fenced SIGTERM was
sent only to the shell. The supervisor replaced shell `3481253` with `3892384`,
whose executable matches the newly installed package. Supervisor `3481239` and
compositor `3481176` retained their identities; all 52 captured terminal/Codex/
related processes survived unchanged at the immediate check. The new shell owns
the tray watcher, and Gabbee re-registered its existing item.

This refresh adopts the new shell/tray UI without logout. It does not reload the
compositor plugin, restart existing applications or replace the inherited
session environment. New File Manager processes load their installed browsing
changes. Compositor changes and session-wide Qt theme defaults still require a
later login. Evidence lives in `.cache/hot-shell-refresh/`.

The user clarified that Settings, widgets and panels should retain their
current appearance. The remaining appearance/usability criticism is specific to
File Manager; do not infer authorization for a broad Qt control reskin.

## Verified Portage delivery (September 8, r1)

**Installed:** `gui-wm/qindaqt-desktop-0.1.0_pre20260908-r1`, built from immutable
runtime `44d83ff53399d42df7ad30338515b72cf04acc67`. Independently reviewed
package candidate `f648effa` is integrated at `4d453768`. The solve updated only
QindaQt; KWin and all backend dependencies remained unchanged. Compilation
finished through Portage with 24 concurrent jobs after preserving and resuming
the objects from the initial six-job invocation.

Portage verified the new binary package's full integrity and signature before
installation. All 1,070 installed payload files match its bytes/symlink targets
and are owned by the new VDB entry. The installed Qt platform plugin passes all
five private-bus/offscreen test cases for live palette/font updates and owner
recovery. The payload includes the native KWin plugin, decoration, shell,
services and bundled apps. The prior signed package is retained for rollback.

The original session, shell, compositor and captured terminal processes retained
their process start times. No service, app or desktop restart was performed.
The user can now log out and back in to load the new code. Installed-byte and
private-fixture evidence does not establish live third-party tray actions or
resolve the unconfirmed duplicate grouped-window report below.

Evidence is preserved under `.cache/tray-package/.cache/`: the Portage build,
24-job resume and install logs, `r1-payload-verification.json` and
`r1-installed-verification.json`. The signed package is
`/var/cache/binpkgs/gui-wm/qindaqt-desktop/qindaqt-desktop-0.1.0_pre20260908-r1-1.gpkg.tar`.
The combined 31 focused gates, strict MkDocs and 218-document link check pass.
The source-shape checker still reports the pre-tray `EntryGrid.qml` `qsTr`
function-span false positive; no unrelated source refactor was included.

## Focused tray and shared Qt appearance repairs (September 8)

Independently accepted tray candidate `06bc22ca108076f647cc4fc703b9dc28bdf5708f`
is integrated at `c82c60c4`. Tray context menus now consume application-exported
DBusMenu actions through the existing shared client, including checked actions,
submenus and configuration-window requests. Primary/middle clicks now reach
the item; menu-only activation, wheel input and actual global coordinates are
forwarded. Existing tray styling remains in place. All 25 tray/shared-menu tests
pass, including relocated package checks and two offscreen full-stack fixtures
with exactly one configuration action. Native QTest input lacks a compositor
popup-grab serial, so these captures are explicitly offscreen evidence. Gabbee's
menu export was inspected read-only; no live third-party action is claimed.

Independently accepted Qt candidate `bf5d9c965c79c6c261413898a3fe0a6f7a3c9e68`
is integrated through `746645f4`. The additive Qt platform theme shares the
existing palette, fonts and icon theme with standard Qt applications, preserving
explicit application and user overrides. Existing first-party skins, QSS,
layout, compositor and backend dependencies are unchanged. Five focused Qt and
session gates pass, including a relocated plugin, live Settings1 changes and
preservation of Qt-owned native service delegation. This does not qualify every
third-party custom UI or Qt 5 application.

The combined production shell and Qt platform plugin build and all 31 tray,
shared-menu, Qt platform and session-environment gates pass on `746645f4`. Strict MkDocs and
the 218-document link checker pass.

The user's current direction is to preserve the desktop they already like and
repair specific problems. Useful targeted KDE dependencies, including PowerDevil,
remain authorized. A compositor fork, dependency purge and broad application
reskin are outside this delivery. The separate unfinished QWidget styling
candidate `f6115476` is not integrated. These repairs are installed in the verified r1 Portage package above; no
session restart has been performed.

## File Manager browsing comfort (September 8)

Independently accepted candidate `3117fedd4854849b7411942bd836f32bc7638de3`
adds draggable overflow scrollbars, Ctrl+wheel and keyboard icon zoom, direct
Details/Icon view shortcuts, keyboard paging and type-to-select, mouse history
buttons, and a current-folder name filter. Toolbar and Places surfaces are flat;
compact windows retain Forward navigation. Selection identity survives filtering,
zoom and view changes. Zoom and filtering remain session-local presentation of
the existing directory listing, without introducing filesystem or persistence
contracts. Repeated view commands remain idempotent.

All 28 File Manager CTest rows pass, including the disposable installed-runtime
and private-bus menu tests. Twelve private native captures cover compact, light,
dark, high-contrast, Details and large-icon layouts at observed 100%, 125% and
150% output scales. Strict MkDocs and the 215-page documentation link check pass.
The exact candidate received independent source, regression and visual review.
These changes are installed in the verified r1 Portage package above.

The broader daily-driver request remains open: standard file clipboard
operations, drag-and-drop, properties, recursive search and the remaining
mount/network roadmap are not completed by this browsing slice. See the
[File Manager contract](wiki/apps/file-manager.md) and
[testing harness](wiki/development/testing-harness.md).

## Dock container identity repair (September 8)

Accepted candidate `a14ec749e1cfbd8ef548f49a098b530c115d22a4` gives grouped
task entries a stable symbolic stacked-window icon in the chosen container
color. Successful container rename/color edits now invalidate shell task facts,
so a chrome-only repaint cannot leave stale dock appearance. Independent review
accepted the exact candidate after both fixture findings were repaired; all
21 focused task-list CTest rows and strict MkDocs/link checks pass.

The compiled QML regression injects grouped facts and verifies four dock/taskbar
orientations, rendered color pixels, representative changes, detach projection,
and stale/suppressed member action rejection. It does not execute real tab/tile
merges. The user-reported extra live member entries remain unconfirmed: source
grouping already suppresses them, the running shell matches its installed
executable, and the production session has no development snapshot endpoint.
The repair is installed in the verified r1 package above. No restart or
native-session convergence is claimed.

## First-party material and window ownership checkpoint (September 8)

Runtime source `c1952e90a84005aa3ce3aee07cea1b6d89b6a35c` implements the
reviewed redesign. Editor owns one document per ordinary window, with independent
close consent, restore inventory and exported menus. File Manager defaults to a
visual grid with bounded asynchronous image thumbnails, concise breadcrumbs and
original artwork. Terminal retains one PTY per window and now has independently
readable ANSI, search and profile-dialog colors. All three use themed icons;
QindaQt containers retain exclusive ownership of grouping, tabs and splits.

Pearl, Smoked Plum and Velvet replace the built-in palette values while keeping
persisted theme IDs. Shared icons, opaque reading surfaces with translucent
highlights, confirmed font/accessibility inputs and high-contrast fallbacks are
covered by ADR 0109–0112. Existing accepted ADR 0098–0107 remain unchanged.

The full native Debug build passed with 24 parallel jobs. The final application
and shared-runtime selection passes 121/121. Fresh native app fixtures pass all
four observed output rows: 1080p 100%, WUXGA 100%, 1440p 125%, 1080p 150%, including
compact, light/dark/high-contrast views and actual Terminal PTY input. Independent
reviews accepted the exact app candidates and inspected the repaired captures.
These artifacts live in the ignored `.cache/qq-material/build/dev` tree.

Broader verification is **not** a clean release-suite claim. TTY and socket-path
failures were rerun with offscreen defaults and a short private TMPDIR. Five
Settings installed-route poison checks discover ambient host QML modules; six
notification-live rows fail during isolated session qualification. Fractional
full-desktop topology checks reject mismatched geometry. These gates remain
separate from the passing app matrix; do not mark the entire desktop release
qualified from this checkpoint. Source-shape checks, 310 SVG validation, strict
MkDocs and the 215-page link checker pass.

The dated `gui-wm/qindaqt-desktop-0.1.0_pre20260908` recipe pins the exact runtime
source above. Its local source archive is Manifest-verified; no public source
push is implied. Portage's plan resolves one upgrade on this systemd host.
A signed rollback gpkg of the installed September 7 revision is retained using
the existing local signing key. The new package built successfully with 24 jobs. Portage's gpkg reader verified
its required signatures and extracted its payload for inspection. SHA256:
`a8a18ee6b8a87682f9ba3daf41d5359b489f123cf3c243525b89b53d8bd923a8`.
The extracted image passes the exact KWin build/install release contract;
Editor/Terminal resolve their installed themes and File Manager's production
mutation UI probe succeeds. The actual packaged Terminal shell confirms a real
PTY on stdin/stdout on private native Wayland, and the packaged Editor keeps a
fixture document window live. Normal-scale desktop 1080p/WUXGA/dual interaction and
both panel-visibility rows pass after the reviewed Gentoo `lib64` harness repair.
**Installed and verified:** at the user's explicit direction, Portage merged
`gui-wm/qindaqt-desktop-0.1.0_pre20260908` using the verified signed binary package.
The existing desktop and worker sessions were preserved. All 1,067 installed
payload files exactly match the signed package and have the expected Portage
owner. The installed File Manager production mutation UI probe passes; the
installed Editor opens a document on private native Wayland; the installed
Terminal executes a shell with real PTY stdin/stdout. The installed exact KWin
release contract also passes. Newly launched apps use the redesigns; existing
processes retain their loaded code until restarted. Fresh-login acceptance of
the entire desktop is separate from this completed app installation.
See the [Gentoo install procedure](wiki/development/gentoo-desktop.md).


## September 7 checkpoint complete

The installed Gentoo r1 checkpoint is released as `v0.1.0-pre.20260907`.
Named workspace restoration and daily controls passed installed-session checks.
Native CI run `34180153305`, job `101917487408`, passed the complete build,
staging, release contract, three static checks, and both mandatory native boots
on `dc8a54cc`. Product source remains the installed `8486e058`; subsequent
changes are tests, packaging, CI setup, and documentation. See the
[release notes](wiki/development/release-checkpoint-2026-09-07.md).

This closes the bounded active goal. New bundled-app design work may proceed
in its separate worktree. The broader hardware/performance/migration matrices
and unrelated CI failures are not represented as complete.

## Installed idle preference verified

The private installed-session writer check passed Settings1 default 10 → user
override 11 → default 10, revisions 0 → 1 → 2. The installed desktop-controls
process changed all three PowerDevil profile timeouts 600 → 660 → 600 seconds
without a diagnostic refresh call. The earlier real inhibition checks remain
separate evidence; this writer diagnostic does not exercise inhibition.

## Installed service refresh

The real KDE privilege prompt appeared in session 39 and was corroborated by
the user. Terminating the pending request removed it without disrupting the
desktop. Settings1 was still an obsolete pre-install daemon; after restarting
it, the ten-minute idle preference matches PowerDevil AC display-off at 600
seconds. Audio, Bluetooth, Network, and Power services also had deleted old
executables and were restarted successfully through their existing user units.

## Desktop-controls integration follow-up

Reviewed screenshot candidate `3b191acd` is integrated as `a5f1fdd8` and
`f8f0b504`; its input prerequisite was already integrated. Print now delegates
to Spectacle. The private installed-session proof captured and decoded a real
region image and observed volume increase with one shell feedback popup.
The installed package is now `0.1.0_pre20260907-r1`, built from exact source
`8486e0588e8dd8c21f176be162b53d81ee73a5b6`. Portage build and merge both passed.
The two-session workspace proof passed against the actual installed launcher
and plugin, without an artifact overlay. Its reviewed regression is integrated
at `83d07911`. The native CI boot checks and release tagging are complete.

## Earlier component qualification

Main `541cddef` contains the reviewed combined workspace and desktop-control
implementation. Save/Reopen is wired into the compositor; containers carry
names and colors, roll up into movable strips, and iconify as one dock item.
The final raise-only repair keeps shaded members hidden while bringing a
partly covered strip forward; explicit activation unrolls before focusing.
Its independent review accepted `61dce8be` after the live interaction proof.

The exact combined tree builds the production desktop and session probe.
Controls pass 16/16 focused CTest rows; workspace persistence, workspace UI
policy, and chrome-manager checks pass. Real private nested PowerDevil tests
pass native Wayland, portal Idle, and legacy ScreenSaver inhibition: each
holds display-off, then permits it after release. Documentation validation
covers 209 pages; strict MkDocs and source-shape checks pass. These results
do not establish installed-session acceptance.

The remaining acceptance work is two-session Save/Reopen through the real UI,
media keys and feedback, actual Spectacle capture, a privilege prompt, and
verification after installing the complete Gentoo package. The staged Terminal
has executed a shell command with both input and output attached to a real PTY.
The staged prefix is a test artifact, not a host installation.

External Calendar changes remain outside the integrated commit. Their three
CMake edits were restored exactly after the fast-forward. The schema retains
all three Calendar preferences alongside the new idle preference; a backup
stash and the original patch are retained in the manager's ignored scratch area.

## Gentoo development checkpoint installed; release acceptance pending

The full package pinned to `d1232e75` built successfully through Portage's
compile, install-image, and package phases. Compilation resumed with 24 jobs
at the user's request, preserving completed objects. The resulting gpkg is
25,098,240 bytes. Its image contains all three bundled applications, the
production shell, session launcher, desktop controls, KWin plugin, and
KDecoration plugin. Checked application/shell dynamic dependencies resolve;
the release contract verifies exact KWin 6.6.6 and both build/image artifacts.

The local overlay and package-specific keyword are configured. Portage's
host plan resolves the desktop package and replacement of the apps-only
package with all blockers satisfied. Apps-only was deselected without
uninstalling its files; a fresh rollback gpkg was created from the installed
apps. The binary package then merged successfully and replaced the apps-only
package. Portage CONTENTS confirms ownership of the desktop and app files.
The inactive QindaQt session was ended for the merge; SDDM and TTY workers
were retained. A fresh login uses this development checkpoint.

The installed Terminal launched its shell with real PTY input/output and
executed a proof command. This offscreen check is narrower than a complete
GUI acceptance run. The pending screenshot ownership repair requires a new
final source pin, and installed-session workspace/desktop-control acceptance
and the release tag remain open.

## Shell recovery integration

Reviewed candidate `cd951c65` replaces the destructive one-restart shell limit
with paced retries capped at 30 seconds. The notification host and applications
remain resident across repeated shell failures; initial startup failure,
explicit stop, host exit, and compositor death retain their terminal behavior.
The integrated process/activation/refresh gates pass 3/3, including the full
70-second supervisor test. The basic render-loop default and renderer diagnostics are also integrated;
a private OpenGL/llvmpipe run recorded the basic loop and all three shell roles.
Installation and physical-GPU qualification remain pending; the mitigation is
not a claim that the render-memory fault is repaired.

## Native release and Gentoo package definition integrated

Reviewed release candidate `8f676db7` adds the full desktop ebuild, exact KWin
source/ABI checks, native plugin build and boot CI, and release/upgrade guides.
The candidate's fresh full production build and two nested plugin boots passed;
the manager verified its build/install contract and remote KWin source objects.
The integrated documentation passes validation for 202 pages and strict MkDocs.

The reviewed ebuild and Manifest now pin integrated source `d1232e75`
(package integration `80d88779`). Archive size, both digests, and selected
production source bytes were independently verified. Any further accepted
production repair requires a new source pin and Manifest before installation.
Remote CI, the full Portage merge, installed-session acceptance and the release
tag remain pending. The definition is integrated; no new desktop installation
or qualified release is claimed.

## CI source-size blockers repaired

Kimi's product candidate `d4f65d84` and handoff `61c39519` passed independent
Luna review. The Global Menu action delegate is a registered and installed QML
component; Gabbee CMake rows and process-start helpers are split without
changing test names or startup order. The limits were not relaxed.
Root reran the integrated Gabbee units: 26 passed; the PTY suite ran 21 with
two documented real-sink skips. Candidate offscreen QML coverage passed 8/8.
The integrated checker now passes with zero errors after the Terminal startup
helper repair (`abe3413a`). That repair preserves profile/argument handling and
reduces `main()` to 179 lines. Remote native CI remains unpassed; no release
qualification is claimed.

## Terminal now leaves tabs and splits to containers

Reviewed and repaired candidate `e92243f0` removes the internal tab strip and
tab actions. New Terminal launches a separate process with the selected saved
profile and observed working directory. Root reran six focused window,
container, action-catalog and private-bus menu tests: 6/6 passed. The integrated
Terminal source/tests match that exact candidate; its dependent app-shell,
theme and settings sources have not changed since the candidate base.

The first review caught an obsolete menu action in the test fixture; the
repair uses `file.new-terminal` and the real private-bus activation test passes.
Combined release build and installation remain pending. The installed Terminal
still has the previous interface until the full Gentoo package is updated.

## Interactive Terminal fixed; Gentoo package installed

This supersedes the earlier Terminal installation claim below. The earlier
checks proved process startup and plain output, but missed the normal Gentoo
interactive prompt. Silent bell handling removed BEL, which also terminates OSC
window-title sequences; the renderer swallowed the prompt and later output.
Fix `3ec80588`, integrated at `89ad375d`, preserves PTY bytes and handles sound
only through parsed bell notifications.

The complete TerminalWindow regression now starts an isolated interactive Bash
with a BEL-terminated prompt, enters a command through widget keyboard events,
and verifies searchable output and painted glyphs. It passes on Wayland; the
real-widget suite passes 8/8 cases and six focused Terminal CTest rows pass.

`gui-apps/qindaqt-apps-0.1.0_pre20260907::qindaqt` is installed through Portage
from the immutable fixed commit. It owns File Manager, Editor, Terminal and
shared QML runtime files, declares slot-bound dependencies and is in world.
All 40 installed object checksums match Portage's CONTENTS. Executable RUNPATHs
resolve under `/usr`; no build/source paths or missing libraries remain.
The original `--buildpkg` attempt hit unconfigured local GPG verification; a
source-only resume merged successfully without changing binary trust policy.
Portage adopted the previously unmanaged files and reported no owning-package
collision. [Gentoo installation](wiki/development/gentoo-apps.md) documents updates.

A fresh installed Terminal launched with no options and published the normal
`user@qinda container-wm` shell title through the compositor inventory. It was
left open for the user at verification time; the later shell crash ended that session. Installed File Manager UI actions pass. Installed Editor
reports a 46 ms first frame and 17,160 KiB median PSS. Evidence and the fixed
window capture are under ignored `.cache/terminal-visible-install/`.

The main checkout contains unfinished Calendar edits owned by the separate
worker, so its full reconfigure currently fails on missing Calendar CMake files.
Those edits are preserved. Verification and the Portage build use the exact
committed snapshot, excluding that unrelated working-tree state. Documentation
validation and strict MkDocs pass for 193 pages; the previous three unrelated
source-shape violations remain outside this fix.

## Bundled applications installed — September 7

The primary assistant personally implemented and checked candidate `4dfbe5a2`,
integrated at `44fff730`. The user explicitly requested no delegated coding;
no independent worker review is claimed.

- Text Editor: line numbers, syntax highlighting, current-line and cursor
  position, Go to Line, undoable indentation, auto-indent, per-tab wrapping and
  zoom. KF6 SyntaxHighlighting is installed; ADR-0095 confines it to presentation.
- Terminal: preserve monospace fonts on theme changes, per-tab zoom, and new
  tabs in the active shell's current directory. Live PTY input/output and owned
  process-directory observation are tested.
- File Manager: Kimi's S2 plus the selection and keyboard repairs described
  below are rebuilt with the same integrated dependencies and installed.

Main passes **66/66** app CTest rows, including global-menu composition and
staged packages. Installed `/usr/bin` binaries match the main build. Native
Wayland launch checks pass for Editor and Terminal; Terminal's child confirms
TTY input/output and its working directory. Editor's installed offscreen first
frame is 51 ms and median PSS is 21,954 KiB, within the existing 400 ms/65,536 KiB
limits. The actual installed File Manager UI-action probe passes.

Evidence is in ignored `.cache/apps-integrated-*.log` and
`.cache/apps-installed-proof/` (hash manifest, launch logs, runtime measurements
and previous executable backups). Documentation validation passes for 191 pages,
strict MkDocs and whitespace checks pass. The source-shape checker still reports
three violations already present at base `67b61c61`: GlobalMenuApplet.qml length,
tests/session/CMakeLists.txt length, and `_run_inner_phases` length in
`tests/session/gabbee/gabbee_terminal_boot.py`. No new violation is introduced.

The existing desktop session was preserved. Launching an app again uses the new
binary. Kimi separately owns Calendar. File Manager's later icon/preview,
mounting and SMB slices remain on its documented roadmap.

## File Manager S2 integrated and installed

Kimi’s `0ab8cd75` plus primary-assistant repair `01e41ede` are integrated
at `0f280019`. The user requested the primary assistant do this personally;
no independent review of the repair is claimed. The original independent
findings are addressed by shared identity-based selection, navigation clearing,
list/grid keyboard parity, stable focus, and meaningful batch confirmations.
All 22 File Manager rows pass on the integrated tree, including real QML
actions, global-menu routing and staged installation. The installed executable
matches the main build and its actual `--check-ui-actions` probe passes.
Documentation, strict MkDocs and whitespace gates pass; the current source-shape
qualification is recorded above.

The Terminal and Text Editor follow-up is now installed, as recorded above.

## Bounded usability checkpoint complete

The September 6 reported-task checkpoint is complete and deployed. The final
requirement table and qualification limits are in [Task list](TASK_LIST.md).
The user confirmed setting the Samsung 4K monitor to 125% through Settings;
independent readback shows HDMI-A-1 scale 1.25, DP-1 scale 1.0 at x=3072,
and no pending transaction. The manager did not change that preference.

Both packages match their manifests, the shell and six services were refreshed,
and Settings plus its service and appearance portal run the new binaries. The
compositor plugin is byte-identical to the one already deployed for this session.
Closing tests pass 661/661; native interaction and hardware evidence are scoped
precisely in the task table. No additional feature work or logout is needed for
this checkpoint. File Manager S2 has since been repaired and integrated, as recorded above;
mounts and SMB remain later file-manager slices.

## Final dual-output diagnosis

Run `085a865f3f804842b342c06f088e0213` verifies actual member-title
hide/restore and group minimize/restore using the measured context-menu row
relative to its current anchor. The remaining scale failure is explained by
the exact KWin 6.6.6 source: its nested Wayland backend ignores requested
scale. Settings sends 1.25 correctly, while the nested output remains 1.0.
The source downloaded from upstream matches the local release archive byte
for byte. Physical preview/Keep/Cancel scaling evidence remains valid and
separate; no physical Settings-pointer cycle is claimed. See the
[testing harness](wiki/development/testing-harness.md) for the precise boundary.
The private run restored its frozen harness files and left zero survivors.

## Gabbee command shortcut activation verified

Private run `29894db03d7d49d2ad9766a346b3f181` passes all four phases
against the real KDE GlobalShortcuts backend. The actual Gabbee binding receives
exactly one command pressed and one command released callback from injected
F11 input, with the duplicate-observation window retained. This complements
the earlier push-to-talk F1 activation proof. User-specific F23/F24 bindings
and physical microphone transcription are outside these synthetic-input checks.

The manager also compared the newly installed compositor plugin with the
pre-install backup: they are byte-identical. The existing compositor session
already loaded the accepted changes; this refresh does not require a logout.
A fresh host screenshot was unavailable through both Spectacle and the
standard screenshot portal (response 2); no successful host capture is claimed.

## Installed checkpoint and component refresh

The user entered sudo credentials in a native terminal. Both installers
completed; independent post-install hashing matched all 1,077 QindaQt and
3,181 Sloom entries. The manager removed the temporary Display override and
restarted the six resident services. Every service returned a snapshot; no
recent user-service errors were logged. The shell restarted at 08:33 MDT on
September 7 as PID 2205657, with the original compositor and session preserved.
Settings, its D-Bus service, and the appearance portal were refreshed afterward.

Final running-desktop interaction checks and any required compositor refresh
remain outstanding. Installation is no longer blocked on credentials.

## Host shortcut configured

The manager configured this user’s previously unassigned note shortcut through
KGlobalAccel as Meta+Shift+F1. A preflight query showed no owner for that key;
readback returns `318767152`, and `kglobalshortcutsrc` persisted the sequence.
The previous configuration is preserved in `.cache/shortcut-note-host-binding`.
The running old shell still advertises the old default; the staged build has
the corrected card and default. This host check proves binding and persistence,
not physical key activation.

## Combined deployment prepared

The existing `.cache/session-checkpoint-current/install.py` now resolves to
a combined installer. It verifies both payloads before installing either:
1,077 QindaQt entries and 3,181 Sloom files/symlinks, including file modes.
The Sloom installer copies the complete package into a staging directory,
verifies it, then replaces `/opt/sloom-studio` while retaining the previous
directory as `/opt/sloom-studio.before-qindaqt-f459b0fd`. Both installers
write installation receipts and leave process restarts to the manager.
Verification-only execution passes; no system installation has occurred.

## Final native checks and Sloom package inspection

The compact Settings check is complete: run
`d7a0ca34b3234d3ea1de20b892756ef8` reaches Customize by keyboard and
reveals its tab after shrinking the window. A notification popup overlaps part
of the capture; the independent five-case Qt geometry test supplies the exact
viewport-fit evidence.

Sloom candidate `f459b0fd3b22e33047590ae5d307a6c410d3fc03` passed
independent source review and 20/20 focused tests. Native run
`a20d3aed75694d879a0a1cfab499c033` opens Help → About through real pointer
input with no duplicate window menu. The manager inspected the About capture,
verified successful cleanup, and compared all three changed production files
inside the packaged ASAR byte-for-byte against the accepted commit. Its SHA-256
is `1cc9658d2b57edf2d2826e6dab0017a21bbccc0075ea87f2fe0a8c91ce53e7ad`.
Live host withdrawal was not exercised; focused lifecycle tests cover fallback.
The additional package-review worker stopped at a provider usage limit; no
independent package-audit result is claimed.

QindaQt and Sloom installation, the legacy note binding adjustment, and checks
in the refreshed host session remain outstanding. The staged QindaQt payload
still passes 661/661 closing tests; sudo currently requires a password.

## Updated checkpoint and shortcut proof

The current integrated tree `29be28fd` passes the closing selection again:
**661/661**, exit 0, 129.73 seconds (`.cache/finish-closing-29be28fd.log`).
The new 1,077-entry payload `.cache/session-checkpoint-29be28fd` is staged and
manifest-verified; the previously supplied current installer now resolves to
it. No system installation has occurred.

The note default is now Meta+Shift+F1 because KWin already assigns Meta+F1 to
Desktop 1. Independent and integrated focused tests pass 2/2. Private run
`b752e061dc2a402f9729ab08b9606fca` proves the exact active/default binding,
then real keyboard input changes the dismissal preference false → true → false.
The manager inspected the visible card's full corrected shortcut label.
Existing remaps and disabled bindings remain preserved by the product. This
user's unassigned legacy note binding still needs deliberate configuration
with deployment. The run's overall failure was a separate compact-hook route
expectation; the shortcut evidence itself is complete.

Compact tab visibility is integrated at `1d6d00f1`, independently tested 5/5
and integrated-tested in all three navigation rows. Its final native capture
remains separate. The Sloom staged package now proves global Help → About via
real pointer input (run `b1bc50b9400d45168d7819393e06b70b`); its duplicate
local menu exposed an observer using a well-known rather than the required
unique exporter name. The isolated Sloom repair is being requalified.

## Menu labels and Settings native evidence

Integrated `575e30d2` keeps admitted top-level menu names complete while the
existing whole-entry `+N` policy handles limited space. The manager reviewed
exact candidate `8182b752`, independently passed 14 applet, 12 overflow and
3 vertical checks, and inspected the full `Tabs` label in private run
`5b76fbf122f043bbae405a34fd055ba1`. The integrated module build and all 10
menu QML/boundary CTest rows pass. This production change is not yet installed.

That run also provides inspected Appearance destination, Color capability,
Clipboard popup theme, compact route activation and Power controls evidence.
Power changed the timeout to 15 minutes and restored the original disabled/5
minute preferences. The overall run remains failed: Got it dismisses the note,
but Meta+F1 does not reopen it. The compact screenshot also exposes a distinct
remaining defect: keyboard selection reaches Audio without scrolling its tab
into view. Both are assigned focused follow-up work. Private files and both
temporary menu-library overlays were restored, with no surviving test processes.

Sloom's real exporter and native Help popup are verified in run
`fd96e399e6524357ac956c5e9ed886ca`; About action acceptance remains open.
The capture shows a duplicate local menu. A separate Sloom worktree is adding
consumption of the existing ADR-0077 hosting acknowledgment; no new QindaQt
protocol is needed. Failed hook calls and startup-only runs are not product
failure evidence.

## Updated closing suite passed

The integrated popup controls, Gabbee test registration and private font
configuration pass the updated closing selection: **661/661**, exit0,
129.78 seconds (`.cache/finish-closing-661.log`). The versioned deployment
payload is `.cache/session-checkpoint-375dc660`, with all 1,077 entries verified.
The previously supplied `.cache/session-checkpoint-current/install.py` command
resolves to that installer. System installation remains outstanding; the
Settings/Sloom native acceptance runs are the remaining active runtime work.

## Native Gabbee shortcut routing verified

Private run `bd01eade1a1442d7ac9bc4147ac293d2` passes 4/4 phases against the
real `/usr/libexec/xdg-desktop-portal-kde` backend. Both `push_to_talk` and
`command` register using private test bindings F1/F11. An F1 press/release
through the compositor keyboard path produces exactly one Gabbee push-to-talk
pressed callback and one released callback, with a duplicate-observation
window. Manager inspected the real backend executable evidence, registrations,
input route and callback events. This does not assert that the command binding
was activated or that physical microphone capture was tested.

Private font configuration `6b628be9` passes independent and integrated focused
checks (10/10 each), including real fc-match parsing. Its minimal environment
patch and fixture are copied to the frozen visual runtime with the original
file preserved under `.cache/fontconfig-frozen-backup`. The private shell stage
is refreshed to popup-controls `375dc660`; Settings visual acceptance is next.

## Popup controls follow the shared theme

Integrated `375dc660` completes the themed-button repair for Clipboard Close,
Bluetooth pairing Confirm/Cancel and Power profile/session actions. Root reviewed
the exact candidate and independently passed all 13 affected checks; the
integrated shell build and the same 13 checks pass. The existing availability,
accessibility and action guards are preserved. Strict MkDocs and documentation
links pass; final native visual capture and installation remain outstanding.

## Gabbee sink live acceptance passed

The real `gabbee.agent_input.AgentInputTextSink` passes both standalone and
group-member Terminal delivery in private runs `bd2ad5a9fa424203ab552f7075a90834`
and `6fbbe1a2f3f0485880eb4925cf057cf8`. Each run passes 11/11 phases, with
`method=agent-input`, successful non-uncertain delivery, separate unique Unicode
sentinels and actual shell-written files. Manager inspection independently
compared all four files with the expected bytes. Each sink session used the real
portal approval; direct helper sessions carried only framing keys and pointer
focus. Both runs clean up. This closes the terminal adapter delivery gate for
integrated `f23f6710`; it does not claim a physical microphone transcription test.

Native panel fast-click run `b9959bfb91df43e49b5a5d4568aafcb4` uses a measured
93 ms click at the lower File-label edge, retains the popup after release and
one second, then adds exactly one tab through New. Separate native captures
verify lower-edge Clipboard and Bluetooth popup opening. The top menu Tabs
label remains visibly elided and has a bounded repair owner.

## Gabbee sink candidate accepted for integration

Independent GLM review accepts exact `fc8723a1` after rechecking all three
blocking findings: the real external sink now sends the sentinel, the wiki
corrects its earlier host-uinput claim, and the unit/syntax rows are registered
with CTest. Source decomposition keeps the runner and collaborators cohesive.
Integrated verification passes all three CTest rows and 47 discovered
unit tests against the actual Gabbee checkout; strict MkDocs and link validation
pass. The live sink run remains required; the earlier direct-helper readbacks are
not substituted for it. The actual external Gabbee checkout now passes its
complete 187-test suite (one GI deprecation warning), beyond the 44 focused
checks previously recorded.

## Adapter and portal verification update

Gabbee focus restoration now precedes its terminal helper route; the applied
external source passes 44/44 focused checks, including failed focus restoration
and uncertain-delivery no-replay cases. Candidate `cd0d4465` proves byte-exact
Unicode PTY readback through the real portal helper in standalone and grouped
Terminal windows, twice. Inspection confirms this fixture calls the helper
directly, so it does not yet qualify the Gabbee text sink itself. That adapter
path is the next required proof, and the candidate remains unintegrated.

The live portal pair was refreshed without logout. Both connect to `qindaqt-0`;
the frontend identifies QindaQt and exports RemoteDesktop, GlobalShortcuts and
ScreenCast. The KDE backend intentionally retains its KDE-specific desktop
identity. Startup repair is integrated through `e360059e`, after independent review
and correction of backend facts and asynchronous restart wording. The integrated
session build and three supervisor/environment/refresh tests pass; strict MkDocs
and documentation links pass. The updated session binary still needs deployment.

## Closing suite and prepared system installation

The updated closing selection passes **660/660** on integrated `8179a0f9`
plus documentation-only follow-ups. The complete staged payload contains
1,077 files/symlinks, verified against its manifest. The prepared installer is
`.cache/session-checkpoint-current/install.py`; `--verify-only` validates the
payload without privilege, and running it with sudo installs the staged files
with backups and post-copy checks. It does not restart the graphical session.
The expired passwordless sudo grant prevents the manager executing this system
installation. The user-level Display service remains deployed and verified.

The Gabbee worker's claimed absence of a Weston backend and earlier portal
proof was disproved: `usr/lib/libweston-15/headless-backend.so` exists, and run
`2a2db7b6777e487b8694c5275d51443e` has an exact Unicode expected/readback match
with helper READY and exit0. Its remaining terminal proof has been redirected
to that known working private Weston setup; no environment blocker is accepted
on the contradicted report. Candidate `f1187bad` is preserved but unintegrated.

## Panel hit-target repair integrated

`8179a0f9` removes invisible interactive scrollbars from the panel's click
areas and corrects cross-axis allocation. The exact candidate passed 20
independent checks; the integrated shell build and the same 20 checks pass,
including lower-edge/corner menu clicks, status controls, vertical layouts,
overflow and dock geometry. Strict MkDocs and link validation pass. The
running shell has not yet been replaced, so the user still sees its old panel.

Gabbee's applied helper integration still has 41 passing focused tests.
The private terminal proof has not reached input delivery: its compositor
setup lacks the portal's screencast interface. The implementer is repairing
only that private launch configuration, using the earlier successful portal
fixture as a reference. No terminal insertion completion claim is warranted.

## Physical scaling verified and user-level deployment complete

Integrated `347eb03f` retains valid inventory events that arrive before the
independent apply acknowledgement. The repaired candidate passed independent
and integrated transaction gates (five groups each), strict MkDocs, and the
link checker. The physical HDMI-A-1 preview reached 125% and AwaitingConfirmation;
Cancel restored both displays and cleared the transaction. A separate Keep
cycle confirmed 125%, then a second confirmed change restored the original 100%
configuration. Evidence is in the manager's live-scale-proof result and
confirm-result artifacts. This is direct Display1/compositor evidence; it is
not a screenshot-based Settings interaction claim.

The service is now deployed to `$HOME/.local/libexec/qindaqt-checkpoint/` with
a persistent user systemd ExecStart override. Its bytes match the verified
build (SHA256 `3b58f66f14704fba247b2541df6e2e63322844e258dc314dd6141abaec841317`).
The temporary build-directory override and Wayland tracing were removed.
The system-wide `/usr/bin` copy has not been replaced: passwordless sudo has
expired. Session-startup refresh `7d2c8f8a` still awaits deployment.
No full graphical-session restart occurred during these checks.

## Live Display connection repaired — 2026-09-06 21:04 MDT

The old Display service PID 1780106 retained `WAYLAND_DISPLAY=wayland-0`
from KDE, despite the current QindaQt shell and Settings using `qindaqt-0`.
The systemd activation environment was already correct; it had not updated the
existing service. Restarting only Display at 21:04:35 produced PID 2012983
with `WAYLAND_DISPLAY=qindaqt-0` and a fresh public Display1 snapshot.
There was no logout. The session-lifecycle repair is integrated through `7d2c8f8a`, with independent
and integrated focused tests passing; its new session binary is not yet installed.
It refreshes Display and Clipboard after publishing activation environment to
prevent this mismatch. A subsequent physical preview exposed a second defect: Wayland
reports HDMI scale 1.25, but the QindaQt inventory remains at 1.0 and triggers
rollback. A further direct Compositor Outputs read proved its scale and
generation are correct. The transaction machine rejects observations during
Applying, so an inventory event preceding the independent apply acknowledgement
can be lost. The compositor-notification candidate was stopped; the transaction
ordering repair is assigned in `codex/display-observation-order`. Preserve this
distinction: do not integrate the earlier speculative notification or UI patch.

The verified `3591a081` Display runtime is temporarily running from the canonical
build through a user runtime systemd override. It clears the formerly stuck
no-op rollback correctly; the latest probe restored both original output
positions/scales and left no transaction. The override also enables temporary
Wayland tracing; remove tracing when diagnosis is complete. This is not a
system-wide installation of that newer binary.

The reviewed Gabbee terminal helper integration is now applied to the external
checkout after baseline hash checks and backups. All 41 focused tests pass on
the applied copy. Actual standalone/grouped terminal PTY readback remains open;
the terminal-proof worker owns the private runtime lane. The manager must not
launch another private compositor concurrently.

## Graphical refresh confirmed — 2026-09-06T20:21:09-06:00

The user is back in QindaQt. KWin PID 1981017 started at 20:17:41 MDT;
qindaqt-session PID 1981273 and qindaqt-shell PID 1981276 started at 20:17:42.
The shell maps /usr/lib64/libqindaqt_global_menu_qml.so. Installed shell, menu
library, and compositor hashes match the independently verified 1,077-file
payload. The earlier SDDM restart did not complete automatic QindaQt login;
its temporary autologin configuration is gone. Do not interrupt the current
session again during verification. Display and Network services report active.

The closing suite now passes **658/658** on integrated `48a5b58d` after the
AUTOMOC and navigation-fixture repairs. The strict documentation build also
passes. The no-op rollback repair is integrated through `3591a081`; it does
not establish successful scale application and is newer than the installed
Display service.

Two fresh physical-session reports remain open: selecting display scaling
returns to 100%, and the lower portion of global-menu labels/status controls
is difficult to click. Separate Claude CLI workers own those repairs in
isolated worktrees. Gabbee terminal delivery is undergoing candidate review;
its new helper sink has not yet been applied to the external checkout.
The external Kimi file-manager worker was interrupted by the earlier logout;
the user restarted it and the manager posted a reconnect message in its
existing shared thread. Its paths remain reserved. No new session restart
is planned while these workers run.

## Host refresh — 2026-09-06 18:20 MDT

Installed the complete a3be5ee0 production runtime: 1,077 files independently hash/link verified. Six QindaQt services restarted at 18:17:35 and report active. Agent-input acknowledgement repair 9b60cf7c was separately installed after independent 25/25 tests. The manager is transitioning KDE to QindaQt through SDDM. Read actual session/process state before claiming graphical restart completed.

Closing suite: 654/658, four test-fixture/scanner failures repaired through a822d5b9, but test build still needs StubScreenLockSettings AUTOMOC header registration (Terra owns repair). Production runtime unchanged by those test fixes. Sol owns actual scale Apply/no-op rollback bug in isolated display_transaction paths. Luna and Terra coordinate Gabbee helper ACK sink; external sink snapshot is not yet applied. Grouped editor insertion b3ac957acaf64dfdbf8b429919c59513 passed direct AT-SPI with no clipboard fallback.

Fresh native run a1bdb644aa3f4cdebd6a174f5ad7d7d9 shows complete menu labels, correct dark/amber context palette, arrangement Apply/Revert and group minimize/restore. Scale transaction stalls and rollback falsely becomes Stuck; not accepted. Goal remains active.

## Current integration and runtime ownership — 2026-09-06 17:56 MDT

The original goal task is the sole integration, shared-stage, runtime, and
host-deployment manager. The parallel completion task has stopped its workers;
its preserved candidates remain available. The independent file-manager worker
retains its paths.

Screen-lock candidates `5653b576` and `795198e3` are integrated through
`94b302ea`. The manager independently reran all seven focused tests successfully.
Power settings now exposes automatic idle locking and a duration selector that
retains custom values. The host Autolock preference is already false; the new
Settings UI still awaits the desktop installation.

Native-menu run `de9f130640494649993e7001d75810a7` uses the rebuilt library in
both staged library locations. Manual screenshot review shows File anchored
under its label and remaining open after release and a one-second wait. Pointer
New adds exactly one tab (one to two); keyboard New adds exactly one more (two
to three), without modifying its content. The automated semantic check cannot
see accessibility nodes and remains false; this is scoped manual evidence,
not an automated pass. The Tabs label still clips and is being repaired.
Earlier run `3177910e6a73461c8c58af2cd5ccd030` remains rejected.

Display writer `976ae25d` is integrated. Run
`518c44670d5f4ab3b3613924c978fcea` uses the rebuilt Display service and proves
actual arrangement Apply/Revert plus whole-container minimize/restore. Its scale
interaction did not complete, so overall Display qualification remains open.

Approved Unicode insertion was read back exactly in run
`2a2db7b6777e487b8694c5275d51443e`; the outer run failed on a process-sampling
race. Gabbee app/terminal/group direct insertion remains under qualification.
A minimal GI Text call correction was applied to the existing dirty external
Gabbee checkout with a complete pre-edit backup; unrelated changes were retained.

There has not yet been a complete host desktop install or session restart.
A closing build is running; accepted palette/menu candidates and remaining
runtime checks must be recorded accurately at deployment.

## Completion restart after connectivity report — 2026-09-06

The user returned to KDE and requested completion of already-started work,
without added scope. Current integrated source is `963b2893`; the deployed
QindaQt session still needs the final accepted refresh. The remaining gates are
native menu switching/keyboard behavior, approved input and Gabbee insertion,
the preserved screen-lock Settings candidate, actual Display/Color/chrome
acceptance, the closing combined suite, and installation verification. The
independent Kimi worker retains all file-manager ownership.

Native Alt-Tab run `5f700906669c498ab4889da621667fc7` passes forward/reverse
selection and grouped representative activation, with its production package
present, screenshots inspected, restored harness files, and no survivors.
The two-monitor Settings discovery run `812814054ac9409a9133b9f9f5047323`
fails before acceptance: the private Display state root is invalid and the
unarranged group-drag fixture does not converge. Neither run proves physical
monitor or ICC acceptance.

The native-menu repair is independently reviewed and integrated through
`a30fe46b`. The reviewer found inherited KDE input behavior, stale dynamically
created menu colors, and initial selection of disabled/separator rows; repaired
candidate `1a74ff5e` passes the manager's seven focused QML rows and its module
build. The combined integrated selection passes **658/658** in 114 seconds,
including current Display arrangement, grouped geometry, Gabbee unit, and
switcher/package checks. Installed/private-desktop rows remain separate gates.
The Qt/KWin accessibility package transaction has completed, and private
AT-SPI now enumerates the editor and actual portal approval dialog. Final
approved Unicode delivery and Gabbee insertion remain unproved.

Read-only NetworkManager inspection reports current connected/full state.
The recorded 16:53:40 disconnect came from live KDE `plasmashell` PID1600891,
followed by successful reconnection at 16:53:55. The user places the outage shortly before switching sessions, with their phone
unaffected. Resolved logs show the upstream DNS feature downgrade at 16:40:37
and repeated DNSSEC validation failures from 16:40:39, while NetworkManager and
kernel logs show no preceding Wi-Fi disconnect. DNS lookups succeed after the
KDE reconnect; the cause of the resolver failure and any QindaQt involvement
remain under investigation. Host networking has not been changed for this audit.


## Installed-session completion in progress — 2026-09-06

Runtime update: both normal Meta+Shift grouping and late Shift now pass in
private runs `7bf2271d708648ee99e1afd80493ef40` and
`d90a2e7ddd8747a38dea9e06dc106bb9`. Editor and Settings form a real hybrid
container, their actual frames converge, Meta+Arrow stays container-local, and
standalone Welcome still quick-tiles independently. Both runs clean up fully.

Native pointer lock, confinement, and relative motion pass in private run
`d8f380054b0c44fe8b176692063e6e11` after integrated relative input support
`aadd1497`. The native client received relative motion while locked and
completed its lock/confinement lifecycle; no private processes survived.
This qualifies the representative protocol client, not every game.

Native menu placement and File → New pass in actual run
`e338dd4684cd4a2cb8dbe492d8868686` after `e5955ea8`. The later switching repair
through `de74a9d1` passes 39/39 integrated menu checks, but actual run
`7e660a7d33c14f94a683629975678cb6` still closes Edit without opening File.
Sol is replacing the custom menu-bar event handling with Qt's native MenuBar/
Menu behavior while preserving the public facade and action-generation checks.

The installed input helper and backend-only KDE compatibility are deployed;
the live RemoteDesktop frontend reports device mask 7. Private input remains
unqualified. Exact-owner startup avoids an auto-activation race. Private run
`0dcf0eef1d564c8cbb5a200951f2dea8` proves a healthy isolated PipeWire core and
an actual Remote Control approval window. The fixture also needed an XDG
applications menu: without it KApplicationTrader returned zero portal entries
despite the installed desktop file; with it, the exact executable and declared
Wayland interfaces resolve. No permission checks were bypassed. Approval-control
accessibility and actual helper text delivery remain open; the run cleaned up
all private processes. Run `d7900d12f34b48a0aa167e76d9609573` still finds no Qt
AT-SPI applications. Host Qt headers confirm `QT_FEATURE_accessibility_atspi_bridge`
is disabled; the installed Gentoo qtbase USE flags agree. A coherent exact-version
accessibility rebuild is being planned with its Qt/KWin consumers.
Gabbee probe repairs are integrated at `088a4a4b`, with 24/24 unit tests and
strict post-delivery AT-SPI proof. Actual app/terminal insertion remains open.

The physical DP-1 projector is enabled beside HDMI-A-1. Disabled-display
inventory and output ordering are integrated through `358eff0e`, with fixture
correction `0cbde61f`; 51/51 Display checks pass. Fable's visual arrangement
canvas, completed by Terra and independently reviewed by Sol, is integrated
through `86342441`. It provides logical-size display tiles, drag/snap, keyboard
placement, and per-display scaling through existing reversible transactions.
The combined Display-page/arrangement and switcher/defaults gates pass 5/5.
Physical multi-monitor Settings qualification follows the session refresh.

Dock maximize and restore now pass the original native reproduction after
`04954961`: run `0c4d7868b85b44469417c4d28da7398a` verifies expansion when the
72-pixel dock reservation disappears, contraction when it returns, a second
expansion, and exact original actual/target frames for both restored members.
No private processes survived. Focused integrated placement/reconciliation
checks pass 3/3.

The QindaQt TabBox presentation and absent-key edge/corner defaults are
integrated through `daf86268`; explicit user choices remain intact. Native
Alt-Tab visual and activation qualification is in progress. Live grouped
windows already expose one task/switcher representative per container.

Native grouped fullscreen passes in run `0aca8a74926c44f98def9b87b2a83328`
after independently reviewed repair `511ac79b`. The owner fills 1920 × 1080;
a competing peer request restores peer geometry and preserves owner activation.
Alt-Tab activates the standalone Settings window; native fullscreen exit restores
both actual member frames to their committed targets and preserves that exact
outside window's focus. All private processes clean up. The integrated production
compositor builds and policy/package gates pass 2/2. This is a controlled native
client scenario, not a claim that every video player or game is qualified.
The earlier Alt+F11 probe was invalid because private KWin leaves it unbound.

The user's separate Kimi K3 Max worker owns file-manager work, including SMB
browsing and filesystem mounting. Shared coordination is in
`ops/team/messages/file-manager-kimi-k3-max/`; this team does not infer that
worker's liveness or completion from the user's ownership notice.

The broad integrated selection at `5400320e` passes **640/640** in 97 seconds.
It excludes installed/private-desktop rows and the already identified Gabbee
fixture repair; those gates are handled separately. Source-shape validation
passes across 2,803 files. Later menu/display/assets candidates require their
focused integrated checks before deployment.

## Earlier source checkpoints (historical)

Reviewed layer-shell exclusion and development keys are integrated through
`57b01211`; focused admission/parser/note checks pass 3/3, and the input-device
teardown gate passes separately 1/1. Navigation/transport test decomposition is
integrated through `04feefda`, with four focused tests passing. Source-shape
validation now reports no errors across 2,785 files. Native pointer test support
is integrated at `e73331b3`; it does not claim completed runtime qualification.

Current source checkpoint `d2be019f` builds successfully after independently
reviewed aggregate-fixture repair `a4d552b2`. Integrated Settings/Controls gates
pass 33/33; menu/chrome selection passes 31/31; portal/fixture selection passes
5/5; Sloom/editor selection passes 2/2. Strict MkDocs and 181-document validation
pass. Private Settings run `11cadca49f1f4f5f81f78b065db19ad6` captures ten routes;
Network guidance is compact and top-aligned, with the accepted quieter status
surface and distinct headings. Gesture runs stopped during probe preparation,
so grouped interaction runtime acceptance remains open.

Sloom selector `d2be019f` preserves native KDE address priority and uses the
existing standard exporter only for exact Sloom identities. A fresh live launch
on September 6 produced a KWin `signal-loom` window with PID `1371076` and
`org.signalloom.PanelMenu` owner PID `1371076`, an exact match obtained through
Gabbee's real KWin script bridge and the public D-Bus PID query. The bridge also
successfully discovered this live QindaQt window. Panel action qualification
still follows the compositor refresh. Gabbee GlobalShortcuts routing is
integrated at `3ad28017`; synthetic insertion qualification remains open.

ChatGPT's reported crash reproduced on its X11 backend with an isolated profile
(status139/new core). Native Wayland survived the bounded 12-second comparison.
The reversible user launcher now selects Wayland when both the Wayland session
and display are present; normal repaired launch survived with no new core.
This is an app-backend workaround, not evidence of a compositor-wide defect.
The original launcher is preserved in ignored crash-diagnostic artifacts.

Latest integration update: GitHub `Es00bac/QindaQt` now contains the tested
`ce63d1bb` checkpoint; `git ls-remote` independently confirmed that exact remote
SHA after a non-forced push. The menu repair passed 35/35 focused checks. Private
run `89259c6045c7468db7a3e3b36a2f142f` verifies a File → New click creates a second
editor tab, with no private survivors. The physical shell still runs the earlier
refresh; the new menu implementation is not yet deployed.

Reviewed Settings hierarchy/recovery refinements are integrated through
`327fbb09`. Reviewed focus cues, member chrome, group controls, native context
menus and fullscreen restoration are integrated through `d920cdc3`; the reviewed
late-Shift repair follows at `d1bd494e`. Their combined build and runtime gates
are in progress. These integration facts supersede the candidate-only wording
in the earlier observations below, without claiming physical-session acceptance.
Sloom Studio default menu support and the reported ChatGPT launch crash are now
tracked alongside the original completion scope.

The user's first physical session exposed unfinished service recovery,
Settings usability, menu stability, and container-docking behavior. These
reports reopen the earlier deferred polish work; the full concurrent scope is
in [Task list](TASK_LIST.md). No full completion is claimed at this boundary.

Integrated commits `19effa51`, `579332c3`, and `97745214` restore Display cold
activation/retry while preserving its existing recovery journal, Clipboard
session-bus access, Audio/Power cold activation, current Network connectivity
with dense access-point inventories, and more accurate Bluetooth availability.
The complete Debug build passes. Display/Clipboard focused gates pass 4/4;
the broader service selection passes 100/100 after Bluetooth fixture repair
`df090f0f`. The manager independently reviewed that exact fixture candidate and
reran the integrated suite. Strict documentation and link checks pass.

Live user-owned unit overrides now run the verified Display and Network
binaries and the corrected Clipboard unit property without replacing `/usr`.
Audio and Power installed units were started. Typed snapshots verify Display
with one output, readable Clipboard state, Audio and Power Ready, and Network
Ready with Full connectivity after the Network service replacement. These are
observations of the installed session, separate from private test results.
Bluetooth's system daemon still lacks an active service/activation alias on
this host; noninteractive system-service startup was denied. No working
physical Bluetooth adapter is claimed.

QindaPunk palettes, shared editable controls, selected-only segmented actions,
and the default companion wallpaper are integrated through `3de6ac9f`. The full
Debug build passes, the 26 reviewed Controls visual comparisons pass, and the
integrated theme/control/portal selection passes 46/46 after independently
reviewed fixture repairs `fd739656` and `bc87c7c9`. These update stale palette
expectations and isolate the absent-service D-Bus scenario from installed
activation directories. No theme-related failures remain in that selection.

Settings navigation and focused Appearance destinations are integrated through
`fa606016`; the ten focused Settings/Appearance/Customize gates pass, including
real font typing and visible-text restoration after Revert. ICC application is
integrated through `deb48cd3`, with 13 focused Display writer/Color/Clipboard
checks passing. The saved profile is applied through the compositor's public
output-management protocol and reported active only after compositor acceptance.
Global-menu identity churn and replacement-provider failure handling are
integrated through `90bca1c6`; the 43 focused menu/AppShell gates pass.

Grouped-member Meta+Arrow and native quick-tile cancellation are integrated
through `b4453452`, with the plugin build and seven focused input/policy gates
passing. Late Shift added during an already-started native drag remains open.
The private gesture probe failed during window arrangement before reaching its
behavior assertions; no successful nested qualification is claimed for this
change yet. `e0c7ff78` repairs the takeover's drag-source identity (the
adopted window is now KWin's interactive-move owner, not a pointer hit-test
taken after the cancelled move snaps the window back), alongside the
minimized-container resurrection, stale-focus raise, and tab-drag
self-targeting defects; nested live qualification of the full gesture is still
outstanding.

Actual private desktop run `4c6f5c162db04a23adbe5a785af8b300` captured all ten
Settings routes from the refreshed stage. It exposed clipped Customize panels,
weak Appearance layout, duplicate route controls and confusing unavailable-state
copy. These are active repairs, not accepted final visual design. Astra and
Fable 5.1 independently reviewed the actual renders; Fable was invoked through
the Claude CLI and its returned model identity was observed directly. Generated
concepts do not substitute for production screenshots.

The first visual route repair is independently accepted and integrated at
`1250b909`: Appearance uses horizontal tabs, Customize separates its preview
from supporting tools, and Display/Clipboard/Network unavailable presentation
is clarified. The desktop shortcut note is independently accepted and integrated
at `8ce25f98`; its eight integrated focused checks pass. Meta+F1 toggles it and
dismissal persists through Settings. Actual combined screenshot acceptance is
pending; shared typography/status-card refinements remain a follow-up.

Member-title visibility, parent-frame management controls, stronger focus cues,
Gabbee global-shortcut routing, and fullscreen policy remain isolated candidate
or implementation work. The broader suite's seven remaining fixture repairs
were independently reviewed and integrated at `1a68edf7` and `5fd6fb82`; that
checkpoint passed 638/638 broad checks and 3/3 installed Settings routes. The
combined route-plus-note broad run is in progress.

The requested refresh is installed: 1,054 files were verified after atomic
replacement. The shell reloaded from PID719783 to1130466 while compositor719654
and the user's applications remained running. Settings was restarted and the
new Appearance page opened. Display/Network temporary binary overrides were
retired in favor of the new system installation. Audio, Power, Bluetooth and
Network report Ready; Network reports Full connectivity, Bluetooth has one
adapter, Display has one output, and Clipboard history/privacy report healthy.
BlueZ's system service is now active. These are direct physical-session reads.

Private integrated run `e19980545004468a9e86e192f5886c1a` captures all ten Settings
routes and the shortcut note, with byte-exact harness restoration and no private
survivors. Appearance/footer and Customize layout are accepted as an incremental
refresh. Shared status-card/typography and ordinary-window edge refinements
remain open. Compositor candidates have not been loaded into the physical
session; a deliberate restart follows their interaction qualification.

After the refresh the user confirms that global-menu flicker stopped, but menu
clicks are nonfunctional. This is the immediate active defect; the global menu
is not complete. A new isolated Kimi implementation and a production private
click probe are in progress. The source supervisor permits only one unexpected
shell recovery, which this reload consumed: do not send a second shell SIGTERM
and inadvertently terminate the user's compositor session.

The route-plus-note broad run passed638/640, then the two stale Audio/Clipboard
consumer expectations were repaired at `bb5cb9c1`/`8218e5b5` and passed3/3.
The repeat broad run passed639/640; enabling real BlueZ exposed a fixture that
implicitly expected the host system bus to lack Bluetooth. Its private-system-
bus repair is integrated at `ec960670` and passes the integrated focused gate1/1.
No product regression is inferred from that host-dependent test assumption.

## Host installation completed — 2026-09-05

At the user's explicit request, the tested build was installed on the Gentoo
host under `/usr`, including the **QindaQt (Wayland)** SDDM session entry.
It starts `/usr/bin/qindaqt-wm --drm`, which owns the production session.
The full staged payload contained 1,053 files, with no existing destination
files to replace. Post-install verification found no missing files, byte or
symlink mismatches, or files owned by a non-root user. The launcher, supervisor,
shell, notification host, Welcome application, and compositor plugin resolve
their shared-library dependencies. The installed launcher help runs, and the
user service manager configuration was reloaded. Installation used the user's
authorized sudo operation with a graphical askpass helper; no password was
recorded in the project or chat.

To enter the desktop, log out and select **QindaQt (Wayland)** in SDDM's session
selector. Existing sessions remain available. The current desktop was not
terminated. The first physical login remains the hardware qualification step;
the preceding nested verification does not substitute for it. Bluetooth's
system service was inactive during the pre-install audit. The installed-file
manifest and local installation logs are kept in ignored `.cache/host-install`.

## First-launch tutorial and consistent appearance — 2026-09-05

The installed session starts **Welcome to QindaQt**, a seven-chapter illustrated
guide to ordinary windows, arranging splits, desktop tab pages, moving and
detaching members, customization, and appearance. Its **Show at next launch**
checkbox defaults to checked and saves immediately; clearing it suppresses
automatic opening while the launcher entry still opens the guide manually.
The normal 900 × 640 window also supports compact navigation and a fixed footer
at its smaller size. Instructions distinguish desktop pages from application
document tabs, explain divider resizing, and separate canceling a gesture from
discarding a customization draft. See [Welcome](wiki/apps/welcome.md).

One shared appearance policy resolves Light, Dark, System, and an explicitly
selected high-contrast theme. Confirmed changes update the shell and first-party
applications; explicit command-line theme overrides remain authoritative.
Native decoration and grouped-window chrome consume the confirmed palette,
preserving their compact geometry and existing tiling/tab behavior.
[ADR-0080](wiki/adr/0080-resolve-first-party-appearance-from-settings.md) records
the application boundary; [ADR-0081](wiki/adr/0081-project-confirmed-appearance-into-window-chrome.md)
records its process-local chrome adapter.

Ordinary-surface status icons and warning text now use readable semantic
foreground colors. All five built-in themes have checked normal/muted text
contrast, and the 25 changed Controls reference images were independently
reviewed; all 26 ordinary comparison rows pass without relaxed tolerances.

Integrated verification: full Debug build passes on Gentoo; appearance/tutorial
11/11, Hybrid/chrome 21/21, and installed DesktopVirtual/1080p 2/2 pass. The broad
suite passed 651/652; the remaining font-bootstrap structural check rejected
formatter whitespace, was repaired without changing runtime initialization,
and then passed 1/1. Documentation validates 176 pages and builds strictly.
The final profile/display matrix passes 6/6.

Private run `b84c47f82962435081751c6e7ffe23c5` verifies automatic opening,
pointer opt-out, manual launcher reopening, chapter navigation, scrolling,
compact resizing, and use of the compact footer. Its attempted light capture
was rejected because it remained dark. The dedicated follow-up
`74bf6f71dc2641409b5b46680beeef20` asserts Settings activation and the Appearance
route, applies Light, confirms `qinda-light/light` at settings revision 2, and
captures the still-open guide, shell, native Editor, and title bars in Light.
It then applies and confirms `qinda-dark/dark` at revision 4. Both runs exit
successfully, restore their private harness files byte-for-byte, and leave zero
private survivors. Screenshots remain in ignored evidence directories.

Private run `ec1df32e1479300fad55bb845de67c09` passes real pointer splitting,
member detachment, tab grouping and switching, outer resizing, and tab
detachment against the new chrome, with preserved geometry assertions,
screenshots, byte-exact harness restoration, and zero private survivors.
Its visual inspection exposed default-palette controls in Notification Center.
The repaired center, popup, and card buttons now use themed foreground/background
pairs, including checked and disabled states. Focused QML checks pass 4/4;
the rebuilt installed dark 1080p and light WUXGA checks pass 3/3 including the
package fixture. Both actual captures were reviewed for readable header controls.

### Stopping point and first real login

The user requested a bounded stopping point for moving development into the
desktop, not an overnight polishing run. This is a verified nested-desktop
checkpoint; it is not physical DRM/KMS daily-driver qualification. The next
bounded step is installing/registering the existing **QindaQt (Wayland)** login
entry, then exercising the first actual hardware session. Its entry launches
`qindaqt-wm --drm`; starting `qindaqt-shell` alone does not start a complete
desktop. No QindaQt entry was found in the host's `/usr/share/wayland-sessions`
or `/usr/local/share/wayland-sessions` during this handoff, and the current host
session was not replaced. Use the user's requested native sudo password window
for any privileged installation, rather than collecting a password in chat.

Keep physical output/input, suspend/resume, device integration, and the first
hardware login as explicit acceptance work. One known visual follow-up is the
legacy Notifications Settings page, which remains light inside the dark Settings
frame; its text remains readable. Further aesthetic work and memory optimization
are deferred. No background worker or scheduled continuation is required.

## Visual identity and live wallpaper selection — 2026-09-05

QindaQt now ships its own Mineral Light icon theme: 131 canonical designs and
12 explicit aliases, each with colored and symbolic variants (286 SVGs).
Application, action, device, place, MIME, category, and status icons carry
distinct meanings; Wi-Fi signal and battery levels remain distinguishable.
The freedesktop theme inherits hicolor for third-party coverage. Existing
user theme preferences remain authoritative.

Five original wallpapers accompany the theme: Jade Fold, Porcelain Dawn,
Ink Tide, Qinda Punk, and Compile Club. The last two introduce the user's
QindaHumor direction: a chibi cyborg Linux penguin, jade visor, amber boots,
coffee, and a rubber-duck sidekick. The PNG originals are 1672 × 941, with
full generation prompts in `data/wallpapers/ARTWORK.md`. The visual language is
specified in [Visual identity](wiki/shell/visual-identity.md) and
[Icon theme](wiki/shell/icon-theme.md).

Appearance now exposes thumbnails, a readable No wallpaper card, a custom path,
and scale/center/tile choices. Apply updates the actual background through the
existing Settings client. A small wallpaper controller owns one noninteractive
background per output; the exact `desktop` layer-shell scope keeps backgrounds
out of ordinary windows and task lists. Fresh profiles select Jade Fold;
saved choices, including none, outrank that default. Shell, Appearance, and
DesktopVirtual packages include the artwork. [ADR-0078](wiki/adr/0078-own-wallpaper-surfaces-in-the-shell.md)
records ownership and the narrow private LayerShellQt adapter exception.

Verification on Gentoo: full Debug build passes; affected Appearance/shell
preferences 10/10, icon checks 6/6, artwork validation 286 SVGs, and stage-closure
unit checks 5/5 pass. The broad suite initially passed 645/647; both failures
were repaired and their rerun passed 2/2 (a source-format check and an obsolete
icon-theme expectation). DesktopVirtual package and real 1080p checks pass 2/2.

Private run `dc816c3f936bd8357ecb86fbdc5e4c06` succeeds: Settings displays all
five artwork thumbnails, pointer selection and Apply change Jade Fold to
Qinda Punk, and the settings ledger reports `appearance.wallpaper — Applied`.
Captured pixels show the actual penguin background and new dock icons. Both
tracked applications survive and minimize through their title controls;
cleanup leaves zero private survivors and restores the audit hook byte-for-byte.
Screenshots and logs remain in ignored build evidence, not production sources.

This qualifies nested rendering and live selection, not physical output hotplug
or new Release qualification. Third-party application artwork continues to use
its own installed icons and hicolor fallback. Memory optimization stays deferred.

## Dock refinement and menu placement — 2026-09-05

QindaQt and macOS-inspired shelves now use content-sized rounded translucent
surfaces, 40-pixel real icons in 60-pixel tiles, running indicators, hover motion,
and separate pin/task groups. The preserved 72-pixel shelf height leaves usable
padding without restoring the larger panel. Reduced motion disables icon motion;
reduced transparency and high contrast use an opaque surface. Transparent
unused panel margins pass clicks through to underlying application windows.
The QindaQt command bar uses a system menu, leaving one launcher in its shelf.

First-party File Manager, Terminal, Text Editor, and AppShell QML hide their
local menus only after a live global-menu renderer hosts their exact endpoint.
The local fallback returns when hosting fails or disappears; ordinary focus
changes preserve inactive window geometry. Foreign standard registrars retain
local menus. [ADR-0077](wiki/adr/0077-acknowledge-global-menu-hosting-before-hiding-local-menus.md)
records this additive contract. Launcher rows now expose compact, keyboard-focusable Pin/Unpin buttons using
the existing saved pin state. Rows fill the results viewport and keep
application names on one elided line.

Verification on Gentoo system Qt/KWin: full Debug build; dock/panel focused
28/29 followed by the corrected delegate-lookup test passing; broad 640/644
followed by passing repairs/reruns of all four failures (one duplicate stock
launcher, two dock test-fixture errors, and a too-long temporary socket path);
integrated menu 33/35 followed by passing reruns of both repaired registrar
fixtures; desktop-control offscreen 2/2 and launcher offscreen 1/1 after the
new pin path exposed and repaired an icon transform binding and test focus
state. The five profile/display matrix rows plus package fixture pass 6/6.
A final affected-module sweep passes 46/46. Strict documentation and
source-shape gates pass with 13 decomposition warnings. The newly flagged
543-line launcher QML test received independent decomposition review: its
shared fixture and separate behavior slots remain cohesive; revisit splitting
before further growth toward 600 lines.

Private run `ecb6c8693a8e3efe259cd86af2c2b663` passes with screenshots and
asserted Settings-to-Editor focus transition through an unpainted dock margin.
It also captures outward dock tooltips/context menus, task activation, and an
active Editor global menu with no local duplicate. The GNOME-inspired 125%
matrix screenshot retains the Editor's local menu with no global host.
Private run `ff90df2d9b8e1a8a28a24d2fc1a14862` proves primary-click Pin adds
a real Quick Launch tile and Unpin removes it, with full-width rows, readable
names, and both tracked applications surviving clean session shutdown.
Earlier secondary-click probes missed the unexpectedly narrow row hit region;
they do not establish a compositor or TapHandler defect. The final UI uses
direct buttons and the viewport-width repair. Final run
`767246f24aba33ef7a7705ee4f45c223` passes with the corrected 40-pixel pinned
icon and active Editor global menu, no duplicate local menu, and no surviving
private session processes. The audit hook is restored byte-for-byte.

Remaining refinement includes consistent styling of native/context-menu
controls and notification settings, compositor chrome theme propagation, actual
background blur, and richer application grouping/magnification. This slice
implements translucency and modest hover motion, not complete macOS behavior.
Physical-session and Release qualification remain separate; memory optimization
is deferred.

## Usability audit acceptance — 2026-09-05

The selected repair series covers outward Launcher/Bluetooth/Power popups and
Escape, customization drop delivery and applied Discard baselines, saved startup
layout/catalog merging, shell theme/font/accessibility publication, rendered
menu generations, launcher configuration/authentication environment, separate
panel zones and real rows, lazy applet creation, and all stock preset controls.
Additional verified repairs correct launcher settings keys/string-list persistence,
recovery messages, and selected Settings navigation contrast.

The production resolver reports ten profiles, 92 effective instances, all ready
after the dock refinement adds explicit launcher/pin/task groups.
The compact chrome uses one 28-logical-pixel shared title/tab/control row with
right-to-left Mac tabs, plus functional 24-pixel member title strips. The product
build uses Gentoo system Qt/KWin; private nested testing uses the existing
Weston test dependency. No new package installation was needed.

Current verification: full Debug build and shell-runtime checks 6/6; broad sweep 640/643 followed by independent
review and integrated passing rerun of all three repaired harness checks;
installed-service checks 14/14; live shell theme and saved-layout restart;
outward popup/Escape screenshots; compact Hybrid pointer grouping, member
detachment, two-page tabs, visible-page switching, outer resizing and tab
detachment, with state assertions and clean private-session shutdown. The final
profile/display matrix passes 6/6 including its package fixture: WUXGA, 1080p
at 125%, 1440p at 125%, 1080p at 150%, and dual 1080p. The harness unit/syntax
selector passes 3/3. The matrix validator now respects each selected profile;
GNOME overview-only handling is not required to invent a task-list panel.

Remaining scope includes task-list preference delivery, global-menu arrow-key
wrapping, notification control styling, the original audit's additional risks,
and physical-session qualification. Shell preferences do not yet recolor the
compositor-owned shared chrome or native decorations. This series does not claim
Release qualification or complete emulation of the listed desktop environments.
Memory optimization is explicitly deferred; functionality and usability take
priority. Older entries below retain their historical evidence and are not
blanket acceptance for the current tree.

## Current baseline

Manager integration delta after the public baseline below:

- 2026-09-05 — The usability audit repair series supersedes earlier blanket install-readiness claims. The ten selected repair groups are integrated, including compact shared/member chrome. Current acceptance is the system Qt/KWin Debug build on Gentoo with private nested interaction; this series does not inherit earlier Release or physical-session claims. The final audit acceptance record below is the current scope, and remaining audit findings remain open.

- 2026-09-05T02:40:44-06:00 — **Install readiness restored on exact main `3e658510`** (product commit of the polish merge). Integrated the desktop polish `511ac862` at `3e658510` (task icons proven in the nested capture, shell-owned/non-normal windows excluded from tasks, quiet empty chips, Do Not Disturb default); focused 326/326 in Debug and Release, static gates, broad safe Debug 634/634, nested boot/panel-visibility/interactive/CompositorShell1 rows 6/6, installed rows 14/14, session.installpaths 1/1, broad safe Release 634/634 with the /usr/local prefix confirmed. The manager inspected the headless interactive capture: icon chips, real application icons on task buttons, quiet global menu, styled notification center. The install/SDDM smoke requires the user's sudo.
- 2026-09-04T23:37:23-06:00 — **Exact main `6a2019aa` is verified and usable; install is allowed with three known visible polish defects** (task buttons show letter placeholders because the nested stage lacks desktop entries — the real prefix ships them; the shell's own popup is listed as a task; an empty chip renders as a white square) **that the open `desktop-polish` lane (Frances Arnold, OpenAI Codex) is fixing.** Integrated the icon-first panel applets `7eb5372d` at `6a2019aa` (Barbara McClintock ACCEPT `0/0/0/5` after one repair); focused 325/325 in Debug and Release, static gates, broad safe Debug 633/633, nested boot/panel-visibility/interactive/CompositorShell1 rows 6/6, installed rows 14/14, session.installpaths 1/1, broad safe Release 633/633 with the /usr/local prefix confirmed. Since the withdrawal: shell token publication (ADR-0071), iconography I1/I2 (ADR-0072), the atomic task-fact contract (ADR-0073), and the first-party menu export lifecycle are integrated; the manager inspected the headless interactive capture of this tree (icon chips, working task buttons, quiet global menu). The install/SDDM smoke requires the user's sudo.
- 2026-09-04T21:24:52-06:00 — Integrated the first-party global-menu export for Terminal and Text Editor with the fail-closed exporter lifecycle `bfe60099` at `42191636` (Nettie Stevens ACCEPT `0/0/0/0` after three Codex rejections closed successive lifecycle races); focused 190/190 in Debug and Release, static gates, broad safe Debug 630/630, serialized nested boot, panel-visibility and interactive rows 5/5 on the system KWin 6.6.6 roots. `Menu unavailable` no longer appears for first-party windows.
- 2026-09-04T20:37:02-06:00 — Integrated the compositor atomic task-fact contract `fa0e6d9c` at `92d3348b` (Rita Levi-Montalcini ACCEPT `0/0/0/1`; ADR-0073): the task list now lists and controls real windows instead of showing `Limited`; Release focused 202/202 and Debug broad safe 620/620 (which contains the focused rows), static gates, serialized nested boot and panel-visibility rows 4/4 on the system KWin 6.6.6 roots; the boot row now requires the task list ready with real windows.
- 2026-09-04T19:23:40-06:00 — Integrated the shell iconography module I1 `288574a8` at `1207bf39` (Carolyn Bertozzi ACCEPT `0/0/0/2` after one repair; ADR-0072); focused icons/shell-runtime/applet rows 14/14 in Debug and Release and the static gates pass; the broad suite runs with the icon-first applet batch. QQ-004.16 WIRED.
- 2026-09-04T18:42:24-06:00 — Integrated the production shell runtime repair `99de545a` at `cd760f4e` (Tu Youyou ACCEPT `0/0/0/4`): shell and preview publish the QST token facade before panel QML, the boot row validates a `tokens` fact, and the terminal PTY/render startup races are fixed; focused 198/198 rows in Debug and Release, static gates, broad safe Debug 615/615, serialized nested boot and panel-visibility rows 4/4 on the system KWin 6.6.6 roots. Still open before install readiness: the compositor task-fact contract (task list `Limited`), Terminal/Editor menu export (`Menu unavailable`), and the iconography pass; a headless interactive capture of this tree is being taken for visual review.
- 2026-09-04T15:32:08-06:00 — **Install readiness withdrawn.** A windowed run of the exact Release install tree on the host display (private buses, `qindaqt-wm --windowed`) shows an unusable session: the production shell never publishes the `QindaQt.Tokens` facade (only applications bootstrap it), so every QST-based hosted applet renders unstyled (~36k undefined-token warnings, white panels with bare labels); the task list shows `Limited` and the global menu `Menu unavailable` with an exporting terminal active; the terminal's content area stays blank although its bash children run. The green suite never asserted token readiness or live applet state in the production shell. Repair lane `shell-production-runtime-repair` (Ada Yonath, OpenAI Codex) is open from `dd415f48`; do not run the `/usr/local` install until its fix is integrated and a windowed run is visually verified.
- 2026-09-04T13:57:49-06:00 — Exact main `4cafc37c` is Release-install ready: Color route (`32b1ef71`), Task List hosting (`fdd07126` + `bdfef7da`), and Tray hosting (`4cafc37c`) are integrated; on the system KWin 6.6.6 roots the merged tree `4cafc37c` passes 178/178 focused rows in Debug and Release, the static gates, the broad safe Debug suite 614/614, the serialized nested boot and panel-visibility rows 4/4, and the Release install boundary (installed rows 14/14, session.installpaths 1/1, broad safe Release 614/614, /usr/local prefix confirmed). The production dispatcher renders all ten built-ins. Host note: `fs.inotify.max_user_instances` must be ≥1024 (raised live on 2026-09-04; persist in `/etc/sysctl.conf`) or dbus-daemon's inotify warning fails `desktop.virtual.interaction-probe-cli-unit`. The remaining install/SDDM smoke requires the user's sudo.
- 2026-09-04T10:44:07-06:00 — Bluetooth pairing (`e473bbf` at `4b3f07d9`) and Tray S2 (`544d1c3` at `f3abd4ab`, reconciliations `5157a1e0`/`cbaab4e0`) are integrated after their one funded recheck each (both ACCEPT `0/0/0/0`); verified together: focused 105/105 Debug and Release, static gates, broad safe Debug 601/601. New shell-carrying install components go in `src/shell/<Name>RuntimeInstall.cmake`; the closure guard globs those modules. The Color route merge (`0f2bf167`, assistant-verified 62/62) lands next; task-list and tray hosting lanes are live.
- 2026-09-03T13:55:54-06:00 — Exact main `0998b1f4` is Release-install ready: `sys-release` is configured with `CMAKE_INSTALL_PREFIX=/usr/local` and `KDE_INSTALL_USE_QT_SYS_PATHS=OFF`, builds cleanly, passes all 13 installed-label rows, `session.installpaths` 1/1, broad safe Release 592/592, and the strict documentation/source/JSON/Team Board gates. The compiled `qindaqt-wm` paths resolve the plug-in root as `/usr/local/lib64/plugins`; the host XDG data configuration includes `/usr/local/share`, covering the installed D-Bus service directory. The remaining install/SDDM smoke requires the user's sudo authority.
- 2026-09-03T13:49:46-06:00 — Color Settings route `252b2fd` is shelved after Maryna Viazovska's final funded recheck rejected it `0/1/0/0`. Its fresh ICC-root and non-vacuous DesktopVirtual closure repairs pass, but with both buses provably unreachable the real eager Color singleton emits a warning that aborts three fatal-warning Settings host rows in both Debug and Release (52/55). The delegated integration lane was not opened.
- 2026-09-03T13:35:22-06:00 — Task List T2 repair `1e32f0a` is integrated at `431856a5` after Lauren Williams's terminal ACCEPT `0/0/0/0`; merged-count documentation reconciliation `328f8b5e` closes the only broad-guard failure. System-KWin verification passes 33/33 focused rows in both profiles, static gates, the complete 592-row broad-safe Debug set across the corrected rerun, and 8/8 serialized DesktopVirtual rows including both panel scenarios.
- 2026-09-03T13:35:22-06:00 — Tray S2 `b10692c` is shelved after Rózsa Péter's sole funded review rejected it `0/1/0/0`: a malformed live replacement changes registry presentation to degraded without notifying the controller, and no production acknowledgement path exists. Because both applets did not integrate, the named Task List + tray hosting lane was not opened.
- 2026-09-03T13:35:22-06:00 — Bluetooth pairing `7025a1c` is shelved after Kathrin Bringmann's final funded recheck rejected it `0/0/1/0`: duplicate window-context Escape shortcuts in the real Settings host are ambiguous, so an active prompt receives no cancel reply. No further repair lane is funded.
- 2026-09-03T13:03:46-06:00 — QQ-004.02's installed panel-visibility proof is restored on the host system KWin 6.6.6 by accepted repair `1d86b13` at merge `b5c8d87`; manager verification passes focused 125/125 Debug and Release, broad Debug 586/586, and all 8 serialized DesktopVirtual rows including both 1080p and WUXGA panel scenarios, with no live compositor survivor.
- 2026-09-03T12:57:47-06:00 — Program management handed from Claude to Codex; the full state, live lanes, recipes, and the install plan are in `ops/team/messages/manager-results-first/1788461867-claude-program-manager-handoff-to-codex.md`.
- 2026-09-03T12:47:31-06:00 — Session actions integrated at `70763c7`: a user can now lock, log out, suspend, restart, and shut down from the shell; the Wi-Fi secret agent starts with the session.
- 2026-09-03T12:30:19-06:00 — Clipboard applet hosted in the panel (`82e256d`); Wi-Fi join of visible networks (`c269830`). Panel dispatcher count is now eight.
- 2026-09-03T11:21:44-06:00 — Menu export (`a8c171c`), stage closure guard (`0a59236`), secret agent (`287ba6d`), and Clipboard Settings (`22d9f23`) integrated; whole suite green on the system KWin 6.6.6 roots (`sys-dev`/`sys-release`).
- 2026-09-03T10:23:54-06:00 — The KWin plugin ABI pin is now the host's system KWin 6.6.6 (`a5c1c20`, manifest v6.6.6); build with `~/work_SPaC3/builds/qindaqt-deps/qindaqt-system-kwin-initial-cache.cmake` (system Qt 6.11.1, KF6 6.27, KWin/KDecoration3/PlasmaActivities/KWayland/LayerShellQt 6.6.6; Weston still from the private prefix, confined to the parent compositor's environment). Verified on 6.6.6: compositor 33/33, nested compositor rows 16/16, desktop boot, package contract. Open: both panel-visibility nested rows fail on 6.6.6 (window-overlap-hidden phase) — repair lane open. A `wayland-sessions/qindaqt.desktop` entry is now installed for display managers.
- 2026-09-03T09:48:12-06:00 — Tray S1 transports integrated at `e3eacdd`; new-lane intake paused, in-flight candidates get one funded recheck each.
- 2026-09-03T09:40:00-06:00 — Task list T1 integrated at `90fe400`.
- 2026-09-03T09:33:11-06:00 — Main is nested-qualified again: boot.1080p and both panel-visibility rows green on `ff08ea2` after the staging and capture reconciliations; Clipboard applet C1 and Font F1 integrated.
- 2026-09-03T09:25:01-06:00 — Clipboard applet C1 (`2abc448`), Font F1 (`045f1a1`), and the panel-visibility interaction repair (`ff08ea2`) merged and under batch verification; the DesktopVirtual route staging moved to `tests/session/DesktopSessionRouteStaging.cmake` (`fb2b280`) to restore the source-shape gate.
- 2026-09-03T07:15:39-06:00 — Power Settings route (`a83f34e`) and Display Color C1 (`f6b14b2`, ADR-0066) integrated; any test that constructs the Settings Center's Main.qml in-process must link the static PowerBackend module (`3afa972`).
- 2026-09-03T06:58:16-06:00 — Nested desktop status on main: after the Global Menu and Settings-route merges the private desktop stage lacked libqindaqt_global_menu_qml.so and the Audio/Bluetooth/Power route modules (fixed at `e51372a`, `197f104`; `desktop.virtual.boot.1080p` green again); the two `desktop.virtual.panel-visibility.*` rows still fail on main because the hidden left panel stays mapped at zero size with the Global Menu hosted — an interaction repair lane is open. Treat main's nested panel proof as red until that lands.
- 2026-09-03T06:33:14-06:00 — Text Editor S2 integrated at `28bcd37` (ADR-0065); ADR numbering is assigned at integration when lanes collide.
- 2026-09-03T06:07:45-06:00 — Terminal S2 (search, links) integrated at `9e3422e`.
- 2026-09-03T05:37:29-06:00 — Global Menu G2 (`7de332f`) and File Manager S1 (`0b97954`) integrated; reconciliations `a1bac21` and `4609beb`; the dispatcher now hosts seven built-in applets and every dispatcher-level QML row needs a stub under `tests/shell/qml/imports/QindaQt/Shell/<Module>/` for each module `BuiltinAppletContent.qml` imports.
- 2026-09-03T04:58:12-06:00 — Bluetooth Settings route integrated at `500a33e` (merge `111dedb`); Settings Center order is now appearance, display, network, customize, audio, bluetooth.
- 2026-09-03T04:42:48-06:00 — Controls visual fixtures pinned at `5cf24a2`; the broad safe suite now runs the visual rows again (465 rows).
- 2026-09-03T04:32:48-06:00 — Audio Settings route integrated at `fac8d6a` (merge `f6d47db`); Bluetooth Settings route accepted and merging; Global Menu G2 `f7a49c5`, panel-visibility proof `a52561f`, File Manager S1 `61283bf`, and the controls-fonts repair `b7b5208` are in exact review; Text Editor S2 and Terminal S2 lanes started; GLM is limited until 20:25 and Kimi has recovered.
- This integration merges exact accepted compositor identity descendant
  `8505bdbd09961863538616efd3dd8e7ef834a126` at `58496e8` (ADR renumbered to 0063) and exact accepted
  launcher hosting candidate `7ecdb36f53c60ea03bea40197f17c9cc6bf9b9e1` at `6f5e213`. The authenticated
  boundary now publishes active-window identity facts to the bound shell owner with an exported, validated
  change signal; the launcher applet renders in the production panels with a closed `LauncherAppletRuntime`
  component. Fresh merged-tree Debug and Release each pass compositor 36/36, window-actions/identity and
  client rows, launcher 17/17, and the integrity/runtime/closure/installed rows under host-unset isolation;
  the sixteen nested KWin rows pass serially; the broad safe Debug suite passes 430/430; 127-document validation, strict MkDocs, source shape,
  diff, JSON, and Team Board 16/16 pass. QQ-004.07 advances WIRED → EXECUTABLE.

- This integration merges exact accepted Terminal S1 descendant `00f2db99ce13df2f426abd93e277de3d33411041`
  at manager merge `00b4f45`. Sessions are bounded, each owns its PTY/child, and shutdown completes only
  when the captured process group is verifiably empty; profiles stay within the existing launch policy;
  Settings1 persistence presents asynchronous apply outcomes accessibly and never replays; argv is
  preserved exactly. Dina St Johnston (OpenAI Codex) accepted the second repair at `0/0/0/0`. Fresh
  merged-tree Debug and Release each pass the terminal selector 15/15 under host-unset isolation; the broad safe Debug suite passes 427/427;
  126-document validation, strict MkDocs, source shape, diff, JSON, and Team Board 16/16 pass.

- This integration merges exact accepted Launcher L1 descendant `26f366a4a2ab14fc341407f015d21685b8c8415f`
  at manager merge `71900bd`. The scanner, persistence, execution, and compiled applet adapters compose the
  pure L0 model behind injected seams; every adapter test now runs Core-only or offscreen with host display
  and bus variables unset after a reviewer proved the earlier rows attached to the host desktop. Kay
  McNulty (OpenAI Codex) accepted the third repair at `0/0/0/0`. The candidate's ADR is renumbered to
  ADR-0062. Fresh merged-tree Debug and Release each pass launcher 15/15 and applet integrity rows under
  isolation; the broad safe Debug suite passes 421/421; 126-document validation, strict MkDocs, source shape, diff, JSON, and Team Board
  16/16 pass. Production panel hosting of the launcher applet remains a composition lane.

- This integration merges exact accepted Customize canvas descendant `2500a3d71343f238ce30fd0d98f5cc2aa9a95809`
  at manager merge `ce5541e`. The `customize` route composes only the public customization-editor,
  shell-customization, profiles, and Settings1 boundaries into a WYSIWYG panel/applet canvas with
  pointer/keyboard parity, atomic persistence, and discard confirmation on every departure path,
  including window close across the wide/compact host switch; its boundary scan is allow-list-only. Adele
  Goldstine (OpenAI Codex) accepted the third repair at `0/0/0/0`. Fresh merged-tree Debug and Release each
  pass customize 17/17 (route plus domain rows) and Settings Center 9/9; the broad safe Debug suite passes 412/412; 125-document validation, strict
  MkDocs, source shape, diff, JSON, and Team Board 16/16 pass. QQ-004.08 advances WIRED → EXECUTABLE.

- This integration merges exact accepted compositor window-actions descendant
  `3690a056e667135d486da4fa60d7996882a4560a` at manager merge `135fe65`. A new authenticated
  `org.qindaqt.CompositorShell1` boundary admits activate/minimize/unminimize/close/raise only for the
  D-Bus caller whose credentials match the bound panel-owning Wayland client, authenticates before any
  parsing, bounds every entry field, replies constant-size to unauthenticated or unbound callers, fences
  by generation, rate-limits, routes Hybrid members through container policy, and ships an exact-owner
  shell client; the unauthenticated `Compositor1` mutators stay `control-disabled`. Margaret Rock (OpenAI
  Codex) accepted the repair at `0/0/0/0`. The candidate's ADR is renumbered to ADR-0061. Fresh merged-tree
  Debug and Release each pass compositor 35/35 non-nested rows and the window-action rows 4/4 including the
  nested live row; the sixteen `compositor.kwin-` rows pass 16/16 serially; the broad safe Debug suite passes 406/406; 124-document validation, strict MkDocs, source shape, diff,
  JSON, and Team Board 16/16 pass.

- This integration merges exact accepted Power PB-2 descendant `6cef8b582aeb33522829d6ae838269f31aad7611`
  at manager merge `4ae7f89`. The resident Power1 service now composes production UPower, logind,
  power-profiles, and backlight adapters over injected buses and roots, defaulting to production with an
  explicit deterministic mode; UPower line-power/PowerSupply semantics, dispatch-time logind
  re-authorization, and generation-fenced pending maps were each forced by an exact rejection. Ida Holz
  (OpenAI Codex) accepted the final descendant at `0/0/0/0`. The candidate's ADR is renumbered to ADR-0060.
  Fresh merged-tree Debug and Release each pass the power selector 26/26 with the host system bus
  unreachable; the broad safe Debug suite passes 403/403; 123-document validation, strict MkDocs, source shape, diff, JSON, and Team Board
  16/16 pass.

- This integration merges exact accepted Audio applet descendant `14f3e670d66988ec87648f195b91e26c56a45fbf`
  at manager merge `780981c`. The applet composes only the public AudioClient with separate read/control
  grants and audited routing; the merge also carries the staging-closure repairs that ship the shell's
  Controls/Tokens runtime dependency in every shell-carrying install component (Power, Bluetooth, Audio,
  and the default component) with a new `qindaqt.shell-runtime-component-closure` row, after the first
  manager merge attempt broke two installed-package rows and was reset. Fresh merged-tree Debug and
  Release each pass the three applet selectors 22/22 and the integrity/runtime/closure rows 7/7; the broad safe Debug suite passes 396/396;
  122-document validation, strict MkDocs, source shape, diff, JSON, and Team Board 16/16 pass. QQ-004.12
  advances WIRED → EXECUTABLE.

- This integration merges exact accepted Portal P1 candidate `c33b4908f99cb1dfac04287383441d028ab8f25b`
  at manager merge `2c514ac`. The installed `xdg-desktop-portal` 1.20.4 frontend, started on a private bus
  with a staged portal directory, selects the QindaQt Settings backend only under
  `XDG_CURRENT_DESKTOP=qindaqt`, exposes the QindaQt color-scheme/accent/contrast projection and its
  `SettingChanged` propagation, and a Qt offscreen probe under the `xdgdesktopportal` platform theme
  follows it live; non-Settings families route through an explicit fallback table and never resolve to
  QindaQt. Gertrude Blanch (OpenAI Codex) accepted the exact candidate at `0/0/0/0`. The candidate's ADR is
  renumbered to ADR-0059. Fresh merged-tree Debug and Release each pass the portal selector 9/9;
  the broad safe Debug suite passes 391/391; 122-document validation, strict MkDocs, source shape, diff, JSON, and Team Board 16/16 pass.

- This integration merges exact accepted Clipboard C1 service repair descendant
  `63e884cfa2216d7dc492407e30c7ce28b8512ac0` at manager merge `f34f81a`. The resident host captures only
  after an explicit user-override `services.clipboardHistory` opt-in (both shipped schemas now default to
  `false`), pauses capture and withdraws readable truth unless the authenticated lock state is Unlocked,
  bounds MIME/byte/offer limits, evicts remembered requests with exactly-once semantics preserved, and
  ships D-Bus activation and a user unit. Evelyn Berezin (Kimi K3-256k) rejected the ancestor at `0/1/1/3`;
  Ruth Lichterman (OpenAI Codex) accepted the repair at `0/0/0/0`. The candidate's ADR is renumbered from
  the colliding 0056 to ADR-0058. Fresh merged-tree Debug and Release each pass clipboard 14/14 and the
  Settings, notification-quieting, and appearance rows 29/29; the broad safe Debug suite passes 389/389; 121-document validation, strict
  MkDocs, source shape, diff, JSON, and Team Board 16/16 pass. QQ-005.06 advances WIRED → EXECUTABLE.

- This integration merges exact independently accepted BlueZ adapter candidate
  `f44919a52f67515779f887b8d54a9bb2a57b3c4b` at manager merge `d43463c`. The adapter implements the
  accepted AdapterBackend port over an injected direct-QtDBus `org.bluez` connection (ObjectManager,
  Adapter1, Device1, PropertiesChanged), calls only Properties.Set(Powered), StartDiscovery,
  StopDiscovery, Connect, and Disconnect, retires truth on BlueZ owner loss, bounds hostile values, and is
  selected by the composition root in production with an explicit deterministic escape hatch. Betty
  Holberton (Kimi K3) accepted the exact candidate at `0/0/0/2`; both P3s (an observed-property
  overstatement and a wording precision) are corrected here, and the candidate's ADR is renumbered from
  the colliding 0056 to ADR-0057. Fresh merged-tree Debug and Release each pass the complete 15/15
  Bluetooth service selector including the whole-repository staged-install row; the broad safe Debug
  suite passes 379/379; 119-document validation, strict MkDocs, source shape, diff, JSON, and Team
  Board 16/16 pass. Physical radios, pairing UX, Settings UI, and hardware qualification remain later.

- This integration merges exact independently accepted Bluetooth applet B1 repair descendant
  `882cc0cdbb31ee9d619c625a2856aee90c7a49b0` at manager merge `34a79c2`. The regex-based positive
  controller-surface gate that four reviewers had split over is replaced by a compiled QMetaObject
  surface test comparing the complete ordered property, method, and enumerator surface and the
  QML-visible names, with token-paste, public-slot, and enum negative controls; the textual
  composition-chain contracts (stock-profile placement, QML delegate wiring, shell composition
  tokens) and dependency-policy poisons are retained. Cecilia Payne (Kimi K2.7) and Chien-Shiung Wu
  (Kimi K3-256k) each accepted the descendant at `0/0/0/0`. Fresh merged-tree Debug and Release each
  pass Bluetooth 8/8 and adjacent 6/6; direct boundary gates pass 7+6 and 5+4; 118-document validation,
  strict MkDocs, source shape, diff, JSON, and Team Board 16/16 pass. The broad safe Debug suite on the merged tree passes 373/373 after a clean incremental build (nested-compositor rows and the 25 host-font-drifted controls visual rows excluded as recorded).
  QQ-004.14 advances from ABSENT to EXECUTABLE; the BlueZ adapter, pairing UX, nested interaction,
  and hardware remain later outcomes.

- This integration merges exact independently accepted Global Menu G1 candidate
  `7c27ee5b1b50746e59f70360d89b0e959328dd47` at manager merge `729bebd`. The registrar owns
  `com.canonical.AppMenu.Registrar` on an injected session-bus connection, keys registrations to the
  caller's exact unique name, and retires them on owner loss; the dbusmenu client decodes `GetLayout`
  replies with bounded depth, item counts, and string lengths, treats property-update signals as
  invalidations followed by a complete revisioned reread, and rejects replayed revisions; the transport
  coordinator binds both to the G0 proof-bound lineage. ADR-0056 records the standard-protocol adoption.
  Elizabeth Feinler (Kimi K3) accepted the exact candidate at `0/0/0/1`; the sole P3 (harness prose claiming
  a lower-revision row that no test drives) is corrected in this integration. Fresh merged-tree Debug and
  Release each pass the complete 16/16 global-menu selector; 117-document validation, strict MkDocs,
  source shape, diff, JSON, and Team Board 16/16 pass. The broad safe Debug suite on the merged tree (all 404 registered rows minus the serialized nested-compositor rows and the 25 controls visual rows that drift only by host font rendering) passes 365/365 after a full 2,715-action incremental build.
  Shell composition, applet wiring, submenu popups, and installed-session proof remain later lanes.

- This integration merges exact independently accepted S3 readiness candidate
  `4d4b3dc395d80135a8f66f5ffcb2395cf1874c60`. The installed private desktop
  executes WUXGA, 1440p at 125%, 1080p at 150%, light/dusk/dark themes, and
  dual outputs while booting the production compositor, shell, resident
  services, Settings, and Text Editor. Its readiness contract joins the exact
  active GlobalAccel component/action, stable unique shell owner and PID,
  private closed/hidden center before one Meta+N batch, open/visible center
  with increased counter after it, and one mapped/committed compositor surface
  on the desired/actual output. Mina Shah's external Claude source/archive
  review accepted the immutable candidate at P0/P1/P2/P3 `0/0/0/2`; Lise
  Meitner's independent fresh static+dynamic review accepted it at `0/0/0/0`
  after building 882/882 actions and passing focused 5/5, formerly failing
  1080p@150% plus package 2/2, and package plus the four-row matrix 5/5. Four
  fresh archives prove canonical activation/shell/surface 4/4, false host
  reachability 12/12, bounded PSS, nontrivial captures, empty teardown, and
  exact dual `[WL-1, WL-0]` authority with interaction and capture on WL-1.
  Fresh merged-tree replay configures successfully, builds 882/882, passes
  focused 5/5, passes the formerly failing 1080p@150% plus package 2/2 in
  8.18 seconds, and passes one unretried package-plus-four-row matrix 5/5 in
  33.94 seconds. Manager run IDs are `666752f4`, `6c6f251d`, `73d82c54`, and
  `93ab1392`; all retain containment 12/12, PSS below the 1,024 MiB ceiling,
  byte-authenticated visually coherent captures, empty teardown, and exact
  WL-1 dual interaction/capture. Final process inspection is empty.
  QQ-004.09 and QQ-006.09 advance from WIRED to EXECUTABLE. Complete
  screen-reader/keyboard coverage, heterogeneous mixed scaling, portrait and
  hotplug/lid behavior, physical input/display, GPU/DRM, and perceptual
  baselines remain later qualification.

- This integration merges exact independently accepted Network Settings N2
  repair `6f5d0ba9915851195a4776b3a1e2f224c369a958`. The installed `network`
  route composes only the public Network1 client into secret-free device,
  access-point, and saved-profile presentation; exact owner, epoch, revision,
  and operation fences withdraw stale truth and make displayed action
  availability identical to request admission. Literal hardware addresses,
  credentials, text-entry surfaces, radio mutation, and private service
  implementation remain outside the route. Barbara Liskov's external Claude
  exact rereview accepted the repaired descendant with P0/P1/P2/P3
  `0/0/0/3` after directly closing all four former P2 findings. Fresh merged-
  tree Debug and Release each build **2,036/2,036** and pass the mutation 5/5,
  affected 14/14, public package/policy 5/5, Network 25/25, and Settings 9/9
  selectors. Documentation validates 116 pages; strict MkDocs, source shape,
  JSON, diff, conflict, direct boundary, and poison gates pass. QQ-006.05
  remains WIRED because other platform-service Settings routes and whole-
  desktop qualification remain.

- This integration merges exact independently accepted Portal P0 repair
  `9f59a77aee9cbfd2f4f541b136ecd611e0cda798`. The resident backend owns only
  the standard `org.freedesktop.impl.portal.Settings` endpoint, projects
  complete exact-owner Settings1 appearance truth through QST-1 into the
  standard color-scheme, accent-color, and contrast values, and withdraws
  readable truth on owner, epoch, bus, or projection loss. Source and staged
  package metadata are exact Settings-only singletons; OpenURI, installed
  xdg-desktop-portal 1.20.4 Background, duplicate Settings, extra families,
  and private headers fail closed. Frances Allen's exact rereview accepted the
  repaired descendant with P0/P1/P2/P3 `0/0/0/0`; fresh Debug and Release
  each built 97/97 and passed the contained seven-row selector. The manager
  merge resolved only additive ADR/navigation conflicts and independently
  repeats strict Debug and Release **97/97 plus 7/7** each, 114-document
  validation, strict MkDocs, the 1,715-file source-shape gate, JSON, diff, and
  conflict checks. QQ-005.09 advances from ABSENT to EXECUTABLE. Host portal
  selection, toolkit reaction, every non-Settings portal family, and physical
  distribution qualification remain explicitly outside P0.

- This integration merges exact independently accepted notification live-output
  repair `89557a0a090b6b910621463b4ac97a6d1d054469`. The production shell now
  binds the exact current `org.qindaqt.Compositor` owner, consumes the ordered
  public `Compositor1.Outputs()` projection, and joins its generation and exact
  output-ID set to accepted shell-visibility and Qt inventory truth before
  resolving notification popup/center surfaces. Owner loss, invalidation,
  malformed replies, replacement, generation mismatch, and missing exact Qt
  screens fail closed; stale `QGuiApplication::primaryScreen()` no longer
  selects notification output. Charles Babbage's immutable review accepted the
  candidate with P0/P1/P2/P3 `0/0/0/1`: Debug built 297/297 plus 161/161
  adjacent actions, passed 20/20 and repeated both focused rows 25 times;
  Release built 458/458 and passed 20/20. The sole documentation-precision P3
  is corrected in this manager integration. After an initial Debug attempt
  stopped only because the `/tmp` filesystem filled, exact build-system clean
  targets reclaimed reproducible old outputs and the fresh merged tree passed
  Debug and Release **458/458 plus 20/20** each. QQ-004.09 remains WIRED until
  the preserved S3 worktree proves the real WL-0 to WL-1 layer-surface transfer
  and completes the wider whole-shell matrix.

- This integration merges exact independently accepted Display D6 repair
  descendant `9a7872aec60a5e0f8286b3d5af7fa21209e8fd65`. The packaged Display1
  process now resolves the injected durable journal before mutation authority,
  authenticates its compositor Wayland peer and lock/logind safety inputs,
  and composes the public D4 writer through the resident D2 service. Typed
  observation disposition preserves complete live truth and every Staged-or-
  later transaction across benign same-owner rejection while still publishing
  unavailability after a failed replacement-owner establishment. Mary
  Jackson's same-reviewer rereview accepted the exact descendant with P0/P1
  `0/0`; Debug and Release each passed 19/19 hostile service assertions, 7/7
  D6 package/boundary rows, and 40/40 adjacent D0-D6/session-lock rows. The
  prior in-tree poison and WaylandClient configure defects are closed. Fresh
  merged-tree Debug and Release targeted builds complete 197/197 and 228/228
  actions respectively; each passes the same 40/40 adjacent, 7/7 focused, and
  direct 19/19 hostile gates. The review's unrelated
  customization Release P2 is already repaired by integrated `fa22af50`.
  Nested compositor convergence, mixed/physical output behavior, resources,
  suspend/hotplug, and hardware qualification remain later work.

- This integration merges exact independently accepted customization-editor
  Release-portability candidate `fa22af5028e8dd4bfd9c0951cf742ea74d4b914f`.
  The panel-step helper now constructs the complete `DropTarget` value and
  copies it into the outer optional, removing GCC 15.3's optimization-only
  inactive-storage diagnostic without suppressing warnings or changing the
  panel, zone, or null-anchor contract. Grace Hopper's exact review reproduced
  the parent failure at action 59/85 and found P0/P1/P2/P3 `0/0/0/0`; strict
  Debug and Release each built 85/85 and passed the complete 6/6
  customization-editor selector plus the repaired direct row 3/3. Fresh
  merged-tree verification repeats those affected gates. This portability
  repair does not advance QQ-004.08 beyond WIRED; the Settings canvas,
  provisional live-shell binding, reveal UI, rendered matrix, and installed
  session behavior remain later work.

- This integration merges exact independently accepted Network N1 repair
  descendant `aebc4fd3d887f09ae28149f9c016a08f28c86a92`. The resident Network1
  service now composes the N0 model/client with a public Qt transport and a
  libnm-confined NetworkManager adapter. Exact upstream-owner notifications
  retire old generations beneath the fact-refresh interval; admitted backend
  work is queued until the delayed bus reply is owned; definite scan failure
  removes provisional freshness while uncertain cancellation remains
  conservative. Katherine Johnson's exact rereview found P0/P1/P2/P3
  `0/0/0/0`, passed strict Debug and Release 21/21 each, repeated four
  mutation-sensitive rows ten times each for 40/40, and passed the positive
  boundary, six-poison negative, and installed lifecycle selector 3/3. Fresh
  merged-tree Debug and Release each build 111/111 focused actions and pass
  the complete 21/21 Network selector with host display and bus variables
  removed. Physical radios, UI, persistence, external secret-agent/credential
  interaction, distribution policy, and hardware qualification remain later
  gates.

- This integration merges exact independently accepted Power P2 descendant
  `9e4b7a60f2bcc9c9229418a47c2c1801a343a876`. The production panel applet
  composes only the public PB-1 client through a shell-private controller,
  requests independent `power.read` and `power.control` grants, clears stale
  truth and pending operations on exact-owner replacement, exposes compiled
  keyboard-accessible QML, and is discovered through the audited manifest,
  registry, host, profile, and installed-package seams. Ada Lovelace's exact
  descendant rereview found P0/P1/P2/P3 `0/0/0/0`; Debug and Release each
  passed the six applet-integrity rows, eight Power rows, and 11 direct manifest
  cases. Fresh merged-tree Debug and Release each build 327/327 focused
  actions and pass the combined 14/14 selector plus 11/11 direct manifest
  cases. QQ-004.13 advances from WIRED to EXECUTABLE. PB-1 still reports
  honest `upstream-not-integrated` truth; live providers, successful host
  mutations, nested interaction, and physical hardware remain later gates.

- The manager merge `7277771a63747bbcec957465e5f0b676e69168d0`
  integrates exact accepted Display Settings descendant `2f429c11`. The live
  `display` route composes the public D3 client/coordinator into bounded
  snapshot, draft, topology-validation, preview, confirm, and revert behavior;
  preserves authoritative coordinate truth across output replacement and
  same-output refresh; and exposes keyboard-accessible output selection and
  integer coordinate commits through the installed Settings application.
  Katherine's terminal rereview found P0/P1/P2/P3 `0/0/0/0` after the sole
  documentation-integrity defect was repaired. Exact Debug and Release review
  each built 328/328 focused actions and passed 12/12 rows, the compiled page
  passed 10/10, the independent interaction probe passed 7/7, and four hostile
  mutations were killed. Fresh merged-tree verification builds 328/328 and
  passes the same combined 12/12 selector. Display resident composition is now
  integrated by D6; nested preview/confirm/revert convergence remains S3 work; physical
  displays and assistive-technology integration remain release gates.

- The manager merge of exact accepted candidate `acd0168` integrates Display
  D5's crash-safe filesystem journal behind the D4 `JournalStore` boundary.
  The injected effective-user-owned state root, fixed names, canonical bounded
  codec, mode-0600 exclusive temporary file, file sync, atomic replacement,
  and directory barrier preserve one complete recovery pre-image without
  hidden HOME/XDG authority. A typed `DurabilityUncertain` outcome prevents a
  visible rename or unlink from authorizing forward apply before the directory
  barrier is proven; even an already-absent clear retries that barrier and the
  D1 machine remains cleanup-only `Stuck` with zero apply requests until a
  concrete durable clear. Galileo's terminal exact rereview found P0/P1/P2/P3
  `0/0/0/0` and passed strict Debug and Release journal/writer/transaction
  12/12, direct lifecycle 4/4, adjacent service/client 10/10, package poison,
  docs, strict MkDocs, shape, lineage, provenance, and residue gates. Manager
  replay builds all 130 focused actions and passes the 12/12 and adjacent 5/5
  selectors serially. Resident startup recovery/writer composition,
  authenticated lock/logind safety, nested convergence, mixed
  outputs, resources, and physical hardware remain D6+.

- `26bb7f5` supplies the exact independently accepted private interactive
  desktop S2 replay. Astra's immutable Gemini review found P0/P1/P2/P3
  `0/0/0/0`, completed a fresh 2,338-action build, passed 73/73 desktop-session
  units and both private boot/interaction rows, and preserved the candidate
  byte-clean. The combined D4+S2 manager tree completes 2,201/2,201 build
  actions and passes package, boot, and interactive 3/3 plus 73/73 units. Its
  private run `831b6c817364cd4765468fa3194f0d96` observes zero active centers
  before exact `Meta+N`, then a mapped 440x640 center; captures a 1920x1080
  parent frame with 77 full-frame and 48 bound-region colors; measures 167,633
  KiB across all eight QindaQt roles under the 1,048,576 KiB ceiling; and
  records eleven authenticated terminal phases with zero survivors. This
  advances QQ-006.09 from MODELLED to WIRED without claiming the wider DPI,
  theme, multi-output, screen-reader, GPU, or physical-device matrix.

- `d7691ac` integrates the exact independently accepted Display D4 public
  QtWayland output-management writer. Galileo's immutable review found
  P0/P1/P2/P3 `0/0/0/0`, verified both lifecycle repairs and both decomposition/
  mutation-coverage repairs, and passed Release D4 5/5, Debug D0-D4 26/26,
  installed package poison, exact protocol hashes, docs, strict MkDocs, shape,
  provenance, cleanliness, and zero residue. Fresh manager-tree Debug
  verification built all 23 executable Display targets and passed the complete
  D0-D4 selector 26/26. The packaged resident remains deliberately fail-closed
  until authenticated lock/logind safety, writer/journal resident composition,
  and contained nested convergence land.

- `c819db8` integrates the exact independently accepted Display D3 typed
  asynchronous client and D2 transaction-summary projection replay. Astra's
  immutable Gemini review found P0/P1/P2/P3 `0/0/0/0`; the replay preserves
  all 20 D3 leaf blobs and seven D2 source/test blobs while retaining every
  current-manager shared-registry entry. Fresh manager-tree strict Debug and
  Release builds complete 81/81 targeted actions and pass the exact seven-row
  D2/D3 selector in each profile. D4 now supplies the separately integrated
  compositor writer, D5 supplies the durable journal, and the Display Settings
  route is now integrated; resident composition, nested convergence, hardware,
  and resource proof remain.

- `0c9f4b0` integrates the exact independently accepted Settings Center S1
  repair over typed navigation commit `80a91f8`. Noether's immutable rereview
  found P0/P1/P2/P3 `0/0/0/0`; Debug and Release passed 9/9, the direct page
  binary passed 6/6 under `QT_FATAL_WARNINGS=1`, the external responsive focus
  harness passed 5/5, and package-isolation poison, docs, source shape, strict
  MkDocs, provenance, and cleanliness passed. Fresh manager-tree focused
  build and the exact 9-row selector plus direct 6/6 pass. QQ-006.04 advances
  WIRED to EXECUTABLE; most platform pages, drag-from-configuration editing,
  cross-app visual matrices, and live assistive-technology proof remain.

- `2ae29f3` integrates the exact independently accepted Display Color C0
  series. The GLM repair defeated all eight hostile review reproductions;
  independent Gemini Pro review found P0/P1/P2/P3 `0/0/0/0`, completed strict
  Debug and Release builds, passed 6/6 registered rows and 46/46 direct cases,
  and preserved the candidate tree exactly. The fresh manager tree builds all
  1,597/1,597 actions, passes 6/6 registered rows and 46/46 direct cases, and
  passes documentation, source-shape, strict MkDocs, and diff gates. QQ-005.07 advances
  ABSENT to EXECUTABLE. C0 remains a pure injected model: live ICC discovery
  and import, persistent assignment, compositor application, Settings UI,
  nested HDR/WCG proof, and physical hardware qualification remain later.

- `ea4d986` replays the exact independently accepted Network N0 series onto
  the Terminal and Bluetooth manager tree with additive shared registries.
  Independent exact review found P0/P1/P2/P3 `0/0/0/0`, proved all 49 Network
  leaf blobs byte-identical and all seven shared paths additions-only, and
  passed Debug/Release 13/13, direct 118/118, eight mutation checks, package,
  poison, docs, and provenance gates. Fresh manager evidence passes 64/64
  focused build actions, 13/13 registered rows, source shape over 1,477 files,
  99-page docs, and strict MkDocs. QQ-005.04 advances ABSENT to EXECUTABLE;
  resident service, NetworkManager/secret transport, persistence, UI, radio
  mutation, and hardware qualification remain N1+.

- `c08b32e` replays the exact independently accepted Bluetooth B0 series onto
  the Terminal milestone with additive Terminal/Bluetooth ADR, module, source,
  test, and documentation registries. Independent exact replay review found
  P0/P1/P2/P3 `0/0/0/0`, proved 54/54 Bluetooth blobs byte-identical, and
  passed 9/9 rows, 70/70 direct assertions, the staged package and its poison
  negative. Fresh manager evidence passes all eight source/private-bus rows,
  source shape over 1,431 files, 96-page docs, strict MkDocs, and Team Board
  17/17. QQ-005.05 advances ABSENT to EXECUTABLE; production BlueZ, hardware,
  pairing UX, Bluetooth audio, suspend/hotplug, resource, and UI remain later.

- `4f99a7f` replays the exact independently accepted Terminal S0 series and
  its relocatable-qtermwidget package repair onto the current manager tree.
  Independent exact review found P0/P1/P2/P3 `0/0/0/0`; all 20 production
  Terminal blobs match the private-Weston-qualified candidate. Fresh manager
  evidence passes 63/63 build actions, 9/9 registered rows, 7/7 appearance
  cases, 4/4 real-adapter cases, source shape over 1,383 files, 93-page docs,
  and strict MkDocs. QQ-006.08 advances from ABSENT to EXECUTABLE; S0 does not
  claim tabs/profiles, settings persistence, AppShell/global-menu integration,
  a nested screenshot matrix, or whole-application assistive-technology proof.

- `d0e0809` replays the exact independently accepted Text Editor AppShell
  migration `75f786e9`. The manager tree builds the seven focused editor
  targets in 139/139 actions and passes the Text Editor selector 10/10 plus the
  rebuilt AppShell/File Manager/Appearance adjacent selector 17/17. Source
  shape checks 1,354 files, documentation validates 90 pages, strict MkDocs
  and all 16 Team Board tests pass, and only the manager-owned provider-status
  record remains operationally modified. The later localization/global-menu
  authority is a nonblocking P3; no portal or live desktop claim is added.

- Branch: public `main`
- Functional boundary: public milestone `ab36cd8` plus exact accepted
  Appearance Settings S0 candidate `d71fac4` and the privately qualified
  1920x1080 whole-desktop boot boundary in this integration change
- Outcome: qualified QST-1 and Controls, bounded Audio1, Display D0/D1/D2,
  live Notifications and Appearance settings routes, executable native Text
  Editor S1 and local File Manager S0, and executable shared
  QindaQt.AppShell 1.0 contracts, plus a production-built private whole-desktop
  boot with exact topology, a 1024 MiB PSS ceiling, and bounded teardown
- State: independently accepted, manager-qualified, and published with a
  documentation-only project-identity descendant

The baseline combines generic persistent Settings1 and the first-class
Notifications route with QST-1's pure semantic token derivation, accessibility
overrides, read-only QML adapter, and installed consumer packages. The
Settings1 resident exits on permanent session-bus loss; a new daemon activates
a new process and lineage rather than reconnecting stale repository state.
QST-1 owns semantic policy without importing a general application framework
or widening the theme schema. Audio1 adds a versioned, asynchronous Qt
boundary over a resident service whose production WirePlumber and GLib handles
remain confined to one private worker thread. Run generations, owner/epoch/
revision lineage, and atomic validation prevent stale or malformed backend
state from reaching future shell and Settings consumers. Display D0/D1 adds a
revisioned compositor inventory plus bounded protocol, identity, topology, and
reversible transaction state. Text Editor S1 adds the first native application:
one local UTF-8 document with optimistic conflict checks and atomic persistence.
The installed Notification Live path qualifies the shell shortcut,
keyboard/focus behavior, Settings1 persistence and replacement, Do Not Disturb,
critical bypass, shell restart, authenticated private lock privacy, and bounded
teardown across the required nested resolution and scale matrix.

Integrated evidence:

- The combined production graph built 612/612 targets and the dependency-light
  integrated suite passed 189/189. The private `desktop.virtual.boot.1080p`
  row then passed with one `Virtual-0` 1920x1080@1 output, exact compositor,
  Settings1, Audio1, and Notifications owners, mapped Settings and Text Editor
  windows, the supervised shell/session process topology, zero teardown
  survivors, and 88,688 KiB resident PSS against the 1,048,576 KiB ceiling.
  Cold-boot polling now keeps each probe inside its fixed one-second lifetime:
  service gaps produce retryable complete snapshots under the outer 15-second
  budget instead of allowing an inner wait to self-timeout before evidence.
- The exact Appearance Settings repair `d71fac4` passed independent rereview
  with P0/P1/P2/P3 `0/0/0/1`. Its six-target warning-clean build and direct
  suites passed 7/7 values, 8/8 preview, 11/11 plus 6/6 adversarial model,
  9/9 page, and 10/10 migration checks; registered selectors passed 4/4
  Appearance, 5/5 Settings application/package, and 1/1 migration rows. The
  manager's combined tree repeated those registered rows, retained both
  Notifications and Appearance installed routes, and made `DesktopVirtual`
  stage the Appearance, Tokens, and Controls transitive runtime instead of
  publishing an incomplete Settings package. The remaining P3 is later live
  assistive-technology/nested visual qualification; no host desktop or input
  was contacted.
- The exact File Manager runtime/package repair `3fd3842` passed independent
  rereview with P0/P1/P2/P3 `0/0/0/1`: fresh strict serial build 138/138,
  focused File Manager selector 8/8, hostile parent failure on all three
  repaired seams, real staged `Loading` to `Ready`, bounded timeout/error and
  nested-loop lifetime probes, exact relative RUNPATH, confined QML/library
  inventory, strict docs, source shape, and clean provenance. The manager's
  combined tree separately builds the five focused targets and passes the same
  8/8 selector plus all 53/53 File Manager, QST/Controls, AppShell, and
  Power/Brightness rows after a complete installable-tree build. Strict
  72-page documentation and the 1,098-file source-shape gate also pass. The
  remaining P3 is a
  direct repository-owned timeout/Error unit row; the installed runtime row is
  already non-vacuous and the authority remains read-only/local.
- The exact repaired contained-virtual-desktop candidate `d08747d` passed an
  independent exact-commit rereview with P0/P1/P2/P3 `0/0/0/0`. On the
  combined tree, all 62/62 focused Python units pass, 14 harness sources
  compile in memory, source shape checks 1,069 files, documentation validates
  68 pages, strict MkDocs passes, and the staged diff is whitespace-clean.
  This integrates the authenticated sandbox, package contract, topology,
  resource, evidence, and teardown boundary only. No compiler, private desktop
  boot, screenshot, input, or host-session action ran in this merge.
- The exact PB-0 candidate `3078386` passed independent GLM rereview with no
  P0/P1/P2 finding. The combined tree built all five focused test targets,
  passed 6/6 Power/Brightness CTest rows and 54/54 direct QtTest cases, and
  retained 5/5 Display1 and 5/5 AppShell regressions after their binaries were
  built. Documentation navigation, strict MkDocs, source shape, and whitespace
  also pass. PB-0 remains a pure WIRED boundary, not a resident service or UI.
- The exact PB-1 collision-recovery descendant
  `a8a57a9856666c6293fac6872c27c0be9928d8c4` passed Noether the 5th's
  immutable rereview with P0/P1/P2/P3 `0/0/0/0`. The manager merged it onto
  the D4+S2 tree without conflict, completed 139 incremental build actions,
  and passed the exact client/service/package/private-lifecycle selector 8/8.
  Reviewer probes prove valid profile/session siblings recover both when a
  colliding battery identity is replaced and when battery facts become
  unavailable, while intrinsically malformed profiles never resurrect. PB-1
  is an EXECUTABLE resident injected/unavailable boundary; production UPower,
  logind, profile and brightness adapters, policy persistence, Settings/shell
  UI, physical hardware and suspend/hotplug proof remain later work.
- The exact repaired AppShell candidate `5c914a6` passed independent GLM
  rereview with no blocking finding. The combined tree then built the five
  AppShell targets serially and passed 5/5 action-registry, coordinator,
  offscreen accessibility/close-consent, source-policy, and clean installed-
  consumer rows, plus documentation navigation, strict MkDocs, source shape,
  and whitespace checks.
- The immutable Notification Live candidate passed an independent five-profile
  private nested matrix and ten repeated 1080p lifecycles. The conflict-resolved
  manager commit then passed an independent exact-tree integration review, a
  fresh 1,299-action combined Debug build, 11/11 exact focused regressions, and
  a fresh installed private 1080p smoke. No matching private process or recent
  fixture root remained afterward.
- The exact Text Editor candidate passed independent review, then built in the
  integrated Debug tree and passed all 8/8 focused document, store, controller,
  large-document, offscreen window, desktop metadata, CLI, and installed-theme
  tests. Its accepted candidate also passed Release/package proof and measured
  266 ms startup with 19,511 KiB median PSS.
- The accepted Audio candidate and the exact integrated functional tree both
  received different-worker review with P1/P2/P3 `0/0/0`.
- Fresh strict-warning Debug and Release builds passed 749/749 steps each.
  The focused Audio selector passed 7/7 and the complete QindaQt registry
  passed 108/108 in both configurations.
- Debug and Release activation/runtime/reset lifecycle stress passed all three
  tests for ten repetitions each: 30 executions per configuration, 60 total.
- A fresh ASan+UBSan build passed 59/59 focused steps and all 7/7 Audio tests
  with leak detection and halt-on-error enabled, including the 250-cycle
  worker teardown and deterministic reset-source barriers.
- A fresh testing-disabled production/package build passed 485/485 steps and
  all four QML-lint targets. Its 186-file staged install contains the exact
  Audio executable, public libraries/headers, D-Bus descriptor and XML, and
  hardened systemd user unit with staged executable resolution.
- The exact installed Audio descriptor completed 10/10 private-D-Bus daemon-
  loss/replacement cycles: 20/20 staged service activations and exact PID exits,
  10/10 distinct owner/PID/epoch replacements, zero surviving staged services,
  and zero fixture roots.
- Documentation link/navigation validation, source-shape audit, strict MkDocs,
  whitespace, and post-test process cleanup passed on the integrated tree.
- No active desktop, user session bus, global input, host audio graph/device,
  physical display, or physical screen lock was touched by this evidence.

## September 12 File Manager S5 network browsing integration

- Exact File Manager S5 candidate `da0d1d55` and its independently accepted
  repair `f05f196e` are integrated as `dab497c7` and `c4f5385b`. The public
  boundary now browses bounded asynchronous `smb://` and `sftp://` locations
  through injected KIO, keeps local behavior intact, leaves Empty Trash gated
  only by mutation activity, and disables every Filter entry point while a
  remote folder is current.
- The integrated tree rebuilt the application and four new network/action test
  binaries warning-fatally. The exact network-location, navigation-controller,
  KIO-backend, mutation-action-binding, global-menu identity-policy and private-
  bus export rows pass 6/6 with the documented offscreen environment. The
  private-bus row initially lacked its separately registered helper binary;
  building that target and rerunning only the failed row passed, without a
  duplicate full gate.
- This is source integration, not installed/live adoption. Real credentials,
  mounts, network previews, and assistive-technology qualification remain
  separate. The review's nonblocking P3 is to encode the offscreen environment
  directly on the new CTest registration when that row is next touched.

## Next outcome

Display D7 is integrated through `6c451420` after the same independent reviewer
accepted the bounded ADR-0150 repair `95d4c595`. The integrated tree rebuilt
the seven affected protocol/service/writer targets at `-j2`, passed all six
registered brightness rows, and passed the private two-output nested-KWin proof
20/20. The proof used disposable runtime and D-Bus roots and did not touch host
display state. This delivers immediate Display1 brightness admission for
capable external outputs; Power Settings controls and physical hardware
qualification remain separate.

Extend the accepted private interactive desktop S2 evidence described in
[Task list](TASK_LIST.md) across WUXGA, 1440p, representative 125%/150% scales,
light/dusk/dark themes, and a real multi-output arrangement. Preserve the exact
private-seat input, machine-bound screenshot region, all-eight-role 1,024 MiB
ceiling, and authenticated zero-survivor teardown without connecting to the
host pointer, display, session bus, or user configuration.

The reusable `QindaQt.Controls 1.0` component set is now integrated after exact
independent Debug/Release, visual, accessibility-event, package, source-policy,
and PSS qualification. The revisioned compositor output inventory and contained
virtual-output development seam are also integrated after exact review and
focused integrated-tree verification. The pure Display1 protocol, identity,
topology, and reversible transaction model are now integrated after the
same-revision lineage defect was reproduced, repaired, and exactly rereviewed.
The resident Display1 service and exact-owner compositor inventory adapter are
now integrated at `a5528f8` after the A/B/A epoch-reuse defect was repaired and
two independent exact reviews passed. A fresh combined-tree Debug build passed
68/68 focused build steps and all five Display1 service tests, including both
serial private-D-Bus lifecycle rows, with no surviving service or fixture.
Display1 now exposes the fail-closed D3 typed asynchronous client and
server-projected reversible transaction coordinator; D4, D5, and the Display
Settings route are integrated separately. Production output mutation remains
unavailable until resident writer/journal composition and contained nested
preview/confirm/revert convergence proof land.
Power/Brightness PB-1 is integrated as an EXECUTABLE resident service/client,
package and private lifecycle boundary over the PB-0 protocol/aggregation/
brightness foundation. PB-2 production upstream adapters and policy remain
behind the routed session-lane activation contract. A source-only handoff or a
live worker process is not completion.

### Additional owner outcomes — 2026-09-29T19:51:04+00:00

The owner added a persistent gathered layout for rolled-up containers and iconified
windows, regardless of fullscreen/windowed origin: clear of the top bar, no overlap,
overview ordering/columns, reliable app icons and visible app identity. A fresh isolated
`feature/gathered-minimized` lane owns layout/presentation/restoration and accessible overflow.

A documented opt-in native application placement API is queued: an app can request a new
application window as a container tab or as a tile beside its current window, creating a
container for a solo source. The app owns its accelerator and content/window creation;
the compositor owns authenticated target adoption and atomic topology changes. Existing
unauthenticated development-control mutators must remain disabled in production.

Documentation tooling is preserved in overlay branch `build/mkdocs-portage` at `07bc89e`.
Five new recipes, hashes/Manifests, pkgcheck and nine Portage test-image builds pass.
Strict documentation uses those test images; no system software merge or delivery change.
The bridge failure-mode test now asserts exact expected warnings and fails every other
warning with QtTest: Qt global fatal-warning handling aborts even ignored expected warnings.
Other affected CTests retain `QT_FATAL_WARNINGS=1`.

### Native keyring storage boundary — 2026-09-29T20:08:00+00:00

PK1 candidate `720a503e` passes native configure/build and four focused CTests on
both qinda and qinda-top. Manager strict MkDocs and 438-page links/navigation pass.
Storage owns bounded authenticated crypto/format, wiped locked/dump/fork-excluded
secret pages, and no-follow atomic private-file persistence. The public search key
allows offline attribute guessing; locked loaded results remain unauthenticated until
unlock, as ADR-0292 documents. Daemon caller policy, single-writer/rate limits,
Secret Service transport, PAM, UI and imports remain PK2–PK6. No real keyring data read.

Laptop fork consumer/plugin/launcher/session targets build and six focused ABI/session
checks pass at `f1abe8ed` with the staged fork; no binaries are installed system-wide.

### Native application SDK acceptance — 2026-09-29

Exact candidate `6db8864b` implements optional `qindaqt_window_manager_v1` and
the public Qt/CMake SDK. Apps own accelerator handling and create their new
windows; the compositor authenticates both surfaces on the same connection,
fences foreground/lock/lifetime/rate state, and commits tab/tile placement
atomically. Private installed SDK consumer and native 1080p/150% scenes pass;
each native row verifies 77 results plus actual group, active-page and split
geometry. The complete pre-SDK recovered source tree also compiles successfully.

The owner's added voice scope uses existing Gabbee command mode and hotkey.
A shared typed semantic command boundary and composable target/placement grammar
are being implemented; 90% maximize means centered 90% width and height inside
the usable output, leaving a 5% border on each side. Named targets must resolve
uniquely and stale command contexts fail without retargeting. These source
acceptance results do not claim final deployment or the full Plasma-free program.

Native key-store PK3 source candidate `f0d6edae17ea722a3d8604902cbe142e85f1ad69` is accepted after manager integration build and12/12 focused fatal-warning CTests. SYSTEM owner trust never accepts a supplied PID or user bus address. The system launcher clears display environment and waits for supervisor attachment joined to the native compositor bus owner/kernel peer; each prompt inherits the exact validated ordinary FD. No privileged locker FD is shared. Real system activation/rendered physical roles and credential migration remain pending; PK4 worker owns native Passwords & Keys in a new isolated worktree. Logs `.cache/manager-gates/keyring-pam-integration-{build,tests,docs}.log`.
