# QindaQt project wiki

> **QindaQt is pronounced “kinda cute”** (`KYNE-duh kyoot`,
> /ˈkaɪndə kjuːt/). Use the `QindaQt` spelling in written project names.

QindaQt is a modular, Wayland-first Qt desktop environment. Its distinguishing
feature is a hybrid window model: ordinary windows remain independently usable,
but users may combine them into a movable container containing tabs and
recursive splits.

This wiki is the canonical source for architecture, behavior, and contributor
workflow. It changes with the code and is validated as part of the repository.

## Reading the wiki offline

Open `build/docs/qindaqt-project-wiki.epub` in Calibre's E-book viewer rather
than opening this Markdown file directly. Calibre treats one directly opened
`.md` file as the complete book and therefore does not include linked sibling
pages. Generate the complete EPUB with `tools/build-wiki-epub`; its internal
links include every page in this wiki. The regular relative Markdown links
below remain the source-of-truth links for repository browsers and MkDocs.

## Start here

- [October 17 power and session settings audit](development/power-session-audit-20261017.md)
  traces saved settings to active power, idle, lock and login owners, with
  confirmed defects and a proposed integration order. Repairs remain open.

- [October 17 post-reboot service audit](development/reboot-service-audit-20261017.md)
  records the actual Bluetooth/dictation failures, runtime recoveries, and
  remaining suspend and memory-pressure evidence after the stability release.

- [Everyday desktop audit](development/everyday-desktop-audit.md) records the
  October 7 usability gaps, existing capabilities and verification limits; its
  [delivery plan](development/everyday-desktop-plan.md) defines the subsequently
  authorized implementation, current progress and remaining acceptance gates.
  Planning and assignment do not establish feature delivery.

- [QindaQt handbook](handbook/index.md) organizes project philosophy, desktop
  features, applications, architecture, configuration, and development, with
  complete feature, package, source, and documentation catalogs.

- [Architecture overview](architecture/overview.md) describes the runtime and
  its process boundaries.
- [Module boundaries](architecture/module-boundaries.md) defines ownership and
  dependency direction.
- [QST-1 semantic design tokens](architecture/design-tokens.md) defines the
  immutable theme/accessibility derivation and read-only QML boundary.
- [QindaQt.Controls 1.0](shell/controls.md) defines the compiled token-only
  primitives, accessible state behavior, preview integrity, and focused gates
  used by first-party interfaces.
- [Desktop controls](shell/desktop-controls.md) defines the compiled panel
  controls over bounded launcher, workspace, menu, status, and task facades.
- [Launcher](shell/launcher.md) records the bounded installed-application
  model, deterministic categories/search/ranking, launch intents without
  execution, and the pinned/recent and presentation boundaries.
- [Compositor and session integration](architecture/compositor-session.md)
  records the exact KWin ABI, launcher/plugin boundary, completed Compositor
  MVP evidence, and explicit later-milestone boundaries.
- [Streaming preference and OBS login contract](adr/0248-confirm-streaming-preferences-before-obs-consumption.md) defines confirmed Settings1 state, shared connection gating, and the single login entry.
- [Session autostart](architecture/session-autostart.md) defines one
  supervisor-owned XDG login batch, shared Settings eligibility, and private
  test isolation.
- [Release procedure](development/releases.md) defines the exact native build,
  nested plugin boots, package inspection, review, and evidence required before
  publishing. [KWin upgrades](development/kwin-upgrades.md) keep source objects,
  package versions, and the binary plugin ABI coherent.
- [Settings install checkpoint](development/install-checkpoint.md) defines the
  read-only Settings/audio/network preflight, ignored-prefix source stage,
  saved-state capture, rollback sequence, and later logout/login gates.
- [Notification service](architecture/notifications-service.md) records the
  bounded model, freedesktop adapter, authenticated host/client transport,
  descriptor provisioning, and remaining service policy.
- [Native keyring storage](architecture/keyring-storage.md) records bounded
  encrypted collections, secure memory, atomic persistence and the public
  locked-search trust boundary; Secret Service and PAM remain later slices.
- [Audio service](architecture/audio-service.md) records the typed Audio1
  model/client/service boundary, confined WirePlumber adapter, activation, and
  isolated-runtime qualification.
- [Native power policy](architecture/power-policy.md) defines the Settings1
  schema and safe one-time PowerDevil preference import.
- [Power and brightness](architecture/power-service.md) records the accepted
  Power1, shell-action, fail-closed backlight, and session-bound activation
  architecture, including the resident service, live upstream adapters,
  public client, and activation package.
- [Desktop controls](architecture/desktop-controls.md) records the
  session-owned media-key volume/brightness feedback, Print screenshot
  launch, polkit agent startup, and configurable idle display-off policy.
- [Network service](architecture/network-service.md) records the resident
  Network1 N1 boundary: the unchanged pure N0 values/model/client, exact-owner
  activating Qt transport, fixed-wire service, confined libnm adapter, and
  credential-free boundary. The separate [Network secret
  agent](architecture/network-secret-agent.md) owns authenticated interactive
  credential entry and presence truth without linking Network1. A separate
  Settings route consumes the public client; physical hardware qualification
  remains.
- [XDG Settings portal appearance backend](architecture/portal-service.md)
  records the standard appearance-only backend, Settings1/QST source truth,
  fail-closed lineage, activation package, and private-bus qualification.
- [Pure brightness model](architecture/brightness-model.md) fixes the PB-0
  stable-ID fixture, mirror collapse, raw-range math, owner-loss behavior, and
  transport-free composition boundary.
- [Clipboard service](architecture/clipboard-service.md) records the volatile
  bounded history model, canonical media policy, privacy/generation fencing,
  metadata search, codec seam, and live Wayland clipboard host.
- [Voice input](architecture/voice-input.md) records the org.qindaqt.Voice1
  contract the desktop owns and does not implement, its bounds and revision
  rule, the capability policy over dictation text, and the session's
  input-method responsibility.
- [Display service](architecture/display-service.md) records the pure Display1
  values, identity/topology boundaries, deterministic transaction model, and
  the packaged authenticated D2/D4/D5 runtime composition; nested convergence
  remains a later qualification.
- [Display client](architecture/display-client.md) records the exact-owner
  asynchronous Display1 consumer, atomic publication rules, mutation result
  fencing, and server-projected reversible transaction coordinator.
- [Display compositor writer](architecture/display-writer.md) records the
  direct bounded KDE public-protocol adapter, connector/current-mode mapping,
  and exact in-flight owner/lineage fences without claiming nested convergence.
- [Display color model](architecture/display-color-model.md) records the pure
  Display Color C0 values, validated ICC descriptor metadata, deterministic
  catalog and assignment-intent evaluation, and fail-closed snapshot lineage;
  profile discovery, import, and compositor application are described in the
  linked client and Settings references.
- [Notification presentation](shell/notification-presentation.md) records the
  bounded production popup/center behavior, Settings1-fed interruption policy,
  authenticated lock-state privacy gate, and unqualified boundaries.
- [Window containers](architecture/window-containers.md) specifies the core
  domain model and mutation invariants.
- [Hybrid topology](architecture/hybrid-topology.md),
  [constraints and restore state](architecture/hybrid-constraints.md), and
  [container chrome](architecture/hybrid-chrome.md) define the implemented
  process-local interaction architecture, evidence, and later boundaries.
- [Layout profiles](shell/layout-profiles.md) explains how QindaQt can present
  the QindaQt signature layout, Bliss, and GNOME-, Unity-, XFCE-, NeXTSTEP-
  and macOS-inspired workflows, plus user-created ones, without separate
  shells.
- [Customization editor domain](shell/customization-editor.md) defines the
  presentation-independent gesture, revision, rollback, persistence-adapter,
  keyboard, and accessibility contract for direct layout editing.
- [Production panel surfaces](shell/panel-surfaces.md) defines the real
  LayerShellQt-backed panel runtime and its current qualification boundary.
- [Panel visibility policy](shell/panel-visibility.md) defines window-aware
  hiding, reveal/hold priority, and reservation intent without platform side
  effects.
- [Global application menu](shell/global-menu.md) records the bounded
  menu/action model, active-window ownership, live transport, action
  dispatch, and popup presentation.
- [Applet runtime](shell/applet-runtime.md) defines manifest, host, policy, and
  compiled-implementation gates and records which built-ins are genuinely live.
- [Bluetooth applet](shell/bluetooth-applet.md) records the production
  public-client-only B1 projection, serialized controls, discovery-lease
  teardown, compiled accessibility, and explicit pairing/hardware nonclaims.
- [Clipboard applet](shell/clipboard-applet.md) records the registered bounded
  clipboard-history presentation slice: capability-gated controller over the
  injected C0 seam, compiled QML, lock/privacy purge fencing, and packaged
  install evidence.
- [Keyring applet](shell/keyring-applet.md) records the top-bar padlock:
  the standard Secret Service state watch that never starts the service, Lock
  now, Unlock… on a private connection with its declared reason, the
  `keyring.*` capability tokens, stock-profile placement beside the clipboard,
  and the fake-service verification rows.
- [Testing harness](development/testing-harness.md) defines isolated nested
  sessions, virtual outputs, visual baselines, and the required display matrix.
- [Implementation roadmap](development/implementation-roadmap.md) distinguishes
  completed foundation/compositor work from the upcoming desktop milestones.
- [Profile schema v1](reference/profile-schema-v1.md) and
  [theme schema v1](reference/theme-schema-v1.md) document the data currently
  accepted by the loaders.
- [Compositor control protocol 1.1](reference/compositor-control-v1.md)
  documents the experimental D-Bus methods, signals, and transaction boundary.
- [Notification presentation protocol 1](reference/notification-presentation-v1.md)
  documents the authenticated resident-host-to-shell snapshot boundary.
- [Settings1 protocol 1](reference/settings1-v1.md) documents the generic,
  bounded user-settings snapshot and optimistic-commit boundary.
- [Settings portal backend version 1](reference/portal-settings-backend-v1.md)
  fixes QindaQt's exact standard endpoint, signatures, values, bounds, and
  loss/replacement behavior.
- [Audio1 protocol version 2](reference/audio1-v2.md) documents the fixed
  device/stream snapshot with per-channel truth, managed virtual devices,
  handle lineage, operation results, and bounds; version 1 remains documented
  as the historical contract.
- [Display1 version 1](reference/display1-v1.md) documents display value bounds,
  identity/registry rules, topology projection, codecs, and transaction states.
- [Power1 version 1](reference/power1-v1.md) documents bounded Power values,
  privacy-preserving handles, canonical codecs, and fail-closed validation.
- [Session1 version 1](reference/session1-v1.md) documents the
  shell-PID-authenticated logout surface and fixed teardown order.
- [Network1 version 1](reference/network1-v1.md) documents the fixed resident
  D-Bus methods plus secret-free values, identity, lineage, scan leases,
  canonical codecs, intent admission, and error behavior.
- [Bluetooth1 protocol version 1](reference/bluetooth1-v1.md) fixes the
  backward-compatible inventory/control ABI; the additive [Bluetooth2
  protocol version 2](reference/bluetooth2-v2.md) adds BlueZ-owned
  pairing/trust and exact prompt-ID replies without changing v1 clients.
- [QindaQt Text Editor](apps/text-editor.md) documents the first-party local
  UTF-8 document, atomic-save, external-change, menu, theme, and accessibility
  boundaries.
- [QindaQt.AppShell 1.0](apps/application-shell.md) documents the narrow shared
  lifecycle, action/menu, injected integration, portal, focus, accessibility,
  and installed-consumer boundary for first-party QML applications.
- [Removable media](apps/removable-media.md) describes insertion prompts, graphical mounting, saved choices, safe removal and confirmed formatting.
- [QindaQt File Manager](apps/file-manager.md) documents the first-party local
  directory navigation, breadcrumb/history, bounded file-launch, QST-1/Controls
  presentation, and accessibility boundaries.
- [Android Applications](apps/android-applications.md) records the QindaTK management window,
  public borrowed status/launch port and honest missing-runtime-adapter boundary.
- [QindaQt Viewer](apps/viewer.md) documents the QindaTK image/PDF application,
  local document boundary and Poppler rendering. [Default applications](apps/default-applications.md)
  explains the packaged defaults and user association choices.
- [Settings Appearance route](apps/appearance-settings.md) documents the
  first-party appearance settings surface: validated drafts, QST previews,
  per-key Settings1 commits, and recovery truth.
- [Settings Date & time route](apps/datetime-settings.md) records exact
  Settings1 admission, confirmed first-day-of-week readback, and visible
  refusal, conflict, uncertainty, and Retry outcomes.
- [Settings Display route](apps/display-settings.md) documents the first-party
  display settings surface: output selection, validated drafts, advertised modes,
  logical scale, reversible transaction coordinator preview/confirmation, and
  degraded state handling.
- [Settings Network route](apps/network-settings.md) documents the first-party
  secret-free Network1 client surface: exact-owner inventory, stale and pending
  truth, bounded scan/connect/disconnect actions, and installed-route proof.
- [Settings Customize route](apps/customize-settings.md) documents the layout
  preset gallery: confirmed switching, the user's own presets and edited
  built-ins in the profile store, where layout editing went (the panels), and
  fail-closed package boundaries.
- [Settings Audio route](apps/audio-settings.md) documents the first-party
  Audio1 client surface: bounded device and stream inventory, default-device
  selection, shared availability/admission truth, bounded volume/mute
  intents, and installed-route proof.
- [Settings Bluetooth route](apps/bluetooth-settings.md) documents the public-
  client-only adapter/device inventory, exact-lineage admission, route-scoped
  discovery lease, paired-device controls, and explicit BlueZ authority limit.
- [Settings Power route](apps/power-settings.md) documents bounded supply,
  profile/hold, and brightness truth, exact-lineage admission and convergence,
  keyboard-slider debounce, and the explicit session-action boundary.
- [Settings Clipboard route](apps/clipboard-settings.md) documents the default-
  off Settings1 history preference, content-free Clipboard1 state/count truth,
  exact-lineage confirmed clearing, and explicit no-read/no-replay boundary.
- [Settings Color route](apps/color-settings.md) documents the per-display
  ICC assignment surface: Display1 inventory, C1 discovery/import catalog,
  Settings1 draft/apply truth with conflict/no-replay fencing, and the
  explicit compositor-application boundary.
- [Settings Accessibility route](apps/accessibility-settings.md) documents the
  four consumed accessibility keys, the reserved screen-reader key, per-key
  draft/apply truth, and the tooltip-carried, short-label page.
- [Terminal (QQ_Term)](apps/terminal.md) documents the contract with the first-party terminal
  with one shell per window. Containers provide tabs and splits; Terminal owns
  shell launch, PTY lifetime, profiles, scrollback search, and text rendering.
- [Settings Center](apps/settings-center.md) documents the typed bounded route
  registry, responsive wide/compact navigation, route lifetime, keyboard and
  accessibility behavior, and sanitized package proof.
- [Welcome to QindaQt](apps/welcome.md) documents the first-run tutorial,
  persistent show-next-launch choice, live appearance binding, and manual
  launcher return path.
- [Coding practices](development/coding-practices.md) keeps the implementation
  modular and legible to future agents.
- [Documentation maintenance](contributing/documentation-policy.md) states when
  wiki pages and architecture decision records must change.
- [Architecture decisions](adr/index.md) records durable choices and their
  consequences.

## Product constraints

- The native session is Wayland; XWayland is started only for legacy clients.
- Qt 6 is the UI and application foundation. Plasma is not the shell runtime,
  though focused KDE Frameworks may be reused behind explicit boundaries.
- Conventional floating, minimizing, maximizing, and snapping remain first
  class alongside grouped tabs and splits.
- Appearance and workflow are independently configurable through themes and
  layout profiles.
- The shell, compositor, and default resident services have a deferred
  optimization target of 1,024 MiB aggregate idle PSS and less than 1% average
  idle CPU on the reference machine. These are not current functional delivery
  gates. Prioritize a desktop that boots, renders, accepts input, and behaves
  intuitively; measure performance now and optimize it after those behaviors
  work reliably.
- Accessibility and keyboard equivalents are required for every pointer-only
  customization or window-management operation.

The Foundation, Compositor MVP, and Hybrid interaction milestones are complete.
The repository now has a qualified virtual/nested compositor substrate and an
integrated process-local Hybrid runtime with scene-resident paint-only chrome,
native member detach, complete page operations, collapsed task/switcher
identity, member/transient policy, semantic keyboard and accessibility paths,
bounded unload recovery, live context-menu policy, and process-local evidence.
Final qualification results and limitations are recorded in the
[testing harness](development/testing-harness.md).
Physical DRM/GPU/input qualification remains a release gate.
Pages distinguish accepted contracts from planned implementation; unresolved
durable decisions belong in an ADR rather than being silently embedded in
code.

See [Native keyring daemon](architecture/keyring-daemon.md) (its prompt is an ordinary window since ADR-0467) and the [authentication overlay](architecture/authentication-overlay.md) used by polkit for the native credential process boundary.

See the [native PAM bridge](architecture/keyring-pam.md) for trusted login-token delivery and source-only system activation.

See [Declared reasons and agent recognition](architecture/keyring-daemon.md#declared-reasons-and-agent-recognition) and the [qindaqt-keyringctl reference](reference/qindaqt-keyringctl.md) for how a program or agent says why it needs the keyring.

See [ordinary compositor attachment and idle observation](architecture/compositor-attachment.md) for selected session identity/lifetime and reusable readonly native idle observation.

See [one-time native keyring import](architecture/keyring-import.md) for complete public legacy acquisition, native sealing, compatibility limits and the separate operator delivery gate.
