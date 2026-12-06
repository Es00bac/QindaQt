# Module boundaries

Module boundaries prevent the desktop from turning into one tightly coupled
shell process. Each module owns its implementation, public surface, focused
tests, and the wiki page describing its contract.

## Source ownership

| Area | Responsibility | Allowed inward dependencies |
| --- | --- | --- |
| `src/services/removable_media_protocol` | ADR-0350 owning typed media snapshots/rows/actions/admissions/results, strict structural validation and bounded canonical little-endian codecs | Qt Core only; no connections, UDisks, filesystem/persistence, helper launch, admission policy or presentation; ids/paths never grant authority |
| `src/services/removable_media_client` | Same-thread asynchronous observed Devices-v1 inventory, closed ordinary intents/results, exact-owner/attachment fencing and deliberate graphical recovery | Transport target: public media protocol plus Qt Core/DBus. Separate RemovableMediaLaunch target: public ApplicationCatalog, injected XDG roots and literal argv starter for the fixed installed owner only. No passive helper activation, private UDisks/choices, device policy or presentation ([ADR-0350](../adr/0350-share-removable-media-with-file-consumers.md)) |
| `src/apps/removable_media` | Removable-media detection, per-media user choices, notification/window presentation, fenced UDisks convergence and private Devices-v1 ordinary-action admission/exporter | Qt Core/DBus, public media protocol/AppAppearance/Controls/Tokens; UDisks remains privileged authority; consumers receive owning public inventory, never private paths/tokens/choices (ADR-0350 supersedes only ADR-0315 export restriction) |
| `compositor` | Immutable qindaqt-kwin fork pin (fork commit, version and upstream KWin base), its verifier, and checked-in compositor IPC descriptors (ADR-0291) | Repository tooling and fork source metadata; never shell implementation or a patch series |
| `src/window_management` | Input-independent typed window-management commands, normalized geometry and expiring admission policy | Public Qt Core values and borrowed authority/scene/executor interfaces; speech parsing and compositor platform execution stay in their owners (ADR-0301) |
| `src/application_window_management` | Optional versioned application-owned surface placement, Qt client and installed native protocol | Public Qt GUI client and raw Wayland protocol; pure planner crosses through Hybrid topology commands, authenticated compositor transport owns admission and atomic scene execution (ADR-0298) |
| `src/compositor_names` | The qindaqt-kwin fork's external names: program, config and state files in QindaQt's folders, D-Bus service, paths and interfaces (with the PF21 carve-outs), plugin namespaces, privileged-client keys | Header-only Qt Core constants; every container-wm module names the compositor through it and never spells a fork name itself (ADR-0291) |
| `src/services/compositor_capture` | [Public compositor capture](compositor-capture.md): bounded screenshot request/decoder/geometry/transport and independent ordinary-FD monitor ScreenCast port | Public Qt Core/Gui/DBus, CompositorNames and generated installed Wayland protocols; no app-private/fork-private headers, consent/persistence/PipeWire remote policy |
| `src/services/secret_portal` | [Native Secret portal](secret-portal.md), separate pure app-record/import policy, public-store atomic persistence collaborator and authenticated bounded broker/FD transport | Public KeyringStorage secure records, KeyringProtocol values and Qt Core/DBus; no daemon private storage headers or presentation |
| `src/services/keyring_protocol` | Public bounded Secret Service wire and prompt metadata values | Qt Core/DBus; no policy, persistence or transport ownership |
| `src/services/keyring_client` | [Async native keyring client](keyring-client.md), borrowed connection, owner and operation fencing | Public KeyringProtocol/KeyringStorage secure memory only; no storage access |
| `src/apps/settings/keyring` | [Pure Passwords & Keys model](keyring-client.md), explicit short-lived revealed bytes | Public KeyringClient; no password capture or daemon private headers |
| `src/lock_authentication` | Native lock authentication/account decision, bounded libpam conversation and epoch/request approval coordinator (ADR-0299); owns the attempt and worker-backstop deadline constants | C++20 and libpam through its owned native adapter; no QML, compositor internals, session policy or client-supplied success |
| `src/lock_platform` | Linux core/dump/ptrace and root-managed Qt/worker code paths (ADR-0299) | Qt Core and Linux file/process APIs; no credential, UI or session policy |
| `src/lock_worker_client` | Owned disposable PAM child and bounded asynchronous inherited socket | Public LockAuthentication and LockPlatform, Qt Core; no QML, compositor internals or public success/unlock service |
| `src/lock_greeter` | Per-output native-role QtQuick windows, QindaTK prompt and controller consuming only owned current-token PAM approval; the controller depends on two narrow ports, starts PAM only on user input and retries failed outputs instead of exiting ([lifecycle](lock-greeter.md)) | Public LockProtocol/LockAuthentication/LockWorkerClient/LockPlatform, pure OSK model KeyEmitter, SettingsClient/DesktopControls preference provider and ScreensaverRuntime passive visual host; no LayerShell overlay, compositor-private headers, public result/unlock method or arbitrary QML import root |
| `src/apps/osk` pure `qindaqt_osk_core` | Keyboard geometry, bounded shift/page state, compiled layouts and editing intent | Qt Core/Gui/DBus; KeyEmitter is borrowed for model lifetime and used on the GUI thread. Locker reuse edits only its own credential field; Wayland input-method delivery remains in the standalone OSK adapter |
| `src/lock_protocol` | Native Qt standard per-output ext-session-lock role and borrowed native approval boundary; unusable configures are skipped, never fatal, and a role-free observer accessor exposes the lock without assigning a role | Qt Core/Gui and release-matched Qt Wayland shell integration, standard Wayland protocol; no PAM, persistence or application/session policy |
| `src/services/keyring` | Separate [storage](keyring-storage.md), [daemon](keyring-daemon.md) repository/wire/session/prompt/control collaborators and minimal QindaTK helper; separate [PAM bridge](keyring-pam.md) | Storage: C++20/OpenSSL/Linux only. Daemon: public Storage, Qt Core/DBus/OpenSSL; helper: QindaTK/Qt Quick ordinary decorated window (ADR-0467; no AuthenticationOverlay). PAM: public control protocol/SecureBuffer, Linux-PAM/libsystemd; no direct storage access or existing-wallet import. One-time [importer](keyring-import.md): separate pure snapshot planner, owning catalog adapter and confined libdbus-1 compatibility reader, public DTOs/storage/ordinary attachment/native lock; never a resident legacy dependency or bulk mutation wire |
| `src/authentication_overlay` | [Keyboard-exclusive pre-show Wayland authentication role](authentication-overlay.md) | Qt Gui/Quick and LayerShellQt; no requester, credential, persistence or UI policy |
| `src/workspaces_apps` | XDG application lookup and asynchronous desktop-entry launch; one cached public catalog projection resolves exact window IDs before unique StartupWMClass aliases | Public `QindaQt::ApplicationCatalog`, Qt Core, KF6 Service and KIOGui; no persistence, compositor objects, or UI policy |
| `src/workspaces_ui` | Compact native Qt Widgets saved-workspace dialogs backed by public Workspaces values and a borrowed synchronous platform port | Public Workspaces/Core values plus Qt Widgets; never KWin objects, application-launch implementation, persistence policy, or matching/adoption logic |
| `src/compositor/kwin/kwinworkspaceuiport.*` | GUI-thread KWin implementation of the workspace UI port: preselected live snapshots, eligible window inventory, desktop-entry delegation, and one coordinator-backed restore | KWin live registry/runtime plus public Workspaces UI and desktop-app APIs; borrows all collaborators, never reaches into session private state or bypasses topology coordination |
| `src/compositor/kwin/kwinworkspacecontroller.*` | GUI-thread saved-workspace library lifetime, stable shortcut and native palette | Borrows the KWin workspace port; owns dialogs and action, destroyed before the port/runtime; no topology or persistence policy |
| `src/workspaces` | Saved workspace values, slot assignment, container instantiation and atomic workspace storage | Public Core plus Qt Core; never live compositor handles, app launching, shell or QML |
| `src/services/power_policy` | Immutable native power preferences and pure, bounded PowerDevil import planning | Qt Core and KF6 ConfigCore; no hardware actions, runtime authority, shell or presentation |
| `src/core` | Pure window-container domain model, mutations, invariants, page names/numbers, and serializable values | Qt Core and the C++ standard library |
| `src/hybrid` | Session-wide window ownership, typed topology commands, and atomic candidate/scene publication | `core` and Qt Core; never KWin objects or input events |
| `src/hybrid_constraints` | Recursive member-size solving and lossless independent-window restore values | `core` and Qt Core; never compositor objects or presentation |
| `src/hybrid_input` | Toolkit-neutral pointer/keyboard docking grab and intent state machine | Qt Core/Gui value types and an injected target resolver |
| `src/hybrid_chrome` | Event-free shared-container render-plan layout, typed hit testing, and Qt painting | Qt Core/Gui/Widgets; never topology mutation or KWin policy |
| `src/decorations` | Loadable KDecoration3 member-window presentation and standard window actions | KDecoration3 and Qt Gui; it does not infer container topology |
| `src/profiles` | Layout-profile schema, validation, migration, built-in data, and the sole strict atomic user-profile file writer | `core` only when shared value types are unavoidable |
| `src/shell_layout` | Pure expansion, collision-free logical geometry planning, and per-output work areas | Public `profiles` values and Qt Core; never shell surfaces, compositor objects, or physical-pixel conversion |
| `src/shell/launcher` | Separate targets: the pure bounded desktop-entry and supplied managed-registration model (atomic validation/native masking, stable origin/UUID catalog IDs, deterministic category/search/ranking, pinned/recent identities, exact revision/recipe launch-intent values) and the L1 runtime adapters (injected-root installed-application scanning with debounced watch and generation fencing, Settings1 dock/recent persistence (pins are the dock's applications, ADR-0265), seam-based bounded execution and D-Bus activation, and the shell-private applet controller plus compiled `QindaQt.Shell.Launcher` module) | Pure target: Qt Core only. Runtime target: pure target, public Settings1 client, the pure `src/services/dock_items` value, and Qt Core/DBus/Qml/Quick with filesystem, process, and bus reach confined to the scanner, spawner, and activator adapter files; production composition belongs to `src/shell/runtime`; never settings service internals or third-party process authority |
| `src/shell_customization` | Exclusive editor leases, retained immutable snapshots, manifest-aware mutations, preview/history policy, and atomic candidate validation | Public `profiles`, `applets`, and `shell_layout` values plus Qt Core; never applet execution, shell surfaces, persistence, or settings UI |
| `src/shell_customization_editor` | Presentation-independent customization intents, gesture/revision orchestration, keyboard/accessibility identity, and a narrow profiles-store adapter | Public `shell_customization`, `profiles`, `applets`, and Qt Core; never filesystem policy, QML, shell surfaces, D-Bus, or Settings schema authority |
| `src/shell_visibility_protocol` | Shared size, collection, identifier, and scale limits for the compositor-to-shell visibility wire contract | Qt Core value types only; producer and consumer must never duplicate these limits |
| `src/shell_visibility` | Pure, batch-atomic window-aware panel visibility and reservation decisions | Public `profiles` values and Qt Core; never KWin objects, timers, QML, or layer-shell side effects |
| `src/shell_visibility_client` | Owner-bound asynchronous D-Bus snapshot transport, coalescing, timeout/backoff, and safe-fallback publication | Public `shell_visibility` values plus Qt Core/DBus; never panel geometry, QML, or KWin objects |
| `src/shell_window_actions_client` | Exact-owner authenticated compositor transport: one-in-flight no-replay window actions plus revisioned active-window identity refresh on the same owner binding | Public compositor action/identity values plus Qt Core/DBus; never KWin objects, task-list/launcher/global-menu policy, QML, or automatic mutation retries |
| `src/shell_surface` | Backend-neutral panel and notification logical-surface planning, persistent panel live-set reconciliation, Qt output inventory, and private LayerShellQt adapters | Public `profiles` and `shell_layout` values, Qt Gui/Quick, and LayerShellQt only in adapters; never catalogs, applets, settings, or QML policy |
| `src/shell_orchestration` | Exact output matching, pure cross-module inventory assembly, tokenized reveal/hold interaction state, and runtime panel-plan coordination | Public profile/layout/visibility/surface values and Qt Core; never D-Bus, KWin, LayerShellQt, or QML |
| `src/themes` | Theme schema, validation, token resolution, and built-in theme data | Foundation utilities; never shell objects |
| `src/design_tokens` | Immutable QST-1 semantic derivation and a GUI-thread, read-only QML singleton adapter | Public `themes` values plus Qt Core/Gui; Qt QML only in the adapter; never settings, services, shell, applications, or Kirigami |
| `src/app_appearance` | Pure theme/scheme compatibility resolution and a GUI-thread projection of confirmed Settings1 appearance into one retained validated theme | Public `themes`, design-token facade, and settings client boundaries plus Qt Core/Gui; never settings persistence/service internals, application widgets, QML engines, shell, or platform theme mutation |
| `src/controls` | Compiled `QindaQt.Controls 1.0` token-styled primitives and Qinda-specific form/state presentation | Public `QindaQt.Tokens 1.0` plus Qt Quick, Quick Controls 2, and Layouts; never theme selection, settings, services, shell, applications, LayerShellQt, or Kirigami |
| `src/app_shell` (core, excluding `menu_export`) | Application-owned lifecycle requests, stable action/menu projection, injected integration state, portal-request mediation, and reusable first-party QML window/focus/accessibility presentation | Public QST-1 and `QindaQt.Controls 1.0` plus Qt Core/Gui/QML/Quick; never app domain models, routes, persistence, services, platform portal/dialog code, process exit, shell, compositor, LayerShellQt, or KWin |
| `src/app_shell/menu_export` | Opt-in composition of one AppShell action snapshot, one application window, and one injected session bus into the transport-owned standard dbusmenu server and platform-true AppMenu identity lifecycle, plus the one shared fail-closed `composeFirstPartyMenuExport` entry that File Manager, Terminal, and Text Editor call after their primary window exists | Public AppShell and global-menu protocol/dbusmenu/registrar boundaries plus Qt Core/DBus/Gui; the Qt 6.11 private KDE appmenu hook is confined to one Wayland identity adapter. Never issue canonical owner/epoch/revision lineage, import the shell exporter/selector, declare a dbusmenu interface, reach app domain models or shell runtime/KWin, look up an ambient bus, infer menu hosting, or execute outside `ApplicationCoordinator` |
| `src/applets` | Native applet manifest schema, validation, normalization, and catalog discovery | Qt Core only; it does not load or execute applet code |
| `src/applet_host` | Host selection, capability policy, bounded protocol negotiation, and crash/backoff lifecycle state | `applets` public values and Qt Core; sandbox/process adapters remain separate |
| `src/applet_runtime` | Resolve profile instances through validated manifests, placement, host policy, the compiled built-in registry, and least-authority capability grants | Public `profiles`, `applets`, and `applet_host` values plus Qt Core; never QML, services, or third-party process launch |
| `src/services/agent_usage` | Typed same-thread owning usage snapshots, bounded explicit Codex account metadata collection, strict normalized report validation/read and private atomic publisher | Qt Core only with process/filesystem reach confined to collector and report adapters; never shell/QML, account mutation, agent inference, credentials, conversation payloads or estimated pricing |
| `src/shell/agent_usage_applet` | Pure provider/quota/token/reported-cost projection and compiled accessible popup over one injected usage source; deliberate open/refresh and denied-read presentation | Public AgentUsageSource values, QST-1, QindaQt.Controls, ShellIcons and Qt Core/Gui/QML; concrete collector and audited grant belong to shell-private composition, never file/process/network reads in controller or QML |
| `src/shell/firewall_applet` | Pure Firewall1 projection into six states plus a shell-private `FirewallAppletController` and compiled QML renderer; denied-read presents permanently Unavailable without touching a client | Pure target: public Firewall1 protocol plus Qt Core. Runtime target: pure target, public `FirewallClient`, and Qt QML/Quick; never QDBus, QtDBus, the firewall helper, or a destructive action of any kind |
| `src/shell/keyring_applet` | Pure `KeyringStatus` projection into five states, the narrow `KeyringClient` seam, a shell-private `KeyringAppletController` and compiled QML renderer; plus a separate Secret Service adapter library holding all D-Bus code | Pure target: Qt Core only. Runtime target: pure target and Qt QML/Quick, never QtDBus or the adapter. Adapter target: pure target and Qt DBus, linked only by shell composition; never a secret-bearing Secret Service call |
| `src/settings` | Immutable-v1/active-v2 schemas, validation, migration, layered resolution, optimistic transactions, change sets, and atomic document codec | Qt Core only; service adapters consume this public model |
| `src/services/settings_protocol` | Generic Settings1 constants, typed outcomes, recursive JSON-native codecs, and resource bounds | Qt Core/DBus only; never settings schema/model, shell, or QML |
| `src/services/settings_service` | D-Bus activation/ownership, user-file lifecycle, copy-on-write persistence, revision authority, and changed-key publication | Public `settings` and settings protocol plus Qt Core/DBus; never shell/QML/lock/presenter authority |
| `src/services/settings_client` | Activation, exact-owner/epoch asynchronous snapshots and writes, timeout/uncertainty recovery, and DND-scoped state projection | Settings protocol plus Qt Core/DBus; never service persistence, shell presentation, or settings files |
| `src/services/portal` appearance components | Pure Settings1/QST appearance projection, exact-lineage availability source, standard Settings-backend D-Bus adapter, resident process, appearance-only activation package, and a fail-closed frontend selection policy that routes every portal family explicitly through one D-Bus/systemd resident owner (ADR-0367); separate foundation/chooser/Secret composition owns other advertised families | Public settings client, themes, QST-1, and Qt Core/Gui/DBus; policy sources never import D-Bus, and appearance components never import Settings persistence/service internals, applications, QML, shell, compositor, or non-Settings portal implementation authority |
| `src/services/display_protocol` | Display1 versioned values, hostile-input limits, semantic validation, canonical byte codec, and QtDBus value serialization | Qt Core and serialization-only Qt DBus; never connection/name/service/XML/client/platform state |
| `src/services/display_identity` | Pure privacy-preserving stable-ID resolution plus schema-v2 registry values and v1 migration | Qt Core only; never EDID acquisition, Settings persistence, runtime UUID authority, or logs of private material |
| `src/services/display_topology` | Pure candidate validation, normalization, logical geometry, mirror projection, canonical fingerprint, diff, and no-op | Public display protocol plus Qt Core; never KWin, Wayland, stored preferences, or mutation |
| `src/services/display_transaction` | Pure one-transaction state machine, journal value/codec, rollback/hotplug/recovery truth, and injected clock/port seams | Public display protocol/topology plus Qt Core; never real clocks/timers, files, D-Bus/Wayland, lock/logind, or QObject providers |
| `src/services/display_service` | Exact-owner D0 inventory decode/projection, Display1 owner/epoch/revision reset model, resident D-Bus object/process, deadline scheduling, and injected transaction-port composition | Public display protocol/identity/topology/transaction plus Qt Core/DBus; never KWin private ABI, Wayland, QML, Settings, filesystem journal, logind, or shell |
| `src/services/display_client` | Exact-owner asynchronous Display1 activation/snapshots, validated atomic publication, serialized operations, timeout/uncertainty fencing, and server-state-projected reversible transaction coordination | Public display protocol plus Qt Core/DBus; never service implementation, compositor writer, Settings, shell, or QML |
| `src/services/display_writer` | Fail-closed Display1 apply mapping, narrow topology and ICC-profile compositor configurations, exactly-one-in-flight lineage/owner fencing, and a direct private KDE public-protocol adapter | Public display service/protocol/transaction plus Qt Core and private Qt/Wayland client integration; never KWin private ABI/store, libkscreen production authority, journal persistence, Settings, shell, or physical outputs |
| `src/services/display_journal` | Canonical Display1 journal file load/store/clear, same-directory atomic replacement, restrictive file/root validation, and the deterministic restart-recovery seam | Public display transaction/writer values plus Qt Core and narrow Linux file operations; never environment path discovery, directory selection/creation, compositor/session state, recovery policy, D-Bus, QML, or KWin |
| `src/services/display_runtime` | Packaged Display1 startup order, explicit user-state-root selection, D1 recovery injection, D4/D5 composition, Wayland-peer-authenticated lock safety, and exact-owner logind delay lifetime | Public display service/transaction/writer boundaries, accepted session-lock service, Qt Core/DBus, and process-local environment inputs; never KWin private ABI/store, Settings, QML, journal format/filesystem implementation, or nested-runtime assertions |
| `src/services/display_color_model` | Pure Display Color C0 bounded ICC descriptor/header validation, deterministic catalog values, per-output capability/assignment-intent evaluation, degraded truth, and fingerprinted atomic snapshots | Qt Core only; never Display1 sibling modules, ICC/profile file or host access, transport, persistence, compositor, QML, or display hardware |
| `src/services/display_color_discovery` | Synchronous ICC profile discovery and user import over injected roots only: bounded header/description-tag reads, deterministic C0 import metadata, origin classification, and atomic ADR-0051-style copies with SHA-256 lineage fingerprints | Public `display_color_model` values plus Qt Core; never root/path discovery, profile body interpretation, Display1 siblings, transport, persistence, settings, QML, or hardware |
| `src/services/display_color_assignment` | Strict per-output color assignment document codec and draft engine plus a Settings1-backed store with draft/apply/conflict/no-replay truth over the public settings client; fail-closed on unusable persisted documents | Public `display_color_model` values and the public settings client plus Qt Core; never settings service/persistence implementations, a second journal authority, Discovery internals, transport, QML, shell, or hardware |
| `src/services/night_light` | Bounded night-light values and schedule calculation, resident Settings1-backed Schedule1 authority/client with exact-owner nonce/cookie/revision fencing, injected GeoClue2 automatic-location provider, and the public KWin night-light state/preview client; legacy config parsing is migration input only | Qt Core/DBus plus public SettingsClient and DisplayClient boundaries for the resident scheduler; the temporary legacy reader uses KConfig for read-only migration. GeoClue runs through an injected system-bus connection and honors its policy agent. Never KWin private ABI/output objects, direct file writes as live state, KNightTime/knighttimed schedule authority, unrelated power/portal services, GeoClue allowlist bypass, or QML |
| `src/apps/settings/color` | Color route presentation, public Display1 inventory, ICC discovery/import, Settings1 assignment persistence, and serialized restore/application through a separately owned public display-writer port | Public display client/color discovery/color assignment/display writer boundaries plus Qt Core/QML; never Display1 service internals, KWin private ABI/store, libkscreen, colord, or direct compositor objects in QML |
| `src/services/power_protocol` | Power1 bounded values, canonical/fixed codecs, hostile validation, result lineage, and deterministic aggregate-battery policy | Qt Core and serialization-only Qt DBus; never a connection, service, upstream daemon, platform object, session, or UI |
| `src/services/power_service` | Resident Power1 ownership, generation-fenced upstream collaborator seams (battery/profile/session), atomic last-known-good snapshot orchestration, epoch/revision authority, exactly-once operation completion, and the activation package | Public power protocol and SettingsClient plus Qt Core/DBus; the narrow source-profile policy consumes confirmed public preferences and owns only its tagged hold (ADR-0330); critical policy additionally consumes the public SessionActions client through a private dependency and a confined standard notification adapter (ADR-0331); lid policy borrows that public action boundary and a narrow owned-FD authority seam (ADR-0332); core orchestration never names host daemons, Wayland, sysfs, or client implementation dependencies |
| `src/services/power_service/adapters` | Production UPower, power-profiles-daemon, logind session/action, and injected-root sysfs translation plus explicit production/unavailable composition; the narrow lid authority owns an authenticated selected-session block FD (ADR-0332) | Public power-service/protocol boundaries and Qt Core/DBus; each adapter is confined to its own injected transport, with no Wayland, libupower, privilege helper, polkit UI, process/thread, client, or Display dependency |
| `src/services/power_client` | Exact-owner asynchronous Power1 discovery/snapshots, invalidation coalescing, serialized operations, timeout/uncertainty recovery, stale-reply rejection and shared owned idle-lease lifecycle (ADR-0399) | Public power protocol plus Qt Core/DBus; never service implementation, upstream daemons, or QML |
| `src/services/session_actions` | Exact-owner, bounded asynchronous availability and one-shot dispatch for Session1 logout, ScreenSaver lock, supervisor-owned Sleep1 protected suspend/hibernate, and login1 reboot/power-off; watcher-cached owners and coalesced refreshes (ADR-0379) | Injected Qt session/system bus connections only; owns every Session1, ScreenSaver, Sleep1, and login1 symbol used by presentation, never Power1, service internals, polling, blocking owner queries, shared interface-timeout changes, optimistic state, QML, or automatic replay |
| `src/services/brightness_model` | Pure stable-ID fixture validation, mirror-collapsed display/keyboard composition, and integer raw-range conversion | Public power protocol plus Qt Core; never Display1 headers, connector identity, topology input, transport, persistence, clocks, QML, or mutation |
| `src/shell` | Qt Quick wallpaper/panel/notification presentation, production window factories, narrow built-in-applet facades, shell-owned icon/theme-root composition, launcher, Global Menu, Clipboard, Task List, and Status Notifier composition, interruption/privacy-policy composition, Gather snapshot previews, and global-action controllers | `core`, `profiles`, `themes`, `applet_runtime`, `shell_layout`, `shell_orchestration`, `shell_surface`, `shell/icons`, public launcher/global-menu/task-list and service clients/models/policies, and focused KDE Framework clients behind private adapters; Global Menu and Task List borrow the one shell-owned exact-owner window-actions client and never create a second compositor binding; Gather alone uses a private bounded ScreenShot2 adapter in `src/shell/runtime` and may capture only projected free windows (ADR-0241); Clipboard borrows the scoped Settings1 client and owns only a public Clipboard1 client/transport; Status Notifier owns the S1 watcher service and monitor adapter on the injected session bus behind the applet seam; no service implementations directly; LayerShellQt is limited to the private wallpaper controller exception in [ADR-0078](../adr/0078-own-wallpaper-surfaces-in-the-shell.md), while panel/notification surfaces continue through `shell_surface`; the wallpaper selection (ADR-0286) owns a purpose-scoped Settings1 client and a read-only public Display1 client (snapshots only, never a transaction) and borrows the desktop controls' workspace controller |
| `src/shell/audio_applet` | Pure Audio applet projection values plus a separately linked shell-private `AudioClient` controller and compiled QML renderer | Pure target: public Audio1 protocol plus Qt Core. Runtime target: pure target, public audio client, and Qt QML/Quick; never audio-service internals, WirePlumber, PipeWire, GLib, direct platform transport, files, or persistence |
| `src/shell/bluetooth_applet` | Pure Bluetooth applet projection/request values plus a separately linked shell-private `BluetoothClient` controller and compiled QML renderer | Pure target: public Bluetooth protocol plus Qt Core. Runtime target: pure target, public Bluetooth client, and Qt QML/Quick; may confirm/cancel a public pairing prompt, but never imports Bluetooth service/model, BlueZ/BluezQt, host radios, addresses in presentation, files, or persistence |
| `src/shell/power_applet` | Pure Power applet projection/request values plus a separately linked shell-private `PowerClient` controller, injected `SessionActionsClient`, and compiled QML renderer | Pure target: public power protocol and brightness model plus Qt Core. Runtime target: pure target, public power/session-actions clients, and Qt QML/Quick; never power-service internals, host daemons, direct platform transport, files, or persistence |
| `src/shell/global_menu` | Separate focused targets: canonical bounded menu/action values and authenticated active-window provider ownership policy, fail-closed export lineage, Qt Widgets adaptation, AppMenu/dbusmenu transport, exact-owner identity-to-provider composition, and a compiled recursive applet/popup module | Protocol/policy use Qt Core; the Widgets adapter additionally uses Qt Gui/Widgets; transport uses Qt Core/DBus; applet presentation uses Qt QML/Quick. The module never imports KWin/private compositor objects or a second compositor client, and activation crosses the guarded export lineage exactly once |
| `src/shell/global_menu/registrar` | Bounded standard AppMenu registrar residency, exact caller-unique-name ownership, owner/registration generation fencing, owner-loss retirement, and the bus-daemon credential seam | Public global-menu ownership values plus Qt Core/DBus; name ownership occurs only in its explicit composition root; never focus authority, menu decoding, QML, shell runtime, or KWin |
| `src/shell/global_menu/dbusmenu` | Complete standard dbusmenu v4 server, exact-owner asynchronous client calls/signals/properties, hostile recursive-layout conversion, remote-revision high water, and uncertain activation no-replay | Public global-menu protocol/exporter values plus Qt Core/DBus; the server validates lineage-free canonical content, owns stable numeric wire IDs/revisions and the complete filtered/grouped method surface, but never issues authenticated lineage. Never registrar name ownership, focus authority, Qt Gui/Widgets, QML, shell runtime, or action execution outside the standard Event request |
| `src/shell/global_menu/composition` | Injected focused-window-to-registrar join, proof reauthentication, selector/exporter publication, applet snapshot handoff, and guarded exactly-once activation intent routing | Public global-menu applet/dbusmenu/exporter/ownership/registrar boundaries plus Qt Core/DBus; never owns a bus name, discovers focus, imports shell runtime/QML/KWin, or changes toolkit exporters |
| `src/shell/desktop_menu` | The shell-owned desktop menu shown while no application is active ([ADR-0260](../adr/0260-show-the-file-managers-menu-when-no-application-is-active.md)): the pure canonical-tree builder, presence/activation/confirmation control over the global-menu facade's desktop channel, the `DesktopMenuTargets` port, and the desktop-icons command channel | Public global-menu applet facade and protocol, File Manager's `qindaqt_file_manager_menu_catalog`, and Qt Core only; every effect leaves through the targets port that shell runtime implements over existing controllers. Never a service client, bus, process launcher, KWin, QML, the transport coordinator, or shell runtime |
| `src/shell/clipboard_applet` | Pure Clipboard applet projection values and the hostile-input snapshot admission gate, plus a separately linked runtime target holding the injected client seam, its in-process C0 model adapter, the shell-private controller, and the compiled QML renderer | Pure target: public clipboard model values plus Qt Core. Runtime target: pure target, public clipboard model, and Qt QML/Quick; never clipboard-service/transport internals, Wayland/X11 selection access, host clipboard engines, D-Bus, files, or persistence |
| `src/shell/task_list` | Pure injected-facts task-list values, atomic batch validation, deterministic grouping/ordering, scope filtering, presentation projection, and stale-id intent arbitration | Qt Core only; never transport, compositor objects, window mutation, or presentation side effects ([ADR-0044](../adr/0044-inject-task-list-facts-into-the-shell.md)) |
| `src/shell/task_list/producer` | Exact-owner asynchronous authenticated `CompositorShell1.TaskListSnapshot` reader, hostile bounded wire decoding, owner/epoch/revision/payload lineage fencing, atomic T0 publication, owner-change truth clearing, explicit unavailable publication, and the read-only operation-authority port | Public task-list and compositor task-fact values plus Qt Core/DBus in the injected-connection transport only; never combines independent Compositor1 inventories, fabricates scope/container truth, imports KWin, shell runtime, or QML |
| `src/shell/task_list/operations` | Serialized exactly-once Compositor1 `Submit`/`ReleaseContainer`/`DockWindows` adapter with injected owner/generation/container authority, transport-lifetime token lineage, canonical reply-lineage matching, and truthful Unavailable/Uncertain results | Public task-list operation-authority port plus Qt Core/DBus; never window-level mutations (the separate authenticated window-actions client owns those), KWin, shell runtime, or QML |
| `src/shell/task_list/applet` | Pure bounded strip projection plus the shell-private task-list applet controller over injected operation and icon-name seams and the compiled `QindaQt.Shell.TaskList` module | Public task-list source/presentation, producer authority, operations, and shell-icon QML boundaries plus Qt Core/Qml/Quick; never a bus connection, KWin, the shell runtime, the window-actions client, files, or persistence |
| `src/shell/status_notifier` | Pure StatusNotifier item values, bounded payload validation, exact-owner keyed registry with generation fencing, validated request intents, and deterministic accessible presentation | Qt Core value types only; never D-Bus connections or name ownership, action execution, QML, or platform objects |
| `src/shell/status_notifier/watcher` | `org.kde.StatusNotifierWatcher` service on an injected session-bus connection: registration keyed to caller unique names, owner-loss retirement, and truthful NameOwnedElsewhere degradation | Foundation `status_notifier` values plus Qt Core/DBus; never the registry, item property decoding, QML, or the host bus by construction |
| `src/shell/status_notifier/item_client` | Asynchronous `org.kde.StatusNotifierItem` property reader with hostile-input decoding, generation-fenced late-reply dropping, and the monitor that feeds the registry through `StatusNotifierEventSink` | Foundation `status_notifier` values plus Qt Core/DBus; never registry internals beyond the sink, dbusmenu rendering, QML, or intent policy (the registry evaluates and revalidates) |
| `src/shell/status_notifier/icon` | Deterministic icon-theme lookup over injected theme roots and bounded ARGB32 pixmap decoding into `QImage` with deterministic fallback | Foundation `status_notifier` values plus Qt Core/Gui; never the network, filesystem writes, D-Bus, or QML |
| `src/shell/status_notifier/applet` | Tray applet slice: a pure projection target (phases, bounded rows, menu preview) plus a runtime target composing registry/monitor/icon renderer behind the injected `StatusNotifierSourceInterface` seam, with the controller and compiled `QindaQt.Shell.StatusNotifier` QML module | Runtime may link the public S1 foundation/item-client/icon targets and Qt Core/Gui/Qml/Quick/QuickControls2; it must not open D-Bus connections or call QDBus APIs beyond the injected `QDBusConnection` type (the wire stays in the S1 monitor); never panel QML or the shell runtime |
| `src/shell/icons` | Confined XDG icon-theme lookup over injected roots, desktop-entry-to-icon resolution reusing the launcher's public pure parser, the engine-installed `image://qindaqt-icon/` provider with deterministic placeholder, the `IconRuntime::install` composition seam, and the compiled `QindaQt.Shell.Icons` module ([ADR-0071](../adr/0072-shell-iconography-confined-xdg-icon-themes.md)) | Public `shell/launcher` parser plus Qt Core/Gui/Qml/Quick/Svg; never D-Bus, KWin, LayerShellQt, the status-notifier modules, shell runtime/QML, the network, or filesystem writes; all filesystem reach stays beneath caller-injected roots |
| `src/compositor` | Persistence-neutral transaction bridges plus the release-matched KWin window registry, generation-retaining output inventory, authenticated panel-owner shell actions, active-window identity, and atomic task-fact projection, development-only virtual-output adapter, topology scene adapter, ordinary chrome pointer router, member/transient policy, lifecycle synchronization, and D-Bus plugin | Public `core`/Hybrid/shell-visibility limits, Qt Core/DBus, and explicit release-matched KWin extension points; never registrar-derived identity or shell presentation policy |
| `src/session` | `qindaqt-wm` option validation, backend command construction, session environment, and KWin process handoff | Qt Core; it discovers plugins but does not import compositor internals |
| `src/session_supervisor` | Essential host/shell child startup, descriptor-only token handoff, shell-PID-authenticated Session1 logout, paced unlimited shell and notification-host recovery, shell hang detection (`ShellLiveness`: a private datagram descriptor the shell pings from its GUI thread, SIGABRT then the same paced restart), paced unlimited optional-child supervision (`OptionalSessionChild`), one-shot optional Welcome and XDG autostart process supervision after shell startup, plus D-Bus activation/selected-session attachment for the resident portal without a child, parent-death-witnessed compositor-PID provisioning, native lock/sleep and display-idle composition, and failure rollback | Public presentation-token protocol, session-autostart plans and native lock/sleep/idle module interfaces, Linux process identity/lifetime syscalls, and Qt Core/DBus; never Welcome preferences or UI, compositor internals, QML, direct login1/ScreenSaver transport, or private service implementation headers |
| `src/services` | Settings, session, metrics, notifications, audio, portals, and platform adapters | Shared interfaces and narrowly selected platform libraries |
| `src/services/audio_protocol` | Audio1 typed values, fixed D-Bus structures, aggregate/text limits, and fail-closed validation | Qt Core/DBus only; never transport state, QML, or platform objects |
| `src/services/audio_client` | Exact-owner asynchronous Audio1 discovery/snapshots, invalidation coalescing, serialized operations, timeout/uncertainty, and stale-reply rejection | Public Audio1 protocol plus Qt Core/DBus; never service implementation, WirePlumber, or QML |
| `src/services/audio_service` | Audio backend abstraction, independent gain declarations, separated console codec/binding, operation coordinator, resident D-Bus object/process, confined libwireplumber adapter and prospective private gain/producer/loopback qualification and owner-local exact Portage-image diagnostic (ADR-0361) | Public Audio1 protocol plus Qt Core/DBus and private WirePlumber/GLib worker; never shell/settings UI or PipeWire configuration |
| `src/services/bluetooth_protocol` | Frozen Bluetooth1 and current Bluetooth2 typed values, fixed D-Bus structures, aggregate/text limits, and fail-closed validation | Qt Core/DBus only; never transport state, QML, or platform objects |
| `src/services/bluetooth_model` | Adapter backend port, authoritative epoch/serial/lease/prompt coordination, operation validation, deterministic B0 platform adapter, and restart lineage | Public Bluetooth protocol plus Qt Core/DBus; never QML, shell, local pairing/trust persistence, or D-Bus service ownership |
| `src/services/bluetooth_radio_helper` | Optional selected-radio policy, sender-preserving delegated IPC admission and private Linux rfkill integration | Public same-thread RadioPowerPort/RadioServiceSession and bounded values; private libdbus transport pins bus GUID and exact sender/serial, authority requires complete current intent, existing user ACL only; no root/KAuth, global write, pairing, UI or persistence |
| `src/services/bluetooth_bluez_adapter` | Exact-owner BlueZ ObjectManager transport, bounded Adapter1/Device1 mapping, caller-scoped discovery, BlueZ-owned device mutations, and one bounded Agent1 prompt | Public Bluetooth model port and optional public RadioPowerPort plus Qt Core/DBus; never service residency, QML/shell/settings, local pairing/trust/record persistence, rfkill, ambient bus lookup inside the adapter, or platform handles in public headers |
| `src/services/bluetooth_client` | Exact-owner asynchronous Bluetooth2 discovery/snapshots, invalidation coalescing, separate ordinary/prompt operation lanes, timeout/uncertainty, and stale-reply rejection | Public Bluetooth protocol plus Qt Core/DBus; never service implementation, BluezQt, or QML |
| `src/services/bluetooth_service` | Resident frozen-Bluetooth1/current-Bluetooth2 object/name ownership, caller-scoped discovery-lease watching, pairing/reply wire methods, process entry point, and activation/hardening artifacts | Public Bluetooth model/protocol plus Qt Core/DBus; forwards authority to BlueZ through its injected backend and never stores pairing/trust, supervises BlueZ, or imports shell/settings UI/QML |
| `src/services/network_protocol` | Network1 bounded values, identity normalization, fail-closed validation/redaction, and canonical byte codecs | Qt Core only; never transport state, D-Bus, NetworkManager, platform objects, credentials, or QML |
| `src/services/network_model` | Pure lineage high-water, scan-lease reconciliation, intent admission, and atomic projection | Public Network1 protocol plus Qt Core; never clocks/timers, transport, platform state, persistence, credentials, or QML |
| `src/services/network_client` | Exact-owner asynchronous snapshots and operations, bounded timeout/retry, uncertain outcomes, and injected transport composition | Public Network1 protocol/model plus Qt Core; never a concrete transport, D-Bus, NetworkManager, radios, credentials, or QML |
| `src/services/firewall_protocol` | Pure Firewall1 value types (Headline, Alert, LogWatcherState, AlertSeverity) and their JSON codec; QindaFirewall owns the wire contract, not this module | Qt Core only; never D-Bus, QML, or the firewall helper |
| `src/services/firewall_client` | `FirewallClient` over an injected `FirewallTransport`; no owner/epoch lineage (Firewall1 has no mutation-conflict surface, because this client never mutates anything) | Public Firewall1 protocol plus Qt Core; never a concrete transport, D-Bus, or QML |
| `src/services/firewall_qt_transport` | Production `QDBusServiceWatcher` transport: one `Properties.GetAll` fetch per refresh, `Changed`/`AlertRaised`/`Responded` bound against the well-known name directly | Public `FirewallClient` plus Qt Core/DBus; never QML or shell runtime |
| `src/services/network_secret_agent` | Standard NetworkManager SecretAgent residency, exact-owner request admission, bounded interactive prompt, ephemeral reply dispatch, and presence-name publication | Qt Core/DBus/Quick plus QindaQt Controls and Tokens; never Network1, Settings, libnm, persistence, agent-owned storage, or a QindaQt credential interface |
| `src/services/notification_presentation_protocol` | Versioned presentation values, bounded D-Bus decoding, wire limits, restart lineage, 256-bit presenter-token values, and exact one-shot descriptor records | Qt Core/DBus and Linux descriptor syscalls; never notification policy, child lifecycle, host objects, or shell QML |
| `src/services/notification_presentation_client` | Unique-owner binding, asynchronous authentication/snapshots, serialized operations, initiating-revision result validation, bounded error normalization, uncertain-result recovery, timeout/backoff, invalidation coalescing, and stale-reply rejection | Public presentation protocol plus Qt Core/DBus; never host/service implementation or QML |
| `src/shell/runtime/native_notification_lock_observer.*` | Native notification privacy observation over owned public attachment/receipt collaborators | Public CompositorAttachment and SessionLockState only; supervisor-provisioned PID, selected ordinary peer and same-bus owner lifetime; no service implementation or lock mutation (ADR-0320) |
| `src/services/native_lock_service` | Bounded manual NativeLock admission request and Lock1/ScreenSaver facade; no queue, replay or unlock | Public ordinary compositor attachment, Qt Core/DBus, borrowed readonly SessionLockState monitor, separate request port and public PowerClient caller-owned idle lease client; no idle policy, Settings storage, PAM, privileged FD, QML or compositor-private headers |
| `src/services/session_lock_state` | Fail-closed native readonly lock/protected observation with exact-owner live attachment admission, asynchronous generation/serial fencing and bounded startup retry (ADR-0304); legacy quorum remains a separate migration boundary | Qt Core/DBus, public compositor names and injected trusted owner/PID admission; never shell, compositor-private, PAM, QML, greeter launch or unlock authority |
| `src/session/native_sleep` | Selected-session root-owned logind identity/lifecycle and owned delay FD, protected native sleep coordinator, supervisor-owned Sleep1 manual handoff (ADR-0321) | Public NativeLockRuntime/SessionLockState/SettingsClient plus a constructor-visible readonly power-source identity provider and injected Qt Core/DBus connections and readonly live supervisor/ordinary admission; never PAM/unlock, compositor-private objects, QML, Settings storage, idle policy or Power1 scope advertisement |
| `src/session/idle_policy` | Independent native display-off stage, pure per-source Settings1/Power1 selection, and admitted-FD DPMS production factory | Public ordinary attachment/idle observation, PowerClient/SettingsClient values, Qt Core; KWayland protocol implementation stays private. No lock, suspend, persistence, compositor-private objects or default-scope advertisement |
| `src/session/powerdevil_lid` | Fail-closed PowerDevil lid-close and power-button preference adapter: writes only the `SuspendAndShutdown` `LidAction`, `InhibitLidActionWhenExternalMonitorPresent`, and `PowerButtonAction` entries of the AC, Battery, and LowBattery profiles and requests one daemon reload (ADR-0132) | Qt Core/DBus, KF6 Config, and the injected session bus; never shell, QML, login1, session-actions, ScreenSaver, or compositor objects |
| `src/services/notification_presentation_policy` | Thread-confined, session-volatile interruption state, total popup admission, and a fail-closed private-presentation decision with an optional constructor-injected read-only live admission port | Public presentation-protocol values plus Qt Core; the admission callback's evidence belongs to its caller and outlives policy; never transport, host/service implementation, Qt Quick/QML, persistence, or platform lock observation |
| `src/services/notification_presentation_model` | Privacy-gated baseline/no-replay Active, policy-filtered bounded popup, and in-memory Recent projections; live public privacy rechecks on retained model reads, center and operations; monotonic popup expiry; success-only popup removal; rejection renewal; and bounded busy/error lifetime | Public presentation client plus injected interruption/privacy policies and Qt Core; policy outlives its models; never Qt Quick/QML, LayerShellQt, host/service implementation, persistence, or platform lock observation |
| `src/services/notifications` | Bounded notification policy/model plus a separate freedesktop QtDBus adapter | Qt Core for the domain; QtDBus only in the protocol adapter; never QML or Plasma runtime |
| `src/services/notification_host` | Resident D-Bus ownership, one-shot notification-expiry scheduling, and optional authenticated presentation adapter | Public notification model/adapter and presentation protocol plus Qt Core/DBus; never popup UI, history persistence, sound, token provisioning, or session supervision |
| `src/services/clipboard_model` | Volatile bounded clipboard history: canonical media classification, privacy/opt-in gating, generation-fenced deterministic admission/eviction/dedup/pinning/clear, bounded metadata search, lineage-exhaustion fencing, and value/descriptor codecs | Qt Core only; never transport, Wayland, host clipboard, D-Bus, persistence, clocks, QObject providers, or QML |
| `src/services/clipboard_protocol` | Clipboard1 bounded snapshot/operation values, canonical descriptor reuse, hostile-wire validation, and fixed D-Bus structures | Public clipboard model plus Qt Core/DBus; never transport state, Wayland objects, payload persistence, service ownership, or QML |
| `src/services/clipboard_client` | Exact-owner asynchronous Clipboard1 discovery, atomic snapshots, invalidation coalescing, serialized intents, lineage fencing, and timeout uncertainty | Public clipboard protocol plus Qt Core/DBus and an injected transport; never host implementation, Wayland, payload storage, or QML |
| `src/services/clipboard_wayland_adapter` | Pinned `ext-data-control-v1` selection/primary observation, MIME preflight, bounded asynchronous reads, compositor-peer identity, and explicit selection publication | Public clipboard model values plus Qt Core and public Wayland client protocols; never history policy, D-Bus, Settings1, lock policy, persistence, or QML |
| `src/services/clipboard_service` | Resident volatile history ownership, Settings1 opt-in and authenticated-lock composition, Clipboard1 object/name ownership, caller-scoped request lineage, and activation artifacts | Public clipboard model/protocol/adapter; app-private production composition alone uses public Settings1, CompositorAttachment and native lock-state receipt clients plus neutral compositor names. Host public admission is borrowed, same-thread and checked synchronously at disclosure/capture/publication; no shell/private APIs, legacy fallback, persistence or payload logging ([ADR-0358](../adr/0358-authenticate-native-clipboard-privacy-at-use.md)) |
| `src/services/wallpaper_assignments` | The per-display/per-desktop wallpaper value (`appearance.wallpaperAssignments`, ADR-0286): records, bounds, edits, the strict whole-value Settings1 codec, and the one precedence rule for an output | Qt Core only; never Settings1 transport, Display1, workspace transport, filesystem, or QML (wallpaper values and ids are data) |
| `src/services/dock_items` | The dock's bounded value (`panels.dockItems`, ADR-0265): items, edits, uniqueness and bounds, the strict whole-value Settings1 codec, the one-time migration from `panels.launcherPinned`, and the confirmed-write `Settings1DockPins` helper other processes use to pin | Value target: Qt Core plus the launcher's pure bounds; never Settings1 transport, filesystem, process, D-Bus, or QML (paths are data). Pin target: the value plus the public Settings1 client; never the shell |
| `src/services/font_preferences` | Pure deterministic font family discovery from injected facts, validated typography preferences, exact-typed lossless codecs, pre-application bootstrap derivation (pure apply/gate helpers), atomic LKG publication, and the F1 Settings1 confirmed-snapshot bridge | Qt Core/Gui and the public Settings1 client; fully transport-free (no Qt D-Bus); never host filesystem scanning, fontconfig, KWin, or QML |
| `src/services/font_discovery` | Sole fontconfig-backed producer of F0 `FontFact` values from an internally built `FcConfig` over injected directories and an injected configuration file, with bounded counts/strings, deterministic ordering, and fail-closed unavailable truth; hosts the F1 production composition root (`FontSessionBootstrap`) that reads confirmed Settings1 `fonts.*` preferences pre-`QGuiApplication` and applies them when the live catalog resolves the family | Public `font_preferences` values, Qt Core, and privately linked fontconfig ([ADR-0067](../adr/0067-confine-fontconfig-behind-font-discovery.md)); Qt Gui/D-Bus and the public Settings1 protocol confined to the session bootstrap composition source; never QML, Qt Widgets, host config mutation, or shell/applications |
| `src/sdk` | Versioned client libraries, schemas, manifests, and generated IPC bindings | Foundation libraries only |
| `src/apps` | First-party applications behaving as normal desktop clients | Public SDK and application-focused libraries |
| `src/apps/text_editor` | Bounded multi-window, single-document text policy, independent optimistic local UTF-8 persistence, bounded find/replace, paths-only restore state, and AppShell action/menu presentation on stock Qt Widgets | Public AppShell, Settings1 client, Qt Core/Gui/Widgets/PrintSupport, and private KF6 SyntaxHighlighting in DocumentEditor (ADR-0095); appearance flows from the Qt platform theme per [ADR-0116](../adr/0116-build-bundled-applications-on-stock-qt6.md) with no token/palette projection; never settings service/persistence implementation, shell/compositor internals, or another app's private code |
| `src/apps/file_manager` | Local directory listing/navigation, bounded file launch, identity-checked asynchronous local mutation, home and admitted per-volume Trash/restore policy (Proposed [ADR-0363](../adr/0363-admit-per-volume-trash-without-following-payload-links.md)), copied read-only device-Trash discovery over the public Removable Media consumer, verified cross-volume Move/recovery policy, read-only asynchronous smb/sftp network-location browsing behind an injected `NetworkDirectoryBackend` seam (S5, [ADR-0137](../adr/0137-file-manager-network-location-browsing.md)), AppShell actions/global-menu opt-in, the `go.applications` installed-application browser over the shared application catalog ([ADR-0164](../adr/0164-shared-application-catalog-and-file-manager-applications-browser.md)), stock `QtQuick.Controls` presentation, the `org.freedesktop.FileManager1` "Show in folder" service and Keep in Dock ([ADR-0273](../adr/0273-integrate-the-file-manager-with-the-desktop-like-finder.md)), and the narrow `public/` Desktop-consumer boundary (`FileBoundary`: listing, bounded launch, folder open and reveal in File Manager, mutation-controller composition, and clipboard-controller composition; plus the read-only `QindaQt::FileManagerBookmarksReader` used by the portal file chooser, [ADR-0450](../adr/0450-show-file-manager-bookmarks-in-the-portal-file-chooser.md)) | Public `QindaQt.AppShell 1.0` lifecycle/action seams and AppShell menu-export, `QindaQt::ApplicationCatalog` for the Applications browser, the dock's public `Settings1DockPins` helper over the public Settings1 client for Keep in Dock, plus Qt Core/Gui/Qml/Quick/QuickControls2/DBus (the FileManager1 adaptor), local POSIX filesystem calls, and (network module only) private `KF6::KIOCore`; presentation uses stock controls themed by the Qt platform theme per [ADR-0116](../adr/0116-build-bundled-applications-on-stock-qt6.md); never QST/Controls imports in app QML, shell internals, service internals, mount/helper/portal authority, a remote credential store, or another app's private code |
| `src/session_autostart` | Read-only XDG autostart basename merge, condition evaluation, and bounded desktop-entry launch plans shared by Settings and session | Public ShellLauncher parser plus Qt Core; receives explicit roots/environment facts, never spawns, writes files, imports Settings UI, or owns the supervisor |
| `src/application_catalog` | Shared installed-application catalog: bounded XDG application-directory scanning (including validated StartupWMClass metadata), the nested category tree, explicit supplied managed-registration merge, and pure native/managed launch planning over launcher-L0 values/parsers ([ADR-0164](../adr/0164-shared-application-catalog-and-file-manager-applications-browser.md)). Default scans retain menu visibility; the explicit MIME-handler mode includes `NoDisplay` handlers while always honoring `Hidden` deletion and higher-root masking ([ADR-0218](../adr/0218-use-qindatk-and-poppler-for-the-viewer.md)) | Public `QindaQt::ShellLauncher` (Qt Core) and Qt Core; never process spawning, environment reads, shell/compositor internals, or KDE frameworks |
| `src/windows_runner` | Ordinary registered Windows launch planning and current-recipe/payload-lease dispatch coordination ([ADR-0366](../adr/0366-coordinate-ordinary-windows-launches-through-public-ports.md)) | Public ShellLauncher managed-binding values and Qt Core; injected current registration, stable checked payload handles and literal launch ports. No game/store records, shell/compositor internals, installer/download, process scope or profile deletion |
| `src/apps/windows_runner` | Concrete user-selected PE setup, worker-only installed-runtime/profile/image/receipt work and checked-FD Wine dispatch ([Windows Program Runner](../apps/windows-program-runner.md)) | Public WindowsRunner, Qt Core/Widgets/Concurrent and confined POSIX filesystem/spawn; Portage VDB owns host runtime provenance. No game/store internals, shell interpolation, broad runtime kill or origin/capability inference |
| `src/apps/settings_center` | Bounded built-in route descriptors/registry, process-local navigation history, responsive QST/Controls host, and composition of route-owned public models | Public Settings1 clients, route domain models, themes/QST-1, QindaQt.Controls, and Qt Core/Gui/QML; with the shell built, one read-only workspace controller (read grant only) that names virtual desktops for Appearance's wallpaper scopes (ADR-0286); never settings service/persistence implementations, shell/compositor/platform mutation, arbitrary QML route loading, or one shared transport across independently tokened clients |
| `src/apps/settings/appearance` | Strict Appearance values, per-key draft/rebase and save-result truth, pure QST preview projection, confined personal theme-data editing/live preview catalog composition, and the route's modular QML presentation | Public Settings1 client, themes, QST-1, QindaQt.Controls, Qt Core/Gui/QML, the wallpaper-assignment value, and read-only snapshots of the borrowed public Display1 client for wallpaper scopes (ADR-0286); never settings persistence/service implementations, shell/compositor/display/platform mutation, another route's model, or transport access from QML |
| `src/apps/settings/notifications` | Confirmed DND, quiet-hours, and bounded per-application mute/sound projections for the Notifications route | Public Settings1 client, notification presentation policy codec, public ApplicationCatalog scanner, and Qt Core; no Settings1 persistence internals, notification host/presenter runtime, shell-private headers, or transport authority in QML |
| `src/apps/settings/customize` | Layout preset gallery (ADR-0267): installed and user profile catalogs with provenance, confirmed Settings1 selection and auto-hide delay, own-preset save/rename/duplicate/delete and built-in restore through the profiles store, and responsive accessible QML; keeps `RepositoryCustomizeEditorHost` only as the live-host parity reference | Public Settings1 client, `profiles` (values, loader, user store), QST-1, QindaQt.Controls, QindaQt.Shell.Icons and Qt Core/QML (the reference host alone uses `shell_customization_editor`, `shell_customization` and applet manifests); never private repository headers, settings service persistence, shell surfaces, LayerShellQt, compositor/platform mutation, or layout editing |
| `src/apps/settings/audio` | Public-Audio1 consumer projection for the Settings Audio route: bounded device/stream rows, shared admission truth, closed set-default/volume/mute intents, and the route's modular QML presentation | Public Audio1 client/protocol, themes/QST-1, QindaQt.Controls, and Qt Core/Gui/QML; never the resident audio service, WirePlumber/PipeWire, Qt D-Bus, stream movement, text entry, or transport access from QML |
| `src/apps/settings/bluetooth` | Exact-lineage Bluetooth inventory, route-scoped discovery lease lifetime, admitted device/pairing controls, one inline prompt, and responsive accessible QML | Public Bluetooth client/protocol, QST-1, QindaQt.Controls, and Qt Core/Gui/QML; never BlueZ, private Bluetooth service/model headers, Qt D-Bus, local pairing/trust/remove authority, another route's model, or transport access from QML |
| `src/apps/settings/power` | Bounded supply/profile/hold/brightness projection, exact-lineage admitted profile and debounced keyboard-brightness intents, injected session-action presentation, a separate Settings1-native lock preference model and confirmed per-source idle-display model, plus an injected PowerDevil lid/power-button policy port behind the same fail-closed style, injected external-display brightness rows over the public Display client (ADR-0150), convergence fencing, and responsive accessible QML | Public Power, Display, and session-actions clients, pure brightness math, QST-1, QindaQt.Controls, and Qt Core/Gui/QML; only the named composition root constructs transports/clients and the separate screen-lock and PowerDevil-lid adapter ports, while QML/model code never imports resident services/adapters, UPower, login1, ScreenSaver, sysfs, another route, or transport |
| `src/apps/settings/clipboard` | Settings1 history-preference draft/conflict truth, content-free Clipboard1 state/count projection, and exact-lineage confirmed all-history clearing | Public Settings1 and Clipboard1 clients/protocol, QST-1, QindaQt.Controls, and Qt Core/DBus/Gui/QML in the explicit composition root; never clipboard payload/content reads, private clipboard service/Wayland APIs, per-entry mutation authority, another route's model, or transport access from QML |
| `src/apps/settings/color` | Per-display ICC assignment projection over the Display1 inventory, C1 discovery/import catalog, and C1 Settings1 assignment draft/apply with conflict/no-replay truth, exact owner/epoch/revision admission, and responsive accessible QML | Public Display1 client, public Display Color C1 discovery/assignment/model, the public Settings1 client, QST-1, QindaQt.Controls, and Qt Core/Gui/QML; only the named composition root may construct the public Qt transports, and the module never imports compositor/colord authority, Display service internals, another route, or transport into QML/model code |
| `src/apps/settings/input` | Input route models and QML over four injected ports: pointer/touchpad devices (KWin InputDevice D-Bus), keyboard repeat/NumLock (qindaqt/kwininputrc), keyboard layouts (qindaqt/kwinxkbrc plus a bounded evdev catalog), and global shortcuts (currently kglobalaccel listing, conflict naming, foreign assignment, command components; native Shortcuts1 migration is PF24) | KWin input and the current kglobalaccel D-Bus compatibility endpoint, KF6ConfigCore, Qt Core/DBus/Gui/QML/Quick, QST-1, and QindaQt.Controls; only the InputRouteComposition backend singleton constructs transports and config locations, QML/model code never touches D-Bus or files, and the module never writes schema-v2 settings, another route's model, or the live session outside the injected authorities (ADR-0134) |
| `src/apps/terminal` | Terminal launch policy (argv/shell resolution, child environment, hostile-view clamping), bounded single-session PTY lifecycle with exit truth and guaranteed process-group teardown, the application-owned child-PTY bridge, and Qt action/menu presentation on stock Qt Widgets | Qt Core/Gui/Widgets and `qtermwidget6` privately linked and confined to the rendering adapter per [ADR-0040](../adr/0040-own-terminal-child-pty-and-bridge-through-teletype.md); window appearance flows from the Qt platform theme per [ADR-0116](../adr/0116-build-bundled-applications-on-stock-qt6.md), while the ANSI protocol palette (ADR-0112) remains terminal content derived from the active palette; never shell internals, services, or another app's private code |
| `src/apps/calendar` | Local calendar collection/event policy on KF6 CalendarCore, occurrence expansion, reminder scheduling/delivery, ICS import/export, Settings1 preferences, AppShell action/menu presentation, and stock `QtQuick.Controls` presentation | Public `QindaQt.AppShell 1.0` lifecycle/action seams plus Qt Core/Gui/Qml/Quick/QuickControls2 and private KF6::CalendarCore; presentation uses stock controls themed by the Qt platform theme per [ADR-0116](../adr/0116-build-bundled-applications-on-stock-qt6.md); never QST/Controls imports in app QML, network sync, shell internals, services, or another app's private code |
| `src/apps/welcome` | First-run and manually reopenable desktop tutorial, application-local show-next-launch preference, portable optional hero discovery, and a fixed set of first-party try-it launch actions | Public application-appearance, Settings1 client, QST-1, `QindaQt.Controls 1.0`, and Qt Core/DBus/Gui/QML/Quick; never Settings1 writes, shell/compositor internals, arbitrary process execution, or another app's private code |
| `src/services/android_runtime` | Qt Core AndroidRuntimeProtocol owning copied RuntimePort/types/validation and strict bounded version1 codec; separate private kernel-credential/pidfd/executable-lifetime transport plus helper ProducerEndpoint ([ADR-0372](../adr/0372-bind-private-android-producers-to-kernel-lifetimes.md)) | Pure protocol: public ShellLauncher managed values and Qt Core. Transport: protocol, Qt Core and confined Linux private-descriptor/process observation. No app/GUI dependency, public bootstrap, guest collection, privileged activation or inferred window authority |
| `src/apps/android_manager` | Ordinary QindaTK Android Applications window and separate copied inventory/search/owner-revision-fenced launch controller over a borrowed nonblocking public RuntimePort ([ADR-0369](../adr/0369-manage-android-applications-through-a-borrowed-runtime-port.md)) | Model: public ApplicationCatalog/AndroidRuntimeProtocol, borrowed RuntimePort/SetupPort and Qt Core only. View: QindaTK and Qt Gui/QML/Quick. Separate native setup target alone owns fixed protected QindaPortage process/filesystem dispatch (ADR-0371), without --ask/install/guest calls. Runtime port owns authentication/materialization/dispatch truth; production null runtime port stays unavailable. No Waydroid shell-out, persistence, guessed window/process identity or compositor topology |
| `src/apps/viewer` | Local image/PDF loading, bounded page rendering, view state and QindaTK presentation | Qt Core/Gui/QML/Quick, QindaTK, public AppShell/menu export, and privately linked Poppler Qt6; no Poppler types in QML or other modules, no shell internals, file mutation, network fetch, or new daemon ([ADR-0218](../adr/0218-use-qindatk-and-poppler-for-the-viewer.md)) |
| `src/apps/screenshot` | Screenshot capture policy, region selection, result actions, OBS record control and QindaTK presentation ([ADR-0291](../adr/0289-native-screenshot-and-record-tool.md)) | Qt Core/Gui/DBus/QML/Quick, QindaTK, its own bounded ScreenShot2 port authorized by its installed desktop entry, `org.freedesktop.Notifications`, the public clipboard Wayland adapter, public `ObsClient` plus the OBS applet's pure presentation, and `screenshot_preferences` over a purpose-scoped Settings1 client; no shell runtime, compositor internals, or second websocket client |
| `src/services/application_uri` | Native scheme-handler URI handoff with bounded argv/FD lifetime | Public Default applications store, ApplicationCatalog and Launcher grammar; no Settings route internals, shell execution or ambient display |
| `src/platform/foreign_parent` | Native xdg-foreign-v2 consent parenting and loss | Public owned window boundary; Qt private QPA and generated primary protocol confined here |
| `src/services/portal/foundation` | Separate Access, Notification, Email and Inhibit wire/policy/platform components | Public selected-session attachment, NativeLockStateMonitor, PowerTransport, notification host and ApplicationUriOpener; no Secret storage, power policy or Settings internals ([Native foundation](portal-foundation.md)) |
| `src/services/portal/choosers` and chooser family components | Separate bounded FileChooser/AppChooser values, frontend request adaptors, ordinary child lifetime and native widget dialogs | Public RequestRegistry, PortalSessionBinding, read-only AccessConsent admission, ForeignParent, ApplicationCatalog and File Manager's public read-only bookmarks reader (ADR-0450); Qt Widgets/file-system model belongs only to the helper. No other application's private presentation, command parsing, ambient display fallback or resident GUI ([ADR-0322](../adr/0322-native-portal-choosers.md), [chooser contracts](../reference/portal-choosers.md)) |
| `src/services/portal/remote_input` | Standard RemoteDesktop, InputCapture and Clipboard wire, private Session lifetime and the selected-compositor EIS client | Public RequestRegistry, AccessConsent and the PortalSessionBinding compositor owner; only the compositor `org.kde.KWin.EIS.*` D-Bus surface, never fork headers, KDE portal processes, fake-input or KGlobalAccel ([ADR-0335](../adr/0335-native-remote-input-portal.md), [remote input](portal-remote-input.md)) |
| `src/apps/settings/default_apps` | Installed-application choices, ordered per-MIME XDG default lookup, mixed-category projection, and supported-scope association changes | Public ApplicationCatalog and local KConfig files; no subprocess, D-Bus, renderer, or application-private dependency. Packaged fallback policy lives in `data/session/qindaqt-mimeapps.list` ([Default applications](../apps/default-applications.md)) |
| `src/apps/settings/printing` | Discoverable fixed printer/scanner tool actions, installed metadata projection, explicit refresh and truthful launch submission | Public ApplicationCatalog plus Qt Core; shared QML composition uses Qt Qml/Quick and public Controls/Tokens. Injected XDG roots and literal argv starter; no CUPS/SANE engine, private app/Settings storage, service activation, spool/job/configuration or package command ([ADR-0356](../adr/0356-delegate-printer-and-scanner-settings-to-installed-tools.md)) |
| `tools` and `tests` | Isolated development harnesses, fixtures, integration scenarios, and verification | Public APIs; test-only hooks in test builds |

Not every planned directory exists yet. Add one only when its responsibility is
implemented; do not use placeholder modules to bypass a boundary.

## Dependency direction

- `core`, profile, and theme models never import shell, compositor, service, or
  application presentation code.
- QST-1 consumes themes and explicit caller inputs. Theme/catalog selection and
  Settings1 projection remain outside the token module; QML can observe only
  complete generations. See
  [ADR-0013](../adr/0013-own-qst1-semantic-tokens.md).
- The portal appearance policy consumes a complete public Settings1 snapshot
  and public QST-1 derivation; it never reads settings files or imports the
  service repository. Only its private adapter imports Qt D-Bus, and only the
  standard Settings backend interface is registered. Its installed frontend
  selector explicitly orders external fallback providers and keeps unlisted
  families closed; it does not grant this module their implementation
  authority. See
  [XDG Settings portal appearance backend](portal-service.md).
- First-party presentation imports [QindaQt.Controls 1.0](../shell/controls.md)
  explicitly. Controls consume complete QST roles without inspecting theme
  identity or adding fallback palette/timing authority; domain state and
  availability remain caller inputs.
- The KWin-hosted `qindaqt` WindowSwitcher package consumes KWin's public
  TabBox model and the compositor plugin's process-local, read-only semantic
  palette map. Before that map is available it falls back to Kirigami's host
  palette. It imports no shell code, settings transport, theme identity, or
  palette literals. This boundary is recorded in
  [ADR-0089](../adr/0089-present-task-switching-through-kwins-native-model.md)
  and [ADR-0092](../adr/0092-project-confirmed-palette-into-compositor-ui.md).
- Launcher presentation consumes the pure launcher model's values and resolves
  every activation through the catalog's single intent builder. The L1
  adapters in the same module own scanning, seam-based execution, and
  Settings1 pinned/recent persistence behind their own boundaries; none of
  that platform reach moves into the pure model. See
  [Launcher](../shell/launcher.md),
  [ADR-0042](../adr/0042-launcher-model-without-execution.md), and
  [ADR-0062](../adr/0062-bound-launcher-execution-behind-injected-seams.md).
- First-party QML applications may compose
  [QindaQt.AppShell 1.0](../apps/application-shell.md) around app-owned content.
  The application injects action truth, lifecycle decisions, integration state,
  portal results, desktop identity, and QST publication; AppShell never discovers
  or executes those policies. See
  [ADR-0027](../adr/0027-extract-a-narrow-first-party-application-shell.md).
- The compositor publishes state and accepts validated atomic commands. The
  shell does not link to KWin private objects.
- Notification surface routing consumes only the public, owner-bound
  `Compositor1.Outputs` semantic order. The runtime joins its exact
  `outputGeneration` and output-ID set to the already accepted shell-visibility
  snapshot and current Qt inventory before resolving a `QScreen`; it never
  substitutes Qt's platform-local primary-screen guess or compositor-private
  output objects.
- `src/hybrid` owns the process-local session topology; the KWin adapter may
  orchestrate its public coordinator but may not duplicate tree mutation or
  expose KWin pointers through it. The older Compositor1 bridge remains a
  separate per-container compatibility surface. Compositor1 may mirror actual
  Hybrid revisions and value snapshots for read-only observation without
  becoming the interaction transport.
- The shell depends on service clients, not service implementations. Platform
  adapters never call QML objects. In particular, the freedesktop notification
  server is producer-facing; notification presentation requires a versioned
  private resident-host adapter and public shell client rather than an
  implementation-library link. The shell model consumes that public client,
  and QML consumes the public model projection.
- Audio consumers depend on the typed Audio1 client. WirePlumber and GObject
  handles remain on the audio service's dedicated GLib worker; only bounded
  values cross to Qt. A future Settings route may consume the full model, while
  shell QML receives only a default-output facade and settings-opening action.
  See [Audio service](audio-service.md) and
  [ADR-0014](../adr/0014-confine-wireplumber-to-glib-worker.md).
- StatusNotifier exported menu transport privately consumes the public
  `GlobalMenuDbusMenu` client and its bounded canonical tree. Registry owner
  generations plus local menu revisions fence all menu invocations; the
  applet receives copied presentation values and narrow intents, never wire
  handles. The shared client marks retained layouts non-current during reads
  and AboutToShow preparation. See
  [ADR-0114](../adr/0114-status-notifier-actionable-menus.md).
- StatusNotifier items are owned by their bus unique name, never a well-known
  name, and reach the tray only through bounded validation and an injected
  transport seam; the registry records request intents instead of executing
  them, and the item-client monitor dispatches only registry-validated,
  revalidated intents over the injected bus connection. The watcher service,
  item client, and icon renderer live in dedicated submodules that depend on
  the pure foundation, never the reverse.
  See [Status notifier tray](../shell/status-tray.md) and
  [ADR-0032](../adr/0032-status-notifier-exact-owner-foundation.md).
- Current Bluetooth consumers depend on the typed Bluetooth2 client; the
  frozen Bluetooth1 object remains available to existing v1 clients. BlueZ owns
  pairing, trust, keys, device records, and authorization. Bluetooth2 exposes
  inventory, adapter power, bounded caller-scoped discovery leases, device
  operations, and a bounded exact-ID Agent1 prompt/reply projection. It forwards
  every pairing/trust/removal decision to BlueZ and stores none of it. See [Bluetooth service](bluetooth-service.md) and
  [ADR-0037](../adr/0037-keep-pairing-and-trust-authority-in-bluez.md).
- Network consumers depend on the typed Network1 client. The N0 direction
  remains protocol → model → client, with only an injected transport. N1's
  `network_qt_transport` implements that seam without reversing it;
  `network_service` owns fixed-wire D-Bus residency and an injected backend;
  only `network_manager_adapter` links libnm. Its public boundary exports
  secret-free copies and no NM/GObject handle. NetworkManager profile and
  credential authority remains outside Network1. The separately deployed
  first-party process implements the standard SecretAgent contract without
  linking Network1 or exporting secrets on a QindaQt interface. See [Network
  service](network-service.md), [Network secret agent](network-secret-agent.md),
  [ADR-0045](../adr/0045-fence-network1-pure-boundary.md), and
  [ADR-0069](../adr/0069-confine-network-credential-entry.md).
  The adapter may also submit one bounded visible-Wi-Fi profile through
  `AddAndActivateConnection`: Open, `wpa-psk`, or `sae` only, with every secret
  absent and secured PSKs marked agent-owned. Network1 exposes only the opaque
  access-point selector; NetworkManager retains profile persistence authority.
- Display consumers will depend on a typed Display1 client, not these service
  implementation modules. D1's dependency direction is protocol → topology →
  transaction. Identity depends only on Qt Core and is independent of protocol,
  topology, and transaction. The resident service composes those public D1
  boundaries and consumes only D0's public Compositor1 inventory through an
  exact-owner QtDBus adapter; it never links the compositor or its KWin ABI.
  The separate Display runtime composes D2 with D4, D5, authenticated lock
  state, and logind; those dependencies do not leak back into D1/D2.
  KWin remains live/restore authority, Settings owns later registry/policy
  persistence, and shell geometry never waits for Display1. See
  [Display service](display-service.md),
  [ADR-0016](../adr/0016-display1-transaction-authority.md), and
  [ADR-0053](../adr/0053-compose-display1-from-authenticated-runtime-authorities.md).
- Notification interruption policy is injected into the presentation model by
  shell composition. It filters only the popup projection; it cannot mutate the
  host, private wire, Active/Recent retention, or persistent settings. The
  shell's DND-scoped Settings1 bridge drives the policy from confirmed
  snapshots without reversing this dependency; it fails quiet before baseline
  and retains the last confirmed value across service loss.
  See
  [ADR-0010](../adr/0010-inject-shell-notification-interruption-policy.md).
- Per-application notification preferences use one shared strict codec over
  the public `services.notificationPolicies` Settings1 value. Settings obtains
  desktop-entry identities from the public ApplicationCatalog scanner; the
  shell bridge applies only exact confirmed snapshots to a separate presenter
  policy. Producer-supplied desktop-entry hints match preferences only and
  grant no authority. Mute filters popups and sound while Active/Recent remain;
  platform sound requests are gated by mute, interruption policy, and lock
  privacy. No notification host or private wire changes. See
  [ADR-0255](../adr/0255-persist-per-application-notification-policies-through-settings1.md).
- Session lock observation is a separate public service-client boundary. It
  authenticates the common unique owner of the QindaQt compositor and both
  KScreenLocker names against the supervisor-provisioned KWin PID, then drives
  an injected privacy decision. Privacy denial outranks interruption policy,
  clears every notification projection, and never grants applet or shortcut
  authority. See
  [ADR-0011](../adr/0011-gate-notifications-on-authenticated-lock-state.md).
- The clipboard history model is a pure volatile boundary that the resident
  Clipboard1 host composes with Wayland `ext-data-control-v1` transport and
  authenticated lock state; the model itself never touches transport or
  persistence, payload bytes leave it only through an explicit promote, and
  privacy denial purges content behind a generation fence. See
  [Clipboard service](clipboard-service.md) and
  [ADR-0031](../adr/0031-volatile-bounded-clipboard-history.md).
- Built-in applet QML receives a purpose-specific shell facade, never a general
  shell controller or service model. The notification-center entry can request
  a center toggle and observe open plus read-only Do Not Disturb state, but it
  cannot change interruption policy and receives no notification records,
  operations, or service authority. Its manifest therefore requests no
  capabilities.
- The Power applet receives only its shell-private controller over the public
  PowerClient plus the purpose-built `SessionActionsClient`. Manifest/policy
  `power.read` and `power.control` decisions gate Power1 observation and
  mutation separately. Session buttons consume only typed client facts and
  methods; the renderer never sees a bus, service implementation, upstream
  daemon, or reusable general-power object.
- The Bluetooth applet receives only its shell-private controller over the
  public `BluetoothClient`. Manifest/policy `bluetooth.read` and
  `bluetooth.control` grants gate observation and mutation independently. Its
  controller owns one bounded caller-scoped discovery lease, releases it on
  popup close/teardown, and exposes only public prompt truth plus
  confirmation/cancellation; it exposes no pair initiation, trust, key, PIN,
  address, or BlueZ surface. See [Bluetooth applet](../shell/bluetooth-applet.md).
- The Audio applet receives only its shell-private controller over the
  public `AudioClient`. Manifest/policy `audio.read` and `audio.control`
  grants gate observation and mutation independently; the controller clears
  stale truth and pending operations on exact-owner replacement without
  replay, and exposes no PipeWire, WirePlumber, stream-move,
  default-device, or service-internal surface. See
  [Audio applet](../shell/audio-applet.md).
- The Global Menu applet receives only `GlobalMenuAppletAccess`. Its
  composition borrows the shell's existing `ShellWindowActionsClient`, owns
  AppMenu registrar residency, and joins projected PID/window/menu facts to an
  exact dbusmenu owner. Manifest/policy `global-menu.read` gates observation;
  `windows.activate` remains denied. The QML module sees neither bus nor
  compositor transport. See [Global application menu](../shell/global-menu.md).
- The Clipboard applet receives only its shell-private controller over the
  injected `ClipboardClientInterface` seam. The shell composition owns the
  public Clipboard1 client/transport, borrows its scoped Settings1 client, and
  admits history only with exact user-override consent. Manifest/policy `clipboard.read`
  and `clipboard.write` decisions gate observation and mutation separately;
  the renderer never sees the C0 model, a transport, or a reusable
  general-clipboard object. See [Clipboard applet](../shell/clipboard-applet.md).
- The Status Notifier applet receives only its shell-private controller over
  the injected `StatusNotifierSourceInterface` seam. The shell composition
  owns the S1 watcher service and the S2 monitor adapter (registry, item
  monitor, icon renderer) on the shell's session bus and routes the
  degradation acknowledgement through the seam. Manifest/policy
  `status-items.read` and `status-items.activate` decisions gate observation
  and intent dispatch separately; the renderer never sees the registry, a
  connection, or a bus endpoint. See
  [Status notifier tray](../shell/status-tray.md).
- Shell-wide presentation shortcuts are shell-owned actions registered through
  a private KF6 GlobalAccel adapter. KGlobalAccel/KWin owns conflict resolution
  and user remapping; neither profile data nor applet QML may register or
  reclaim those bindings. This focused dependency is accepted in
  [ADR-0009](../adr/0009-use-kglobalaccel-for-shell-shortcuts.md).
- Applets and applications use the SDK and public IPC. They do not include shell
  private headers or assume a specific panel implementation.
- The Terminal application is the only consumer of `qtermwidget6`; the library
  is mandatory for the terminal target, privately linked and invisible to
  every other module, and its integration contract — including the
  application-owned child-PTY bridge — is pinned in
  [ADR-0040](../adr/0040-own-terminal-child-pty-and-bridge-through-teletype.md)
  (superseding ADR-0030).
- The shell's desktop menu depends on File Manager only through the
  values-only `qindaqt_file_manager_menu_catalog` target rooted at
  `src/apps/file_manager/public` (menu titles, action labels, descriptions,
  shortcuts, and the application's title, entry id, and icon), which File
  Manager's own AppShell catalog also projects
  ([ADR-0260](../adr/0260-show-the-file-managers-menu-when-no-application-is-active.md)).
  It never links File Manager support code or the desktop file boundary.
  The desktop surface's menus read the same catalog for their words
  ([ADR-0273](../adr/0273-integrate-the-file-manager-with-the-desktop-like-finder.md)).
- Desktop-scoped code depends only on the isolated
  `qindaqt_file_manager_desktop_boundary` target rooted at
  `src/apps/file_manager/public`
  (`FileBoundary`'s local listing, bounded file launch, identity-fenced folder
  open in QindaQt File Manager, the reveal that hands Get Info, Open With and
  New File to File Manager, and mutation-controller composition) and on the
  values-only menu catalog above. It never imports File Manager's
  `model/**`, `mutation/**`, or `app_shell/**` headers directly and never
  links the full File Manager support target; those remain File Manager's
  private controllers. See [File
  Manager](../apps/file-manager.md#public-desktop-file-boundary).
- Terminal search admission/counting and link detection/open policy remain
  qtermwidget-free application components. Only the confined adapter maps an
  admitted query to the pinned renderer search surface or extracts its bounded
  live-screen tail; only the application-owned opener may confirm and dispatch
  one absolute-program argv request. Neither extension changes PTY ownership.
- Font discovery and typography preferences follow the F0 pure boundary plus
  the F1 composition seam: only `src/services/font_discovery` links
  fontconfig, tests inject their configuration and directories so host font
  state is never consulted, and confirmed Settings1 `fonts.*` values reach
  first-party applications only through the coordinator bridge and the guarded
  pre-`QGuiApplication` session bootstrap composition. See
  [Font preferences](font-preferences.md),
  [ADR-0047](../adr/0047-pure-font-catalog-and-preference-boundary.md), and
  [ADR-0067](../adr/0067-confine-fontconfig-behind-font-discovery.md).
- Tests use public APIs first. Input-injection providers/devices, fake-device
  creation, output forcing, and similar backdoor authority must be absent from
  normal production sessions and clearly named as test interfaces. A versioned
  public method may remain present for contract tests only when normal sessions
  advertise it disabled and reject it before parsing or changing state.

Cross-process contracts carry explicit version, error, timeout, and restart
semantics. Persisted formats carry a schema version and migration tests. A new
dependency crossing these directions requires an ADR.

The concrete session/compositor boundary and current runtime qualifications are
documented in [Compositor and session integration](compositor-session.md). The
experimental D-Bus payload is documented separately in the
[Compositor1 reference](../reference/compositor-control-v1.md).

## Decomposition rules

Keep data model, mutation policy, serialization, IPC adaptation, and visual
presentation separate. A controller may orchestrate collaborators but may not
also become their storage, renderer, and platform adapter. Split components
when they gain a second reason to change; line-count limits in root
`AGENTS.md` are a final warning, not the definition of modularity.

Future-agent comment conventions and interface documentation requirements are
in [Coding practices](../development/coding-practices.md). Changes to these
boundaries follow the [documentation policy](../contributing/documentation-policy.md).

The application `Controls::applicationIcon` boundary and QML `Icon` are
GUI-thread asset lookup/presentation, with an embedded catalog fallback. They
are separate from the shell icon runtime. `MaterialSurface` uses local layers,
not backdrop capture. AppAppearance projects explicitly subscribed, confirmed
font/accessibility preferences through public QST inputs. See
[ADR-0109](../adr/0109-use-pearl-and-smoked-plum-app-materials.md).

The [Qt platform theme](qt-platform-theme.md) owns only standard palette, font,
icon and scheme projection for ordinary Qt consumers. Its pure projection uses
public ThemeSpec/QST; only the QPA plugin links matching `Qt6::GuiPrivate` and
observes the existing public Settings1 client. It writes no configuration,
implements no QStyle and adds no KDE appearance dependency. Platform services
remain delegated to Qt's generic base theme, except that a D-Bus menubar is
requested only while the AppMenu registrar has an owner
([ADR-0130](../adr/0130-window-attached-menus-without-a-global-menu.md)). See
[ADR-0115](../adr/0115-share-appearance-through-qt-platform-theme.md).

The shared `services/streaming_preferences` boundary owns the three scoped
Settings1 OBS preferences and confirmed-write state. Settings Streaming and
the shell OBS applet consume this service; neither reaches into the other's
UI or private composition. The installed OBS login helper consumes the same
read-only baseline and is started solely by session autostart (ADR-0248).

The TaskList applet's `KeyedRowModel` is a GUI-thread presentation adapter over
bounded row snapshots. DesktopControls consumes it through its existing public
TaskList applet dependency; both controllers retain domain policy and intent
fencing. The adapter owns only copied row data and incremental model signals
([ADR-0278](../adr/0278-retain-dock-delegates-by-presentation-identity.md)).

## Native lock preferences

`src/services/lock_preferences` owns the four native preference values, exact
SettingsClient snapshot decoding/provider and pure bounded legacy import planner
([ADR-0308](../adr/0308-native-lock-preferences-and-atomic-import.md)). Its public
boundary depends on Qt Core and SettingsClient, has borrowed same-thread lifetime,
and exposes no lock, timer, QML or persistence authority. SettingsService alone
owns the source path and atomic repository commit after winning Settings1.
Native policy and the separately migrated Settings UI consume this public
boundary; they do not edit legacy configuration or private repository state.


## Public ordinary attachment and idle

`src/platform/compositor_attachment` owns public same-thread ordinary
session/compositor identity/lifetime binding with constructor-visible caller
session admission, daemon owner/PID, kernel ordinary socket/PIDFD and optional
independent peer expectation. `src/platform/idle_observation` owns readonly
single-seat standard idle observation over the transferred ordinary FD and
borrowed live-lineage callback. Their public headers require Qt Core/DBus or Qt
Core respectively; platform syscalls and libwayland are private implementations.
See [ADR-0305](../adr/0305-public-ordinary-compositor-attachment.md),
[ADR-0307](../adr/0307-public-ordinary-fd-idle-observation.md) and
[compositor attachment](compositor-attachment.md). Neither module owns caller
first-owner/legacy policy, persistence, input synthesis, privileged locker FD,
authentication, RequestLock, sleep or unlock. Consumers migrate independently;
no consumer may include another daemon’s private attachment/idle header.

`src/platform/recovery_backoff` (LGPL) owns the shared bounded retry schedule
and its injectable one-shot timer port (`QindaQt::RecoveryBackoff`), Qt Core
only. The attachment's liveness is event-driven and it re-attaches a retained
selection on that schedule; getters make no bus call and admission callbacks
must not either. The lock-state monitor, logind sleep transport and Display1
runtime use the same schedule, as do the session supervisor's optional children
and its notification host ([ADR-0445](../adr/0445-recover-every-session-component-without-ending-the-session.md)).
It owns no bus, process or policy state. See
[ADR-0379](../adr/0379-make-session-liveness-event-driven-and-self-healing.md)
and [session resilience](session-resilience.md).

`src/platform/service_watchdog` (LGPL) owns the keep-alive ping and the bus-loss
exit (`QindaQt::ServiceWatchdog`), Qt Core and Qt DBus only. `SystemdWatchdog`
reads the `sd_watchdog_enabled` contract from the environment and sends
`WATCHDOG=1` to `$NOTIFY_SOCKET` from a timer on the thread that owns it. A
resident service engages it just before `exec()`, on the thread that serves its
D-Bus requests, and its unit sets `WatchdogSec=`. The same class pings an
inherited descriptor instead (`engageOnDescriptor`), which is how
`qindaqt-shell` proves its GUI thread is running to `qindaqt-session`.
`exitOnBusLoss` ends a process with status 75 when its bus connection is lost, so
a unit's `Restart=on-failure` brings it back; status 0 would be "finished". The
library makes no bus call, owns no process or policy state and does nothing when
nobody is watching. The unit and the program are checked together by
`qindaqt.unit-recovery-policy`. See
[ADR-0445](../adr/0445-recover-every-session-component-without-ending-the-session.md)
and [session resilience](session-resilience.md).

## Programmable input actions

`src/input_actions` owns generic binding/macro values, strict codecs, atomic
macro persistence and a GUI-thread runner over a borrowed `MacroOutput`.
Controller policy aliases its public Binding. The controller KWin plugin
composes the InputActions1 endpoint and shared input sink; Settings uses borrowed
asynchronous JSON ports and never reads those files or platform internals.
The existing Shortcuts1 client owns the asynchronous native shortcut lease, with native readback and the existing compatibility
release-only operation for safe teardown.
See [Input actions](input-actions.md) and
[ADR-0427](../adr/0427-share-programmable-input-actions-and-controller-layers.md).

## Controller desktop input

`src/controllers` owns validated controller-page profile values, atomic profile persistence,
Linux game-consumer observation, SDL3 sampling and its independent KWin plugin.
Its policy target exposes only value types and validation to Settings. The
runtime borrows an input sink; the compositor sink owns key/button reference
counts with modifiers surrounding mouse holds, and exact-owner Voice1 dictation
and command hold requests. The runtime owns the persistent gyro-toggle action;
DualSense has separate family defaults. Settings Input uses its
asynchronous `ControllerPort` and authoritative Controllers1 snapshots;
models and QML never access SDL, process descriptors, compositor internals or
profile files. The Input route owns the picture catalog and its local
per-controller presentation preference under
[ADR-0455](../adr/0455-map-controller-controls-from-device-pictures.md).
[Controller input](controller-input.md) and
[ADR-0347](../adr/0347-controller-desktop-integration.md) define the contract.

## Semantic grouping

The [semantic grouping planner](window-management-commands.md#atomic-grouping-and-addressed-focus)
is a transport-free Qt Core/Hybrid boundary below the compositor executor. It
selects one ownership mutation and includes moved-tab activation in its candidate;
consumers do not edit Core pages or activate again after scene publication.
It remains internal to the product build because Hybrid has no installed export.


### Voice credential configuration

`QindaQt::VoiceConfiguration` is the optional public VoiceConfiguration1 values,
strict codec, owner/revision client and passive Qt transport boundary. Settings
borrows it through a small credential model; its composition owns transport
lifetime and confirmed Voice admission. No desktop module reads a keyring or
constructs a transcription engine. The headless provider owns native secure
storage and asynchronous credential reload, separately from unchanged Voice1.
See [Voice input](voice-input.md#secure-provider-credential-configuration) and
[ADR-0364](../adr/0364-configure-voice-credentials-through-provider-owned-secure-storage.md).

## Shared saver presentation

| Module | Responsibility | Dependencies and limits |
| --- | --- | --- |
| `src/platform/system_telemetry` | Blocking aggregate Linux reader plus one coalesced worker and read-only GUI model | Qt Core and bounded proc/sysfs reads on the worker; no process inventory, compositor, QML, settings or network requests |
| `src/screensaver_runtime` | Shared declared option model, frame clock/cadence policy, per-output display readings and passive visual composition with optional plain-value scene telemetry/age projection | Public DesktopControls catalog, SettingsClient, SystemTelemetry and a read-only current-owner PowerClient for automatic cadence; Qt Quick/Gui/Qml. No power mutations, authentication or compositor-private interfaces. Native hosts only load catalog-trusted package scenes |
| `src/screensaver_animation` | Passive bounded shot/pose and successor/layout evaluation, nonmutating coherent pose inspection, two-slot identity/readiness policy, registered drawing levels and world-anchor motion channels, projected planes and painted-cel graphics; noninstalled local authoring tool | Qt Core/QML/Quick, build-time ShaderTools; consumes host time and optional scene asset-readiness projection for offline export. Installed library: no image I/O in residency policy, telemetry, authentication, settings authority, process launch or media decoder. Only the source Studio may invoke the fixed local artwork validator during explicit save. Optional offline numerical registration reads PNGs without editing them. See [native authoring](../development/screensaver-authoring.md) |

See [Screensaver runtime](screensaver-runtime.md), [ADR-0400](../adr/0400-discover-packaged-saver-scenes-and-options.md)
and [ADR-0404](../adr/0404-sample-aggregate-telemetry-off-the-render-thread.md).

Themes also owns LiveThemeCatalog/ThemeDirectoryWatcher, the bounded validated
definition lifecycle shared by application appearance, shell and Settings
([ADR-0403](../adr/0403-edit-personal-themes-and-reload-valid-definitions.md)).
Personal theme files are user appearance data, not Settings service storage,
executable plugins or trusted screensaver packages.
