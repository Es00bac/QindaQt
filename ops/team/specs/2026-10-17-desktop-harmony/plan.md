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

Animation acceptance clarification: owner explicitly rejects static paintings with camera/rain effects as the final anime saver. Convincing character/environment animation and smooth playback at normal viewing speed are required; image-generator paintings are backgrounds/reference only. Connected video-generation capability is absent; Runway discovered and suggested, connection/credit costs not yet known. Do not mark the anime slice complete on the current illustrated prototype. Independent telemetry/theme/power work continues.

2026-10-18 source checkpoint: container-wm 1fef650f8 and QindaThemes f03e75b are pushed to qinda. New common host renders with real telemetry; fractional Wayland scaling correction newly consumes exact-connector Display1 physical mode (laptop verified 1920x1080@60 scale1.25 versus Qt3072x1728 render buffer/DPR2). Mode/freshness/runtime tests in progress. Decoration shapes, manifest, exact-readback writer, Wayland Num Lock, greeter UI and consumer registration pass. Critical/lid full behavioral run passed actual behavior, then the seven old zero-scope expectations were corrected for the now-real complete consumer registration and those rows rechecked: 5/5 critical rows, 7/7 lid rows, registration CTest passes. Critical warning now starts at Critical, Action remains UPower emergency owner; lid preparation retains its FD and pending request. All 13 theme/decoration/QST checks pass. Full shell preview cold build pulled 1248 objects; stopped that optional build and continued focused targets. Release/nested/full-shell build remains pending, use qinda in an isolated checkout if needed.

Still required: native power UI replacing dormant PowerDevil adapters; safe preservation of system lid defaults through native cutover with easy per-source toggle, physical short-wake diagnosis/resilience, preferred sleep mode consumer and all four public actions, correct external lock delay budget/resume label, effective display-off status, meaningful theme customization UI/hot reload, full cyberpunk layout/theme/wallpaper/login integration, actual directed anime motion/video pipeline, performance/nested checks and Portage deployment/readback. No sleep/session transition, root installation or model delegation has occurred. Do not enable the whole native-exclusive package blindly over stale imported lid=none. Existing system logind behavior must be preserved until an explicit working native choice is confirmed; consider a follow-system default or verified one-time migration. Source plans/design alternatives are not implemented behavior.

- Candidate follow-up (04:36 UTC): preferred Sleep/all four named modes and typed batch are covered by passing focused CTests; native Settings rule editor, safe explicit source ownership switches and finite external deadline are now coded with new gates pending. Initial QML build must be repeated after these additions. Power button is still system managed, wake root cause is unresolved, and anime still lacks moving footage. No cutover, physical resume, finished anime or complete customization claim.

- 05:12 UTC evidence: the combined native rule/deadline/saver gate/theming build passes;15 focused CTests pass, plus the separately named idle-stage gate. Full source-profile/critical/lid subprocess suites are green. Shared buffer correction adds a passing saver-runtime case for actual window1280x720 at effectiveDPR1.25 ->1600x900; QScreenDPR2 is not a buffer. Workbench atomic save/negative paths and actual editor QML, missing-root discovery, malformed-generation retention and same-id app repaint pass. Docs586 and strict MkDocs18.26s pass before final dependency/quality-gate docs additions.
- Tidal now has a real lit3D scene, inspected in a real Wayland/Vulkan window and with private new-schema motion. A new optional-key request against old installed Settings1 safely pauses animation; package/schema coherence is an activation gate. NewQtQuick3D dependency must reach the overlay. Neon painting study is now excluded from ordinary install by a default-off developer switch; a video-capable workspace was requested for real finished anime. MainSettings/shell integration compile, SDDMNeon, power-button/fallback projection, short-wake diagnosis/guard, packaging, integrated nested tests and physical sleep remain open.
