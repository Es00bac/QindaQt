# Desktop harmony implementation

Owner requested all power/session audit repairs, integrated extensible screensavers,
BeOS-style and full-width decorations for every theme/variant, broad appearance
customization, additional themes/schemes/wallpapers and performance-safe polish.

Base: `4854504ba19e91ba6452a11511f42e5a9ce911db` (audit over main `24b89b00e`).
Implementation stays in `fix/desktop-harmony-20261017`; one current model/session,
no delegated workers. Preserve source in qinda hub branches at each milestone.

## Delivery slices

- [ ] Lock rejection recovery, protected sleep semantics/deadlines, typed sleep choices.
- [ ] Effective native policy ownership, lid/button/profile controls, idle execution,
      staged critical battery safety, finite recovery from repeated short sleep.
- [ ] Standard/portal inhibition, coordinated saver/lock/power lifetime, native
      presentation and a declarative screensaver catalog/authoring path.
- [ ] Independent tab/full-width decoration geometry for windows and containers
      across every theme and variant; usable previews/customization controls.
- [ ] User theme customization (palette, chrome, controls, dock, icon selections),
      additional authored themes/schemes/wallpapers, bounded motion/material costs.
- [ ] Owning unit/private-bus/nested rendering gates, docs, source hub integration,
      Portage packaging/install and installed readback. Physical disruptive
      transitions are separately coordinated, never silently triggered mid-work.

## Acceptance

Every audited finding has a repair or a specific remaining root-cause boundary;
no source-only work is reported installed. Screensaver additions have one
validated declarative manifest and documented scene/preview capabilities.
Theme/variant/decoration combinations round-trip and render without clipping;
reduced motion and blur/opacity controls retain bounded, event-driven behavior.
No service polls process/filesystem inventories on the compositor thread.

Owner steering: sleep/hibernate selection follows the power source and must be easy to toggle on/off. Do not hard-code immediate battery hibernation as an unchangeable policy.

Additional owner scope: two new screensavers. Neon Confluence is an original layered cyberpunk anime city with several atmospheric scenes, convincing original adult characters, and REQUIRED real system/monitor telemetry. It must not use decorative fabricated readings or a telemetry-off default. Music is optional. Also deliver a complete unique cyberpunk theme/layout including the real global menu, window/container decoration choices, controls, palette, icons and wallpaper; preserve ordinary usability.

Animation acceptance clarification: owner explicitly rejects static paintings with camera/rain effects as the final anime saver. Convincing character/environment animation and smooth playback at normal viewing speed are required; image-generator paintings are backgrounds/reference only. Owner requires locally authored native animation, not video generation or a video player. Build the drawing, posing, timing and direction tools needed for it. Do not mark the anime slice complete on the current illustrated prototype. Independent telemetry/theme/power work continues.

2026-10-18 source checkpoint: container-wm 1fef650f8 and QindaThemes f03e75b are pushed to qinda. New common host renders with real telemetry; fractional Wayland scaling correction newly consumes exact-connector Display1 physical mode (laptop verified 1920x1080@60 scale1.25 versus Qt3072x1728 render buffer/DPR2). Mode/freshness/runtime tests in progress. Decoration shapes, manifest, exact-readback writer, Wayland Num Lock, greeter UI and consumer registration pass. Critical/lid full behavioral run passed actual behavior, then the seven old zero-scope expectations were corrected for the now-real complete consumer registration and those rows rechecked: 5/5 critical rows, 7/7 lid rows, registration CTest passes. Critical warning now starts at Critical, Action remains UPower emergency owner; lid preparation retains its FD and pending request. All 13 theme/decoration/QST checks pass. Full shell preview cold build pulled 1248 objects; stopped that optional build and continued focused targets. Release/nested/full-shell build remains pending, use qinda in an isolated checkout if needed.

Still required: native power UI replacing dormant PowerDevil adapters; safe preservation of system lid defaults through native cutover with easy per-source toggle, physical short-wake diagnosis/resilience, preferred sleep mode consumer and all four public actions, correct external lock delay budget/resume label, effective display-off status, meaningful theme customization UI/hot reload, full cyberpunk layout/theme/wallpaper/login integration, actual locally authored directed anime animation, performance/nested checks and Portage deployment/readback. No sleep/session transition, root installation or model delegation has occurred. Do not enable the whole native-exclusive package blindly over stale imported lid=none. Existing system logind behavior must be preserved until an explicit working native choice is confirmed; consider a follow-system default or verified one-time migration. Source plans/design alternatives are not implemented behavior.

- Candidate follow-up (04:36 UTC): preferred Sleep/all four named modes and typed batch are covered by passing focused CTests; native Settings rule editor, safe explicit source ownership switches and finite external deadline are now coded with new gates pending. Initial QML build must be repeated after these additions. Power button is still system managed, wake root cause is unresolved, and anime still lacks authored character motion. No cutover, physical resume, finished anime or complete customization claim.

- 05:12 UTC evidence: the combined native rule/deadline/saver gate/theming build passes;15 focused CTests pass, plus the separately named idle-stage gate. Full source-profile/critical/lid subprocess suites are green. Shared buffer correction adds a passing saver-runtime case for actual window1280x720 at effectiveDPR1.25 ->1600x900; QScreenDPR2 is not a buffer. Workbench atomic save/negative paths and actual editor QML, missing-root discovery, malformed-generation retention and same-id app repaint pass. Docs586 and strict MkDocs18.26s pass before final dependency/quality-gate docs additions.
- Tidal now has a real lit3D scene, inspected in a real Wayland/Vulkan window and with private new-schema motion. A new optional-key request against old installed Settings1 safely pauses animation; package/schema coherence is an activation gate. NewQtQuick3D dependency must reach the overlay. Neon painting study is now excluded from ordinary install by a default-off developer switch; The earlier request for an external video workspace was a mistaken implementation direction; owner explicitly requires local native animation and authoring tools. MainSettings/shell integration compile, SDDMNeon, power-button/fallback projection, short-wake diagnosis/guard, packaging, integrated nested tests and physical sleep remain open.

- 05:39 UTC owner correction: animate directly with local tools. No external video workflow or video player. Author a native shot/pose workbench, reusable cel/rig/IK animation, directed city scenes, convincing contacts and expressions; retain required truthful telemetry. Work continues in this session with no model delegation.

2026-10-18T07:19:33Z native authoring checkpoint: source build and3 focused CTests pass (bounded score, painted contact/QML, shared runtime). Offline12-frame export passes. Private virtual compositor and real RADV RENOIR/Vulkan run:1020 intervals after750ms warmup;mean16.678ms,p95 17.241ms,max18.465ms,no intervals over33.5ms. No capture/compilation in that run. Earlier simultaneous-load run had6 intervals over50ms and is not acceptance evidence. First painted6s shot is a study, not the finished anime or loop; all16cuts/118s remains direction. Docs590 and strict MkDocs17.94s pass. No installation, physical sleep qualification or worker delegation. Remaining overall work still includes art/scene/variation completion, full integration/nested/package gates and deployment, SDDMNeon, system-button projection/configuration and short-wake diagnosis/resilience; manual power-saver and system-managed lid defaults remain preserved.

- 2026-10-18T09:01:43Z — Learned-production checkpoint: six-cut20s market/bridge native study; passive registered drawing levels, offline pose-guide/pin tools, held walk drawings, steam, depth rain, staged train/road traffic and actual required telemetry. Rejected repeated-pose and extra-arm regions; corrected close shoulder seam, train track and bounded camera framing. Root asset readiness now makes review export wait or fail; malformed QML/score and interrupted/delayed readiness regressions pass. Latest4 CTests pass9.76s (480 exposures, fixed contacts, source options, three aspect ratios, export failures). Docs591 and strict16.89s pass. Final uncaptured private Vulkan run after coat correction:2636 intervals,p95 17.324ms,max19.655ms,zero intervals>33.5ms. Qt window swaps, not physical scanout. Remote exact-commit build next; no install, final anime acceptance, physical sleep or delegation.

This checkpoint fulfills the local authoring-process slice, not the whole desktop/artwork outcome. Remaining anime gates include stronger normal-speed acting/cloth/stride review, denser/individual crowds, the rooftop/terminal/train settings, more poses/variations, live cold-entry completeness and finished-loop/artistic acceptance. Optional music is unimplemented. All earlier power/login/theme/package/deployment and physical-resume caveats remain; manual power-saver and system lid ownership remain preserved.

2026-10-18T09:07:04Z: Exact18f609463 remote full desktop consumer build exits0,4/4 focused CTests pass7.58s. Candidate remains source-only/default-off for Neon. Durable verification receipt: `ops/team/messages/20261018T090704Z-desktop-harmony-codex-native-anime-process.md`. No overall product/milestone completion or installation claim.

## Owner rejection — 2026-10-18T15:15:06Z

The six-cut/two-setting study is rejected after actual normal-speed viewing.
At least TWENTY genuinely distinct scenes are now the minimum, not twenty
crops or cuts of the same two settings. Replace the horse-like gait rather
than defending its contact tests. The corner telemetry housing is a widget,
not scene integration: actual system AND display readings must inhabit
authored physical equipment within scene coordinates/camera. The market
is the strongest existing scene but remains weak; designs must be darker
and unmistakably cyberpunk, with convincing original cyborg characters.
The earlier five-setting/16-cut scope is superseded. No finished-animation
or installation claim is authorized by the existing technical evidence.

### 2026-10-18T18:03:41Z — twenty-place WIP review checkpoint

- Owner requested exactly Astra Max and Opus 5.5 Max critiques; this authorizes
  those two read-only reviews and no broader fanout. Review both rejected study
  commit `18f609463a115cfa8ebc83db5020dc450922c440` and the frozen current candidate.
- Current source: twenty distinct dark cyberpunk layouts, 34 cuts / 288 seconds,
  registered drawing performances and layered painted props, required real
  system/display snapshots projected onto physical equipment. Most figures are
  still held; this is not twenty completed performances or artistic acceptance.
- Verification: Studio/scene build exit0; five focused CTests pass in12.14s;
  index check exit0; docs link checker593 pages exit0; strict MkDocs exit0
  (17.63s). Native Vulkan16-frame latest cook/bridge/radio/driver export exit0,
  with no compile or capture-based pacing claim. Earlier40-frame native gallery
  covers all20 layouts but predates the final selected prop/driver drawings.
- Remaining: independent artistic/source critique; uncaptured current-candidate
  pacing; full affected consumer rebuild; ordinary installation and real
  session/power cutover; richer drawn acting and final artistic acceptance.

### 2026-10-18T18:34:43Z — response to the two requested critiques

The owner requested exactly Astra Max and Opus5.5Max opinions. Both independently
inspected the rejected study, the frozen candidate8f71b4c215f7e799132b1e9cdb5bdac4fa879457,
actual native image sequences, acting atlases and source. Their complete reports
are under `ops/team/messages/20261018T180500Z-desktop-harmony-{astra,opus}-screensaver-critique.md`.
Neither observed the full sequence at ordinary speed. These are critiques, not
artistic acceptance or approvals for main integration/installation. No feature
completion credit follows from them.

Confirmed production gap: four places contain drawn performances (29 consumed
drawings); sixteen still rely on held figures and environmental effects. Every
camera track in the current edit holds its values. Instruments are physically
projected, but their shared dashboard is often tiny and poorly suited to the
setting. Source also confirms catalogue-parity/+1 prefetch instead of editorial
successor, continuous hidden-next rendering and a default smooth60fps battery
choice. Astra identifies visible rigid-structure UV distortion and the laundry
close-up starting after the cat's action. Opus identifies registration/style
drift and possible face-region seams; their severity needs 1:1 and 1× review.

The proof recommendations differ: Astra suggests completing the radio action;
Opus suggests a new kitchen sequence and substantially more rig/multiplane tools.
Use the kitchen as the next user-facing proof because the owner preferred the
bowl setting and requested the street-vendor interaction. Preserve the radio
action as a registration/release study. The proof must be a completed performance,
not another attractive still or a tool demo.

Next bounded outcomes, still OPEN:

1. P0 correctness: regress reordered/revisited cuts and odd-count wrap; keep
   loaded slots by asset identity and prefetch the score's actual successor.
   Define bounded failed-cut retention/fallback. Measure and reduce hidden-next
   animation/render work without restoring first-cut upload stalls. Respect
   explicit quality choices and battery/profile policy with easy controls.
2. P0 artwork: remove rigid-world distortion; author clean motion/material
   masks and coherent one-way vehicle geography. Retiming the laundry close is
   an immediate editorial repair. Validate all prop/foreground metadata.
3. P0 proof: model sheets, rough key/breakdown/contact drawings and exposure
   timing for the kitchen cook/customer action. Author genuinely different
   layouts for wide/reverse/hand insert/return, sized for their framing. Review
   the rough performance at normal speed before cleanup. Include eye lead,
   support/weight, reactions and a drawn release/settle. No reversed reach or
   perpetual hinge/sine substitutes for the action.
4. P0 instruments: scene-specific readable CRT/gauges/status carriers using
   required actual system/display snapshots, honest units/devices and explicit
   unknown/stale age. Keep all required readings available. A proposed rotation
   of secondary readings is not permission to drop required telemetry. Judge
   text at intended output size through every cut; avoid letting one screen
   constrain all camera attention.
5. P1 authoring: small focused Studio exposure-sheet, distinct-drawing/hold,
   loop-range, registration/pin, mask and instrument-plane tools. Add only the
   rigging/depth support needed by the proof; drawn corrective poses still own
   changing anatomy and contact. Do not turn rigging, moving-camera quotas,
   drawing counts or passing tests into substitutes for visual judgment.
6. Gate the finished proof on ordinary-speed visual review and separate native
   pacing/power/texture residency measurements. Only then scale the proven
   process to twenty purposeful animated settings with variations. The package
   remains default-off; deployed ABI/power/lock/greeter cutover stays a separate
   acceptance gate. Optional music remains deferred.

The reports' proposed numeric typography/performance thresholds are review
suggestions, not new owner-approved acceptance definitions. Opus's uncited TV
drawing-count and production-effort estimates are not established facts or
quality gates. The owner judges the visual result.


### October18 presentation/residency checkpoint

Reproduced a held-cel clock stall in the real SaverSurface without an animated
time label or sensor to conceal it. The new presentation test fails before the
fix; afterwards it and the existing runtime test pass, including hidden-surface
quiescence. ADR0409 defines the visible presentation request, exact-key two-slot
residency, actual directed successor and optional separate layout. Rigid whole
plates no longer receive body/water deformation. The six focused animation and
runtime CTests pass6/6 in14.48s; asset-index validation,594-document link check and
strict MkDocs build18.86s pass. This is a source correctness checkpoint, not
animation acceptance, main integration or installation.


### October18 drawing workbench and kitchen composition checkpoint

The noninstalled Studio now edits exposures, per-cel pins/uniform scale, actor
placement/foreground depth and physical glass corners against the live native
preview. It validates a staged catalogue before per-file atomic writes, fences
external edits and keeps failed drafts. ADR0410 records the authoring-only fixed
validator subprocess and interrupted multi-file save limitation. A delayed
red/green fixture reproduced old-picture export; the repaired capture and native
exact kitchen boundaries now record and show the requested assets.

The22s kitchen is four cuts over three separately drawn views; its return
shares the master layout with a separate bounded drawing set. Prep/customer/
contact/settle contain10/9/5/9 drawing entries. The package still has twenty
places and a35-cut/294s edit; most other figures remain held. All8 focused
CTests pass20.62s, index validation and596-document links pass, and strict
documentation builds in19.54s. Native Vulkan frame exports and the drawing-panel
render succeed. This is an intermediate source/art checkpoint, not a completed
animation milestone or deployment. Close-shot sharpness, shape stability,
counter staging, remaining breakdowns and required readable scene-specific
instruments still need work.


### October18 scene instruments, cadence and clean review checkpoint

Six scene-specific displays now share required real system/display readings,
explicit unknown/stale state and host-owned sample age. Narrow boards use a
compact strip; source fixtures cover every design, unknown needles and age
projection/fallback. Automatic cadence reads only current-owner Power1 truth
(or fresh battery fallback), keeps manual choices and never retimes acting or
resets sampling. Teardown disconnects reconciliation before retiring models.
ADR0411 records these boundaries.

Studio has clean full-screen preview with telemetry on and inspection overlays
off. Play waits for artwork, held drawings have an explicit presentation
request and never-ready timed play fails. Report collection is opt-in, begins
at ready playback, stops on pause and is bounded. ADR0412 records its scope.
The ten-test gate passes27.62s and the subsequent fullscreen/readiness gate
passes12.78s;598-document links, strict docs18.76s and observed native Vulkan
1920x1080 swapchain pass. Uncaptured whole-edit pacing is the next gate.
The four additional full-resolution drawing candidates are preserved but not
exposed; character consistency/acting and broad artistic acceptance stay open.

### October19 registered performance checkpoint and candid owner report

Frozen384516854 completed native1920x1080 Vulkan whole-edit coverage in six
overlapping runs:21104 frame-swap intervals, three over50ms, max69.736ms and
peak process PSS167.884MiB. Two focused repeats had none over50ms. This is not
hitch-free/physical-scanout or artistic acceptance; portable receipts are in
`docs/art/neon-confluence/native-pacing-20261018.json`. Exact qinda consumers
built93 edges with exit0; ten saver checks21.02s and greeter UI0.56s passed.

The new WIP handover separates bowl/arms, uses registered score-owned motion
and drawn grip/release, and corrects native-inspected food contact/withdrawal.
The response uses curated full-resolution cels and cuts on action; unstable
candidate poses remain unexposed. Local tools now bind motion, create named
tracks with explicit clocks, measure registration, and inspect all channels at
one frozen drawing time. ADR0413 records their boundaries. The new49-PNG ledger
is source material, not49 accepted animation drawings or feature completion.

After the owner's many-hours progress question, reported that the code is
functional but the animation is far behind the requested bar and no daily-use
release is installed. Stopped new image generation to preserve a working
checkpoint and prepare a native preview. Twenty locations are not twenty
finished animated scenes. Blank exposures, the eye-layer workflow, convincing
ordinary-speed acting and the broader installed power/theme release remain OPEN.
