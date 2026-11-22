## November 22 — dropped container title rows: desktop r60 on both hosts

A maximized container's auto-hidden title row now hangs from the top of the
screen when it drops (ADR-0464, `175a82ba2`): no frame edge across the
split-deck gap and no member focus cue below the row. Installed on qinda
(source) and qinda-top (qinda's binary) on 2026-11-22 from overlay `18960ba`:
`gui-wm/qindaqt-desktop-0.1.0_pre20261002-r60` (`package/dropped-title-r60`
`04647dc3d`). Takes effect at the next login. Open:

- [ ] Look at a dropped Corner Bar row and a classic row in an installed
  session after the next login.

## November 20 — auto-hidden maximized title bars: desktop r59 on both hosts

Settings → Appearance gains **When maximized** for windows and for containers
(ADR-0463, `215269488`): with Auto-hide a maximized window or container gives
its title rows to the content and the bar drops down over the content while
the pointer rests at the top of the screen. Installed on qinda (source) and
qinda-top (qinda's binary) on 2026-11-20 from overlay `d2a8978`:
`gui-wm/qindaqt-desktop-0.1.0_pre20261002-r59` (`package/maximized-title-r59`
`5b54a78a5`). The option takes effect at the next login. Open:

- [ ] Look at the dropped bar in an installed session after the next login,
  for a window and for a container, with and without a top panel.
- [ ] A touch gesture for the bar.
- [ ] The existing nested pixel rows and this one still lack a capture path
  on the non-dumpable fork.

## November 20 — voice commands: desktop r58 and Gabbee 0.1.0_p20261120 on both hosts

`org.qindaqt.WindowManagement1` gains the read-only `DescribeScene` method
(ADR-0462) and the `rename-tab` operation (`b19336b77`, 23 operations).
Gabbee `2701fd4` adds an optional command interpreter that uses them: ordinary
phrasing, compass placement, named tabs and containers, spoken window names,
application menus, folders, volume, brightness and media. Installed on qinda
(source) and qinda-top (qinda's binaries) on 2026-11-20 from overlay
`1cc26c1`: `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r58`
(`package/voice-assistant-r58` `2fecc50e4`, which also carries the bug sweep
merged after r57) and `app-accessibility/gabbee-0.1.0_p20261120`. The
compositor plugin is adopted at the next login; until then the interpreter
works without containers, tabs and menus. Open: a spoken end-to-end run in an
installed session, the Claude API provider against the real API, moving a
window to another output.

## November 16 — desktop r57 and System Monitor r1 installed on both hosts

System Monitor lays out in text units and stacks into one scrolling column
in small windows (`cf018ec39`); the notification applet imports Tokens and
roster members tolerate a null host (`23a5e63c0`). Installed on qinda
(source) and qinda-top (qinda's binaries) on 2026-11-16 from overlay
`ccca177`: `gui-wm/qindaqt-desktop-0.1.0_pre20261002-r57`,
`gui-apps/qindaqt-system-monitor-0.1.0_pre20261116-r1`. `qcheck` passes on
both; installed Viewer, Voice and Screenshot now apply the session theme.

Paused by the owner, not merged or packaged: QindaStudio literal text sizes
(`work/desktop-text-20261116` `0875283`) and QindaOffice token publication
(`work/desktop-tokens-20261116` `7836811`).

Open: the preset shows briefly when an app starts before Settings1 answers;
System Monitor stacked-mode caveats; unwired QindaTK apps keep the toolkit's
own colours.

## November 16 — QindaTK apps stayed tiny after r56: repaired and installed on both hosts

Three defects: unwired QindaTK apps never got the font size (QindaTK D-364,
ADR-0461); the token session of ADR-0460 never published in installed apps
(`6a4a8661b`, synchronous singleton lookup); the bridge painted status
colours black (QindaTK D-365). System Monitor's columns grow with text.

Installed on qinda (source) and qinda-top (qinda's binaries) on 2026-11-16
from overlay `0c3624a`: `dev-libs/qindatk-0.1.0-r25`,
`gui-apps/qindaqt-system-monitor-0.1.0_pre20261116`,
`gui-apps/qindalink-0.1.0_pre20261116`. `qcheck` passes on both; the
installed System Monitor renders the session theme and large text on both.

Open: theme colours for Screenshot, Voice, Viewer and QindaLutris wait for
the next desktop revision; dashboard panel heights at large text; QindaStudio
literal sizes; the notification applet's missing Tokens import.

## November 15 — text follows the interface font; desktop r56

Settings' font family, size and text scale now reach every shell surface
(the type ramp, panels that grow with text), window and container titles,
and the QindaTK apps, which publish QST tokens through one shared session.
Appearance gains interface density and Text and size presets. Quick launch
grows the hovered pin's name as a tab out of the bar and lifts the pin on a
keycap; Qind Qompany dresses it in enamel, Barlow label tape and its livery
stripe (ADR-0456, 0457, 0458, 0460). The desktop carries an SDK ABI sub-slot
so library consumers rebuild when it changes (ADR-0459).

Container-wm `4e26c654d` on hub main; desktop `0.1.0_pre20261002-r56` is one
build of `package/text-wave-r56` (`f2fa8d662`). 11 touched targets build, 22
focused rows pass, strict MkDocs passes; an independent recipe review found
one blocking pin, repaired in overlay `5e325a9`. Installed on qinda from
source and on qinda-top from the signed binary, with System Monitor,
QindaLink and removable media from the same commit (overlay `f6714a2`).
Both hosts adopt at next login.

Open: a live look at the name tab; QindaStudio on qinda-top; the Android
Applications snapshot (skipped by the owner); container rows fixed at 28 px;
`decoration_painter.cpp` decomposition.
[Exact handoff](../ops/team/messages/20261116T040000Z-claude-text-wave-r56-handoff.md).

## November 15 — Qind Qompany option set, desktop r55

An opt-in appearance for the whole desktop from the owner's game *Qind
Qompany: Origin of Species* (ADR-0455): themes Qind Qompany and Qind Qompany
Seawall; the Workshop Issue decoration (cut-corner navy title tabs on windows
and containers, a marigold livery stripe on the one in use, bone keycap
buttons); the Ledger and Roster layout with the global menu, whose task list
shows every window a container holds; desktops as rungs, a label-tape clock, a
chapter card on the desktop; seven Origin wallpapers and The Lantern saver.
Every default, shipped theme and layout is unchanged.

Container-wm `6c0888f1c` on hub main. The broad sweep passes 555 of 596 rows;
the rest fail identically without this change or cannot run on this host.
Three independent reviews accepted the commit and the recipe with no blocking
finding. Desktop `0.1.0_pre20261002-r55` (overlay `a71e5a4`, source
`package/qind-qompany-r55` `fd7933223` = main plus the controller picture
mapper qinda ran as r54) is installed on qinda from source and on qinda-top
from the signed binary; `qcheck` verifies 2761 files on each and the installed
shell lists the set. Nothing was restarted; both hosts adopt it at next login.

Open: a person looking at the cut-corner decoration on a real window; Barlow
is not packaged; the mapper is still unmerged on main and also claims ADR-0455.
[Qind Qompany](wiki/shell/qind-qompany.md).
[Exact handoff](../ops/team/messages/20261115T234802Z-claude-qind-qompany-r55-handoff.md).

## November 15 — QQ_Term hosts agent CLIs

QQ_Term 0.4.0 (QindaQt_Apps `215554e`, release `3ea533e`) with QindaTK r23
(`5b6dbe5b`, D-363) runs Claude Code, Codex, Kimi Code and OpenCode with the
terminal behaviour they negotiate. The engine answers the kitty keyboard
protocol, synchronized output, colour and capability queries, clipboard
writes, notifications and OSC 7501 program status in front of libvterm. The
window sends real key events through that, reviews only unsafe pastes, turns
status into a title prefix, attention and one notification, draws box
characters without seams, and hangs up a program before killing it on close.

Shift+Enter adds a line in all four prompts. Before this work it submitted,
frames tore while streaming, copying from a full-screen agent did nothing, a
closed window killed the agent outright, and Ctrl+J reached shells as an
escape sequence.

The toolkit passes 172 protocol unit vectors, 61 PTY round trips and its 28
earlier terminal checks. The application passes eight private regression
groups in ten consecutive runs. An independent review of both diffs found
defects reachable from program output (three replies echoed request bytes
into the program's input, one tokenizer state was unbounded); they are fixed
and tested. Each CLI ran from its installed package with offscreen rendering.
Strict MkDocs and the document link check pass.

Overlay `9f5f1a5` publishes `=dev-libs/qindatk-0.1.0-r23` (ABI subslot 0/18
unchanged) and `=gui-apps/qqterm-0.4.0`. Both are built and installed on qinda
with signed binary packages; `qcheck` verifies 743 and 58 files and
`/usr/bin/qqterm` reports 0.4.0. Rebuilt against the installed toolkit, the
application's eight groups pass; the installed engine shows a two-line prompt
after Shift+Enter in all four CLIs; the installed terminal hosts Claude Code
on headless Weston and ends it on close. Existing sessions keep loaded code;
`qqterm --new-instance` starts the updated executable. qinda-top installed
both signed binary packages the same day (`qcheck` 743 and 58 files); its
default resolver needed `--backtrack=0`, see the November 15 laptop message.

Open: a person at the keyboard on the live desktop, logical-line reflow,
`OSC 8` hyperlinks and grapheme-cluster widths.
[Terminal integration](wiki/apps/terminal.md#november-15-agent-clis).
[Exact handoff](../ops/team/messages/20261115T093953Z-claude-qqterm-agent-clis-handoff.md).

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

## November 2 — QindaLink M2: applet, phone apps, notifications and SMS integrated and proven on the phone

Integrated on main (`0436d85ce`):
- the panel applet (ADR-0437);
- phone apps as desktop windows (ADR-0435, FFmpeg/VA-API), with the user's
  pause-on-screen-off decision;
- phone notifications;
- SMS/MMS (`Link1.Messages`);
- the phone UI on QindaTK (QindaTK main `9ff55fb`: the D-354 Android build
  plus the D-355 qmldir fix).

Each candidate passed an independent review and a repair round. The
merged-tree gates on the combined tree were:
- 16/16 `qindaqt.link-*` rows (core, notifications, messages, mirror);
- the JVM engine suite;
- 25 applet guard and panel rows;
- validate-docs and mkdocs --strict.

**Verified on the user's SM-S948U (Android 17), read-only, with no content
printed:**
- USB pairing with the Keystore identity; both sides showed 576 763.
- Reconnection after a service restart without pairing again.
- The QindaTK home screen rendering.
- A 45-notification snapshot plus a test notification mirrored (lengths and
  hashes only).
- 429 SMS threads with no duplicates.
- One 27,665-message thread (19,539 SMS, 8,126 MMS) paged in 139 pages with
  no duplicates.
- A streamed calculator accepting taps and text, resizing, and reporting
  that it exited.

**Not done:**
- Any SMS send (it needs the user's approval).
- Live phone input and macros. That needs one RemoteDesktop portal approval
  from the user, and the lane is in repair.
- Vault (the phone part is in progress).
- Caller authority for sensitive Link1 members (in progress).
- The QindaTK desktop app (in progress).
- LAN mode and packaging.

## November 2 — QindaLink link core integrated (desktop service + phone engine)

The QindaLink desktop core (`922695b60`) and the phone engine (`e52aae6c2`)
are merged on main. An independent cross-review accepted both with P1s, and
the same implementers repaired them. The review also tightened the
[protocol 1 contract](wiki/reference/qindalink-protocol-v1.md), adding
edge-case vectors and bounds on unpaired connections.

**Desktop.** `qindaqt-link-service` exports
[`org.qindaqt.Link1`](wiki/reference/link1-v1.md) over:
- TLS 1.3 with pinned P-256 keys;
- code-comparison pairing;
- a 10 s hello deadline, a 120 s unpaired lifetime, at most 8 unpaired
  connections and one pairing at a time;
- durable-pin-or-abort, and a fail-closed identity;
- ADB reverse tunnels (the unit keeps USB/hotplug visible and does not kill a
  shared adb server).

**Phone.** A Java engine in a debug APK, with a plain-QtQuick UI. Its writes
are bounded, it uses a write watchdog, and its pairing code uses
locale-independent digits.

Integration evidence on the merged tree:
- 9/9 `qindaqt.link-*` CTest rows pass.
- The JVM runner passes 68/68 vector checks plus the session tests.
- `phone/engine-tests/run-cross-impl.sh` pairs the real Java session with the
  real service over TLS 1.3 on a private bus: equal codes, pin stored, phone
  status in `Devices()`.
- validate-docs, mkdocs --strict and source shape (no QindaLink issues) pass.

**Not yet recorded:** on-device pairing over USB, and the Keystore handshake
on the phone. The phone was unplugged during integration. Not installed; no
package revision. Next are the QindaTK Android build and the app-streaming
lanes (running), then the M2 features.

## November 2 — QindaLink phone companion design accepted

QindaLink is a phone companion written for QindaQt to replace KDE Connect.
It covers SMS, phone notifications, phone apps as desktop windows,
phone-as-touchpad/keyboard with macros, and a phone-held password vault that
types into the desktop. The user chose Qt/QML + QindaTK for the phone UI and
the name QindaLink.

[ADR-0433](wiki/adr/0433-qindalink-phone-companion-architecture.md) fixes the
components. The phone engine is Java and its UI is QML/QindaTK. Streaming uses
a shell-user mirror server over ADB. The desktop runs `qindaqt-link-service`
with `org.qindaqt.Link1`, sends input only through the RemoteDesktop portal,
and never holds vault secrets.
[ADR-0434](wiki/adr/0434-qindalink-pinned-tls-transport-and-sas-pairing.md)
fixes TLS 1.3 with pinned P-256 keys and committed six-digit code pairing.
The wire contract is
[QindaLink protocol 1](wiki/reference/qindalink-protocol-v1.md). Golden
vectors in `tests/link/vectors/` bind the C++ and Java codecs. The
[plan](wiki/architecture/qindalink.md#delivery-plan) starts with four
parallel lanes: QindaTK for Android, desktop link core, phone engine, and
app streaming.

Design only. No QindaLink code is integrated and no feature-completion credit
changed.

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

## November 10 — QQ_Term selection, paste and command assistant

QindaQt_Apps source `95b484c` is integrated in the qinda hub. The terminal adds
word and line selection, rectangular copy, drag scrolling and paged multiline
paste review. Plain English and command completion use a separate editor and a
configured provider. Suggestions can be edited, copied, or inserted into the
shell prompt for the user to submit.

Seven application regression groups, the X11 primary clipboard fixture, and
the headless Wayland launch pass. The source build is available for live
provider testing. Portage delivery and logical-line copy are open.
[Terminal integration](wiki/apps/terminal.md#selection-clipboard-and-command-assistant).
[Exact handoff](../ops/team/messages/20261110T231626Z-codex-qqterm-assistant-handoff.md).

## November 10 — QQ_Term cursor and rendering repair

QQ_Term 0.3.2 is integrated and published to qinda (QindaQt_Apps source
`a431eb6`, release/tag commit `016defd`). Exact viewport geometry repairs
cursor clipping after output/zoom and keeps startup/resize aligned. Scrolled
history preserves its reader anchor. Unchanged rows avoid repainting; changed
rows snapshot on the GUI thread and batch compatible ASCII while preserving
cell rendering for Unicode, styles and selection.

All six private application regression groups pass (45 QtTest results and the
D-Bus process fixture); the additional actual resize-geometry check passes.
Inspected captures and pixel comparisons pass. The 300-paint/120-cell synthetic
fixture drops from 263 ms to 10–12 ms; no whole-application ratio is claimed.
The existing engine reflow/logical-copy blockers remain outside this repair.

Overlay `cb6edcf` publishes exact `=gui-apps/qqterm-0.3.2`. The focused Portage
retry built, signed and installed only that package on qinda after the user
changed sudo authentication. Configured MAKEOPTS was inherited unchanged.
Portage's GPKG verifier accepts its signatures and checksums. `/usr/bin/qqterm`
reports 0.3.2 and passes the isolated 50,000-line output, screen-clear and
exit-status smoke in 1.823 seconds. This supersedes the earlier pending-install
state. Existing sessions keep loaded code; `qqterm --new-instance` starts the
updated executable without closing them.
[Current contract](wiki/apps/terminal.md#november-10-cursor-and-responsiveness-repair).
[Exact handoff](../ops/team/messages/20261110T192419Z-codex-qqterm-viewport-handoff.md).
[Installed receipt](../ops/team/messages/20261110T193717Z-codex-qqterm-installed.md).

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

## Laptop playback and screensaver frame stalls — 2026-10-17

Controller process inspection blocked the compositor for roughly 450 ms once
per second. Source `b331c826c` moves it to one coalesced worker and preserves
game priority, current-result fencing and neutral resume. The signed r32 package
is Portage-installed and its controller plugin is live without restarting the
compositor or shell. Five controller test groups (28 QtTest cases), complete
installed-file verification, strict docs and local links pass. The final trace
has no long stalls; the controller had disconnected by then, so connected-device
playback confirmation is separate. See [acceptance evidence](wiki/architecture/controller-input.md#october-17-frame-timing-acceptance).

## Post-reboot service incident — 2026-10-17

The owner's Bluetooth/dictation report is reproduced in the
[current boot audit](wiki/development/reboot-service-audit-20261017.md).
Selected-index unblock restores radio power; saved Media Next and an idle-only
provider restart restore active compositor bindings. The helper sandbox's
session-bus denial is corrected in the live installed service through a scoped
user setting; the signed r31 default image is now inherited by installed r32,
with override retirement/default-unit verification still separate. Gabbee r8 is installed
and verifies both portal Session endpoints. Physical dictation confirmation,
s2idle early wakes and attribution of the six OOM kills remain open. This is not acceptance of
all stability or everyday-desktop journeys.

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

## Android setup menu user acceptance and release retention — 2026-10-09T05:46:00+00:00

The owner confirmed the installed Android Applications entry appears in the app menu and its setup/status window opens. This qualifies component menu/startup presentation, not guest app launch; the package-owned collector still returns Unavailable/no rows until guest package/task evidence exists. The four signed R24/R3/WindowsRunner/Android component gpkg artifacts were hash-verified and retained in ignored release caches on qinda and qinda-top for rollback; installation remains Portage-owned.

## Installed Android Applications setup component — 2026-10-09T05:39:00+00:00

Reviewed source fe01fd6 and QindaGentoo recipe a30007f ship a separate package-owned Android setup manager and private native collector without rebuilding R24. The immutable source archive SHA-256 3a561a46… produced a signed gpkg SHA-256 323bb922… after one resource-capped build and six-second warm continuation. Full signature, embedded recipe and component-only image passed on qinda and laptop. Normal laptop Portage installed one binary in 11.763 s; the manager, collector, visible setup desktop entry and fixed recipe match package hashes, and a 150-ms offscreen manager startup passed. QindaPortage r4 is a runtime dependency; the menu entry is visible only in this focused component. The helper reports Unavailable/no app rows and never starts Waydroid without qualified guest image/package/task evidence. No Android application launch, QindaQt tile/tab or Audio1 is claimed.

## File Manager .exe double-click accepted — 2026-10-09T05:08:00+00:00

The owner double-clicked Wine's Portage-installed Notepad PE in File Manager and confirmed the installed WindowsRunner setup window opened. In the earlier same-handler temporary-profile check, pressing Run opened a visible Notepad window. Thus basic File Manager PE dispatch and one concrete program startup work on R24 plus WindowsRunner-r1. Installer completion, save/relaunch, blue managed app identity, tile/tab, per-app Audio1 playback and Windows Global Menu remain open.

## Android separate-renderer lifetime source — 2026-10-09T04:57:00+00:00

Reviewed source 952c318 adds HeldRendererLifetime and a RuntimeRendererBinding for a broker/collector distinct from its native Wayland renderer. Shared pidfd/executable checks fence death, exec replacement and PID reuse synchronously; a KWin-only helper extracts a live managed WaylandWindow internal ID and kernel PID into the existing ADR0373 evidence gate. It does not patch the compositor registry or publish a guest app owner. Owner focused compile against installed QindaQtKWin 6.6.6.1 passed in 31.930 s; three suites/23 Qt methods passed in 1.16 s, with strict docs 550 pages. Trusted bootstrap and authenticated package/task/surface collection, real Android app launch, tiling/tabs and Audio1 remain open; installed R24 contains none of this source.

## Real USB sidebar and Windows Notepad checks — 2026-10-09T04:52:00+00:00

After R24/R3, the reconnected 120 MB USB volume mounted normally. A read-only decoded live /Devices snapshot showed one ready USB Disk row with Open and Eject enabled; the owner then confirmed File Manager automatically displayed the drive and Eject button. No Eject action was submitted, so safe removal itself remains unqualified. WindowsRunner-r1 on R24 opened one temporary-profile first-run window for Wine's packaged Notepad PE; the owner pressed Run and reported that the Notepad window opened. Its capped user unit ended successfully after about 39 s with no global wineserver kill or user-data write. The exact File Manager double-click journey, ordinary typing/save/resize/relaunch, Audio1 playback stream, blue app identity and Windows Global Menu remain open.

## Android native renderer evidence source — 2026-10-09T04:48:00+00:00

Reviewed source 998e606 adds a QtCore compositor boundary for a live native Wayland renderer PID tied to the authenticated runtime process lifetime. It expressly returns only host platform origin, never an Android package/task or app-window owner. The service getter now withdraws origin immediately on private socket HUP, even before Qt dispatch. Owner focused renderer/descriptor build and two CTests/15 Qt methods pass, including an owned-fork endpoint-close case with no event-loop tick; strict docs 548 pages pass. No KWin registry/publisher hook, production renderer composition, trusted guest package/task/surface collector, Android app launch, QindaQt tile/tab or Audio1 is installed or qualified. The manager UI remains hidden/null runtime.

## Portal single-owner lifecycle source — 2026-10-09T04:45:00+00:00

Reviewed source 78aabd4/8336272 removes a competing session-spawned portal child and lets the standard D-Bus/systemd activation own one resident backend. It captures the exact selected unique caller and retires when that owner exits, preventing replacement from inheriting stale session authority. The reviewer found and the manager fixed a Qt named-connection fixture lifetime bug. Warm portal target build passed seven actions; private-bus owner-loss/replacement test passed three Qt checks in 153 ms. The activation source also passed a direct strict C++20/PIC compile in 2.314 s. This is source only: R24 carries R23 bytes, the live portal was not restarted, and broker result handling, supervisor full link and installed fresh-login exit/reactivation remain acceptance gates.

## Installed Windows .exe handler component — 2026-10-09T04:32:00+00:00

Focused WindowsRunner-r1 signed gpkg SHA-256 964d8a21… was built by Portage, then independently verified for full signature, embedded exact source recipe and a four-file image. Normal binary-only Portage installed it on the R24 laptop in 10.993 s with a version-pinned ~amd64 acceptance. It owns only the runner executable, NoDisplay desktop entry, /etc/xdg/qindaqt-mimeapps.list PE defaults and documentation; R23/R24 File Manager files were untouched. All three PE MIME queries now resolve org.qindaqt.WindowsRunner.desktop. Installed hashes/VDB/world/profile pass. This establishes generic File Manager double-click/Open With dispatch to the setup window; an actual visible Wine application, typing/save/relaunch, blue window identity, Audio1 and HMENU Global Menu are not yet proven. The previous private native probes stopped at unsupported old bubblewrap argv and private-display readiness respectively; no further VM loop is required for source coding.

## Android private producer source — 2026-10-09T03:24:00+00:00

Reviewed source c88c1ee/2c0415f moves Android RuntimePort values into a QtCore service protocol and adds a private seqpacket producer/receiver with kernel SCM_CREDENTIALS, held pidfds, executable-object checks, bounded packets and no-replay operation ledger. Owner focused build 42.155 s and three CTests/30 Qt cases passed, including real fork, forged sender, death and exec replacement; a fixture-only SIGTERM cleanup check passed separately. Strict docs passed. This is transport, not an admitted guest: executable/session/recipe bootstrap, trusted package/task/surface collector, compositor association, QindaQt tile/tab and Audio1 remain. The Android Applications entry stays hidden with a null production runtime port; no Android app launch is claimed.

## Windows handler bwrap compatibility — 2026-10-09T03:20:00+00:00

Causal source c7da959 replaces unsupported bubblewrap --preserve-fds with installed 0.11.2 options --ro-bind-fd and --sync-fd. The changed target and focused source check pass in 9.034 s. The first private Wine attempt submitted the real backend but bwrap exited on the unsupported option; the one authorized retry stopped earlier when its private display missed an 8-second readiness deadline. Neither produced a visible Notepad window, so installed .exe behavior remains unqualified. A separate focused WindowsRunner Portage component -r1 is the next release candidate; do not claim working Wine, File Manager defaults, Audio1 or HMENU yet.

## Installed USB File Manager service pair — 2026-10-09T03:12:00+00:00

Signed desktop R24 and Removable Media R3 were adopted together through normal binary-only Portage in 25.358 s. R24's image matches all 2,622 reviewed R23 paths; its recipe changes only the exact media post-dependency. R3 supplies the /Devices inventory absent in R2. Package signatures/embedded recipes passed on both hosts, installed VDB has R24+R3, and world/profile hashes are unchanged. The installed R3 private-session synthetic /Devices check passed; the session supervisor refreshed only its old R2 child, and the live D-Bus /Devices interface now answers GetSnapshot. The USB drive is currently unplugged, so physical hot-plug sidebar population and Eject remain unqualified; no storage operation was submitted.

## Windows .exe handler source — 2026-10-09T02:39:00+00:00

Reviewed source c981526/98844ce adds a concrete Windows Program Runner: a responsive first-run chooser, per-program retained Wine profile, checked Portage Wine/bwrap payloads, and one fenced process submission. Owner focused strict builds (35.619 s initial, 10.893 s changed target), one CTest/seven Qt cases and strict docs passed. No real Wine application or installed .exe journey is claimed yet. R23 File Manager's generic MIME and IncludeNoDisplay Open With paths can use a separately packaged handler, and the standalone source route 4e85cb1 compiled/staged its own two files in 33.005 s. A small Portage component and one bounded ordinary launch are next; no full desktop rebuild is needed.

## Android setup and USB package boundary — 2026-10-09T02:18:00+00:00

Reviewed Android menu gate 71ef7a6 and closed QindaPortage setup source 01e2fca are integrated. The hidden Android Applications binary can open package planning for fixed runtime/images atoms; it has no admitted registration/runtime producer or real Android app/window/audio journey. USB Removable Media R3 source and signed package SHA-256 71c19400… provide the /Devices exporter missing from installed R2. Portage refuses R3 alone because desktop R23 has an exact R2 PDEPEND. A dependency-only R24 desktop package and paired R24/R3 adoption are next. No physical Eject or installed R3 is claimed.

## Windows .exe File Manager source route — 2026-10-09T00:58:00+00:00

Reviewed source4e622 adds real PE/header admission, held file identity and a public File Manager double-click/Open With route that preserves user defaults and never falls back after uncertain Windows dispatch. Five focused CTests/79 Qt cases pass; no actual Windows process launches because the production Windows port and first-run profile handler are still absent. Next: package-owned setup/profile and transactionally fenced process adapter, compiled MIME/desktop handler only when it exists, then one short ordinary .exe journey. File Manager GUI inspection must remain responsive; no installed support or ED-22 completion is claimed.

## Removable Media R3 source for File Manager USB — 2026-10-09T00:54:00+00:00

The mounted USB drive is visible to the system, but installed Removable Media r2 exposes only Activate while File Manager R23 expects the public /Devices inventory and Eject actions. Reviewed source5266 and QindaGentoo r3 recipe4b586 provide the matching exporter and R23 dependency floor. Short production helper compile and synthetic export smoke passed; optional standalone tests were not completed. One Portage package build, image check, installation and fresh-login sidebar observation remain before ED-04 physical completion. The user's mounted drive has not been operated on.

## QindaTK Android manager source — 2026-10-09T00:48:00+00:00

The independently reviewed QindaTK Android Applications manager cfd13c is integrated as a truthful status/search/launch UI over a borrowed runtime port. It does not connect to stock Waydroid yet: default production state is unavailable, and no Android app is launched or associated with a QindaQt window. Owner focused build, controller and compact UI checks plus strict docs passed. A desktop release must connect an admitted setup/runtime port or hide/omit the currently visible entry to avoid a dead end. Next: admitted registration/materialization/runtime adapter, normal catalog launch, DeX-like mixed native tile/tab, files/input/clipboard and Audio1. R23 remains without Android support.

## Guarded Audio1 send source — 2026-10-09T00:37:00+00:00

Exact Audio1 prerequisite1184 (byte-equal product/test source to previously accepted e000) and guarded send source10258 are accepted for integration. Independent strip/send/bus gain and configured-output reconciliation compile behind a default-OFF fixed PipeWire image gate; focused public Audio1 pin/readback and failure-mode tests pass. This is no audible PCM or installed mixer claim. Fixed PipeWire r1 Portage qualification, actual graph/PCM, mono/channel-trim and Android/Windows streams remain.

## Integrated WindowsRunner core — 2026-10-09T00:28:00+00:00

WindowsRunner source67a8 is being integrated as a QtCore planning/coordinator seam with literal Wine/UMU plans, revision/recipe recheck and one-dispatch truth. Its owning short build,2 CTests/44 Qt checks and docs passed. The concrete catalog bridge, checked payload/process adapter, ordinary Notepad/WordPad journey, blue live window identity, Global Menu and Audio1 remain unimplemented. Do not count a working Windows app or ED-22 completion.

## Integrated shared managed-app catalog — 2026-10-09T00:24:00+00:00

The independently source-reviewed Android/Windows catalog candidate 07f798 adds stable origin-qualified IDs, revision/digest launch bindings, native override masking and fail-closed managed launch preparation. Its focused build and 12 CTests passed; two legacy consumer translation units remain for release compilation. It does not yet launch an app, present QindaTK management, bind a live window, tile/tab, or route Audio1. WindowsRunner and QindaTK product slices follow this public seam; no whole ED-20–24 completion or feature weight is claimed.

## Fast integration and verification directive — 2026-10-09T00:15:00+00:00

The owner directed shorter, product-first Android/Windows delivery. Current
work writes shared managed-app identity and launch binding, public runtime
adapters, and QindaQt/QindaTK window/tile/tab presentation before more private
VM loops. Android fixed-size fallback and real Audio1 remain acceptance gates.
Routine checks target 30 seconds and stop at 60; build touched targets, then
perform one release-candidate package build when code is ready. Historical
long test plans below remain evidence, not standing instructions to rerun.

## Current delivery state — 2026-10-08T23:50:00+00:00

R23 desktop and Gabbee R6 are installed through paired, signed Portage
packages with independently checked installed-image parity and unchanged
world/profile. The current login still runs its pre-install process images;
fresh-login UI, ElevenLabs authentication and physical peripheral readings
remain unqualified. Audio1, PipeWire/WirePlumber, Bluetooth1, Network1,
Power1 and keyring run; the session portal owns its bus name while a duplicate
disabled systemd portal unit failed on duplicate composition; user-unit
reload/reset cleared its stale failure, but lifecycle repair remains.

Stock Android has two actual simultaneous Calculator/Clock windows in a
private guest with strict cleanup. Rendered input, resize, independent
close/relaunch, ordinary launcher identity, persistence and Audio1 remain.
Windows has two actual Wine windows but no guarded text input or full
ordinary app journey. Its proposed Global Menu HMENU bridge is not
implemented; same-PID/focus/epoch and hosted-acknowledgement contracts apply.
The complete mixer, remaining ED-01–24, AI provider feeds, hardware and
newcomer acceptance remain required. No feature weight advances from
package presence, candidate branches or this planning update.

## Current foreign-app Audio1 acceptance and R23 delivery — 2026-10-08T22:36:17.754819+00:00

The owner requires Android and Windows application audio to use QindaQt's Audio1
control and observation boundary, with real identified playback streams in the
same PipeWire graph as native applications. ED-24 now requires public per-app
level/mute readback and actual signal through configured mixer buses/outputs,
including simultaneous native playback, device changes and reconnect. Silent
Calculator/Clock and Notepad/WordPad feasibility fixtures, and the Android
guest's private startup Pulse socket, cannot qualify this audio outcome.
Microphone/capture needs separate permission and routing proof. The
[foreign-app integration plan](wiki/development/foreign-app-integration-plan.md#audio1-acceptance-for-foreign-applications)
holds the exact gates; no ED-24 completion credit is recorded.

Reviewed R23 desktop source metadata is on qinda hub main7c73464fc; overlay
recipe on masterfe46200. The signed Portage build is active under8CPU/12GiB
limits; no desktop R23 artifact, image gate or laptop installation has passed.
Gabbee-r6 signed artifact25fc928a is independently verified and copied to the
laptop, but paired adoption has not occurred. Installed laptop versions remain
desktopR20/providerR5.

Six private stock Android boots progressively reached actual LXC container
setup; the sixth stopped on stock Waydroid's missing private Pulse socket.
No Android app window is qualified. Windows reached two genuine Wine app
windows in an earlier run, but input failed peer-focus admission; later
diagnostics isolated an unrelated second-child executable mismatch before
typing. No Windows ordinary app journey or public runner is qualified. All
ED-01–24, full mixer, accessibility, administration and newcomer tasks remain
required. Historical checkpoints follow below.

## Current Power source milestone and combined release — 2026-10-08T21:58:07+00:00

Peripheral Power source276151/candidatec12 is integrated with source/test parity38/38 and independent source/native acceptancebc722/5e6b. Manager strict Release19targets build0/60.89s; owning22/22 CTest/193Qt pass with zero failed/skipped/blacklisted. The applet keeps its declared fatal-QML-warning gate. Earlier manager configuration failure and an added global-fatal abort on the existing disconnected-bus QFileSystemWatcher warning are retained; the supported owning registry passes. New independent64-row battery inventory/nonce receipts and compact scrollable popup preserve old Power1 wire, laptop aggregation and critical actions. Shell composition/full production package and actual installed peripheral readings remain next. Voice/Files are already accepted; combine in newR23 with signed Gabbee-r6. R20/providerR5 remain installed. R21/R22 archives stay immutable and unbuilt; full original remaining scope remains open.

## Current Voice delivery boundary — 2026-10-08T21:27:35+00:00

Accepted Voice desktop e86b77f667a1beb8a9f4f116e246fda92c2d1d38 and Gabbee b4462610de605490336b0c1e702f15b7a45f4b4b are integrated in source. Independent final review c819cd6e3 accepted the exact pair. Manager source/test parity28/28, strict Release build0 and owning4/4 CTest (39Qt, zero failure/skip/blacklist) pass; provider manager98pytest plus2subtests pass1.47s. Root inspected compact normal/2x masked-entry and truthful fallback captures. Gabbee hub and clean normal checkout are fast-forwarded. Signed Gabbee-r6 and desktopR22 package/image/installed credential recovery remain next; R20 is still installed. No real ElevenLabs account authentication or dictation is claimed.

Peripheral Power inventory is a new required outcome, assigned in isolated base373fa539 worktree/ADR0365. Actual UPower exposes speaker50percent and DualSense5percent; implementation is not installed. Android stage/archive passed, guest remains unrun. Windows745 reached two genuine ordinary app windows but failed its focus/input gate; compatibility remains unqualified. Full original ED-01–24 scope stays active. Earlier sections below are historical.

## Active source milestone — 2026-10-08T20:25:44+00:00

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

## Current verified Audio source and release gate — 2026-10-08T13:49:37+00:00

Integrated source7993df5f passes strict build, owning7/7, Qt28/0/0/0 and
30 staged probes after independent72bf/9c5feb acceptance. Corrected R20
recipe/archive/package and installed qualification are next. R18 remains
installed; R19 rejected/uninstalled. No whole ED or full-mixer completion.

## Current Audio delivery gate — 2026-10-08T13:44:10+00:00

Reviewed source72bf0c28 fixes complete Audio QML installation; author native
7/7,Qt28/0/0/0 and30 probes are accepted9c5feb. Manager reruns and corrected
immutable package remain next. R19 is rejected/uninstalled; R18 is installed.
Astra actual36 Qt-only receipt acceptancee85 closes a bounded parser gate;
no old/Core/image/production gain or full ED milestone is complete.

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

## Current integrated slice and remaining gates — 2026-10-08T10:23:03+00:00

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

## Current installed build and remaining-work estimate — 2026-10-08T09:15:31+00:00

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

## Installed R18 and actual Viewer gates — 2026-10-08T08:22:04+00:00

Portage-only R18 binary adoption passes0/20.36s and2321files+4links match image/
VDB; world and saved profile unchanged. Current shell remains running; compact
UI next-login/physical usability remains open. Indexed installed proofe95ffcaf
is verified on both hosts. Exact251 Viewer strict build passes, actual eight
owning tests3/8: long-text fixture bound and empty edit.text shortcut block
the other five rows. Actual failuree30009a0 is preserved; no keyboard pass.
All full-plan, mixer, foreign, provider and required newcomer outcomes continue.

## Current exact artifact and native continuation — 2026-10-08

R17 remains installed. Runtime5858 compact Audio and newer Clipboard/Power/
Bluetooth fixes are packaged in signed R18 cd9e3632, independently accepted by
fd93c266 from exact author850af828. Root verifies all113 indexed raw payloads
on the laptop. Portage adoption and installed/physical qualification remain;
the package build is no longer pending. Native lock authority source cross-check
d9 establishes no equivalent Qt reply-sender defect and does not add runtime
evidence.

Root Viewer full configure passes; first strict native build stops on two
test-loop warnings. Source-only25123fd24 preserves the failure and changes only
two QString references; same-reviewer recheck and actual seven-target/eight-row
qualification are pending. Full audio gain/processing, ED01–24 required journeys,
both foreign app platforms and informative real provider feeds remain open.
Best remaining estimate50workingdays, plausible30–80, immediate core/UI1–3.
This incorporates existing source/test work; release numbers and worker activity
are not plan completion or a valid ED percentage.

## Active everyday delivery — 2026-10-08

Installed R17 restores public Audio inventory/control; the owner confirms
Settings device discovery and the AI popup opening. Compact b0210bd/00c427f is
independently source-accepted and root visually accepted at owner scale.
Integrated runtime freeze 5858bcc passes strict 28-target build, 33/33 owning
CTests with 185 Qt checks and four profile/resolution rows with 88 Qt checks.
The compact popup and Settings page are not installed. Initial R18 recipe
14e4406/overlay af4e8ed passed source review, but the private Portage build
failed before compilation at dependency resolution. The nonexistent
dev-libs/dbus atom is corrected to actual sys-apps/dbus in exact recipe
ea14088c/overlay a829b04f. Actual private pretend selects only R18; independent
superseding review 7c2f2e99 accepts the repair. Signed build/artifact gates
are next. Failure4fe2a58ac and runtime/archive identity remain preserved.

Integrated Clipboard 22/172, Power 6/56 and Bluetooth 40/282 gates pass.
Bluetooth source 3040022/7686226 is integrated at 3b4275ace with independently
verified raw evidence and public SDK header poisons. Accepted ADR0359 does not
close installed helper, physical radio or ordinary startup acceptance.
Signed delivery remains the next core gate.

Media's c17fd9/de491fa and overlay b489a5f8 have source acceptance. Package-image
admission, lifecycle/ASan, Portage qualification and working mixer processing
remain required. Source-only image/lifecycle ec1cef36 is accepted after the
992 newline repair; production gain remains unwired. Display Preview's possible lock-quorum mismatch awaits a
private native-positive reproduction. See [current exact evidence](HANDOFF.md).

The full ED01–24, Android/Windows, actual AI provider feeds, mixer and newcomer
scope remains required. Neither foreign runtime has a complete app journey.
Best planning estimate remains 10 working weeks, plausible 6–16; core/UI work
1–3 working days. These slices do not complete a whole milestone.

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

# October 7 incident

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

# QindaQt product task list

This is the outcome-oriented source of truth for active product work. It does
not count assignments, processes, reviews, or partially implemented code as
completion. Architectural detail and long-range milestone state remain in the
[implementation roadmap](wiki/development/implementation-roadmap.md).

## October 4 — Black lock-screen recovery and QtKeychain backend repair

The owner's authorized SDDM restart restored the laptop's physical tty7 desktop.
The previous native compositor was locked/protected without a locker process;
its installed custom permission-list reader retained the trailing semicolon and
rejected the packaged `ext_session_lock_manager_v1` entry. Accepted fork
`24d0c6a6` preserves the installed r5 shortcut fixes; exact independent review
and manager focused tests pass (3/3 CTests, 32 Qt checks). Full matched r6/r13
Portage builds and signed artifact checks pass. The contained real greeter
launch passes lock-role, buffer and frame-feedback checks without physical
devices or PAM authentication, including one repeat with the installed r13
greeter. Exact binary installation completes on both hosts; 2,747 installed
files/links per host verify with zero mismatches and world selections preserved.
The owner chose to keep the current desktop open. The repair activates at the
next login; current physical-session/PAM qualification is deferred accordingly.

Separate bounded packaging follow-up: Network's disk-only authenticator still
rejects five nested fallback QML paths absent from the full r13 image. Its
preferred embedded resources and plugin registration are present and static
runtime closure passes; align the disk install destination with qmldir before
claiming the complete fallback/package contract.

QindaMail's installed QtKeychain lacked `USE=keyring`, so native Secret Service
ownership did not prevent KWallet activation. A scoped Portage rebuild enables
that feature on both hosts. A laptop synthetic missing-entry lookup loads libsecret
and returns EntryNotFound with plaintext fallback disabled. The tracked native
profile default is accepted, integrated and synced. Mail recovery requires additional application and session fixes.
The independently accepted Office UI/native adapter is integrated as `f1f3492b`;
12/12 Mail CTests and 246 Qt checks pass. Full signed Portage build, independent
artifact review, both-host only-Office binary installs and all 68 installed-file
checks pass with world preserved. The owning-window credential dialog and typed
read-only import adapter are installed; real authentication is still open.
All three preserved Password entries are in one locked Login collection.
Nondismissed live unlock immediately relocks because the later native daemon
lost its startup-only session attachment and cannot observe lock/idle status.
A reviewed retained supported attachment now restores actual idle/screen
observation without weakening policy. The caller remains for this desktop's
lifetime. A subsequent unlock ended cancelled; user prompt visibility/readiness,
Mail reopening and actual authentication remain open. Permanent supervisor
owner-replacement source `f2f2d392` is independently accepted and integrated as
`bae1f8fd`. Manager 5/5 affected CTests, 37 Qt checks and two actual resident
observer cases pass, with strict MkDocs/510-document links. Signed only-Desktop
r14 delivery is next; all build/test work stays on qinda.
The desktop stays open and lock policy stays enabled. Google browser sign-in needs the
intended project's client identity; the downloaded OpenClaw-branded client is
removed from Mail configuration. No incident tool reads or alters credentials.

See [Handoff](HANDOFF.md), [native session locking](wiki/architecture/native-session-lock.md)
and [QtKeychain clients](wiki/architecture/keyring-daemon.md#qtkeychain-clients).

## October 3 — Native desktop installed; Plasma packages removed

Both hosts have the final five native signed packages installed. Actual import
sealed three collections/twelve items on the laptop and three collections/
sixty-seven items on qinda. Complete authenticated full-source exact retries
and unchanged catalog/ciphertext hashes verify every copied record. Original
stores and private backups remain intact.

Independent installed verification passes all five package/source identities,
5,709 files/seven links per host, approved SDDM PAM hashes and preservation of
the laptop custom configuration. Installed two-root PF25 has zero forbidden
runtime dependencies on either host. Native compositor/Gabbee, first-party
application deliveries and private capture/input/clipboard/profile/shortcut
qualification remain complete; no laptop build or GPU test was needed.

Native Secret Service ownership is active on both hosts. Ordinary libsecret
store/read/delete passes for a temporary persistent-default item on the laptop
and a volatile-session item on qinda; qinda's persistent Login unlock remains
pending after unanswered normal dialogs. Final scoped depclean removed all
26 remaining retired Plasma packages on each host. Zero retired packages
remain, with signed snapshots and complete 32-binary rollback graphs retained.
All 1,359 other laptop packages and 1,541 qinda packages were preserved, along
with unchanged world/world_sets and current applications.
Fresh physical login, native PAM automatic unlock, physical power/suspend and
live legacy-sharing acceptance remain separate unqualified gates.
See [Handoff](HANDOFF.md) for exact evidence and remaining work.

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

## October 1 — Supplied painted icons and complete hand-rendered sibling

The supplied `QindaQt-Breeze-Painted` theme is installed and retained through
Portage on both hosts as `x11-themes/qinda-breeze-painted-1.0.0_p20260929`.
Both use the same signed binary, with all 7,172 named PNGs matching the original
inputs, 7,231 package files verified, and twelve source-exact Qt render samples.
Editable source and notices are preserved; the saved icon choice stays unchanged.

The separate `QindaQt-Handdrawn` family is complete at QindaIconArt `6cdcfecc`:
7,172 exact category/name paths, 3,261 distinct hand-rendered raster drawings,
transparent PNG output, complete provenance and actual-size visual inspection.
Independent review accepts the exact QindaGentoo package recipe `07ab05d`.
Portage installs and retains version `1.0.0_p20261001` on both hosts from the
same signed build-ID-1 binary. Each host passes all 7,213 package-file checks,
exact icon bytes, forced signature verification, twelve native Qt samples and
production theme discovery. Saved preferences are unchanged; no laptop source
build or GPU test was required.
See [Icon themes](wiki/shell/icon-theme.md).

The requested live working gallery is delivered on the recovery branch from
`d93a6c99`, with independent exact review `8f348f61`. It opens the current pack
with filename search, category filtering and larger views, and automatically
refreshes additions every five seconds. Its counts describe present working
files, including additions awaiting review. The gallery does not advance full
artwork acceptance or the Plasma-free milestone.

Supported native source-profile policy `ce84b0a5` is independently accepted and
integrated at `ac689f42`. The manager's actual integrated build and five CTests
pass all 65 Qt cases, with strict documentation checks. Power-saver and
performance holds preserve external holds and manual cancellation; automatic
balanced policy remains deferred. Production defaults to off until explicit
native-exclusive cutover. Critical-battery countdown/action source `f951bffc`
and independent exact ACCEPT `bcb8cac6` are integrated at `594a981a`.
The manager's affected six-target strict build and nine private CTests pass
101 Qt checks, with no failures or skips. Confirmed notifications, cancellation,
current settings and action authority fence the configured public action.
The resident stays dormant by default; whole PF2, installed/hardware delivery,
the full lid matrix and shared idle-inhibitor consumption remain open.

Bounded native lid source `6ca86388` is independently accepted in `ef21c651`
after a fresh strict seven-target build, first-close/owned-descriptor cleanup
checks and ten private CTests with 137 Qt passes and no failures or skips.
It is integrated at `38076ae1`, with the manager's combined seven-target strict
build passing against the accepted production fork prefix. The default-off
policy owns current authenticated lid handling before dispatching a supported
public action. Manager private replay remains next; ScreenOff, the complete
source/dock matrix and installed/physical qualification remain deferred.

Capture fixture identity and authentic PipeWire object-serial selection repairs
produce real Screenshot pixels and continuous decoded frames in the first
seven-case native group. Native lock exposes a synchronous scene-view lifetime
defect in accepted fork `447eed96`. Narrow lifetime candidate `68c4d74f` keeps
immediate capture revocation and defers source destruction; its monitored lock
test passes three Qt checks and compositor survival. Independent exact review
accepts the lifetime repair after its own first unmonitored lock replay. The
manager's complete 1,418-action production fork build, 455-path collision-free
stage and identity check pass with test authorization off. Startup amendment
`24fa776c` is independently accepted after seven startup checks, thirteen channel
checks and an eager-start negative control, without claiming the historical
refusal cause. A separate coherent noninstallable native test build is required
because the unchanged driver uses test-authorization APIs absent from production.
That exact-fork build passes 1,228 actions. The manager's unchanged existing
native matrix then passes all seven behaviors / thirteen Qt checks on the AMD
renderer, and four focused fork CTests pass 28 Qt checks. All observed child
processes are gone and artifact hashes stay unchanged. Decoder repair `d6002623`
has independent ACCEPT `3278ce24`: the fixed actual graph passes five Qt checks,
while byte-identical `ca29910d` genuinely consumes unrelated blue default frames
and fails the original assertion. Its earlier rejection remains preserved.
The broader consumer foundation has independent exact ACCEPT `85b0b285`, with
87 own focused Qt checks, and is integrated with its preserved decoder/startup
reviews. The exact fork development pin `cb0877f4` is independently accepted in
`61123c4b` and integrated; authoritative fork hub and clean checkout match
`68c4d74f`. On exact combined integration `92f6888ad`, the manager's strict
29-target consumer/plugin/affected build passes, followed by 22 private CTests
and 200 Qt checks with zero failures or skips. This repeats the accepted
capture/Screenshot, startup/decoder and power/action regressions together.
Dynamic package/plugin and additional privacy gates remain; installed routing
and full PF19 remain open.

## September 30 — Graphical removable media

The independently accepted handler source `5bff539e` provides insertion prompts,
mount/open, read-only access, per-media automatic choices, safe removal,
encrypted unlock and separate typed-device format confirmation through UDisks.
Combined manager gates pass 9/9 CTests and 25/25 wrapper tests; strict wiki
build and the 475-document validator pass on the combined source.

Installed on both hosts through Portage as
`gui-apps/qindaqt-removable-media-0.1.0_p20260930-r2`, pinned by overlay `d2fe9ad`.
The component supports both existing desktop checkpoints.
The installed synthetic UI, Activate-only singleton endpoint and 13/13 file
integrity checks pass. Its watcher is active on qinda-top; a packaged
XDG entry handles future logins until the new supervisor is delivered.
The already-connected NTFS data volume is mounted read-only because writable
mounting was refused for filesystem errors; its ignored recovery partition is
preserved. Optical/hotplug and destructive disposable-media qualification remain
open. See [Removable media](wiki/apps/removable-media.md) and [Handoff](HANDOFF.md).

## September 29 — Complete the Plasma-free program

October 1 recovery fetched the authoritative hubs and preserved unrelated laptop
and workstation work. The independently accepted PF25 dependency guard is integrated
in QindaGentoo at `c78ac162`; both independent and integrated runs pass 28/28 tests,
including actual private Portage resolver cases. Installed diagnostic closures on
both hosts still contain 28 forbidden Plasma packages. The final two-root fork/desktop
closure cannot qualify until consolidated recipes exist. Native display-idle source
`891092f6` and portal foundation `9c3d0489` are independently accepted and merged
on the recovery integration branch; their independent scoped runs pass 22/22 and
21/21. Fork `690c0112` removes the obsolete KNightTime discovery and is independently
accepted, with a production build and collision-free private stage. The consumer
pins that exact tree. Shell privacy `a8b20b06` repairs review-discovered cached
admission and popup retirement gaps; independent rereview passes nine focused
gates and the unchanged failure reproduction, and its source is merged on the
recovery branch. Native logind sleep `e6072eb1` is independently accepted and
merged, with seven private gates and 71 Qt checks; combined consumer/plugin,
native and hardware qualification remains. Native FileChooser/AppChooser
`684ca904` is independently accepted with 24/24 real frontend/native/routing/
staged and adjacent gates and merged on the recovery branch. Installed/sandbox
and combined-tree qualification remain. Inherited keyring idle fixture `f1d7b89b` passes
independent build and 2/2 tests and is integrated. The combined production/plugin
and affected-module build passes its expanded 248-target scope, including choosers,
Screenshot and adjacent Secret portal fixtures, against exact fork `690c0112`.
The prior combined runtime/privacy/sleep run passed 32/33 and exposed a lost
final-On DPMS request. Exact repair `d08e49d1` is independently accepted with
2/2 private CTests and 18 Qt checks and merged on the recovery branch; it waits
for acknowledgement or a bounded deadline before teardown. The original assertion
remains unchanged. The repaired combined source `faaaf746` passes the 248-target
build, runtime/privacy/sleep 33/33, fatal privacy 9/9, portals/choosers 24/24 and
Screenshot 6/6. Exact-fork ABI pin/rejection and seven private plugin/output
scenarios pass. The synthetic native key-store UI journey passes with seven Qt
cases and fourteen visible production-prompt approvals. A shell-disabled test
configuration repair `37347fe4` is independently accepted and merged with review
at `61e07eb8`; the unchanged four-branch configuration gate also passes on
integrated source `addccb7a`. Native popup `6181566a` is independently accepted and merged at `e21c1757`;
the integrated strict helper build and focused native gate pass (1/1 CTest,
four Qt passes). Native sleep-mode candidate `50fb9c11` is independently accepted with eight private
rows and 143 Qt checks, and merged with exact review at `8b471794`; its integrated
affected seven-target rebuild and eight-row rerun pass on `6d449d98`, with
143 Qt checks and no failures or skips. Hardware and consolidated
installed qualification remain open.
No milestone or installed
Plasma-removal completion advances from candidate activity.

The owner confirmed the complete [native replacement program](plans/2026-09-28-plasma-free-qindaqt.md),
including the compositor fork, lock/power services, helpers, portals, shortcuts, and key store.
The exact integration and packaging boundaries are recorded in [Handoff](HANDOFF.md).

The screenshot replacement is source-integrated and passes six laptop checks. The recovered
polish candidate passes six manager checks: theme-default versus explicit title action, active
portal twin, one-shot touch lift, and saved-workspace container names. Saved workspaces retain
custom and default names when restored under fresh IDs; unsaved live topology is not
automatically restored on restart. The fork consumer passes 16 manager checks plus the adjacent six; native polkit passes nine manager checks and strict documentation.
The native keyring storage core passes four focused manager checks on both hosts and
strict documentation. Its native Secret Service daemon passes nine manager gates, including
20 private-bus protocol/lifetime cases with real clients. Native PAM login/rekey is source-integrated; resident disclosure/privacy and native client checkpoint `d8815298` passes 22 manager checks; the native Secret portal and complete synthetic collection importer are source-integrated with focused manager evidence. The full native UI journey and real installed legacy acquisition remain active delivery gates. Remaining native service work
is active, with no complete-program or installed-delivery claim.

## September 29 — Gather minimized items and expose native application placement

The owner requests rolled-up containers and iconified windows at the usable upper-left
output corner using overview columns, with no mutual overlap and the same placement
from fullscreen/windowed origins. Restore geometry is preserved; app icons and labels
identify iconified windows. Accessible finite-capacity overflow is part of the outcome.

A documented native application API must let an app place its newly created window as
a container tab or as a tile beside its current window, creating a container for a solo
source. Shortcuts remain app-owned. Authentication and atomic model invariants are
required. The native application SDK is source-integrated and passes native normal/actual 150% rows with 77 responses each. Gathered candidate `21809c56` is integrated with eleven focused manager CTests, 17 native verdicts and the exact-plugin 33-check lock privacy matrix. Installed delivery remains open.

The shared authenticated command broker has 22 source-integrated capabilities, including 90% maximize, regional placement, names/colors and page/split operations. Gabbee command-mode wiring and atomic group-tab/group-tile are source-integrated. Correlated installed-app launch, the production application catalog and the interactive placement chooser remain active. Unsupported capabilities are not advertised.

## September 27 — Correct Corner Bar, light appearances and full icon themes

Installed on both hosts: desktop r6/source `4c704e12`, patched KWin `6.6.6-r1`,
and six QindaThemes icon families/source `e530b03`, pinned by overlay `c9afe6b`.
The File Manager palette, caption contrast and live icon selection repairs pass
native and installed verification. Real corner click-through has positive and
negative native evidence; new compositor/decoration code activates at the next
normal login. Existing physical sessions remain intact.

The additional Settings preview repair is delivered on both hosts as desktop r7,
source `6a9ca787`, overlay `3ffb419`: transparent cutout, shared contour shadow
and clipping at the client seam. Independent review, native rendered checks,
matching installed artifacts, package integrity, Settings routes, private startup
and resident health checks pass. Reopen Settings. See the current
[delivery and evidence record](HANDOFF.md).

## September 27 — Add custom wallpapers through a user folder

Delivered source `26ea670b` through overlay `3fc245c`, signed desktop r5,
on both qinda and qinda-top. **Add image…** safely copies the chosen file to
Pictures/Wallpapers (or the folder selected with **Choose folder…**), adds it
to the live gallery and selects its draft. **Set wallpaper** applies through
the existing Settings1 boundary; source files and existing bundled choices
are preserved. External file additions/removals refresh the gallery.

Independent source/archive review, focused native checks, matching installed
artifacts, package integrity and all 21 actual installed Settings routes plus
Wallpaper destination checks pass on both hosts. Reopen Settings for this
update; no desktop restart is required. See the
[delivery record](HANDOFF.md#september-27--user-folder-wallpaper-gallery).

## September 27 — Keep aged sessions responsive and recover core services on both hosts

Delivered repair: preserved the degraded physical sessions while measuring the
laptop (about 33 hours old) and workstation (about two hours old), eliminate
panel repaint/invalidation feedback, avoid repeated task-row icon resolution,
and retain dock delegates across ordinary window changes. Independently reviewed
row-publication candidate `7d2a1601` is integrated; manager rerun passes 3/3.
Reviewed compositor feedback candidate `152ab42d` and retained-delegate /
confirmed-save candidate `8414e435` are integrated. The dock now preserves
objects, focus and preview identity through ordinary updates and same-owner
Settings refresh, and only new tiles fade in (reduced motion honored).
[ADR-0278](wiki/adr/0278-retain-dock-delegates-by-presentation-identity.md)
records the presentation boundary. Combined gates identified direct-file module
loading and an offscreen retained-popup focus fixture gap; both were repaired
and independently rereviewed (`e37f01f9`, `292cd361`). Native repaint retry and
staged/relocated package consumer and four offscreen applet rows pass.
Signed r4, pinned to `c25c680f` through overlay `ad13d76b`, is installed
on both hosts with matching live shell hashes, 1,642/1,642 good package files
and passing actual installed private boots. Workstation profiling after the
first shell reload exposed costly missing-icon probes; reviewed `7f5b8431`
repairs that path and passes all four integrated icon gates. Final ten-second
shell CPU samples are 4.6% laptop and 10.9% workstation, compared with initial
45.5% laptop and 80.9% workstation before the final icon repair. The user's
live observations on both machines confirm smoother docks. Application identities and
physical compositor/supervisor processes survived the final shell reload.

The cross-host recovery audit also found stale environment-file overrides at
login, omitted core services, and qinda reports blocked by loopback SSH. Gabbee
repair `141e044` passed independent review and 84 focused tests and is installed
on both hosts as signed Portage package `0.1.0_p20260927`. Each host passed one
real power-service crash/restart/report check; qinda drained its previously stuck
reports and laptop Clipboard is restored. Final checks show all nine service
bus owners present, active watchdog timers and empty report queues on both.
Source, overlay, installation and immediate live verification are complete.
The installed compositor and supervisor require the next normal physical login
to activate; physical login/logout qualification and multi-day observation
remain open evidence, not completed acceptance claims. See the
[delivery record](HANDOFF.md#september-27--delivered-long-session-performance-and-recovery-repair).

## September 27 — Keep Settings responsive at FormRow's breakpoint

Integrated `e39909ba`: `FormRow` chooses its responsive one/two-column layout
from its stable visual container instead of feeding its own changing implicit
width back into the breakpoint. This closes the live Voice/Appearance Settings
freeze observed as a 358×49 ↔ 492×89 Qt Quick polish loop and adds a focused
container/row-width mismatch regression. Controls behavior passes 1/1 and the
416-document validator passes. Packaging and live installed verification are
complete: the signed `0.1.0_pre20260927-r1` package is installed on both hosts
with exact binary parity and clean package integrity, and a fresh physical
Voice Settings process is warning-clean and idle after startup. The current
qinda login predates the repaired supervisor and needs one logout/login before
its shell process graph can be qualified.

## September 26 — Keep private desktops from disconnecting live dictation

Integrated the independently reviewed session activation isolation repair
(candidate `58d1e338`, review `223e926f`, integration `768bbb01`). Private/nested
supervisors no longer publish activation environment or refresh the physical
session's resident services. Explicit physical DRM sessions retain their native
systemd activation path, including privileged KWin process identification.
See [ADR-0276](wiki/adr/0276-isolate-private-desktops-from-host-activation.md).
The reviewed executable is installed on qinda-top without restarting its active
desktop. Gabbee's separate watchdog repair `794ed46` allows a bounded reconnect
after a new healthy portal owner replaces a prior dependency. Long-duration
reliability remains an observation task; this is not a claim of zero crashes.

## September 24 — Code-first round: desktop menu, Finder-style File Manager, dock, edit mode, presets, decorations (plan W7, W9–W20)

Integrated on main from `round/code-first-20260924`: **W7** File Manager menu when no application is
active (ADR-0260), **W9** Applications as a File Manager place (ADR-0262), **W17** Mac-style default layout
(ADR-0263) and **W18** gear Settings icon and Nest mark, **W19** fifteen data-driven window button styles and
title-bar options (ADR-0264), **W13** dock drag and drop, groups, pinning and permanent File Manager/Trash
ends (ADR-0265), **W14** edit mode on the panels (ADR-0266), **W15** Settings Customize as layout presets
with user presets (ADR-0267), **W20** familiar desktop experiences (ADR-0268), **W10** right-click set, Open
With and archives (ADR-0269), **W11** Icons/Details/Columns/Gallery views on QindaTK (ADR-0270), **W11s**
Finder/Explorer/Commander styles and tabs (ADR-0271), **W16** Quick Look, type-to-select and Recents
(ADR-0272), **W12** FileManager1 and Keep in Dock (ADR-0273). Independent review waived by the owner; gates
are the full build and full ctest (see Handoff). The package needs KArchive. Live checks on qinda-top
remain for all of the above after a fresh login.

## September 24 — Settings search, meters, key caps, Network applet, desktop icons (plan W1–W5, W8)

Integrated on main: **W1** Ctrl+K search in Settings (`11ecca24`, ADR-0257), **W8** desktop icons laid
out inside the panels' work area (`212af0a8`, ADR-0261), **W2/W3** Settings signal and charge meters and
QindaTK empty states (`20c278d5`), **W4** Input shortcuts drawn with QindaTK key caps (`4e3cf916`), and
**W5** the Network panel applet over public Network1 (`e4505fd5`, ADR-0258). W1 was independently
reviewed (REJECT, repaired, ACCEPT); W2/W3 was reviewed (REJECT on alignment, repaired); the owner waived
further independent review on 2026-09-24, so W8, W5 and the W2/W3 repair integrated on implementer tests
plus the manager gates. Combined gates on the integrated tree: full build; Settings 136/136 after a
test-only timeout fix for a load-sensitive screen saver preview case; desktop surface 12/12; applet
runtime/catalog/network applet/System Status 16/16; network and Settings Network 44/44; validate-docs.
`ctest -L shell` 199/205: the six `shell.notification-live.*` rows fail staging the absolute
`/etc/xdg/autostart/qindaqt-obs-login.desktop` without privilege (the known r4 test limitation) and the
`desktop.virtual.*` rows skip. The desktop package must require QindaTK 0.1.0-r5 (KeyCap, CommandPalette).
Live checks on qinda-top remain: Ctrl+K search, the meters, key caps, the Network applet, icon placement.

## September 24 — Screen saver Preview shows the saver, never the lock screen (plan W6)

Integrated `1f26b4da` (reviews `aaa2c7ef`). Settings → Screen saver → Preview
runs the configured saver exactly as the idle launcher does (same catalog
program and arguments); Blank previews in Settings-owned black windows on
every display; the kscreenlocker greeter path is removed (ADR-0259 supersedes
ADR-0226 clause 4). Preview holds an org.freedesktop.ScreenSaver inhibition,
verified against KWin/KScreenLocker 6.6.6, so the idle lock cannot appear over
it; it fails closed without one, ends after at most 60 s, and reports display,
focus and saver-exit failures. Reported by Jarrod: Preview showed only the
lock screen and required a password. Independent review: REJECT (4 findings),
repaired, ACCEPT. Integrated gates: full build, Settings 133/133, screensaver
6/6, secret agent 9/9, validate-docs. Live check on qinda-top remains.

## September 24 — Wi-Fi password agent fix integrated (plan W0)

The Settings/QindaTK/Network plan (`plan/settings-qindatk-network-20260923`
on the hub) is being delivered in reviewed slices. W0 is integrated
(`f02c5a0b`, reviews `c04baab9`): the network secret agent admits the IP-config
and DNS wire forms NetworkManager really sends, scrubs every decoded copy
under an explicit shared-storage wipe contract, and stays resident after its
last prompt. Before this, new secured Wi-Fi networks never reached the
password prompt. Independent review: two REJECT rounds repaired, then ACCEPT.
Integrated gates: full build, secret-agent 9/9, network and Settings Network
39/39, validate-docs. Live qualification on qinda-top (join a new secured
network; cancel, then prompt again) remains after the desktop package
installs.

## September 23 — Settings repair in progress on qinda

The September 23 audit is being repaired in independent slices. These are
integrated in the qinda source tree and included in the r4 package installed
on qinda-top. Live page and hardware checks remain to qualify:

- Default Applications (`e02cd663`): per-MIME eligibility and effective
  associations, mixed aggregate defaults, partial-write reporting, reset
  across user-precedence layers, and catalog/watcher refresh. Independent
  review accepted the candidate; the combined Settings suite passed 122/122.
  Live file opening and watcher timing remain to qualify.
- Input (`5bb5fb73`, `0c41a5e3`): live per-device state, unplug clearing,
  owner-pinned KWin writes, readback and partial-write rollback. Independent
  review accepted the repaired candidate. The integrated Input gates are
  recorded in [Handoff](HANDOFF.md); a real KWin hotplug session remains to
  qualify.
- Touch controls (`e3602974`): the enabled state, hold-time slider and
  touch gestures now wait for confirmed Settings1 authority, retain refusal
  feedback, and serialize the final requested slider value. Exact owner
  replacement retires queued gestures without replay. Three candidate
  revisions received independent review before the final one was accepted.
  The combined build, focused 17/17 and broad Settings 126/126 pass; physical
  touchscreen use remains to qualify.
- First day of week (`2b885b6c`): the Date & Time picker shows the
  confirmed Settings1 choice and reports pending, refusal, conflict and
  uncertainty. Retry refreshes without replay. Shared write-admission state
  disables actions while another request owns the client. Independent review
  accepted the exact candidate, including an actual-page keyboard/refusal
  probe. The merged build, focused 5/5 and broad Settings 127/127 pass; live
  locale/calendar use remains to qualify.
- Idle Display (`1ea1ed98`): the Power control now distinguishes the
  runtime fallback from confirmed Settings1 policy. It keeps edits unavailable
  without current authority, fences owner/revision readback after Applied,
  preserves refusal/conflict/uncertainty, and restores the confirmed value
  after refused mouse and keyboard input. Independent exact review accepted
  the candidate; the merged Power set passes 10/10 and broad Settings 131/131.
  Live screen blanking and physical input remain to qualify.
- Screen saver (`214fe1ae`): Settings now distinguishes fallback
  values from confirmed Settings1 policy, gates saver/delay edits on exact
  write admission, restores confirmed selections after refusal, and keeps
  conflict/uncertainty visible. A stale post-Applied readback hang in the
  first candidate was reproduced and repaired with bounded refetch/deadline;
  independent review accepted the no-manual-refresh probe. Merged affected
  tests pass 8/8 and broad Settings 131/131. Live saver activation remains
  to qualify.
- Notifications schedule and Do Not Disturb (`3785d58f`): controls
  now reflect exact Settings1 write admission even while a same-owner refresh
  occupies the client. Pending, refusal and uncertainty stay attached to
  their initiating choice, and a refused switch returns to confirmed Off.
  The first candidate was rejected by an actual-page false-On reproduction;
  the same reviewer accepted the repaired route and its regression. Customize
  fixture descendants c91209e4 and 865fb40d passed independent exact review.
  The merged lifecycle test passes, broad Settings 131/131 and strict docs/381
  pass. Live interruption and overnight schedule use remain to qualify.
- All-route Settings construction (`aa238517`): a registry-derived
  witness now requires every one of the 21 Settings route Loaders to either
  construct its page or produce an explicit unavailable diagnostic. Offscreen,
  poisoned-bus, missing-witness and relocated-install checks reject silent
  fallthrough and QML warnings. Independent exact review accepted the repaired
  documentation and 11/11 focused rows; merged broad Settings 133/133 passes.
  Live desktop navigation and hardware routes remain to qualify.
- Network radio outcomes (`05612ac3`, independent exact review): Wi-Fi and
  airplane-mode switches now report admission, pending work, refusal and
  uncertain completion against Network1 readback. Same-owner refresh and
  owner replacement cannot leave a stale successful Off banner after the
  observed radio turns On. The first candidate was rejected on that exact
  reproduction and repaired. Integrated focused Network/navigation rows
  pass 9/9 and strict documentation validates 383 pages. Broad Settings
  passed 132/133 under high parallel load; its one route-construction
  timeout passed alone on rerun (1/1). Live radios were not changed while phone tethering;
  physical Wi-Fi operation remains to qualify.
- Settings catalog reconciliation (`f1b81087`, independently accepted):
  the completeness reference and handbook now match all 21 registered routes
  and classify all 85 Settings1 keys by actual authority/editor status. Five
  route pages no longer claim to be the newest route. This is documentation
  truth, not hardware qualification or a new editor for missing contracts.
- Appearance monospace font (`fdbc50f4`): the font picker now edits
  `fonts.monospaceFamily` separately from the UI family and keeps the
  confirmed value visible. A qinda Qt metadata false-negative excluded the
  shipped default; the rejected candidate was repaired with resolved-family
  glyph checks and independently accepted. The merged build, 11/11 focused
  Appearance/font-consumer rows and broad Settings 126/126 pass; live font
  application and relogin remain to qualify.
- Voice (`6a2d9e2d`, `58ca80c7`): confirmed Off withdraws desktop provider
  use even through a conflicting or uncertain save. The rejected first
  candidate was repaired and independently accepted. The combined build,
  9/9 focused/route/private-bus rows and broad Settings suite (123/123)
  pass. Physical microphone and nested-shell behavior remain to qualify.
- Startup (`1d5de5e3`, `79a037c8`): Settings and the session share XDG
  autostart eligibility; eligible entries run once per login under session
  ownership, and private-session tests suppress ambient user autostarts.
  A desktop-entry escape defect was repaired and independently accepted.
  The combined build and 15/15 affected Settings/session/wrapper rows pass;
  a disposable nested live login remains to qualify.
- Streaming (`351a497f`): Settings and the OBS applet now consume only
  confirmed preferences, with visible pending/refused/uncertain outcomes. One
  system XDG autostart entry uses the existing session runner and a bounded
  Settings1-gated helper to start OBS only when the login setting is confirmed.
  Independent review accepted the repaired readback-ordering candidate; the
  combined Settings/shell/helper build, 13/13 affected rows, strict docs and
  staged install boundary pass. A real OBS login/reconnect remains to qualify.
- Manual LAN audio and tabbed Audio Settings (`c99ef063`, integration
  test `4abb0306`): Audio1 stores typed send/receive peers and routes only
  through the selected output. Settings uses QindaTK tabs for devices, mixer
  and other computers, with a clear trusted-LAN warning. The original
  stale-active route report was rejected and repaired; independent review
  accepted the exact repair and tab-aware wheel test. Combined build, 36/36
  Audio/Settings rows, installed applet and Settings-route checks, and strict
  docs pass. Private runtimes carried nonzero stereo PCM in both directions
  between qinda and qinda-top; physical speakers were not tested. Discovery,
  pairing and synchronized multichannel playback remain later work.
- Guided two-computer stereo setup (`a7e203aa`, independently reviewed):
  Audio Settings creates a versioned code from a saved outgoing stream and
  selected non-loopback local IPv4 address. The receiver reviews that code,
  explicitly chooses a physical speaker, acknowledges the trusted-LAN warning,
  saves reception disabled and then enables it through Audio1 readback. A
  shared code revokes after sender edits/removal or Audio1 owner replacement.
  Independent review rejected compact overflow, implicit speaker choice and
  stale codes before accepting the repairs. A later integrated build found
  two navigation test targets missing the owning Audio codec library; the
  same reviewer accepted its narrow link repair. Integrated Audio/VBAN/
  navigation tests pass 17/17 and broad Settings 135/135. Live physical playback,
  discovery, authentication, encryption and synchronized surround remain open.
- Audio1 package-upgrade lifecycle (`d492ee80`, independently accepted):
  session startup now restarts Audio1 after publishing the activation environment
  and waits up to two seconds for an older D-Bus owner to retire before desktop
  consumers start. ADR-0256 records the private-bus warning-and-continue limit.
  The integrated session group passes 10/10; the full Settings tree builds and
  its 138-row suite passed 137/138 in parallel, with the timed-out installed
  route passing 1/1 alone. qinda-top r4 installed with 1,624/1,624 files good;
  the newly started Audio1 and Settings1 processes answer D-Bus. A fresh-login
  Settings Audio page check remains to qualify.
- Panel auto-hide timing (`6476e40d`, independently accepted): Customize
  Settings exposes panel reveal and hide delays through the existing shell
  visibility policy. A held arrow key originally committed on auto-repeat
  release; the reviewer rejected it, and the repaired editor waits for the
  final release. The accepted candidate passed 20/20 affected rows. On the merged tree,
  23/23 focused rows and the broad Settings suite 136/136 pass. Live
  pointer and panel behavior on qinda-top remains to qualify.
- Windows saved versus applied status (`5290e12d`, independently accepted):
  Windows Settings keeps the confirmed Settings1 choice separate from the
  session KWin apply result. The session reports Applied only after exact-owner
  write/readback/reconfigure/readback; failed writes, reconfigure, owner loss
  and retry are visible. A direct A-to-B service replacement originally left
  stale Applied visible; the same reviewer accepted the repaired immediate
  revocation and delayed-reply regression. Integrated build and 9/9 focused
  Windows, private-bus, nested and installed-route rows pass. Broad Settings
  passed 136/137 under load; its one global installed-route timeout passed
  alone 1/1. Live qinda-top effects remain to qualify.
- Install checkpoint helper (`8ed0e55c`, independently accepted): a qinda-only
  diagnostic workflow audits generated install destinations before and after
  build, contains a future CMake stage under ignored DESTDIR, and records a
  host-bound rollback recipe. The integrated 32/32 helper tests and strict
  documentation gates pass. No stage or live install has run; the qinda-top
  release uses its existing Portage package path.
- Per-application notification mute and sound (`8f0ca030` plus accepted
  `341060fb` unavailable-model repair): Notifications saves per-app policy in
  one Settings1 object. The shell applies confirmed mute/sound rules; a save
  waits for exact-owner readback, and keyboard navigation traverses virtualized
  rows. Reviewers accepted delayed-readback, 30-app focus, and absent-model
  regressions. The per-app sound uses the platform alert sound. This source
  update is included in qinda-top r4; live notification and speaker behavior
  remain to qualify after the next login.
- Per-application audio routing (`5c8aae4b`): playback and recording
  streams now offer direction-matched device choices in Audio Settings. The
  picker tracks confirmed Audio1 routing, handles pending/refused/stale
  outcomes and preserves wheel scrolling. Independent review rejected an
  initial concurrent-move false-success report; the repaired candidate keeps
  each failed stream and aggregate error visible and passed the exact
  two-move recheck. The merged build, 9/9 focused Audio rows and broad
  Settings 129/129 pass; live app/device movement remains to qualify.
- Audio wheel controls (`35392d6b`, `40768275`, `8f384cb4`): Settings and
  applet controls handle partial/multiple detents, pixel input and boundaries
  while preserving confirmed volume. Two review-found pending/readback races
  were repaired. The combined build and 16/16 affected rows pass; live
  device wheel use remains to qualify.

Other asynchronous reporting, service capabilities and route coverage
remain open. Network audio discovery and measured synchronized multichannel
playback remain future slices. The audit and acceptance plan are staged on
qinda under
`/tmp/qindaqt-settings-audit-2026-09-23/`.

## September 21 — voice input is a first-class desktop feature

The desktop now owns a voice contract and consumes it from three surfaces. It
implements none of it: `org.qindaqt.Voice1` is QindaQt's interface, and a
separate provider process does the listening, transcribing and inserting.
[ADR-0233](wiki/adr/0233-own-voice-input-as-a-contract-not-an-implementation.md)
records why, and [Voice input](wiki/architecture/voice-input.md) is the
normative page.

What landed:

- `QindaQt::VoiceProtocol` — the `a{sv}` wire contract, its bounds and its
  validation. A provider is implementable in any language on purpose; the
  strictness a D-Bus structure would have given is recovered on decode.
- `QindaQt::VoiceClient` — exact-owner consumption, revision ordering, one
  in-flight intent, and uncertainty that is reported rather than replayed.
  `QtVoiceTransport` is the only translation unit with a bus.
- The Voice panel applet: a microphone chip with capture state, a level meter,
  the live partial, and the last-dictation actions, behind `voice.read` /
  `voice.control`. Placed in the stock profile's top bar beside audio.
- The Settings Voice route: the desktop's two preferences
  (`services.voiceInput`, `services.voicePanelTranscript`), the provider's
  live state and capabilities, provider choice, and a "try it" control.
- `qindaqt-voice`, the QindaTK console: this session's dictation history,
  provider detail, and every intent in one window. It is the second consumer,
  which is what justifies the protocol/client/presentation split.

Gabbee is the provider packaged with the desktop. Its side of the contract
(`gabbee.qindaqt_voice`), a recorder peak-level observer, an `input_enabled`
flag `start()` honours, and D-Bus activation landed in its own repository as
`6a64da06`, together with the whole previously uncommitted realtime stack.

Verification: strict Debug build of the whole tree and the 1000-row suite.
Every row this adds or touches passes; the remaining failures are two
`-j4` timeouts that pass in isolation and pre-existing File Manager,
Secret Service and fractional-scaling baseline rows, all listed in
[Handoff](HANDOFF.md). The documentation validator covers 342 pages and
Gabbee's own suite is 221/221. The provider was
published on a private session bus and driven by an independent client:
introspection reports `a{sv}` on every member and a second `StartDictation`
over a live recording is refused with `already-capturing`. Two defects that
run found are fixed and covered: a `pyqtSignal(object)` on the exported class
was being offered on the bus and rejected, and `VoiceClient` stayed in
`Starting` forever when no provider was installed.

Not claimed: no microphone, no speech provider and no text insertion into a
real window was exercised. `session.voice-interop` is the row that drives the
real provider end to end and needs a host with a Gabbee checkout.

## September 20 — panel popups, start panel, terminal and layouts

Integrated `9d199663`, `8cc89b85`, `2f266c1a`, `3c79dd56`, `f75dddd7` and
`72372645`; packaged as desktop `0.1.0_pre20260920`.

- **Every panel popup opens against its own control.** On Wayland, QtWayland
  anchors a `Popup.Window` at its parent item's top-right corner, and only the
  desktop controls had the edge-aware placement that works around it. The Bliss
  start panel, the launcher browser and the audio, power, Bluetooth, clipboard,
  OBS, smart-lights and tray popups opened with no placement at all, which is
  why the start menu appeared in the upper-right corner of the start button.
  `QindaQt.Controls.PanelPopup` is now the one owner (ADR-0221).
- **The start panel builds only the rows it can show.** A nested `Repeater`
  instantiated the whole catalogue inside `popup.open()`: measured at 336 of
  336 rows before, 16 of 336 over a 364 px viewport after. The row fails above
  120 rows and below 8, so neither eager instantiation nor an empty list passes.
- **QQ_Term replaces `qindaqt-terminal`.** `src/apps/terminal` (8100 lines) and
  its tests are removed with the `Terminal` install component, desktop entry,
  icon alias and release-contract entry; `gui-apps/qqterm` is a post-dependency
  of the desktop package. `Terminal=true` desktop entries launch for the first
  time — the launcher's terminal prefix was empty in production, so every such
  entry refused — through the `-e PROGRAM ARG...` form added to QQ_Term in the
  same change (ADR-0222).
- **Nine stock layout profiles, one per distinct feel** (ADR-0223), each with
  its own default theme, plus the three applets those profiles asked for and
  never had and a `variant` setting choosing which Windows start menu the
  start-menu applet reproduces (ADR-0224). Three profiles had named plugins
  with no manifest, so those controls silently vanished; two carried a setting
  nothing reads; two asked a 32-pixel launcher to live in a 26-pixel strip.
  `windows-classic` and `mate-inspired` are retired.
- KWin's overview effect no longer reserves the top-left screen corner, so the
  desktop's own gather arrangement can own that gesture.

Verification: full build clean under the strict warning set (two pre-existing
System Monitor `-Werror` breaks fixed to get there); 193 focused rows across
profiles, applets, task list, start menu, panel QML, global menu, launcher,
controls and session defaults pass, plus the broad safe suite. The pre-existing
`desktop.virtual.stage-closure` failure (`StreamingBackend` has no `qmldir`)
reproduces on the clean tree and is unrelated.

Still open: the gather overview itself — the trigger path and the hot-corner
release landed, but live window previews need the compositor texture readback
that [ADR-0119](wiki/adr/0119-authenticated-window-preview-channel.md) records
as not yet implemented, the same blocker as dock hover thumbnails.

## September 19 — recurrent shell crash repaired on qinda

Integrated `999d5d65` fixes the global-menu registrar reading a removed hash
entry when an application connection disappears. AddressSanitizer reproduced
the freed-owner write before the fix; all 13 focused menu rows pass afterward.
The independently reviewed backport `db088c55` is installed as desktop r9 over
r8 on qinda. Three packaged-shell resolution checks, live retirement of 256
menu registrations, and continuity of 20 application/session processes pass.
Only the shell was restarted. See [handoff](HANDOFF.md) for exact pins and
qualification; qinda-top remains on its prior package. No unrelated milestone
weight changes.

## September 19 — keyboard and file-browsing audit verified

Integrated `cbed67b0` repairs launcher activation/focus, disabled command-search
traversal, File Manager location/filter lifecycle, additive selection and
path identity, special-route action state, remote folder creation, and empty
bookmark layout. Independent source review, affected builds, twelve focused
CTest rows across the repair runs, and strict documentation checks pass.
This is build-tree verification; see [handoff](HANDOFF.md) for coverage and the
separate backend findings. It does not advance an unrelated roadmap milestone.
## September 19 — UI overflow and Audio/OBS repair installed

Desktop r8 (`c99d39c4`) and QindaTK r2 (`d59b080c`) are installed on both
hosts. Tall global menus accept wheel scrolling, Settings and File Manager
scroll their complete navigation columns, and the documented related menu,
dialog, navigation and route-switch defects are repaired. The independently
reviewed audio/OBS fixes are included, with OBS controls added beside Audio
in each saved top bar. Affected components have been reloaded on both hosts.

The production builds, focused final checks and installed package integrity
checks passed. Both live OBS bridges authenticate and report Audio1 ready
with eight buses and eight strips. qinda-top's incorrect saved webcam device
selection is corrected. Both hosts group the ecosystem under `~/QindaQt`;
qinda-top has the same SDDM themes and selects `qinda-reclaimed`.

See [diagnosis](diagnostics/2026-09-19-ui-overflow.md) and
[handoff](HANDOFF.md) for exact pins, checks, the post-build submenu correction,
backups, and the existing OBS mixing-policy/hardware limits. This completes
the requested repair slice without advancing unrelated roadmap milestones.

## September 19 — image/PDF Viewer, defaults and shared delivery installed

Installed on qinda and qinda-top through Portage: desktop r6, exact source
`41c9a2fd`, and QindaMPV 0.1.0_p20260919, source `6bfde664`. The C++/QindaTK
Viewer uses Poppler for PDFs; common app defaults include Viewer and QindaMPV.
Both hosts' PNG/PDF/MP4/Ogg associations resolve correctly, and package
integrity checks pass for all seven desktop/player/screensaver packages.
The desktop includes Opus's five-saver and lock-screen update `dcdec4e1`;
qinda-top also received all five current saver packages from qinda.

The user-selected `qinda-sync` command is installed on both machines for
explicit package updates, clean committed-code exchange, and verified archive
publication through the existing qinda Git/Portage hub. Actual no-op updates
pass on both hosts. See [handoff](HANDOFF.md) for source pins, checks, the
resolved laptop signing failure, and new-session adoption. This completes the
requested slice; broader first-party milestone weights/state remain unchanged.

## Installed delivery checkpoint (September 18, r11)

Exact source `70d28f52` is installed through Portage on both machines as
`gui-wm/qindaqt-desktop-0.1.0_pre20260917-r11`, verified by reading
`QINDAQT_COMMIT` back out of each installed ebuild. The laptop reports
`1501 out of 1501 files are good`. This supersedes the r2 and r6 checkpoints
below.

Main is `7b172233`; the two merges past r11 are test-only and were deliberately
not given a revision number, because a revision name is a promise about exactly
one tree.

**The laptop needs one logout/login** — its session predates the install.

### Done in this wave and installed

- Live desktop customization: Meta+right-click, the editor hosted in the shell,
  the chord seeded so the compositor does not consume it.
- Settings routes now run to index 17: Streaming, Date & time, Windows &
  workspaces, Default applications, About this computer, Startup applications.
- `windowManagement.*` is bridged into `kwinrc` live, so the Windows route's
  controls act on a running session rather than at next login.
- OBS: console buses and strips as named OBS sources, the applet on the panel,
  and first-run connection when OBS appears rather than only at shell startup.
- Theming v2: surfaces, radii and motion in a theme; decoration themes as their
  own documents.
- A window rolls up to its icon chip; the audio applet and Settings console are
  laid out as desk equipment.

### Not done, and explicitly not claimed

- **Nobody has used the live editor by hand on a real desktop.** Its unit and
  nested rows pass; moving a panel with Meta+right-click and logging back in to
  see it persist has not been done by a person.
- **`org.qindaqt.Settings1` activation fails on the desktop every five seconds
  and has since `Sep 16 13:00:22`** — `xdg-desktop-portal-qindaqt` requests it,
  the activated process exits 3 at `settings_service/src/main.cpp:44`, repeat.
  A healthy service owns the name on another scope at the same time. The
  two-session-bus reading is unproven and needs the live session to confirm.
  Not caused by anything in this wave.
- `tools/validate-docs` still does not detect duplicate ADR numbers. Three
  collisions landed in one day and all three passed it.
- Route QML modules added this wave are `STATIC` while the eleven older ones are
  `SHARED`, which is why each new route must be hand-linked into three
  in-process `Main.qml` hosts and two session lists. Making them `SHARED`
  retires that whole class of breakage.
- Three nested drivers still start a stock `dbus-run-session` and can activate
  the host's installed services: `test_installed_plugin_discovery.py`,
  `test_desktop_session_probe_cli.py`, `test_parent_wayland_session.py`. Their
  rows are green; the fix is one line each.
- `src/apps/settings_center/Main.qml` is 371 lines against the 350 ceiling. It
  was already 360 before the last route stack, so no single lane put it there.
  The fix is moving the pre-existing inline `Component`s into
  `AddedRouteComponents.qml`, which that file's own note deferred until the
  concurrent route lanes landed. They have all landed, so it is unblocked.

### The two follow-ups worth doing first

Both are named here because they retire whole classes of failure rather than
single defects, and both were identified by the people who kept hitting them:

1. **Make the route QML modules `SHARED`.** Four routes hit the in-process-host
   trap in one day — Streaming, Windows, Date & time, and the last O13 stack —
   and every catch was a person reading a `CMakeLists.txt`, never a gate.
   `SHARED` removes the coupling instead of documenting it, and it also retires
   the `Name:target-suffix` special case the staging loop needed for
   `default_apps` and `about_computer`.
2. **Teach `tools/validate-docs` to reject duplicate ADR numbers.** Three
   collisions landed in one day (0200, 0201, 0193) and every one passed the
   checker with both files present. It is a loop over the filename prefixes.

## Installed delivery checkpoint (September 17, r2)

Exact source `b23b2ca3` is installed through Portage on both machines as
`gui-wm/qindaqt-desktop-0.1.0_pre20260917-r2`. This is Checkpoint A of the
September 17 wave and it carries four defect repairs, each independently
reviewed at an exact SHA:

- The rolled-up container badge paints its label at all. `localizeChromeRenderPlan`
  never translated `badgeLabelRect` or `indexBadgeRect` out of global
  coordinates, so the label was drawn outside the frame-local image and clipped
  away; the badge also now measures its label instead of fitting it into a fixed
  rect (ADR-0189).
- Internal-panel brightness is written through
  `org.freedesktop.login1.Session.SetBrightness` where the sysfs attribute is
  root-only, which is every laptop panel this project has met (ADR-0186).
- A horizontal panel serves its start zone first, so the global menu takes the
  width it needs instead of one third of the panel (ADR-0188).
- Two displays can mirror from Settings, and a rotated or mirrored output says
  so on its card (ADR-0190).

Also installed: the Wiz smart-lights applet (ADR-0187).

**Both machines need one logout/login before the badge can be judged**: the
KWin plugin and the decoration adopt only at the next login. Shell, Settings
and the resident services adopt on a process restart, which covers the panel
width, the display mirror row and the brightness slider.

Installed verification: the package built and installed from the pinned commit
on both machines, and the laptop's installed ebuild was read back to confirm it
pins `b23b2ca3` rather than trusting the version string — an earlier revision
name in this wave was reused by two lanes for two different commits, which left
the machines disagreeing under one version. The merged tree passes the
`display` label 69/69 and the four chrome/badge rows.

## Installed delivery checkpoint (September 16, r7)

Exact source `a11aef14` is installed through Portage as
`gui-wm/qindaqt-desktop-0.1.0_pre20260916-r2` (superseding r6). This
checkpoint installs console macro buttons — named lists of console
operations in the user's own document, run through `RunMacro` (ADR-0183) —
bus recording to a FLAC file through libsndfile, one bus at a time
(ADR-0184), VBAN send/receive streams declared from the user's document
(ADR-0185), and the condensed desk-density mixing console in Settings:
wrapping card flows with LED-segment meters, on-handle fader readouts,
zero-padding routing pads, and a single full-width rotary-knob rack band,
with no horizontal scrolling anywhere in the surface. It declares
`media-libs/libsndfile` as a runtime dependency, and removes `PrivateTmp`
from the session service units so a service restarted on the session's own
bus (socket under /tmp) can still reach it. Installed verification:
the packaged service runs a macro over D-Bus on a private session bus; the
audio page, settings navigation, and audio applet suites pass 15/15; the
audio label passes 29/29.

## Installed delivery checkpoint (September 16, r6)

Exact source `a4b7f54c` is installed through Portage as
`gui-wm/qindaqt-desktop-0.1.0_pre20260915-r6` (superseding r5). This
checkpoint installs the console's strips in the tray applet — fader, mute and
meter per strip (ADR-0181) — console presets saved, loaded and deleted through
Audio1 and published in the snapshot (ADR-0182), and the fix for a
denoiser-only rack never being declared to the graph. Installed verification:
a denoiser-only rack on the packaged service loads its chain; the tray shows
the strips; a preset round-trips through the packaged service.

## Installed delivery checkpoint (September 16, r5)

Exact source `fcedb223` is installed through Portage as
`gui-wm/qindaqt-desktop-0.1.0_pre20260915-r5` (superseding r4). This
checkpoint installs the strip denoiser (RNNoise before the gate) and the
physical-bus rack — a three-band equalizer and stereo channel modes, with a
pre-rack sink that exists only while the rack does (ADR-0180) — and declares
`media-libs/noise-suppression-for-voice` as a runtime dependency. Installed
verification: the packaged service loads the denoiser chain and a bus chain
on the live graph and tears both down cleanly.

## Installed delivery checkpoint (September 16, r4)

Exact source `ea0ee25e` is installed through Portage as
`gui-wm/qindaqt-desktop-0.1.0_pre20260915-r4` (superseding r3). This
checkpoint installs the strip rack — gate, compressor, three-band EQ and
limiter per strip, one filter-chain each, persisted with the console and
folded into every hardware strip in the Settings console (ADR-0179) — and
declares `media-plugins/swh-plugins` as the runtime dependency that provides
the dynamics. Installed verification: with a rack switched on, the packaged
service loads the chain, the strip's sends and meter move onto the processed
source, and switching it off tears the chain down.

## Installed delivery checkpoint (September 16, r3)

Exact source `fe2f37d8` is installed through Portage as
`gui-wm/qindaqt-desktop-0.1.0_pre20260915-r3` (superseding r2). This
checkpoint adds per-strip and per-bus device pins by device name, persisted
and surfaced as a picker on every hardware strip and physical bus in the
Settings console (ADR-0178), and grants the packaged audio unit write access
to the console document (ADR-0176). Installed verification: the packaged
audio service accepts `SetStripSource` and `SetBusTarget` on the live session
and publishes the pin in its schema-5 snapshot.

## Installed delivery checkpoint (September 16)

Exact source `dbff18a0` is installed through Portage as
`gui-wm/qindaqt-desktop-0.1.0_pre20260915-r2` (superseding r1). This
checkpoint installs the audio console as a console rather than a drawing of
one: real meters and a console attached to the user's hardware (ADR-0174),
virtual strips and buses as nodes the console owns — "Virtual Input" gives an
application its own fader and "B1" is a submix other applications record
(ADR-0175) — a console that remembers itself across restarts and logins
(ADR-0176), and pan applied as balance on every send (ADR-0177). It also
carries the tray host registration (ADR-0166), one desktop across every
output (ADR-0167), the never-displaced rolled-up title (ADR-0168), Wine and
Proton window identity (ADR-0169), the portal screen-capture fix (ADR-0170),
the one gain law (ADR-0171), the File Manager Applications place (ADR-0172)
and the console slice itself (ADR-0173). Installed verification: the packaged
audio service publishes a schema-4 snapshot with the console's endpoint
nodes present in the live graph and the `Levels` signal flowing. In-session
everyday acceptance (assigning a microphone strip to A1 and watching both
meters move, choosing "Virtual Input" as an application's output) remains the
user's validation step.

## Installed delivery checkpoint (September 15)

Exact source `e7b76451` is installed through Portage as
`gui-wm/qindaqt-desktop-0.1.0_pre20260915-r1` (superseding r7). This
checkpoint adds three user outcomes: the container aspect-ratio lock behind
the group menu's Aspect Ratio submenu (content-area ratio, ADR-0162), a
user-visible name for every container with a never-blank rolled-up badge
label (ADR-0163), and workspace picker slots — the File Manager Applications
browser (Go > Applications, Ctrl+Shift+A; `--choose-application` picker mode)
over the shared application catalog, and Reopen-dialog slots that reopen with
a picker the launched application atomically replaces
(`ReplaceMemberWindow`, ADR-0164/0165). Installed verification: the packaged
binaries answer the new chooser route and aspect/naming surfaces; the
release gate rows `kwin-abi-pin`, `rejects-conflicting-kwin-abi`,
`kwin-plugin-nested`, and `installed-plugin-discovery` pass on the pinned
source. In-session everyday acceptance (locking a game container, reading a
rolled-up badge name, reopening a layout with a picker replacement) remains
the user's validation step.

The prior checkpoint: exact source `a3312f53` was installed as
`gui-wm/qindaqt-desktop-0.1.0_pre20260913-r7`. Revision r7 routes the session
supervisor's systemd user-manager calls through sd-bus (the manager's private
endpoint never answers Hello, so QtDBus deadlocked and the session-bus name
spawned a failing second manager), and makes the Settings Center preflight
its own QML root for directory-resolved route modules before engine work so
relocated copies can no longer silently borrow modules from the system Qt
install. The prior r6 source Revision r6 repairs
external-monitor brightness: the display transaction port now records the
latest accepted compositor brightness device frame and replays it, queued,
when the resident service binds late, so startup no longer loses the facts
that make external outputs brightness-capable; both monitors now publish
sliders in Power Settings on the running session. Revision r5 adds
rubber-band marquee selection to Desktop icons and both File Manager views
(Shift unions, Control toggles, empty click clears), Ctrl/Shift-click and
Ctrl+A multi-selection, Desktop group drag with per-icon persisted placement,
Delete-to-Trash and a selection-scoped Cut/Copy/Delete icon menu, a
clipboard-gated Paste on the desktop menu (composed through the existing
FileBoundary seam so desktop clipboard policy stays byte-identical to File
Manager), alternating Details-row backgrounds in File Manager, and a 16-128
logical-pixel icon size range everywhere. The earlier repair
restores the shared session bus and supervised global-shortcut daemon, safe Display service
activation, live decoration-control placement, all six selectable appearance
themes, desktop applet editing and Desktop Icons, Dock task-list connectivity,
Global Menu connectivity, and compact colored container roll-up strips. It also
isolates the Desktop surface from the full File Manager application runtime so
the shell can start from a staged or installed tree without an accidental
AppShell/KIO dependency. Revision r2 adds the actual installed KWin decoration
catalog and repairs the Customize canvas so the top bar, Dock, and applets are
visible and interactive. Revision r3 gives the desktop context menu positive
Wayland surface dimensions, preventing the fatal protocol disconnect observed
on physical right-clicks. Revision r4 anchors the desktop context and
Applications menus beneath the physical pointer, makes Desktop icons freely
movable with persistent per-screen placement, and adds per-icon Open/Rename
menus backed by File Manager's identity-fenced mutation controller.

The r5 source build inherited the configured `MAKEOPTS=-j24 -l24`; the host
plan contained exactly one package upgrade. `qcheck` verifies 1,340/1,340
files, the installed VDB ebuild records the exact source pin, and all
inspected executables and native plugins have complete shared-library closure.
The supervised live shell was replaced and now maps the installed r5 inode. A private installed compositor launch loaded the
QindaQt plugin and propagated one newly bootstrapped D-Bus address to its child
session. The installed shell independently enumerates all 12 profiles, six
themes, and 26 applets. Portage owns the installed runtime; there were no raw
`/usr` copies, and both the prior package and a fresh pre-merge rollback package
remain available. The compositor and session remain running; only the
supervised shell child was replaced and now maps the installed r4 inode.
Physical cursor placement, drag, and rename remain the user-visible acceptance
gestures because production test-input injection is intentionally disabled.

## Active outcomes

### Smart Lights panel applet for Wiz luminaires (September 17)

A new first-party applet finds Wiz luminaires on the local network, reads what
each one can actually do, and offers power, brightness, white temperature,
colour, scene, and speed control plus named arrangements saved to the user's
own configuration. Four new modules keep the layering honest: a pure protocol
(wire format, decode bounds, capability inference, admission rules), a pure
model (inventory, reachability, revision accounting), a client over injected
transport and clock seams, and the single UDP socket implementation.
[ADR-0187](wiki/adr/0187-smart-lights-speak-to-luminaires-from-the-shell-process.md)
records why this stack composes in the shell process instead of behind a
resident service, and the
[applet page](wiki/shell/smart-lights-applet.md) documents the contracts.

Verification on branch `smart-lights-applet`: a strict Debug build of the whole
tree, eight focused rows (protocol, model, client, store, presentation, request
state, controller, offscreen QML) passing, and the documentation validator. Two
real ESP25_SHRGB_01 luminaires on firmware 1.38.0 were discovered, interrogated,
dimmed, recoloured, renamed, saved as an arrangement, and restored through the
production controller; that run is what exposed the firmware's MAC-less
getModelConfig reply, now covered by a regression row. This is source
integration, not installed/live-desktop adoption: the desktop is installed
through Portage, so the applet reaches the running session only through a
package build.

Live use on the installed `pre20260917` desktop exposed a third firmware fact
and the defect behind "the applet sees the light but cannot control it": a
registered luminaire pushes `syncPilot` from an ephemeral source port, and the
model adopted that port as the device's control endpoint, so every later poll
and control datagram went where the light never listens while the pushes kept
the row looking live. A packet capture of the shell showed polls leaving for
ports 51501 and 59321. Only a reply now teaches the endpoint port; the decoder
marks pushes unsolicited, and the protocol, model, and client rows replay the
captured datagram. The same session measured the luminaire's link at roughly a
third of pings lost and replies of up to 1.2 s, which the 1.5 s deadline and
single retry tolerate but which will still surface an occasional "did not
confirm" notice; that is the radio, not the stack.

### Movable, editable Desktop icons and cursor-positioned menus (September 13)

Installed r4 fixes both compositor-corner popup placements by parenting each
window popup to a pointer-positioned one-pixel Wayland anchor. Desktop icons
can be dragged inside their output and persist by output plus device/inode
identity, so rename keeps the chosen position. Each icon owns an Open/Rename
context menu; rename crosses only the existing File Manager mutation boundary.
Five focused desktop-surface rows pass, the documentation validator covers all
261 pages, and ADR-0161 records the new persistence contract.

### Truthful window decorations and usable Customize canvas (September 13)

The installed r3 package repairs two user-visible Settings failures.
Appearance now lists installed native and Aurorae KWin decorations separately from QindaQt
appearance themes, applies the exact KWin plugin/theme pair through an explicit
action, and never paints a QindaQt mock as the preview for a foreign plugin.
Customize now derives its monitor aspect and coordinate origin from the current
primary output, keeping the top bar, dock, and their applet targets visible and
interactive on tall or non-zero-origin displays. The focused combined selector
passes 16/16, including the staged installed-route row. The running Settings
application now maps r3 and is open to Appearance; the installed Customize
canvas was visually captured with its top panel, bottom Dock, and applet targets.

### Immediate desktop and File Manager usability wave (September 12)

The narrow Desktop/local-file boundary is integrated at `7067f509` after an
independent review of candidate `ae9865d5`. A fresh strict manager build and
all seven selected File Manager rows pass, including the installed-runtime
row. The boundary is not a new framework: the next slice uses the existing
action catalog, coordinators, dialogs, and controllers to make background and
selection context menus truthful and consistent in grid and details views.
Dock geometry candidate `aef75d22` received independent ACCEPT and is integrated
as `8d4e3142`: user-requested logical sizing remains immutable while tiles and
gaps shrink to fit constrained panels, with bounded input overscan. A fresh
strict production-shell closure and the four exact affected rows pass on main.
This is source integration, not installed/live-desktop adoption. Independent
review rejected File Manager menu candidates `6f0b77f1` and `ae74a0d1` for a
retained-focus background Paste target, incorrect busy-state truth, and then a
coordinator bypass. Exact descendant `fec87fa5` repaired the full lineage and
the same reviewer accepted it after direct former-red 5/5, browsing/installed
2/2, and mutation-action 1/1 checks. The final tree is integrated as
`b12a02d6`; manager-tree build and the three affected registered rows pass.
The existing `desktop-icons` surface is enabled in the stock `qindaqt` source
profile at `3c9da358`, and exact Desktop-contents candidate `ec4f1d73` received
independent ACCEPT before integration as `6ee11e14`. It now lists real files
and folders from the user's Desktop through the public File Manager boundary;
regular files may dispatch to their configured handler, while folder-tile
opening remains a later public-boundary outcome. The five affected rows pass on
the integrated tree. Exact container-shade descendant `0dcefa42` also received
same-reviewer ACCEPT after closing the sole executable-mode defect; its product
and mode repair are integrated as `a117c109` and `86c9eb36`. No user profile,
installed package, live desktop, or physical input/display was changed. The
manager controller/unit rows pass 2/2, and three of four serialized nested rows
passed. The fourth stopped before product verdict on the disclosed
placement-sensitive dock-gesture fixture defect, not on a ghost or input
failure. Its test-only fixture fallback now groups a source mapped entirely
beneath its target; all four rows pass on the integrated plugin, including
three reversed drags at that geometry. Exact fallback candidate `0b21207a`
received independent GLM ACCEPT and is integrated as `6a873081`; the manager
unit row passes 24/24 and the serialized integrated-source former-stop replay
completed with 22/22 verdicts and session exit 0. Global Menu evidence
descendant `12f20444` received
same-reviewer Opus ACCEPT and is integrated as `cc8bf4cf`; its manager-tree
native-switch row passes 9/9. Exact popup-anchor candidate `fe6ad0b7` then
received independent Sol ACCEPT and is integrated as `a5b6c59c`: top-level
native menus request an origin adjacent to their triggering item on all four
panel edges while Qt retains switching, submenu, keyboard, dismissal, lifetime,
and activation ownership. After explicitly building the main-tree Global Menu
QML plugin, the exact affected selector passes 9/9; docs validate 254 pages and
strict MkDocs passes. This is source integration, not installed/live-panel
adoption. Exact five-path vertical-panel admission descendant `14f0339a` then
received independent Sol ACCEPT and is integrated as `588c399a`. The existing
Global Menu applet is admitted at start, center, and fill on left/right panels
without changing profiles, policy, grants, or implementation; the integrated
four-target build and exact four-row selector pass 4/4, docs validate 254 pages,
and strict MkDocs and diff checks pass. Installed/live-panel adoption remains
separate. Exact Active Application Wayland-anchor candidate `7815189b` then
received independent Sol ACCEPT and is integrated as `904e79f0`. The stock
top-bar control's private nested proof places the control at `(82,2)` and its
popup at `(82,32)`, aligned beneath the control's left edge. The exact
integrated desktop-controls selector passes 10/10; docs validate 255 pages,
strict MkDocs and the lineage diff check pass. This remains source/nested
evidence, not an installed or live-session adoption claim.
Terminal audible-attention
candidate `53402c13` received independent GLM ACCEPT and is integrated as
`4a39d5bb`: an audible parsed bell preserves the existing beep and requests
standard Qt attention for its owning visible top-level window, while silent
profiles and hidden-window alerting fail closed. The integrated-tree Terminal
and read-only Task List selector passes 6/6. No live bell, installed package,
or desktop-session adoption is claimed.

The corresponding Dock/panel presentation lineage `88ffc346` plus exact repair
`ac06ddd0` received independent same-reviewer ACCEPT and is integrated as
`8ff215bc` plus `34cbf438`. Urgency uses a restrained opacity breath when motion
is allowed and a static text cue when reduced motion is enabled. The integrated
task-list applet/boundary selector passes 14/14; no live-session adoption is
claimed.

Settings Customize display scope candidate `2f6e31eb` received independent
Sonnet/high ACCEPT and is integrated as `fc7be200`. Revisioned output truth now
offers explicit Primary display and All displays choices and fails closed on
absent or ambiguous primary identity. The retained manager build completed and
the five affected Customize rows pass 5/5. Installed/live Settings adoption
and physical multi-output qualification remain separate.

File Manager authenticated network browsing candidate `28e5c160` was rejected
for superseded remote jobs and a contradictory authentication contract. Exact
same-author repair `45b08b30` received bounded same-reviewer ACCEPT and is
integrated as `32d7a8c2` plus `b9a6311f`. Ordinary SMB/SFTP authentication now
uses KIO's standard UI delegate while QindaQt remains credential-free, and a
replacement listing cancels the prior generation. The integrated-tree network
rows pass 2/2; docs 250, strict MkDocs, and diff checks pass. Remote regular-file
opening is now integrated through independently accepted lineage `2b37f9c1` →
`bc51cf1b` → `9e3fea96`, mapped on main to `f9b9d931` → `3e6dea68` →
`39c061b6`. It uses KIO's standard desktop handler/Open With facilities and a
QWidget-capable File Manager application composition. The integrated affected
selector passes 10/10; docs 251, strict MkDocs, and diff checks pass. Remote
Rename exact-parent descendant `28b109a0` received independent ACCEPT and is
integrated as `133d5f54`; its eight-row integrated File Manager/bootstrap
selector passes 8/8, docs 252, strict MkDocs, and diff checks pass. Remote New
Folder lineage `504dd87a` → `12e4ef49` also received same-reviewer ACCEPT after
the exact test-only split restored the source-shape hard limit, and is integrated
as `9f5cce93` → `8ddf96af`. The strict affected build and focused integrated-tree
selector pass 9/9, including the newly split
`qindaqt.file-manager-navigation-controller-network-mutation` row; docs validate
253 pages, strict MkDocs and diff checks pass. Remote Copy To lineage
`07becad3` → `b8a8cc02` received independent same-reviewer ACCEPT and is
integrated as `bf0ac7ed` → `70f2df8c`; one selected listed SMB/SFTP child can
be copied to a validated same-authority remote destination through KIO, while
multi-selection fails closed and the shared Cancel action reaches the active
copy. The strict affected build and exact integrated selector pass 11/11,
including the split network-mutation, browsing UI, and former-red copy-guard
rows. Remote Move To lineage `e88d2e35` → `ad8ca232` received bounded
same-reviewer ACCEPT and is integrated as `c858d724` → `a54476ac`; a
monotonic operation identity keeps Cancel/retry late results from aliasing the
replacement while listing freshness remains independently fenced. The exact
integrated Move/navigation selector passes 2/2; docs validate 255 pages, strict
MkDocs and diff checks pass. Remote write-in-place lineage `2ca8b9e4` →
`1d2a28f` received same-reviewer ACCEPT and is integrated as `71e8f787` →
`261b8d66`; regular remote files now resolve through the session KIOFuse
service to a local write-back path, while unavailable resolution preserves the
existing direct-KIO open fallback. The integrated exact KIOFuse row passes 1/1;
docs validate 256 pages, strict MkDocs and diff checks pass. Installed/live
credential validation remains a separate boundary.

Customize applet editing and configured-wallpaper preview are integrated as
the accepted stack `9594bb7f` → `dd405f81` → `cf939e69`. Exact repair
`b542ad2a` closes unsafe integer narrowing, malformed integer/enum schema
classification, and compact/wide keyboard-accessibility proof. The integrated
non-installed Customize selector passes 8/8; docs 250, strict MkDocs, and diff
checks pass. Truthful contained-window preview lineage `eee34543` → `0448e9eb`
→ `5a647721` is also independently accepted and integrated as `eefa25e8` →
`df8a2679` → `5fba7edb`; it reuses the compositor decoration resolver/painter
and consumes both required theme keys. The combined integrated non-installed
Customize selector passes 9/9; docs 251, strict MkDocs, shape and diff checks
pass. Exact independently accepted isolation candidate `94ee62e8` is integrated
as `65ef555b`; the exact Customize selector now passes 10/10, including the
staged installed route while an ambient host QindaQt module is hidden in a
private mount namespace. Live Settings adoption remains a separate boundary.

### Finish the bundled applications on stock Qt 6 (September 9)

**Completed September 10.** The product owner retired the custom token UI for
bundled applications; [ADR-0116](wiki/adr/0116-build-bundled-applications-on-stock-qt6.md)
scopes QST-1/`QindaQt.Controls` to system surfaces (shell, panels, Settings,
Welcome) and puts Calendar, File Manager, Terminal, and Text Editor on stock
Qt 6 themed through the Qt platform theme (ADR-0115). All four apps are
converted, their listed features landed, and every app's focused rows pass at
the integrated tree (Calendar 12/12, File Manager 31/31, Text Editor 27/27,
Terminal 24/24). Remaining limits and the next packaging step (re-pin the
desktop ebuild at or after `dc992d63` and rebuild through Portage) are in
[Handoff](HANDOFF.md). Per-app detail follows for the record.

Calendar progress (September 10): **the Calendar portion is done** — stock
Qt Quick Controls presentation, uid-stable in-place event editing with
recurrence/reminder edits, an event details pane with Edit/Delete, 12
registered `calendar`-labelled test rows (all green), the
[Calendar wiki page](wiki/apps/calendar.md), and the `Calendar` component in
`gui-apps/qindaqt-apps` with `kde-frameworks/kcalendarcore:6` declared. File
Manager, Text Editor, and Terminal portions remain pending.

File Manager progress (September 9): **presentation converted to stock Qt
Quick Controls** per ADR-0116 — the `ui/` files import only `QtQuick`,
`QtQuick.Controls`, and `QtQuick.Layouts` with palette, fonts, and control
metrics from the Qt platform theme (ADR-0115); the QST publish machinery and
`--check-theme` are removed, while `--theme`/`--theme-directory` stay accepted
as deprecated no-ops for external harnesses. The `FileManager` component drops
the importable QindaQt QML module metadata/sources and the per-app theme
catalog, retaining only the AppShell seam's backing shared libraries.

File Manager progress (September 10): **daily-use completion landed** —
clipboard cut/copy/paste (`Ctrl+X`/`Ctrl+C`/`Ctrl+V`, context menus, Edit
menu) with identity-checked own snapshots, copy-only foreign adoption, and
cut clearing after a committed paste; drag-and-drop of the selection within
the view, onto folder entries, and onto places/bookmarks (move by default,
Ctrl copies; the Trash place is excluded); an `Alt+Return` properties dialog
with a bounded, cancellable total-size walk; and a bounded recursive search
behind the filter bar's Subfolders toggle (2000 results / 24 levels / 100000
visited, no symlink descent, guest result listing). All 31
`qindaqt.file-manager*` test rows pass, including the new
`clipboard-controller`, `recursive-search`, and `entry-properties` unit rows
and the production-QML clipboard action stage. Per-volume Trash, mounts, and
network locations remain open (S4–S5).

Text Editor progress (September 10): **the Text Editor portion is done** —
presentation converted to stock Qt 6 Widgets per ADR-0116 (no token→palette
projection and no application QSS; palette, fonts, and icon theme come from
the Qt platform theme with Fusion, and `--theme`/`--theme-directory` remain
accepted as deprecated no-ops), native printing and print preview
(`Ctrl+P`/`Ctrl+Shift+P`, plain-text pages in the base font without syntax
colors, with a dialog-free PDF seam for tests), and crash-recovery autosave:
bounded per-document content journals (4 MiB each, 32 entries, atomic
owner-only writes beneath the same `openat`/`O_NOFOLLOW` state root as the
restore inventory) written on the first dirty edit and debounced at two
seconds, retired on every dirty-to-clean transition, with explicit
Restore/Discard consent when a journal exists and a startup sweep that adopts
untitled orphans. All 27 `qindaqt.editor*` rows pass, including the new
printing and recovery rows; the [Text Editor wiki
page](wiki/apps/text-editor.md) documents the contracts. Terminal's portion
remains pending.

Terminal progress (September 10): **presentation converted to stock Qt 6
Widgets per ADR-0116, session restore landed, and the OSC-8 investigation
concluded.** De-chrome: no QST token projection, application QSS, or per-app
theme catalog remains; palette, fonts, and icon theme come from the Qt
platform theme, `--theme`/`--theme-directory` are deprecated no-ops, and
status severity is conveyed by text and the accessible announcement, never
color. Terminal content keeps the ADR-0112 exception: the ANSI protocol
palette is derived from the live platform palette, the profile's
`system`/`light`/`dark` scheme (legacy `qinda-*` ids mapped at decode), the
accessibility contrast preference, and the platform FixedFont. Session restore
is opt-in via the renamed `services.terminalRestoreWindows` key (default
false): a clean exit appends the window's profile id + `/proc`-observed
working directory to an atomic, owner-only, 16-entry/64 KiB state file under
`$XDG_STATE_HOME/qindaqt/terminal`; the next plain launch consumes the
inventory on load (crash-safe) and replays admissible entries, dispatching the
rest as separate Terminal processes. Session content, scrollback, argv, and
environment are never persisted. OSC-8 hyperlinks are pinned **unsupported**:
qtermwidget 2.4.x discards attribute 8 in `Session::setUserTitle`, so no
hidden link target exists and detection sees printed text only (locked by the
`osc8SequencesExposeNoHiddenLinkTarget` real-adapter row). All 24
`qindaqt.terminal*` rows pass, including the new `terminal-restore-policy`
row; the [Terminal wiki page](wiki/apps/terminal.md) documents the contracts.

### Repair tray interaction and share appearance with ordinary Qt apps (September 8)

**Built, installed and verified through Portage r1.** The tray uses real
exported application menus and forwards primary, middle, context and scroll
input. An additive Qt platform theme propagates the existing palette, fonts and
icons to standard Qt consumers. Existing desktop styling, layout and useful
backend dependencies are preserved. See [Handoff](HANDOFF.md) for exact accepted
candidates, focused evidence and live-session qualification limits.

### Make File Manager comfortable for everyday browsing (September 8)

**Browsing slice integrated and installed through Portage r1.** Draggable scrollbars,
Ctrl+wheel and keyboard zoom, explicit Details/Icon views, keyboard paging and
type-to-select, mouse Back/Forward, and current-folder name filtering are
implemented with flat toolbar/sidebar surfaces. The independently reviewed
candidate `3117fedd4854849b7411942bd836f32bc7638de3` passes all 28 File Manager
tests and twelve private native layout captures across three observed scales.
See [Handoff](HANDOFF.md) for evidence and qualification limits.

The user's broader daily-driver requirement remains active. File clipboard
operations, drag-and-drop, properties and recursive search are delivered as of
September 10 (see the ADR-0116 entry above); per-volume Trash, mounts and
network locations still need delivery, so the full File Manager roadmap is not
complete.

### Make first-party applications visual and container-native (September 8)

**Installed and verified through Portage.** Editor uses ordinary
single-document windows and independent menus/consent; Terminal retains one shell
per window. File Manager defaults to an icon grid with bounded real thumbnails,
concise navigation and original artwork. Pearl/Smoked Plum materials, branded
SVGs and readable light/dark/high-contrast controls are shared across the apps.
The native build with 24 jobs build,121 focused tests and four observed-scale native app
capture rows pass. The installed payload, native app smoke, and broader desktop failures are recorded
in [Handoff](HANDOFF.md); this does not declare the full desktop roadmap complete.
The September 7 per-tab descriptions below are historical checkpoints superseded
by this ordinary-window behavior.

### Let containers manage Terminal tabs and splits (September 7)

**Integrated, installation pending:** one shell per Terminal window. Removed Terminal's
internal tab strip, tab navigation, and tab-specific actions. New Terminal
opens a separate window with the current working directory/profile behavior;
QindaQt containers provide grouping, tabs, and splits. Keep search, copy/paste,
font, zoom, and the verified interactive PTY/prompt behavior. Install the change
through the maintained Gentoo package after focused regression checks.
(Installation completed: the September 8 Portage r1 rebuild above superseded
the pending note.)

### Correct the interactive Terminal and Gentoo installation (September 7)

**Installed:** the silent-bell parser bug is fixed at `89ad375d`. A full-window
interactive Bash regression verifies the prompt, keyboard input and visible
output on Wayland. Portage now owns the three bundled apps and shared runtime
files as `gui-apps/qindaqt-apps-0.1.0_pre20260907`, with declared dependencies and
installed RUNPATHs. This corrects the insufficient earlier normal-shell and
raw-copy installation checks. See [Handoff](HANDOFF.md) for evidence.

### Finish the bundled applications (September 7)

The user requests primary-assistant implementation, with no delegated coding.
File Manager S2 is integrated and installed: 22/22 tests plus the installed
UI-action probe pass. Stable selection repairs supersede the rejected original
candidate. Text Editor now has line numbers, syntax highlighting, line navigation,
indentation, per-tab wrapping and zoom. Terminal preserves its font on theme
changes, supports per-tab zoom, and opens tabs in the active shell’s folder.
**Installed and verified:** all 66 File Manager/Editor/Terminal rows pass on
main at `44fff730`. The installed Editor and Terminal launch in native Wayland;
Terminal’s shell owns a working PTY. Editor also passes its installed startup
and memory limits. This closes the daily-use app update, not the later File
Manager mounts/SMB roadmap.
Kimi is separately implementing Calendar; these changes do not own that app.


### Complete the installed desktop experience (2026-09-06)

**Completed as the bounded usability checkpoint on September 7, 2026.**
The reviewed changes are installed, the shell and services are refreshed,
and the closing suite passed 661/661. This closes the reported-task checkpoint,
not the broader desktop roadmap or File Manager S2.

| Requirement | Acceptance evidence |
| --- | --- |
| Stable menus and usable hit areas | Native lower-edge File/status-icon clicks, retained popups and exactly-once actions; full labels in `5b76fbf122f043bbae405a34fd055ba1`; installed shell refreshed. |
| Sloom global menu | Reviewed `f459b0fd`; actual Help → About and absent duplicate local menu in `a20d3aed75694d879a0a1cfab499c033`; complete installed package hash-verified. |
| Services, displays and color | Six refreshed services return snapshots; physical ICC apply/readback/removal; physical scale preview/Keep/Cancel; user confirms Samsung Settings 125%, independently read back with no pending transaction. |
| Focused Settings and QindaPunk design | Inspected Appearance, Color, Power and popup captures; compact navigation geometry tests plus native `d7a0ca34b3234d3ea1de20b892756ef8`; human guides and reviewed theme assets integrated. |
| Grouping and grouped geometry | Normal and late-Shift native runs `7bf2271d708648ee99e1afd80493ef40` and `d90a2e7ddd8747a38dea9e06dc106bb9`; container-local arrows with independent standalone tiling. |
| One container task and appropriate switching | Task identity regressions and native forward/reverse TabBox `5f700906669c498ab4889da621667fc7`. |
| Chrome, active frames and group iconify | Native title toggles, inspected context menu and minimize/restore in `085a865f3f804842b342c06f088e0213`; scoped container checks pass although that run's unsupported nested scale check fails. |
| Dock work area | Hidden/revealed/hidden maximized geometry and exact restore in `0c4d7868b85b44469417c4d28da7398a`. |
| Note and automatic locking | Native note hide/reopen with corrected shortcut; host Meta+Shift+F1 persisted; actual Power switch/15-minute selection and restoration in `5b76fbf122f043bbae405a34fd055ba1`; host idle locking remains disabled. |
| Gabbee and approved input | Real sink-to-PTY standalone/group Unicode readbacks; 187/187 Gabbee tests; real-backend push-to-talk and command callbacks each exactly once in their native runs. |
| Fullscreen and representative games input | Native fullscreen focus/restoration `0aca8a74926c44f98def9b87b2a83328` and pointer lock/confinement/relative motion `d8f380054b0c44fe8b176692063e6e11`. |
| Deployment and maintenance | 1,077 QindaQt and 3,181 Sloom entries independently match installed files; refreshed shell/services/Settings; compositor plugin matches the already refreshed session; reviewed integration pushed to GitHub, documentation gates pass. |

Qualification limits remain explicit: native private captures supply visual
checks because fresh host screenshot capture was unavailable. KWin's nested
Wayland backend ignores requested scale; the physical Settings path is verified
by the user's confirmation and live 1.25 readback. Synthetic dictation checks
cover delivery and shortcut routing, not physical microphone transcription or
every game. The user's Samsung remains at 125%; the projector remains at 100%.


The physical-session report supersedes the earlier visual-polish deferral.
These are concurrent requirements; later reports add to this list rather than
replace earlier work:

- Restore usable Display, Audio, Power, Bluetooth, Network, and Clipboard
  service states, including cold startup and recovery. Display/Clipboard
  activation and Audio/Power/Network/Bluetooth recovery code are integrated;
  the repaired Bluetooth fixtures and the full 100-test service selection pass.
- Detect connected displays, including disabled projectors, and offer usable
  enable/layout controls in Settings. Include visual monitor positioning,
  per-monitor scaling, mixed-resolution layouts, and understandable Apply/Keep/
  Revert behavior; raw coordinates alone are not the main arrangement workflow.
  The physical DP-1 projector is enabled beside HDMI-A-1; inventory and
  arrangement presentation repairs are integrated through `86342441`.
  The reported scale rollback is repaired through `347eb03f`: physical Display1
  preview/Cancel and Keep cycles reached 125% and restored the original layout.
  The verified service is deployed through a stable user-level systemd override;
  the user subsequently confirmed the physical Settings 125% change, and
  live readback verifies 1.25 with no pending transaction.
- Make maximized containers follow the available work area when the dock hides
  or changes its reservation, preserving their normal restore size. Integrated
  `04954961` passes actual hidden/revealed/hidden and exact restored-member
  geometry in run `0c4d7868b85b44469417c4d28da7398a`.
- Finish existing Color profile application and explain actual hardware
  capabilities without protocol jargon or nonfunctional controls. ICC application
  is integrated through `deb48cd3`; 13 focused checks pass. Physical KScreen application/readback/removal of a standard sRGB ICC profile
  passed and restored the original state (`.cache/live-color-proof/result.json`).
  The actual Color unavailable-state presentation was inspected in the
  native Settings run; physical ICC application evidence remains separate.
- Make Settings and the wider desktop human-friendly: focused Appearance
  destinations, clear selection and apply behavior, usable customization,
  consistent controls, compact navigation, and real visual verification.
- Rewrite the main user guides in clear, practical language: explain what
  people can do and what happens next, use consistent window-container terms,
  and keep contributor implementation details in contributor references. Start
  with getting started, desktop/window management, Settings, and applications.
- Develop the QindaPunk-inspired theme with original, reference-informed art
  direction. Use image generation across the design process where useful;
  preserve explicit wallpaper/theme choices. Palettes, shared editable controls,
  and reviewed Controls baselines are integrated through `3de6ac9f`; final
  Settings consumer review and native desktop visual acceptance are recorded
  in the checkpoint table above.
- Eliminate global-menu flashing and make pointer and keyboard actions reliable.
  The refreshed session still has undersized or vertically displaced click
  targets on menu labels and status icons. Integrated `8179a0f9` removes
  invisible scrollbar interception and expands usable hit areas; independent
  and integrated checks pass 20/20. Native run
  `b9959bfb91df43e49b5a5d4568aafcb4` verifies a measured 93 ms lower-edge
  File click, a popup retained after release and one second, and exactly one
  New action. Separate captures verify lower-edge Clipboard and Bluetooth
  opening. The new shell is installed and was refreshed at 08:33 MDT on September 7.
  Native-menu fixes are integrated through `71f3b49b`. In isolated run
  `de9f130640494649993e7001d75810a7`, inspected screenshots show a correctly
  anchored File popup staying open after release and a one-second wait, with
  exactly one new tab per pointer/keyboard New action. The semantic observer
  was unavailable, so the automated gate remains false. The earlier Tabs sizing
  repair `a631a02c` was insufficient. Integrated `575e30d2` now keeps admitted
  labels complete; native run `5b76fbf122f043bbae405a34fd055ba1` shows full
  Tabs text, and all 10 affected integrated CTest rows pass. The refreshed
  installed QindaQt session started at 20:17 MDT; live action verification
  remains separate from that installation proof.
- Offer automatic screen-lock configuration in Settings and respect the user's
  choice to disable idle locking. Integrated through `94b302ea`: Power settings
  has an automatic-lock switch and duration selector, preserving custom values
  and unrelated locker preferences; independent focused tests pass 7/7. The
  host automatic idle-lock preference is off. The updated Settings UI is installed
  in the refreshed desktop. Private run `5b76fbf122f043bbae405a34fd055ba1`
  exercises the real switch and 15-minute selection, then restores disabled/5
  minutes; physical host interaction remains separate.
- Support Sloom Studio by default through its existing Electron/custom-KDE
  global-menu integration. Its standard dbusmenu twin is exported at
  `/org/signalloom/menus/active` by `org.signalloom.PanelMenu`; preserve that
  existing contract and qualify real menu actions. The reviewed selector is
  integrated at `d2be019f`; focused Sloom/editor checks pass 2/2. Real installed
  Sloom exports the expected service from its Electron main process; panel
  consumption and Help → About now pass in private native run
  `a20d3aed75694d879a0a1cfab499c033`. The separately reviewed Sloom
  candidate `f459b0fd` also removes the duplicate local menu; its packaged
  production files match the accepted source. Host installation is complete and all packaged files were independently verified.
- Diagnose the reported ChatGPT launch segmentation fault and repair any
  established desktop/runtime integration defect without resetting user data.
  Resolved launch regression: isolated X11 launch reproduced SIGSEGV; native
  Wayland remained running. The user launcher now selects Wayland in a Wayland
  session, with the original preserved and a normal-launch survival check.
- Maintain the project on the user’s GitHub with reviewed integration commits,
  working CI dependencies, isolated worker branches, and ignored build/session
  output. `origin/main` was pushed through `7d63ebca`; isolated candidates and
  rejected speculative fixes remain separate from the integration branch.
- Make Meta+Shift left-drag consistently combine windows into QindaQt
  containers without competing KWin custom/thirds tiling. Normal and late-Shift
  grouping pass private runs `7bf2271d708648ee99e1afd80493ef40` and
  `d90a2e7ddd8747a38dea9e06dc106bb9`, including actual member-frame convergence
  and container-local Meta+Arrow. Standalone Welcome still tiles independently.
  These compositor repairs are included in the verified runtime installed for
  the QindaQt session started at 20:17 MDT.
- Show each window container as one dock/task-list entry, suppress its member
  entries, and route activation/minimize/restoration through the container.
  Detaching restores a standalone task; verify transfers, member exit, and
  normalization against the existing task-list contract.
  September 8 source repair gives the group a stable chosen-color symbolic
  icon and invalidates dock facts on name/color edits. Independent review and
  21/21 focused task-list checks pass, including injected group/member changes
  and stale member-action refusal. The reported extra live member rows still
  require native reproduction; this does not close that runtime acceptance.
- Remove competing default corner/edge tiling and make Alt-Tab visually fit
  QindaQt window containers. Private run `5f700906669c498ab4889da621667fc7`
  passes native QindaQt TabBox forward/reverse selection and activation with
  one container representative. Normal and late-Shift grouping runs above
  verify container-local versus standalone tiling. The installed compositor plugin matches the tested session; native visual
  acceptance is recorded separately from host capture, which was unavailable.
- Add a keyboard toggle for grouped-member title chrome, keeping container
  ownership and a visible focus cue in both clean-tile and title-visible modes.
- Provide a dismissible desktop shortcut note with an obvious way to reopen it;
  its actions must match the completed window-management behavior. Integrated
  `8ce25f98` provides persisted dismissal. Integrated `29be28fd` changes the
  default to Meta+Shift+F1 to avoid KWin Desktop 1. Private run
  `b752e061dc2a402f9729ab08b9606fca` verifies real hide/reopen input and the
  corrected visible label. The verified build is installed and the host
  binding is persisted as Meta+Shift+F1.
- Add QindaQt-specific parent-frame controls for member-title visibility and
  a compact management menu using the existing arrange, detach, and ungroup
  actions, without obscuring normal window controls.
- Keep contained-member handlebars usable at narrow split widths: one shared
  layout must retain all miniature window controls, a centered grip, and a
  real button-free native detach region at the documented supported minimum.
  Integrated `ca32dd1a` provides the independently accepted 108-logical-pixel
  layout; its eight affected main-tree rows pass. Installed compositor adoption
  remains separate.
- Make the active container and active member unmistakable through stronger
  theme-consistent frame cues, including when member titles are hidden.
- Replace stock KWin chrome context menus with QindaQt group/member-aware
  controls, exposing the same completed actions as the parent frame.
- Add whole-group roll-up/shade or iconify behavior appropriate to the selected
  interface, with parent controls and reliable member/focus restoration.
  Run `a1bdb644aa3f4cdebd6a174f5ad7d7d9` records the actual context-menu
  minimize action and taskbar restoration of both members. Its overall result
  remains false because display scaling failed; this is scoped container evidence.
- Provide an easy user-approved production mouse/keyboard path for agents and
  Gabbee, also usable for realistic testing and debugging. Reuse the standard
  RemoteDesktop portal and its approval/session lifetime instead of exposing
  the development-only injector. Verify pointer, keys, and text delivery into
  an explicitly chosen test application.
- Qualify Gabbee dictation, its global shortcuts, and text insertion into
  ordinary applications and terminals, including correct grouped-window focus.
  Integrated `f23f6710` has two real sink-to-PTY runs, each 11/11: standalone
  and grouped terminals receive separate unique Unicode sentinels, independently
  matched against shell-written files. The actual Gabbee checkout passes 187/187
  tests. Native push-to-talk run `bd01eade1a1442d7ac9bc4147ac293d2` and
  command run `29894db03d7d49d2ad9766a346b3f181` each verify exactly one
  press/release callback through the real KDE backend. Physical microphone
  transcription and user-specific F23/F24 activation are not claimed.
- Qualify fullscreen video and games: fullscreen entry/exit and restoration,
  input focus, panel visibility, and pointer capture/confinement behavior.
  Controlled native fullscreen run `0aca8a74926c44f98def9b87b2a83328` passes
  competing-peer rejection, outside Alt-Tab, and exact grouped restoration while
  retaining outside focus. Pointer lock/confinement/relative-motion run
  `d8f380054b0c44fe8b176692063e6e11` also passes. Both clean up completely;
  these representative clients do not establish compatibility with every game.

Claude, GLM through Kimi, Kimi, and Codex workers contribute isolated candidates
and independent reviews. Product completion requires integrated evidence;
worker activity alone does not advance the milestone. See [Handoff](HANDOFF.md)
for the current installed and integrated boundaries.

### Explicit checkpoint stopping rule (2026-09-06)

The renewed September 6 instruction freezes scope to finishing work already
started. Investigate the reported connectivity loss, close the existing
implementation and acceptance gaps, and deploy the accepted result. The
independent Kimi worker retains file-manager ownership. No new feature queue
is authorized by this completion request.

The user explicitly requested a goal with a finite stopping point. Finish the
reported desktop-experience list above as one usable deployed checkpoint:
independently reviewed integration, focused checks, one closing broad suite,
and a bounded actual-desktop pass for Settings, menu actions, grouping/chrome,
shortcuts, and fullscreen. Verify Gabbee with synthetic insertion and document
hardware-dependent evidence precisely. Refresh the tested shell/services and
perform the compositor session restart when its accepted changes are ready.
Stop when those outcomes pass; do not expand the checkpoint into unrelated
features or open-ended aesthetic polishing. A task is not complete merely
because its worker handed off code or a screenshot looks improved.

### Consistent appearance and first-launch tutorial (2026-09-05)

Correct light/dark and contrast across shell, popups, Settings, and first-party
applications. Add a detailed, attractive, human-readable startup tutorial with
a persistent **Show at next launch** checkbox and a launcher entry for reopening.
Contrast, shared live appearance, themed window chrome, and the seven-chapter
tutorial are integrated. The full build, eleven focused appearance/tutorial
checks, and installed desktop startup pass. Actual first-launch, compact layout,
live light/dark switching, tiling/tab interaction, and the display matrix are
verified. Notification control contrast is repaired and visually rechecked.
Host installation and QindaQt (Wayland) session registration are now complete.
The next bounded outcome is the first physical login; nested acceptance does
not claim full hardware daily-driver qualification.
See [Handoff](HANDOFF.md) for exact evidence and the remaining visual follow-up.

### QindaQt visual identity (2026-09-05)

Create a complete native icon theme and a coordinated original wallpaper set.
Mineral Light uses soft geometry, jade, ink, porcelain, and apricot. The icon
theme and five wallpapers are integrated, including the QindaPunk cyborg
penguin and Compile Club. Appearance selection changes the actual desktop
without restarting; existing user preferences remain authoritative. Exact
review, asset validation, runtime checks, and real desktop screenshots are
recorded in [Handoff](HANDOFF.md).

### Dock refinement and menu placement (2026-09-05)

Refine the QindaQt and macOS-inspired docks with content-sized translucent
surfaces, larger real icons, running indicators, spacing, and outward task
menus. Hide first-party in-window menus while the global menu actually hosts
their actions, restoring local menus when that host becomes unavailable.
Dock, panel, menu placement, and launcher Pin/Unpin changes are integrated.
Focused regression repairs and the profile/display matrix pass. The private
desktop verifies outward menus, global/local menu placement, transparent-margin
click-through, and real Pin/Unpin changes to Quick Launch. Launcher rows now
fill their viewport with readable names and compact actions. Evidence and
remaining refinement are recorded in [Handoff](HANDOFF.md).

### Audit repair acceptance (2026-09-05)

Repair the ten user-selected audit groups: outward Launcher/Bluetooth/Power
popups and Escape; real customization pointer drops; applied-content Discard
baselines; saved startup layout and merged user catalogs; shell appearance and
accessibility preferences; rendered global-menu action generations; child
configuration/authentication environment; panel zone budgets and real rows;
single-instance applet creation; and all 31 unresolved stock preset instances.
The selected repairs are integrated. Final acceptance includes exact candidate
review, integrated regression tests, and private nested visual interaction.
The shared chrome now combines tabs and group controls in one 28-pixel row
(right-to-left tabs in Mac style); native members use responsive 14-pixel
handlebars with a 108-logical-pixel supported minimum.
Current evidence and remaining scope are recorded in [Handoff](HANDOFF.md).
This does not close the other audit findings or assert complete desktop-environment
parity. Memory optimization remains deferred behind usability.


### Shell and customization delivery queue

**User-stated acceptance (2026-09-04):** the deliverable is a full desktop environment that a person can use — styled panels, working applet
popups, window icons and application icons rather than text labels, a working terminal — verified by looking at a headless capture of the real
session, not only by the test suite. The production-shell runtime repair and the iconography outcome (QQ-004.16) are the active steps toward it.

Finish QQ-004 through the durable [Shell queue](../ops/team/queues/shell.md):
global menu; launcher, task list, tray, and remaining system applets; direct
WYSIWYG customization; and whole-shell output, DPI, theme, keyboard, and
accessibility qualification. Existing production panels and notification
qualification remain preserved integrated foundations.

### Platform services delivery queue

Finish QQ-005 through the durable [Platform queue](../ops/team/queues/platform.md):
remaining Display1 nested convergence and hardware work,
production Power/brightness upstream adapters,
Network credential/profile/radio mutation, persistence, external secret-agent
integration, and hardware qualification over the resident Network N1 boundary,
production BlueZ/UI over the Bluetooth B0 boundary, private clipboard history,
display color, font application,
host portal selection/toolkit reaction, and every non-Settings portal family.
The standard Settings appearance backend is now an executable integrated
foundation. Existing Audio1, Display1 foundations, and
resident Power PB-1 remain preserved integrated foundations; Network N1 now
owns the confined production NetworkManager transport and an installed public-
client-only Settings route, while Bluetooth B0 is an executable bounded
foundation without a production platform backend or UI.

### First-party experience delivery queue

Finish QQ-006 through the durable
[First-party queue](../ops/team/queues/first-party.md): complete Settings routes,
later File Manager and Terminal capabilities, application migrations, and
cross-app responsive, DPI, visual, keyboard, and accessibility qualification.
QST-1, Controls, AppShell, Text Editor, the read-only local File Manager S0,
the single-session Terminal S0, and live Notifications, Appearance, Display,
and Network Settings routes remain preserved integrated foundations.

### Interactive virtual desktop integration

The integrated QindaQt session must boot beneath an isolated parent Wayland
compositor, render the compositor, shell, resident platform services, and test
applications, accept synthetic input confined to its private nested seat, and
produce reviewable screenshots. Acceptance covers 1920x1080, 1920x1200 WUXGA,
and 2560x1440 with representative 100%, 125%, and 150% scale, light/dusk/dark
themes, and at least one multi-output arrangement. The workflow must prove that
it neither connects to nor moves the host desktop pointer.

The initial aggregate idle PSS ceiling is 1,024 MiB. A measured overage remains
a real defect, but optimization beyond that starting ceiling follows reliable
end-to-end boot, interaction, screenshot, teardown, and repeatability evidence.

## Completed outcomes

- 2026-09-05 — Added the separate [QindaQt handbook](wiki/handbook/index.md):
  17 categorized pages covering project philosophy, desktop behavior, applications,
  architecture, privacy, development, and complete snapshot catalogs of 7 features,
  34 steps, 174 evidence records, 48 settings, 10 profiles, 5 themes, 11 applet
  manifests, and 144 canonical wiki pages. Source snapshot `97286120`; documentation
  candidate `519ca7a6`, independently reviewed with no blocking findings.
  Strict MkDocs, repository links, catalog coverage, and all
  17 rendered pages' local destinations/anchors pass. This documentation outcome
  changes no product feature maturity or runtime qualification.

- 2026-09-05T02:40:44-06:00 — **Install readiness restored on exact main `3e658510`** (product commit of the polish merge). Integrated the desktop polish `511ac862` at `3e658510` (task icons proven in the nested capture, shell-owned/non-normal windows excluded from tasks, quiet empty chips, Do Not Disturb default); focused 326/326 in Debug and Release, static gates, broad safe Debug 634/634, nested boot/panel-visibility/interactive/CompositorShell1 rows 6/6, installed rows 14/14, session.installpaths 1/1, broad safe Release 634/634 with the /usr/local prefix confirmed. The manager inspected the headless interactive capture: icon chips, real application icons on task buttons, quiet global menu, styled notification center. The install/SDDM smoke requires the user's sudo.
- 2026-09-04T23:37:23-06:00 — **Exact main `6a2019aa` is verified and usable; install is allowed with three known visible polish defects** (task buttons show letter placeholders because the nested stage lacks desktop entries — the real prefix ships them; the shell's own popup is listed as a task; an empty chip renders as a white square) **that the open `desktop-polish` lane (Frances Arnold, OpenAI Codex) is fixing.** Integrated the icon-first panel applets `7eb5372d` at `6a2019aa` (Barbara McClintock ACCEPT `0/0/0/5` after one repair); focused 325/325 in Debug and Release, static gates, broad safe Debug 633/633, nested boot/panel-visibility/interactive/CompositorShell1 rows 6/6, installed rows 14/14, session.installpaths 1/1, broad safe Release 633/633 with the /usr/local prefix confirmed. Since the withdrawal: shell token publication (ADR-0071), iconography I1/I2 (ADR-0072), the atomic task-fact contract (ADR-0073), and the first-party menu export lifecycle are integrated; the manager inspected the headless interactive capture of this tree (icon chips, working task buttons, quiet global menu). The install/SDDM smoke requires the user's sudo.
- 2026-09-04T21:24:52-06:00 — Integrated the first-party global-menu export for Terminal and Text Editor with the fail-closed exporter lifecycle `bfe60099` at `42191636` (Nettie Stevens ACCEPT `0/0/0/0` after three Codex rejections closed successive lifecycle races); focused 190/190 in Debug and Release, static gates, broad safe Debug 630/630, serialized nested boot, panel-visibility and interactive rows 5/5 on the system KWin 6.6.6 roots. `Menu unavailable` no longer appears for first-party windows.
- 2026-09-04T20:37:02-06:00 — Integrated the compositor atomic task-fact contract `fa0e6d9c` at `92d3348b` (Rita Levi-Montalcini ACCEPT `0/0/0/1`; ADR-0073): the task list now lists and controls real windows instead of showing `Limited`; Release focused 202/202 and Debug broad safe 620/620 (which contains the focused rows), static gates, serialized nested boot and panel-visibility rows 4/4 on the system KWin 6.6.6 roots; the boot row now requires the task list ready with real windows.
- 2026-09-04T19:23:40-06:00 — Integrated the shell iconography module I1 `288574a8` at `1207bf39` (Carolyn Bertozzi ACCEPT `0/0/0/2` after one repair; ADR-0072); focused icons/shell-runtime/applet rows 14/14 in Debug and Release and the static gates pass; the broad suite runs with the icon-first applet batch. QQ-004.16 WIRED.
- 2026-09-04T18:42:24-06:00 — Integrated the production shell runtime repair `99de545a` at `cd760f4e` (Tu Youyou ACCEPT `0/0/0/4`): shell and preview publish the QST token facade before panel QML, the boot row validates a `tokens` fact, and the terminal PTY/render startup races are fixed; focused 198/198 rows in Debug and Release, static gates, broad safe Debug 615/615, serialized nested boot and panel-visibility rows 4/4 on the system KWin 6.6.6 roots. Still open before install readiness: the compositor task-fact contract (task list `Limited`), Terminal/Editor menu export (`Menu unavailable`), and the iconography pass; a headless interactive capture of this tree is being taken for visual review.
- 2026-09-04T15:32:08-06:00 — **Install readiness withdrawn.** A windowed run of the exact Release install tree on the host display (private buses, `qindaqt-wm --windowed`) shows an unusable session: the production shell never publishes the `QindaQt.Tokens` facade (only applications bootstrap it), so every QST-based hosted applet renders unstyled (~36k undefined-token warnings, white panels with bare labels); the task list shows `Limited` and the global menu `Menu unavailable` with an exporting terminal active; the terminal's content area stays blank although its bash children run. The green suite never asserted token readiness or live applet state in the production shell. Repair lane `shell-production-runtime-repair` (Ada Yonath, OpenAI Codex) is open from `dd415f48`; do not run the `/usr/local` install until its fix is integrated and a windowed run is visually verified.
- 2026-09-04T13:57:49-06:00 — Integrated the Color Settings route `85c8e8c` (assistant merge `0f2bf167`, landed `32b1ef71`), Task List T3 hosting `e78e407` (`fdd07126`, reconciliation `bdfef7da`), and Tray S3 hosting `a257d73` (assistant merge landed `4cafc37c`) after Maryna Viazovska's, Henrietta Leavitt's, and Jocelyn Bell Burnell's ACCEPT verdicts; on the system KWin 6.6.6 roots the merged tree `4cafc37c` passes 178/178 focused rows in Debug and Release, the static gates, the broad safe Debug suite 614/614, the serialized nested boot and panel-visibility rows 4/4, and the Release install boundary (installed rows 14/14, session.installpaths 1/1, broad safe Release 614/614, /usr/local prefix confirmed). QQ-006.05 widened (Color live at Ctrl+0); QQ-004.10 and QQ-004.11 now host the task list and tray in the production panels (ten built-ins rendered). Exact main `4cafc37c` is the install boundary.
- 2026-09-04T10:44:07-06:00 — Integrated Tray S2 `544d1c3` at merge `f3abd4ab` (reconciliations `5157a1e0`, `cbaab4e0`) after Rózsa Péter's recheck ACCEPT `0/0/0/0`, and Bluetooth pairing `e473bbf` at merge `4b3f07d9` after Kathrin Bringmann's recheck ACCEPT `0/0/0/0`; on the system KWin 6.6.6 the merged tree passes 105/105 focused Bluetooth/Settings/status-notifier/applet/shell-runtime rows in Debug and Release, the static gates, and the broad safe Debug suite 601/601. QQ-005.05 widened (Agent1 prompts, Pair/Remove/Trust, Settings/applet pairing UX); QQ-004.11 stays EXECUTABLE with the tray registered and its hosting lane open.
- 2026-09-03T13:55:54-06:00 — Qualified exact main `0998b1f4` for the real `/usr/local` install: Release builds cleanly with the host's system KWin 6.6.6, all 13 installed-label rows and `session.installpaths` pass, the broad safe Release suite passes 592/592, and strict documentation/source/JSON/Team Board gates are green. The remaining SDDM login smoke requires the user to run the documented sudo install and select “QindaQt (Wayland).”
- 2026-09-03T13:35:22-06:00 — Integrated Task List T2 `1e32f0a` at merge `431856a5` after Lauren Williams's terminal ACCEPT `0/0/0/0`; reconciliation `328f8b5e` corrected the merged dispatcher-count wording caught by the broad guard. On system KWin 6.6.6 the tree passes 33/33 focused rows in Debug and Release, strict static gates, every one of the 592 broad-safe Debug rows across the initial 591/592 sweep plus the corrected guard rerun, and all 8 serialized DesktopVirtual package/boot/loader/panel rows. QQ-004.10 now includes the registered compiled QST applet, but production hosting remains open; the named combined hosting lane was not opened because Tray S2 ended its only funded review at REJECT `0/1/0/0`.
- 2026-09-03T13:03:46-06:00 — Qualified the integrated KWin 6.6.6 panel-visibility repair `1d86b13` at merge `b5c8d87` after Dana Ulery's exact ACCEPT `0/0/0/1`: fresh manager verification on the host system KWin passes 125/125 focused rows in Debug and Release, static gates, broad safe Debug 586/586, and all 8 serialized DesktopVirtual package/boot/validator/loader/panel rows including `single-1080p` and `single-wuxga`, with no live KWin or Weston survivor. QQ-004.02 remains EXECUTABLE with its installed nested proof restored on the production compositor pin.
- 2026-09-03T12:47:31-06:00 — Integrated session actions `23d99f5` at merge `70763c7` (Session1 logout, lock/suspend/restart/shutdown client, Power applet and page sections, Meta+L, secret-agent autostart, ADR-0070); on the system KWin 6.6.6 the merged tree passes 61/61 focused rows in Debug and Release, the static gates, and the broad safe Debug suite 582/582; the nested boot row runs once the private seat frees. QQ-004.13 widened.
- 2026-09-03T12:30:19-06:00 — Integrated the Clipboard applet hosting `fef9222` at merge `82e256d` (reconciliation `dfe08e4` guards its QML rows behind the shell target) and the Network N3 visible-network join `beef29e` at merge `c269830`; on the system KWin 6.6.6 the merged tree passes 66/66 focused rows Debug/Release, broad safe Debug 579/579, static gates, and the nested boot row. QQ-004.15 and QQ-005.04 widened.
- 2026-09-03T11:21:44-06:00 — Switched the compositor pin to the host's system KWin 6.6.6 (`a5c1c20`, harness fixes for the sandbox library path and explicit `--kwin`, wayland-sessions entry) and integrated the first-party menu export `e37d906` (`a8c171c`, ADR-0068), the stage closure guard `91377ac` (`0a59236`), the Network secret agent `dbeab3f` (`287ba6d`, ADR-0069), and the Clipboard Settings route `6f4f728` (`22d9f23`, Ctrl+9). Against the system KWin: focused batch 118/118 Debug/Release, nested compositor rows 16/16, desktop boot, broad safe Debug 569/569, Release rows 88/88, static gates. Open: panel-visibility nested rows on 6.6.6.
- 2026-09-03T09:48:12-06:00 — Integrated tray S1 `68009bb` at merge `e3eacdd`; merged tree passes tray/shell-runtime/applet rows 16/16 Debug/Release, broad safe Debug 551/551, and static gates. QQ-004.11 EXECUTABLE.
- 2026-09-03T09:40:00-06:00 — Integrated Task list T1 `bf555ed` at merge `90fe400`; merged tree passes task-list/shell-runtime/applet rows 22/22 Debug/Release, broad safe Debug 547/547, and static gates. QQ-004.10 EXECUTABLE.
- 2026-09-03T09:33:11-06:00 — Integrated the Clipboard applet C1 `72a79fd` (assistant merge `35a548f`, landed `2abc448`), Font F1 `4f5452f` (assistant merge `8d4c880`, landed `045f1a1`), and the panel-visibility interaction repair `cae66fc` (`ff08ea2`) after the staging reconciliations `e51372a`/`197f104` and the source-shape split `fb2b280`; reconciled tree passes 153/153 focused rows Debug/Release, broad safe Debug 543/543, static gates, and the nested desktop boot and both panel-visibility rows serially. QQ-004.15 EXECUTABLE, QQ-005.08 widened, QQ-004.02 EXECUTABLE.
- 2026-09-03T07:15:39-06:00 — Integrated the Power Settings route `0392aee` at merge `a83f34e` (reconciliation `3afa972` links the static PowerBackend module into the Main.qml test hosts) and Display Color C1 `4c4f2c4` at merge `f6b14b2` (ADR renumbered 0066); merged tree passes Settings/power/display-color rows 89/89 Debug/Release, broad safe Debug 520/520, and static gates. QQ-006.05 widened (Power at Ctrl+8); QQ-005.07 widened.
- 2026-09-03T06:33:14-06:00 — Integrated Text Editor S2 `d68f8b1` at merge `28bcd37` (ADR renumbered 0065); merged tree passes editor/settings/app-shell/terminal/file-manager rows 97/97 Debug/Release, static gates, and broad safe Debug 494/495 (the one failing `desktop.virtual.interaction-probe-cli-unit` row passes on isolated re-run while a nested-row review runs concurrently). QQ-006.06 widened.
- 2026-09-03T06:07:45-06:00 — Integrated Terminal S2 `e030a42` at merge `9e3422e`; merged tree passes terminal/app-shell/editor rows 34/34 Debug/Release, broad safe Debug 489/489, and static gates. QQ-006.08 widened (search and links).
- 2026-09-03T05:37:29-06:00 — Integrated Global Menu G2 `24240e9` at merge `7de332f` and File Manager S1 `9ade95a` at merge `0b97954`, with two manager reconciliations (`a1bac21` launcher guard expects seven dispatcher entries; `4609beb` adds the omitted `QindaQt.Shell.GlobalMenu` test stub that had broken the launcher dispatcher and notification-center offscreen rows); the reconciled tree passes 87/87 focused rows Debug/Release, broad safe Debug 485/485, and static gates. QQ-004.06 and QQ-006.07 widened.
- 2026-09-03T04:58:12-06:00 — Integrated the Bluetooth Settings route `24129a2` at merge `111dedb` (delegated registry reconciliation, landed at `500a33e`); merged tree passes Settings and Bluetooth rows 64/64 in Debug and Release under host-bus isolation, broad safe Debug 472/472, and static gates. QQ-006.05 widened (Bluetooth route live at Ctrl+7).
- 2026-09-03T04:42:48-06:00 — Integrated the Controls visual gate host-independence candidate `b7b5208` at merge `5cf24a2` (owned paths only; the branch's stale synced files dropped); merged tree passes controls 34/34 Debug/Release, visual rows twice, broad safe Debug 465/465 now including the 25 visual rows, and static gates. QQ-006.02 stays QUALIFIED with pinned fixtures.
- 2026-09-03T04:32:48-06:00 — Integrated the Audio Settings route `d10abe2` at merge `f6d47db` (delegated registry reconciliation by an integration assistant, landed at `fac8d6a`); merged tree passes all Settings rows (audio 4, customize 7, center/package/navigation rows) in Debug and Release under host-bus isolation, broad safe Debug 435 rows with zero failures, and static gates. QQ-006.05 widened (Audio route live); Bluetooth Settings `24129a2` accepted 0/0/0/0 and its merge delegated next.
- `8505bdb` and `7ecdb36` — The compositor's authenticated `CompositorShell1` boundary now projects a revisioned
  active-window identity (credentials-derived client PID or XWayland client id, AppMenu window id, announced
  app-menu service/path) with an exported change signal validated by the public generation rule on both sides
  (ADR-0063), and the compiled launcher applet is hosted in the production shell panels through a composition
  with production seams and a closed install component. Margaret Rock (OpenAI Codex) rejected the identity
  candidate once at `0/2/1/0` and accepted the repair at `0/0/0/0`; Annie Cannon (Z.AI GLM) accepted the hosting
  at `0/0/0/2`. The fresh merged tree passes compositor 36/36 non-nested rows, the window-actions/identity and
  client rows, the nested KWin rows serially, launcher 17/17, and the integrity/runtime/closure/installed rows in
  Debug and Release, the broad safe Debug suite passes 430/430, and all static gates. QQ-004.07 advances WIRED → EXECUTABLE; the Global Menu G2
  composition is unblocked.

- `00f2db9` — Terminal S1 adds a bounded multi-session tab strip in which every session owns its PTY/child with
  process-group-complete teardown, validated profiles within the existing launch policy, Settings1
  persistence with presented asynchronous apply outcomes, AppShell action-catalog exposure, exact argv
  preservation, and keyboard/accessibility parity. Dina St Johnston (OpenAI Codex, a different worker)
  rejected the first candidate at `0/2/1/1` for a shutdown that reported clean while an HUP-immune descendant
  survived and for apply failures never presented, rejected the next at `0/0/1/0` for a vacuous dialog
  proof, and accepted the second repair at `0/0/0/0`. The fresh merged tree passes terminal 15/15 in Debug and
  Release under host-unset isolation, the broad safe Debug suite passes 427/427, and all static gates. QQ-006.08 stays EXECUTABLE with a wider
  stopping point; search, links, global-menu export, and the nested matrix remain.

- `26f366a` — Launcher L1 adds the production adapters around the pure L0 model: an injected-root desktop-entry
  scanner with canonical containment, non-regular-file refusal, capped reads, debounced generation-fenced
  refresh, and errno-aware degraded truth; Settings1 pinned/recent persistence with uncertainty convergence; a
  seam-based bounded execution adapter with entry-level policy inheritance and no shell interpolation; and a
  compiled, registered, fatal-warning-clean launcher applet with persistence status, keyboard traversal, and
  accessibility (ADR-0062). Kay McNulty (OpenAI Codex, a different worker) rejected three candidates,
  including a host-isolation P0, before accepting the third repair at `0/0/0/0`. The fresh merged tree passes
  launcher 15/15 and applet integrity rows in Debug and Release under host-unset isolation, the broad safe Debug suite passes 421/421, and all
  static gates. QQ-004.07 stays WIRED with a wider stopping point until the production dispatcher hosts the applet.

- `2500a3d` — The direct Customize Settings canvas composes the integrated customization-editor domain into an
  installed `qindaqt-settings --page customize` route: a scaled WYSIWYG canvas with a manifest-sourced applet
  palette and properties pane, pointer drag through the domain's preview bracket with exactly one undo step
  per gesture, complete keyboard parity with accessible identities, Settings1 profile selection, atomic
  user-profile persistence, and dirty-draft discard confirmation on route departure and window close across
  responsive host switches. Klara Dan von Neumann (Kimi K3) rejected the first candidate at `0/0/2/3`; Adele
  Goldstine (OpenAI Codex) rejected two descendants at `0/0/2/0` and `0/0/1/0` and accepted the third repair
  at `0/0/0/0`. The fresh merged tree passes customize 17/17 (route plus domain rows) and Settings Center 9/9 in Debug and Release,
  the broad safe Debug suite passes 412/412, and all static gates. This advances QQ-004.08 from WIRED to EXECUTABLE; live-shell binding, reveal
  affordances, and the nested matrix remain.

- `3690a05` — The compositor exposes an authenticated `CompositorShell1` window-action boundary (activate,
  minimize, unminimize, close, raise) admitted only for the D-Bus caller whose unix credentials match the
  bound panel-owning shell client, with authentication before any parsing, explicit entry bounds,
  constant-size unauthenticated replies, generation fencing, rate limits, Hybrid container policy routing,
  and an exact-owner asynchronous shell client (ADR-0061). Margaret Rock (OpenAI Codex, a different
  worker) rejected the first candidate at `0/1/1/0` for pre-authentication parsing and unbounded reflected
  replies and accepted the repair at `0/0/0/0`. The fresh merged tree passes compositor 35/35 non-nested
  rows and the four window-action rows including the nested live row in Debug and Release, the sixteen `compositor.kwin-` rows pass 16/16 serially,
  the broad safe Debug suite passes 406/406, and all static gates. This widens QQ-004.10 without changing its WIRED state; the shell-side
  facts producer and applet hosting remain.

- `6cef8b5` — Power PB-2 adds the production upstream adapters behind PB-1's collaborator seams: UPower with
  correct line-power/PowerSupply/battery semantics, logind actions re-authorized at dispatch time with
  generation-fenced exactly-once completion across restart, power-profiles, and an injected-root backlight
  adapter, all selected by the composition root in production with an explicit deterministic mode
  (ADR-0060). Ida Holz (OpenAI Codex, a different worker) rejected the first two candidates at `0/2/1/1`
  and `0/1/0/0` and accepted the second repair at `0/0/0/0`. The fresh merged tree passes the power selector
  26/26 in Debug and Release under an unreachable host system bus, the broad safe Debug suite passes 403/403, and all static gates. QQ-005.03
  stays EXECUTABLE with production adapters; physical hardware, suspend/resume, and the Settings page remain.

- `14f3e67` — The production Audio applet composes only the public AudioClient through a shell-private
  controller with separate read and control grants, audited manifest/registry/host/profile routing, compiled
  keyboard-accessible QML, and exact-owner replacement fences. Integration exposed that the shell's new
  Controls/Tokens link dependency was not staged by the Power, Bluetooth, or default install components;
  the accepted staging-closure descendant ships that closure in every shell-carrying component and adds a
  component-closure row. Reviews: `caaf7d9` accepted `0/0/0/0` on Codex, `b623b00` rejected `0/1/0/0`,
  `14f3e67` accepted `0/0/0/0` by Frances Bilas (OpenAI Codex). The fresh merged tree passes applet 22/22 and
  integrity/runtime/closure 7/7 in Debug and Release, the broad safe Debug suite passes 396/396, and all static gates. This advances
  QQ-004.12 from WIRED to EXECUTABLE; physical devices and nested panel interaction remain.

- `c33b490` — Portal P1 proves host frontend selection and toolkit reaction with the real `xdg-desktop-portal`
  1.20.4 on a private bus: the QindaQt Settings backend is selected only under `XDG_CURRENT_DESKTOP=qindaqt`,
  the frontend's values and `SettingChanged` follow the QindaQt projection, Qt's `xdgdesktopportal` platform
  theme reacts live, and every non-Settings family routes through an explicit fail-closed fallback table
  (ADR-0059). Gertrude Blanch (OpenAI Codex, a different worker) accepted it at P0/P1/P2/P3 `0/0/0/0` with
  9/9 in Debug and Release; the fresh merged tree repeats 9/9, the broad safe Debug suite passes 391/391, and all static gates. QQ-005.09
  stays EXECUTABLE with host selection and Qt reaction now proven; GTK/Flatpak reaction and the other
  portal families remain.

- `63e884c` — The Clipboard C1 service adds a bounded `ext-data-control-v1` capture adapter, the private-bus
  `org.qindaqt.Clipboard1` protocol and exact-owner client with bounded remembered-request eviction, and a
  resident host that captures only after an explicit user-override opt-in (the Settings1 schema default is
  now `false`), withdraws truth unless the authenticated lock state is Unlocked, and ships activation
  artifacts. Evelyn Berezin (Kimi K3-256k) rejected the first candidate at `0/1/1/3` for first-start capture
  without consent and permanent request-cache exhaustion; Ruth Lichterman (OpenAI Codex) accepted the
  repair at `0/0/0/0`. The fresh merged tree passes clipboard 14/14 and Settings-related 29/29 in Debug and
  Release, the broad safe Debug suite passes 389/389, and all static gates; the candidate's ADR is renumbered to 0058. This advances
  QQ-005.06 from WIRED to EXECUTABLE; applet composition, live nested capture, and persistence remain.

- `f44919a` — The production BlueZ adapter reaches `org.bluez` through an injected direct-QtDBus
  connection behind the accepted AdapterBackend port, driving only adapter power, the reference-counted
  discovery lease, and paired-device connect/disconnect while BlueZ keeps pairing and trust authority;
  owner loss retires truth, hostile properties are bounded, and the composition root defaults to production
  with an explicit deterministic mode. Betty Holberton's independent Kimi K3 exact review accepted it at
  P0/P1/P2/P3 `0/0/0/2` with 14/14 rows in Debug and Release under an unreachable host system bus. The fresh
  merged tree passes 15/15 Bluetooth rows including the whole-repository staged-install row in both profiles,
  the broad safe Debug suite 379/379, and all static gates; the candidate's ADR is renumbered to 0057 to
  follow the already integrated ADR-0056. QQ-005.05 stays EXECUTABLE with a production backend; physical
  radios, pairing UX, Settings UI, and hardware qualification remain.

- `882cc0c` — The production Bluetooth applet B1 composes only the public Bluetooth client
  through a shell-private controller with separate read and control grants, audited
  manifest/registry/host/profile routing, compiled keyboard-accessible QML, and exact-owner
  replacement fences. Its controller surface is now proven by a compiled QMetaObject contract
  with token-paste, public-slot, and enum negative controls instead of the former regex gate,
  while textual composition-chain and dependency-policy contracts keep their independent
  poisons. After a 2/2 split on the regex ancestor, the same reviewers Cecilia Payne (Kimi K2.7)
  and Chien-Shiung Wu (Kimi K3-256k) accepted the repair descendant at P0/P1/P2/P3 `0/0/0/0`.
  The fresh merged tree passes Bluetooth 8/8 and adjacent 6/6 in Debug and Release, direct
  boundary gates 7+6 and 5+4, the broad safe Debug suite 373/373 (nested-compositor and host-font visual rows excluded), and all static gates. This advances
  QQ-004.14 from ABSENT to EXECUTABLE; the B0 service still runs the deterministic unavailable
  backend, so BlueZ, pairing UX, nested interaction, and hardware remain later outcomes.

- `7c27ee5` — Global Menu G1 adds the production transports behind the G0 foundation: an exact-owner
  `com.canonical.AppMenu.Registrar` service on an injected bus keyed to caller unique names with owner-loss
  retirement, an asynchronous `com.canonical.dbusmenu` client whose decoder bounds depth, counts, and lengths and
  rejects hostile or stale layouts atomically, and a transport coordinator bound to the proof-bound G0 lineage.
  Elizabeth Feinler's independent Kimi K3 exact review accepted it at P0/P1/P2/P3 `0/0/0/1` after reproducing
  Debug and Release 16/16 and staging hostile second-owner, decoder, and stale-revision reproductions. The
  fresh merged tree repeats 16/16 in both profiles; docs, strict MkDocs, shape, diff, and Team Board gates pass.
  Shell runtime instantiation, applet wiring, submenu popups, and installed-session proof remain later work, so
  QQ-004.06 stays EXECUTABLE with a wider stopping point.

- `4d4b3dc` — The private S3 desktop executes the production compositor,
  shell, resident services, Settings, and Text Editor across WUXGA, 1440p at
  125%, 1080p at 150%, light/dusk/dark themes, and a dual-output arrangement.
  Exact shell-readiness joins prove the active GlobalAccel component/action,
  stable unique shell owner and PID, closed/hidden center before the sole
  private-seat Meta+N batch, open/visible center with an increased counter
  after it, and one mapped compositor surface on the selected output. Mina
  Shah's external Claude source/archive review accepted the immutable
  candidate at P0/P1/P2/P3 `0/0/0/2`; Lise Meitner's independent fresh
  static+dynamic review accepted it at `0/0/0/0` after an 882/882 build,
  focused 5/5, formerly failing 1080p@150% 2/2, and package-plus-matrix 5/5.
  Four fresh archives prove containment 12/12, bounded PSS, nontrivial
  captures, empty teardown, and exact dual `[WL-1, WL-0]` authority with
  interaction and capture on WL-1. Fresh merged-tree replay also builds
  882/882, passes focused 5/5, formerly failing 1080p@150% plus package 2/2,
  and an unretried package-plus-four-row matrix 5/5; its four captures are
  byte-authenticated and visually coherent, all PSS values remain below the
  1,024 MiB ceiling, and final process inspection is empty. This advances
  QQ-004.09 and QQ-006.09 to
  EXECUTABLE without claiming complete screen-reader/keyboard coverage,
  heterogeneous mixed scaling, physical devices, GPU/DRM, hotplug, or
  perceptual baseline qualification.

- `6f5d0ba9` — The installed Network Settings route composes only the public
  Network1 client into bounded, secret-free inventory and admitted saved-
  profile actions. Barbara Liskov's external Claude exact rereview accepted
  the repair at P0/P1/P2/P3 `0/0/0/3` after directly closing all four former
  P2 findings. Fresh manager Debug and Release each build 2,036/2,036 and pass
  mutation 5/5, affected 14/14, public package/policy 5/5, Network 25/25, and
  Settings 9/9. Credentials, secret-agent ownership, profile editing, radio
  mutation, persistence, session-runtime proof, and physical qualification
  remain separate outcomes, so QQ-006.05 remains WIRED.

- `9f59a77a` — The standard Settings v1 portal backend exports confirmed
  QindaQt Settings1/QST appearance through the standard desktop-portal
  endpoint, with exact owner/epoch withdrawal, bounded standard values,
  activation, hardened service packaging, and complete Settings-only source
  and staged metadata. Frances Allen's exact rereview accepted the repaired
  descendant at P0/P1/P2/P3 `0/0/0/0` after independently proving the former
  installed Background escape is closed. Debug and Release review and fresh
  manager gates each build 97/97 and pass the contained 7/7 selector; docs,
  strict MkDocs, shape, package, provenance, and residue gates pass. This
  advances QQ-005.09 from ABSENT to EXECUTABLE without claiming host frontend
  selection, toolkit reaction, or any non-Settings portal family.

- `89557a0a` — Notification popup and center output selection now consumes the
  exact-owner ordered public compositor-output authority and accepts it only
  when generation and complete output-ID sets match accepted shell visibility
  and Qt inventory. Missing, stale, malformed, replaced, or unmatched truth
  clears both roles instead of falling back to Qt's stale primary screen.
  Charles Babbage's independent review accepted the immutable repair with
  P0/P1/P2/P3 `0/0/0/1`; fresh manager-tree Debug and Release each build
  458/458 bounded actions and pass the complete 20/20 adjacent selector. The
  remaining P3 prose precision is corrected here. The real dual-output
  layer-surface transfer and broader whole-shell matrix remain S3 work, so
  QQ-004.09 stays WIRED.

- `9a7872ae` — Display D6 packages the authenticated resident composition of
  D2 service, D4 public writer, D5 durable journal, compositor peer, lock, and
  logind authorities. Typed observation disposition preserves live truth and
  active transactions across benign same-owner rejection while failed owner
  replacement still withdraws stale authority. Mary Jackson's exact rereview
  accepted the repaired descendant after both former P1 defects closed.
  Fresh manager Debug/Release targeted builds complete 197/197 and 228/228;
  both pass hostile service 19/19, focused D6 7/7, and adjacent
  D0-D6/session-lock 40/40. Nested convergence, mixed/physical
  outputs, resources, suspend/hotplug, and hardware qualification remain.

- `6c451420` — Display D7 admits immediate brightness only for a capable
  external output through Display1 and the bounded public QtWayland writer.
  The exact lineage was independently accepted after the ADR-0150 reference
  repair. Integrated verification built all seven affected targets, passed
  the six registered brightness rows, and passed the private two-output
  nested-KWin proof 20/20. Power Settings controls and physical brightness
  hardware qualification remain separate outcomes.

- `fa22af50` — GCC 15.3 strict Release portability repair for the
  customization-editor panel-step value. The accepted two-path change
  aggregate-initializes the exact panel/zone/null-anchor tuple and avoids the
  diagnosed nested-optional inactive-storage move without suppression or
  semantic drift. Grace Hopper's exact review found P0/P1/P2/P3 `0/0/0/0`,
  reproduced the parent failure at action 59/85, and passed strict Debug and
  Release 85/85 builds, the full selector 6/6, and the direct repaired row 3/3
  in each profile. QQ-004.08 remains WIRED pending its Settings canvas,
  live-shell binding, reveal presentation, rendered matrix, and installed
  session outcomes.

- `aebc4fd3` — Resident Network N1 ownership, public Qt transport, confined
  libnm NetworkManager adapter, activation/package lifecycle, exact upstream
  owner-generation retirement, queued delayed-reply dispatch, and conservative
  scan-lease truth. Katherine Johnson's independent rereview passed with
  P0/P1/P2/P3 `0/0/0/0`, strict Debug and Release 21/21 each, 40/40 repeated
  mutation-sensitive executions, and boundary/six-poison/installed lifecycle
  3/3. Fresh manager Debug and Release each build 111/111 focused actions and
  pass the complete 21/21 Network selector. UI, persistence, external
  secret-agent/credential interaction, physical radios, distribution policy,
  and hardware qualification remain later.

- `9e4b7a60` — Production Power applet composition over the public PB-1 client,
  with separate read/control grants, exact-owner and pending-operation fences,
  audited manifest/registry/host/profile routing, compiled keyboard-accessible
  QML, and installed relocation/source-poison proof. Ada Lovelace's exact
  descendant rereview passed with P0/P1/P2/P3 `0/0/0/0`; fresh manager-tree
  Debug and Release each build 327/327 focused actions and pass 14/14 combined
  applet/host/Power rows plus 11/11 direct manifest cases. Live upstream
  providers, successful host mutations, nested interaction, and physical
  hardware remain later outcomes.

- `2f429c11` via manager merge `7277771a` — First-class Display Settings route
  over the public D3 client/coordinator with bounded draft/topology validation,
  preview/confirm/revert, authoritative coordinate refresh, keyboard-accessible
  output selection and integer coordinate commits, and installed route/package
  composition. The exact docs-only descendant passed terminal independent
  rereview P0/P1/P2/P3 `0/0/0/0`; its fully exercised parent passed strict
  Debug/Release builds 328/328 each, focused 12/12 each, compiled page 10/10
  each, interaction probe 7/7, and four mutation controls. Fresh merged-tree
  verification repeats 328/328 and 12/12. Resident writer composition, nested
  convergence, physical displays, and live assistive technology remain later.

- `acd0168` — Display D5 adds a separate crash-safe filesystem journal adapter
  with an injected, ownership-validated state root; fixed bounded paths;
  canonical hostile-input decoding; mode-0600 exclusive temporary writes;
  file and directory durability barriers; atomic replacement; safe load and
  clear behavior; and typed post-commit durability uncertainty propagated
  through D4 into D1. An already-absent clear retries the directory barrier,
  and composed recovery stays cleanup-only `Stuck` with zero compositor apply
  requests until durable absence is proven. Independent exact rereview passed
  P0/P1/P2/P3 `0/0/0/0`, strict Debug and Release 12/12, direct lifecycle 4/4,
  adjacent D2/D3 10/10, package, docs, shape, lineage, provenance, and residue
  gates; manager replay built 130/130 focused actions and passed 12/12 plus
  adjacent client 5/5. D6 now supplies resident startup recovery/writer
  composition and authenticated lock/logind safety; nested convergence, mixed
  outputs, resource proof, and hardware qualification remain later outcomes.

- `a8a57a9` — Resident Power PB-1 service/client, exact-owner asynchronous
  transport, installed package, private activation/residency lifecycle, and
  fail-closed multi-domain publication are integrated. Independent exact
  rereview passed P0/P1/P2/P3 `0/0/0/0`, Debug and Release selectors 8/8,
  seven hostile mutation paths, and the collision-clear, battery-disappearance
  and malformed non-resurrection probes. Production UPower/logind/profile/
  brightness adapters, Settings/shell UI, persistence, policy, hardware and
  suspend/hotplug qualification remain later outcomes.

- `26bb7f5` — Private interactive desktop S2 boots the production compositor,
  shell, resident services, Settings, and Text Editor beneath an isolated
  Weston parent at 1920x1080; injects exact `Meta+N` through the private nested
  seat; observes a 440x640 active notification center; captures and validates
  its exact framebuffer region; accounts for all eight QindaQt production
  roles below the 1,024 MiB ceiling; and tears down with zero authenticated
  survivors. Independent exact review passed P0/P1/P2/P3 `0/0/0/0`, a fresh
  2,338-action build, 73/73 units, and both private boot/interaction rows.
  WUXGA, 1440p, fractional scales, theme variants, multi-output, broader
  accessibility, and physical-device proof remain the next matrix outcome.

- `d7691ac` — Display D4 adds a bounded public QtWayland KDE
  output-management writer with complete/surviving-value mapping, exact
  owner/lineage/request fencing, synchronous-callback deferral, restart and
  proxy-lifetime safety, pinned protocol inputs, and an installed poison-tested
  boundary. Independent review passed `0/0/0/0`; fresh integrated-tree Debug
  verification built all 23 executable Display targets and passed D0-D4
  26/26. Resident writer/journal composition, authenticated lock/logind policy,
  nested convergence, and hardware remain later.

- `c819db8` — Typed asynchronous Display1 client and reversible transaction
  coordinator with exact-owner activation, validated atomic snapshots,
  owner/epoch/revision and late-reply fencing, bounded operation completion,
  installed public/private package proof, and a real private-bus lifecycle.
  The current-manager replay passed exact Gemini review `0/0/0/0`; fresh
  strict Debug and Release manager builds each completed 81/81 targeted
  actions and passed the seven-row D2/D3 selector. The separately integrated
  D4 writer and D5 journal now supply the public mutation and durability
  boundaries, and the Display Settings route is integrated separately;
  resident composition, nested convergence, hardware, and resource
  qualification remain later outcomes.
- `0c9f4b0` — Native Settings Center S1 with a typed bounded route registry,
  stable per-route lifetime, responsive wide/compact navigation, guarded
  unavailable-route focus, keyboard and accessibility paths, sanitized
  installed packaging, and ADR-0048 route ownership. The repaired descendant
  passed exact independent review `0/0/0/0`; Debug/Release passed 9/9, the
  direct fatal-warning page test passed 6/6, the external navigation harness
  passed 5/5, package-isolation poison passed, and fresh manager-tree gates
  passed. Remaining platform pages, drag-from-configuration customization,
  cross-app visual matrices, and live assistive-technology proof remain later.
- `2ae29f3` — Display Color C0 pure model with strict bounded ICC header and
  catalog validation, deterministic capability-aware assignment, canonical
  lineage fingerprinting, and atomic revisioned snapshots. The exact GLM
  repair passed independent Gemini Pro review with `0/0/0/0`; all eight hostile
  reproductions are defeated, strict Debug/Release builds pass 6/6 registered
  rows and 46/46 direct cases, and fresh manager-tree gates pass. Live profile
  discovery/import, persistence, compositor application, Settings UI, nested
  HDR/WCG evidence, and physical hardware remain later slices.
- `ea4d986` — Network N0 bounded protocol, canonical identity/codec/redaction,
  pure lineage/lease/intent model, and injected exact-owner asynchronous client.
  Exact independent replay review passed `0/0/0/0`, Debug/Release 13/13,
  direct 118/118, all eight mutation controls, package poison, 49/49 leaf-byte
  equality, and seven additions-only shared registries. The combined manager
  tree passes 64/64 focused build actions, 13/13 rows, source shape, 99-page
  docs, and strict MkDocs. Resident service, NetworkManager/secret transport,
  persistence, UI, radio mutation, and hardware qualification remain N1+.
- `c08b32e` — Bluetooth B0 bounded protocol/model/client/resident service with
  exact unique-owner lineage, deterministic least-authority backend, bounded
  discovery leases, activation and owner-loss lifecycle, configured D-Bus and
  systemd packaging, and BlueZ-owned pairing/trust authority. Exact independent
  replay review passed `0/0/0/0`, 9/9 including staged install, 70/70 direct,
  package poison, and 54/54 blob identity. The manager tree passes all eight
  source/private-bus rows plus source shape, 96-page docs, strict MkDocs, and
  Team Board 17/17. Production BlueZ, physical adapters/rfkill, Agent1 UX,
  Bluetooth audio, suspend/hotplug, UI, and hardware proof remain later.
- `4f99a7f` — Native QindaQt Terminal S0 with an owned child PTY, nonblocking
  teletype bridge, bounded launch policy, deterministic child/PTY teardown,
  QindaQt theme projection, truthful selection/copy behavior, qtermwidget
  confined behind one adapter, desktop metadata, and relocatable installed
  packaging. Exact independent review passed with zero findings; the manager
  tree passes 63/63 build actions, 9/9 registered rows, 7/7 appearance and 4/4
  real-adapter cases, source shape, 93-page docs, and strict MkDocs. Multiple
  tabs/profiles, settings persistence, AppShell/global-menu migration, whole-
  application accessibility, and the nested screenshot matrix remain later.
- `d0e0809` — The native QindaQt Text Editor now consumes
  `QindaQt.AppShell 1.0` through a typed action catalog, fail-closed file
  selection request/result bridge, lifecycle/integration projection, and
  consumer-owned native picker adapter. Exact independent Debug/Release,
  hostile coordinator, component-only package/RPATH, source-policy, adjacent
  application, documentation, and manager-tree verification pass. This does
  not claim a real portal transport or global-menu exporter.
- `d71fac4` — First-party Appearance Settings S0 as an ordinary
  `qindaqt-settings --page appearance` route with validated theme, scheme,
  font, smoothing, wallpaper, and logical-scale intent; per-key Settings1
  draft/apply/conflict/no-replay truth; complete QST preview; compact
  keyboard/accessibility traversal; and sanitized installed-route packaging.
  Applying those preferences to the compositor, displays, fonts, wallpaper,
  and other applications remains with later platform and convergence slices.
- `3fd3842` — Native QindaQt File Manager S0 with bounded local-directory
  launch intent, asynchronous listing, navigation history, QST/Controls UI,
  keyboard/accessibility metadata, desktop packaging, and a relocatable
  component-only installed runtime. The slice is deliberately read-only;
  mutation, mounts, trash, search, previews, portals, recovery, nested visual
  matrices, and live assistive-technology qualification remain later work.
- `d08747d` — Contained virtual-desktop S0+S1 source boundary: authenticated
  bubblewrap sandbox and staging, exact production package contract, bounded
  simultaneous topology/readiness proof, application/output/input/dock
  identity checks, aggregate 1,024 MiB PSS accounting, authenticated teardown,
  and failure-safe evidence archival. The registered private 1080p boot row is
  not yet qualified and contributes no live-desktop or screenshot claim.
- `3078386` — PB-0 bounded Power1 values/codecs, deterministic aggregate-
  battery policy, result lineage, and pure brightness composition/math with
  fail-closed identity, mirror collapse, integer conversion, installed public
  headers, and focused tests. PB-1 now composes this foundation into the
  resident executable boundary recorded at `a8a57a9`.
- `5c914a6` — Narrow installed `QindaQt.AppShell 1.0` shared boundary with
  atomic action/menu values, lifecycle and injected integration state,
  fail-closed portal replies, close consent, focus reporting, truthful
  degraded/unavailable presentation, accessibility identity, and an installed
  consumer. Real portal adapters, application migrations, and nested/live-AT
  qualification remain later outcomes.
- `a5528f8` — Resident `org.qindaqt.Display1` service and exact-owner
  compositor inventory adapter with restart-unique process lineage, hostile
  A/B/A epoch-reuse rejection, private-D-Bus owner replacement, deadline
  re-arm, and complete observer/name/object teardown. Output mutation remains
  fail-closed pending durable journal/resident writer composition and UI; the
  typed client is integrated separately at `c819db8` and the bounded writer at
  `d7691ac`.
- `1b4e284` — Installed live notification interaction qualification: real
  `Meta+N` registration/remapping, keyboard/focus traversal, Settings1
  persistence/failure/replacement, Do Not Disturb and critical bypass, shell
  restart, authenticated private lock privacy, teardown, the complete
  1080p/WUXGA/1440p/125%/150% matrix, and ten repeated 1080p lifecycles.
- `1cd5dab` — Native QindaQt Text Editor S1 with one local UTF-8 document,
  optimistic conflict detection, atomic persistence, QST/Controls presentation,
  keyboard and accessibility metadata, installed packaging, and bounded
  large-document behavior.
- `fac2756` — Bounded `org.qindaqt.Audio1` protocol, asynchronous Qt client,
  resident service, confined WirePlumber worker, deterministic reset
  lifecycle, and isolated null-device runtime and package qualification.
- `05a8636` — QST-1 semantic design tokens, immutable palette/metric
  derivation, accessibility overrides, read-only QML exposure, and installed
  C++/QML consumer boundaries.
- `c498269` — Persistent notification quieting through generic Settings1,
  including the Notifications settings route, shell projection, restart and
  transport-loss behavior, and independent staged-service qualification.
- `11c1f4b` — Notification presentation is denied unless an authenticated
  compositor-bound lock monitor conclusively reports `Unlocked`; transport
  loss revokes visibility immediately.
- `c93c45e` — Session-scoped Do Not Disturb policy and presentation behavior.
- Hybrid interaction, Compositor MVP, and Foundation are complete as recorded
  in the implementation roadmap.

## Later outcomes

- Production Power and brightness adapters, policy, UI, persistence and
  hardware work from the accepted PB-0…PB-5 architecture; Bluetooth, network,
  clipboard, remaining display, color, font,
  portal, and policy platform services.
- The complete applet-based settings center and remaining first-party desktop
  experiences.
- Physical hardware, performance/memory, packaging, recovery, migration, and
  upgrade qualification.

### Audit repair priority clarification (2026-09-05)

The user explicitly prioritizes a working, intuitive desktop and coherent
appearance over additional security architecture. Audit repairs must not add
permission provisioning, sandbox infrastructure, or capability abstractions
solely for hardening. Simplify gates that unnecessarily disable ordinary desktop
controls; retain state correctness, persistence, recovery, and intentional
confirmation of session-ending actions. Update normative architecture where a
concrete simplification changes its contract. Show actual private desktop
screenshots in the conversation as visual verification proceeds.

The 1,024 MiB aggregate idle PSS target is explicitly deferred by the user.
Memory measurements remain useful evidence, but this audit repair effort does
not gate functional completion on that target or spend implementation time on
optimization. Working desktop behavior and usability come first.

### Compact container chrome follow-up

The user requests space-efficient window chrome: tabs inside the main title
bar, right-to-left placement in the macOS layout, and minimal tiled-member
title strips that preserve pointer controls, dragging, resizing and detaching.
This is a functional visual follow-up, not a memory optimization task.

### Reusable workspace checkpoint (2026-09-07, complete)

September 7 controls follow-up: reviewed Print delegation and the real private
installed-session capture/volume proof are integrated (`a5f1fdd8`, `f8f0b504`).
The integrated controls build, shortcut gate, three runner contracts, and strict
documentation build pass. The final `0.1.0_pre20260907-r1` package is installed
from source `8486e058`. The actual installed launcher/plugin passed two-session
Save/Reopen, exact layout and manual window assignment, and identity re-save.
Native CI run `34180153305` passes both mandatory boots and the complete native
build. Release tag: `v0.1.0-pre.20260907`. Installed idle-preference
verification passes: changing 10 → 11 → default 10 through Settings1 updates
PowerDevil profiles 600 → 660 → 600 seconds through the production binding.
The real KDE privilege prompt appeared
in installed session 39; the user corroborated it, and canceling the pending
request left the agent and desktop healthy.

- Preserve named layouts and application intent across logout; provide Save
  workspace and Reopen workspace with missing-app reporting and explicit window
  assignment when several windows belong to the same application.
- Give each container a name and optional user-chosen color. Carry that identity
  through its title bar, rolled-up title strip, and single dock item.
- Add Roll up / Unroll and Iconify / Restore to container title-bar controls and
  the QindaQt context menu. Roll-up retains a compact movable title strip;
  iconifying hides the whole group behind one dock item. Restoring either must
  preserve geometry, layout, active member, and member ownership.
- Verify media keys with feedback, Print Screen, privilege prompts, and
  configurable idle display-off behavior in the installed session.
- Compile and boot the pinned plugin in CI; document KWin upgrades and publish a
  tagged, Gentoo-installable desktop checkpoint.

The stopping point is the installed behavior above, including a named workspace
surviving logout and reopening. Foundation tests and unintegrated candidates do
not establish completion. Automatic grouping rules follow this checkpoint.

Workspace foundation evidence: `f3fd6dc9` integrates reviewed candidate
`1824b3cd`; 3/3 integrated Core/workspace tests pass. This is the portable
model, storage and assignment boundary only; the checkpoint above remains active.

Capture and desktop-entry launch evidence: `2b479c6b` integrates independently
accepted candidate `df5b5a91`; 4/4 integrated Core/workspace tests pass.
Atomic adoption is integrated at `6bdde945`, and native dialogs at `343600b2`.
The reviewed KWin runtime port candidate `e64e96b6` is integrated. Session
wiring is integrated at `541cddef`; installed Save/Reopen qualification remains open.

Session crash recovery is also open: the September 7 shell render-thread crash
ended the compositor session after the old one-restart budget was exhausted.
The reviewed paced-retry replacement (`cd951c65`) is integrated and its three
process/activation/refresh gates pass. Install and verify it in the desktop;
diagnose and verify the rendering mitigation separately.

Kimi's three original CI source-size fixes are integrated and independently
reviewed. The new Terminal `main()` size error is repaired through startup
helper extraction; the integrated source-size gate now passes with zero errors.

Release infrastructure candidate `8f676db7` is integrated: exact native-stack
checks, full Gentoo desktop package definition, native build/boot CI, and
release/upgrade guides. Candidate production build and nested boots passed;
remote CI and the final combined source pin, Portage installation, installed
acceptance and tag are still required.

The combined implementation is integrated at `541cddef`, including reviewed
container identity, genuine roll-up, raise-only handling of shaded strips,
workspace UI composition, desktop controls, and session-owned PowerDevil.
The production build and 16/16 combined control tests pass. Real nested native,
portal, and legacy idle-inhibition tests pass all three modes. Workspace
persistence and UI policy tests pass; actual two-session UI reopening and
installed everyday-control acceptance remain required.

The Gentoo plan accepts the existing tuned Power Profiles provider. The final
source pin and Manifest, the apps-only package ownership transition, remote
native CI, installation, and release tag remain open. No new installed desktop
or completed checkpoint is claimed by this integration.

### Dock hover behavior (user addition, 2026-09-07)

Add a configurable dock hover mode: window/container preview, temporary raise,
or off. A container's dock item represents its whole group. Temporary raise
must not move keyboard focus, and leaving the item must restore the previous
stacking unless the user explicitly activates the item. A preview must depict
the represented window/group, not merely repeat its title. Preserve normal
click activation and fullscreen behavior.

Queue implementation after the container identity/dock candidate integrates,
so hover handling and name/color projection do not collide. This remains open;
no preview or hover-raise runtime completion is claimed.

### Container aspect lock, roll-up naming, and workspace picker slots (user addition, 2026-09-15)

Three user outcomes landed on `main` this wave, each with its wiki pages and
ADR integrated in the same change:

- Container aspect-ratio lock (ADR-0162, integrated at `a991f6c6`): the group
  menu's Aspect Ratio submenu locks the content-area ratio (current frame or
  16:9/4:3/21:9/1:1); pointer and keyboard outer resizes keep it, minimum
  sizes win, maximize ignores it, and the lock is process-local placement
  state. A container reduced to a single window still unwraps, so the lock
  applies to grouped content only.
- Container naming (ADR-0163, integrated at `c36efb06`): every container has
  a user-visible name — the rename override or a stable generated
  `Container N` — and the rolled-up badge label is never anonymous. The
  unshaded shared row, the rename prefill, and dock/task titles keep their
  existing contracts.
- Workspace picker slots (ADR-0164 `53b3bc10`, ADR-0165 `03ba2c89`): the File
  Manager gains an Applications browser over one shared application catalog
  (`src/application_catalog`, launcher-L0 parsers; the execution-key grammar
  is now launcher-L0 public API), and `--choose-application` turns it into a
  workspace picker. A Reopen-dialog slot can reopen with a picker instead of
  its saved application; the chosen application is launched by the
  compositor and atomically replaces the picker via the new
  `ReplaceMemberWindow` topology command, preserving the leaf id and every
  ratio. The chooser route on `org.qindaqt.Compositor1` validates that the
  active window is a registered picker; pendings expire and a manually
  closed picker disarms.

Verification on the integrated tree: full build clean under the strict
warning set; core, hybrid, compositor (75), workspaces, file-manager (46),
launcher (19), application-catalog (4), and docs suites pass 166/166; the
file manager `--check-qml-root` probe loads warning-free in normal and
`--choose-application` modes. Still open for this wave: installed-session
acceptance of all three outcomes in the packaged desktop, the nested
two-session picker replacement scenario, and compositor-restart persistence
of aspect locks, generated names, and pending replacements (none of the
process-local state persists yet, by design of the current session model).
The pre-existing `compositor.kwin-plugin-dependency-contract` failure
reproduces on the clean tree and is unrelated.

## 2026-09-29 Plasma-free PF1 integration

- [x] Settings1 native per-source power preferences and bounded, one-time PowerDevil import (`151dce49`, preservation repair `c29a285c`). Second-resolution idle durations, disabled action and sleep modes are preserved.
- [ ] PF2 Power1 v2 policy runtime, lid/critical battery/profile/inhibitor authority.
- [ ] PF3–PF4 idle stages, native brightness feedback, native Settings route and PowerDevil retirement.

## 2026-09-29 native locking integration

- [x] PF5–PF6 native lock server/input/output/capture fence (`qindaqt-kwin cf6cce99`, consumer docs `9a943c41`); private native matrix 23/23, manager CTest 1/1 and production test-auth-OFF build passed.
- [x] PF7 compositor-owned private launch and protected Qt greeter/PAM source boundary (fork `dca1e5b3`, consumer `37ebb332`): native33 checks, manager native1/1 and integrated authentication4/4 pass. Installed trust binding and physical qualification remain below.
- [ ] PF8 Lock1, ScreenSaver compatibility, logind sleep ordering and native Settings routes.
- [ ] Installed trusted-greeter binding, physical DRM and real PipeWire consumer pipeline qualification.

## 2026-09-29 native application and voice window management

- [x] Optional versioned application SDK: same-connection source/new-window authority, atomic new tab or four-direction tile placement, and solo-source container creation (candidate `6db8864b`, ADR-0298).
- [x] Private installed SDK consumer and real 1080p/150% native fixtures, each with 77 request results and independent scene evidence.
- [x] Authenticated semantic compositor source endpoint20 capabilities (`e4ed1520`): current/named target admission, single-use expiry/owner/consent/lock fences, regional/inset geometry, restore, container appearance and tabs/splits; normal and actual 150% private native rows pass.
- [ ] Gabbee command-hotkey/parser consumer, atomic grouping and correlated installed-application launches. The owner's examples are not an exhaustive operation list. Dictation never dispatches window management.
- [ ] Shared interactive placement chooser and consolidated installed-session qualification.

### Native key-store PAM and display source checkpoint

Integrated candidate `f0d6edae17ea722a3d8604902cbe142e85f1ad69`: fixed SYSTEM owner/PIDFD token delivery and optional login/password-change handoff; native session display attachment pins an ordinary Wayland connection for prompts rather than guessing a socket. Manager integrated build22 targets and12/12 focused fatal-warning CTests pass, including actual private display-owner/FD/launcher and synthetic PAM failures. Production activation/install, real credential migration and physical native prompt qualification remain explicit gates; native Passwords & Keys PK4 follows.

### Shared ordinary compositor and idle source boundary

Integrated candidate `8c409f2cb506fc4e375ff6a5f2dc42027c891977` adds public ordinary compositor attachment and real Wayland idle modules. Manager targeted build and five fatal-warning focused CTests pass, including the first-owner advertisement repair and actual bus-daemon identity. Consumer rewiring and native policy composition remain separate gates; this does not claim installed locker authority.

### Native key-store shared consumer and voice source checkpoints

Candidate `070c0799` removes duplicate private attachment/idle implementations while retaining resident key-store policy. Manager targeted build, twenty fatal-warning keyring/public-module CTests and the separate keyring-check parser regression pass. Gabbee `31147a55` is integrated in its main hub as `eadb8995`; manager focused88 tests and20 subtests pass. Native command capability remains20 until grouping and app launch gates qualify. Full rendered key-store UI, portals, migration, and consolidated deployment remain open.

### Passwords & Keys presentation source integration

Candidate `297d6fbf` incorporates UI07 with current native privacy affordances. Manager integrated Settings build, five fatal-warning route/model/clipboard rows and the 22-witness route-construction row pass. Fully rendered native backend/prompt, installed prefix and physical clipboard qualification remain open. Final native disclosure authority also requires the ongoing authenticated policy/state receipt gates.
