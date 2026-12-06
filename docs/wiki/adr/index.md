# Architecture decision records

Architecture decision records (ADRs) preserve durable choices and their
tradeoffs so future agents do not have to reconstruct them from code. The
[documentation policy](../contributing/documentation-policy.md) defines when to
create or supersede one; start from the [ADR template](template.md).

| ADR | Status | Decision |
| --- | --- | --- |

Numbers are never reused, including for rejected or superseded records. A gap
may be reserved by another coordinated outcome and is not available for reuse;
integration retains every accepted decision in numeric order.










| [ADR-0001](0001-use-kwin-as-compositor-base.md) | Accepted | Use a small downstream KWin integration as the compositor base |
| [ADR-0002](0002-native-qindaqt-applet-api.md) | Accepted | Define a native, capability-declared QindaQt applet API |
| [ADR-0003](0003-docs-as-code.md) | Accepted | Maintain the project wiki and ADRs as repository source |
| [ADR-0004](0004-process-local-hybrid-topology.md) | Accepted; chrome portion superseded | Keep Hybrid topology process-local and compose member plus shared chrome |
| [ADR-0005](0005-scene-resident-hybrid-chrome.md) | Accepted | Render shared Hybrid chrome as a member-anchored scene item |
| [ADR-0006](0006-profile-global-applet-identity.md) | Accepted | Make applet instance identity global within a layout profile |
| [ADR-0007](0007-layer-shell-panel-surfaces.md) | Accepted | Use LayerShellQt behind a QindaQt panel-surface boundary |
| [ADR-0008](0008-lean-notification-service.md) | Accepted | Own a bounded QtDBus notification service without Plasma runtime |
| [ADR-0009](0009-use-kglobalaccel-for-shell-shortcuts.md) | Accepted | Use KGlobalAccel for user-remappable shell-wide shortcuts |
| [ADR-0010](0010-inject-shell-notification-interruption-policy.md) | Accepted; lifetime/UI clause superseded | Inject notification interruption policy on the shell side |
| [ADR-0011](0011-gate-notifications-on-authenticated-lock-state.md) | Accepted | Gate full notification presentation on owner/PID-authenticated KWin lock state |
| [ADR-0012](0012-persist-notification-quieting-through-settings1.md) | Accepted | Persist notification quieting through an activatable Settings1 authority |
| [ADR-0013](0013-own-qst1-semantic-tokens.md) | Accepted | Own QST-1 derivation and isolate optional Kirigami reuse behind adapters |
| [ADR-0014](0014-confine-wireplumber-to-glib-worker.md) | Accepted | Confine libwireplumber/GObject ownership to a dedicated GLib worker |
| [ADR-0015](0015-qualify-function-before-resource-refinement.md) | Accepted | Qualify the isolated virtual desktop before tightening its initial resource ceiling |
| [ADR-0016](0016-display1-transaction-authority.md) | Accepted | Make Display1 the QindaQt display-transaction authority while KWin owns live state and restore |
| [ADR-0017](0017-persistent-output-identity.md) | Accepted | Derive privacy-preserving persistent output identities with explicit ambiguity |
| [ADR-0019](0019-restart-the-production-shell-once.md) | Superseded | Restart the production shell once per compositor session |
| [ADR-0020](0020-authenticate-private-live-evidence.md) | Accepted | Authenticate a private, read-only live-session evidence boundary |
| [ADR-0021](0021-isolate-controls-visual-rows.md) | Accepted | Isolate every Controls visual row in its own process |
| [ADR-0022](0022-keep-text-documents-local-and-atomic.md) | Accepted | Keep Text Editor documents local, optimistic, and atomically persisted |
| [ADR-0023](0023-split-power-authority-across-service-and-shell.md) | Accepted | Split platform power observation from shell-owned session-action authority |
| [ADR-0024](0024-route-brightness-through-power1.md) | Accepted; write route superseded by ADR-0024 | Route fail-closed internal brightness through a Power1 provider |
| [ADR-0025](0025-arbitrate-session-bound-power1-activation.md) | Accepted | Arbitrate session-bound Power1 activation without reciprocal takeover |
| [ADR-0026](0026-contain-virtual-desktop-qualification.md) | Accepted | Contain integrated virtual desktop qualification in a private namespace and exact stage |
| [ADR-0027](0027-extract-a-narrow-first-party-application-shell.md) | Accepted | Extract a narrow first-party application shell without domain or platform authority |
| [ADR-0028](0028-compose-appearance-settings-through-settings1.md) | Accepted | Compose the Appearance settings route through Settings1 and QST-1 |
| [ADR-0029](0029-file-manager-bounded-local-launch.md) | Accepted | Open File Manager files through a bounded local launch intent |
| [ADR-0030](0030-confine-qtermwidget-behind-terminal-adapter.md) | Superseded by ADR-0030 | Confine the qtermwidget6 VT/rendering dependency behind the Terminal rendering adapter |
| [ADR-0031](0031-volatile-bounded-clipboard-history.md) | Accepted | Keep the clipboard history volatile, bounded, and fail-closed |
| [ADR-0032](0032-status-notifier-exact-owner-foundation.md) | Accepted | Key the status-notifier tray on exact unique-name owners |
| [ADR-0033](0033-canonical-menu-model-and-authenticated-menu-ownership.md) | Proposed | Own a canonical menu model with authenticated active-window menu ownership |
| [ADR-0037](0037-keep-pairing-and-trust-authority-in-bluez.md) | Accepted | Keep Bluetooth pairing and trust authority in BlueZ; defer Agent1 pairing |
| [ADR-0040](0040-own-terminal-child-pty-and-bridge-through-teletype.md) | Accepted | Own the Terminal child PTY and bridge it through the qtermwidget teletype |
| [ADR-0041](0041-adopt-flow-team-delivery-loop.md) | Accepted | Use workgroup queues, exact review loops, prompt integration, and capacity refill |
| [ADR-0042](0042-launcher-model-without-execution.md) | Accepted | Keep the launcher a pure model whose launch intents never execute |
| [ADR-0043](0043-isolate-the-customization-editor-domain.md) | Accepted | Isolate the customization editor domain as its own module |
| [ADR-0044](0044-inject-task-list-facts-into-the-shell.md) | Accepted | Inject immutable task-list facts rather than importing compositor internals |
| [ADR-0045](0045-fence-network1-pure-boundary.md) | Accepted | Fence Network1 owner, lineage, lease, secret, and pure-module contracts |
| [ADR-0046](0046-display-color-c0-model-boundary.md) | Proposed | Keep display color as a pure bounded model first |
| [ADR-0047](0047-pure-font-catalog-and-preference-boundary.md) | Accepted | Pure Font F0 catalog, preference, and bootstrap boundary |
| [ADR-0048](0048-settings-center-navigation-and-route-ownership.md) | Accepted | Keep Settings navigation typed and route authority local |
| [ADR-0049](0049-capture-private-parent-framebuffer.md) | Accepted | Capture one private Weston parent framebuffer after private-seat interaction |
| [ADR-0050](0050-direct-kde-output-management-writer.md) | Accepted | Use a direct bounded KDE public output-management writer |
| [ADR-0051](0051-persist-display-journal-in-injected-state-root.md) | Accepted | Persist canonical Display1 recovery truth in one injected user-state directory |
| [ADR-0052](0052-confine-networkmanager-behind-network1.md) | Accepted | Confine libnm, credentials, and upstream-owner replacement behind resident Network1 |
| [ADR-0053](0053-compose-display1-from-authenticated-runtime-authorities.md) | Accepted | Compose Display1 from explicit journal, Wayland-peer, lock, writer, and logind authorities |
| [ADR-0054](0054-export-appearance-through-the-standard-settings-portal.md) | Accepted | Export confirmed Settings1/QST appearance through the standard Settings portal backend |
| [ADR-0055](0055-compose-network-settings-through-network1.md) | Accepted; radio clause superseded by ADR-0251 | Compose Network settings through public Network1 without credential authority |
| [ADR-0056](0056-adopt-standard-appmenu-dbusmenu-transports.md) | Accepted | Adopt standard AppMenu/dbusmenu transports behind proof-bound ownership |
| [ADR-0057](0057-reach-bluez-through-direct-qtdbus-behind-adapter-backend.md) | Accepted | Reach BlueZ through injected direct QtDBus while preserving BlueZ authority |
| [ADR-0058](0058-isolate-clipboard-capture-in-a-volatile-host.md) | Accepted | Isolate clipboard capture and payloads in a volatile resident host |
| [ADR-0059](0059-route-unimplemented-portal-families-explicitly.md) | Accepted | Route unimplemented portal families through an explicit fail-closed table |
| [ADR-0060](0060-confine-production-power-upstreams.md) | Accepted | Confine production power upstreams behind injected adapters |
| [ADR-0061](0061-authenticate-shell-window-actions-by-panel-owner.md) | Accepted | Authenticate shell window actions by the exact panel Wayland owner PID |
| [ADR-0062](0062-bound-launcher-execution-behind-injected-seams.md) | Accepted | Bound launcher execution behind injected seams |
| [ADR-0063](0063-project-authenticated-active-window-identity.md) | Accepted | Project authenticated active-window identity to the exact shell owner |
| [ADR-0064](0064-confine-file-mutation-to-identity-checked-local-authority.md) | Accepted | Confine File Manager mutation to identity-checked local authority |
| [ADR-0065](0065-persist-text-editor-path-inventory.md) | Accepted | Persist only Text Editor's bounded path inventory |
| [ADR-0066](0066-discover-icc-profiles-from-injected-roots-and-persist-assignments-through-settings1.md) | Accepted | Discover ICC profiles from injected roots and persist assignments through Settings1 |
| [ADR-0067](0067-confine-fontconfig-behind-font-discovery.md) | Accepted | Confine fontconfig behind the Font F1 discovery provider |
| [ADR-0068](0068-compose-first-party-menu-export-through-appshell.md) | Accepted | Compose first-party menu export through an opt-in AppShell transport boundary |
| [ADR-0069](0069-confine-network-credential-entry.md) | Accepted | Confine network credential entry to a separate secret agent |
| [ADR-0070](0070-confine-session-actions-behind-authenticated-boundaries.md) | Accepted | Confine logout, lock, and machine power actions behind authenticated boundaries |
| [ADR-0071](0071-publish-and-prove-shell-token-readiness.md) | Accepted | Publish QST-1 before shell QML and prove readiness at boot |
| [ADR-0072](0072-shell-iconography-confined-xdg-icon-themes.md) | Accepted | Shell iconography over confined XDG icon themes |
| [ADR-0073](0073-publish-atomic-authenticated-task-facts.md) | Accepted | Publish atomic task facts only to the authenticated production shell |
| [ADR-0074](0074-compose-shell-preferences-through-settings1.md) | Accepted | Compose shell layout and token preferences through Settings1 |
| [ADR-0075](0075-desktop-controls-and-workspaces.md) | Proposed | Compose desktop controls over bounded shell facades |
| [ADR-0076](0076-register-launcher-persistence-in-panel-settings.md) | Accepted; pinned list superseded by ADR-0265 | Register launcher persistence in panel settings |
| [ADR-0077](0077-acknowledge-global-menu-hosting-before-hiding-local-menus.md) | Accepted | Acknowledge global menu hosting before hiding local menus |
| [ADR-0078](0078-own-wallpaper-surfaces-in-the-shell.md) | Accepted | Own wallpaper surfaces in the shell |
| [ADR-0079](0079-own-welcome-presentation-preference-locally.md) | Accepted | Own Welcome preference locally and supervision in session |
- [ADR-0080: Resolve first-party appearance from confirmed Settings1 preferences](0080-resolve-first-party-appearance-from-settings.md)
- [ADR-0081: Project confirmed appearance into native and grouped chrome](0081-project-confirmed-appearance-into-window-chrome.md)
- [ADR-0082: Publish the current session activation environment](0082-publish-session-activation-environment.md)
- [ADR-0083: Apply saved color profiles through public output management](0083-apply-saved-color-profiles-through-public-output-management.md)
- [ADR-0084: Own the desktop shortcut note on wallpaper surfaces](0084-own-the-desktop-shortcut-note-on-wallpaper-surfaces.md)
- [ADR-0085: Pre-empt KWin's native custom-tile from an early, narrow input filter](0085-early-late-shift-takeover-filter.md)
- [ADR-0086: Route GlobalShortcuts only to a verified backend](0086-route-globalshortcuts-only-to-a-verified-backend.md)
- [ADR-0087: Deliver agent and Gabbee input through the RemoteDesktop portal](0087-agent-input-via-remotedesktop-portal.md)
- [ADR-0088: Scope the KDE portal compatibility identity to its backend process](0088-enable-kde-remote-desktop-for-qindaqt.md)
- [ADR-0089: Present task switching through KWin's native model](0089-present-task-switching-through-kwins-native-model.md)
- [ADR-0090: Keep File Manager bookmarks in an app-local bounded state file](0090-keep-file-manager-bookmarks-app-local.md)
- [ADR-0091: Configure KScreenLocker preferences through a narrow Settings adapter](0091-configure-kscreenlocker-preferences-through-settings.md)
- [ADR-0092: Project the confirmed palette into QindaQt compositor UI](0092-project-confirmed-palette-into-compositor-ui.md)
- [ADR-0093: Acknowledge agent input only after portal acceptance](0093-acknowledge-agent-input-portal-acceptance.md)
- [ADR-0094: Refresh resident Wayland-connected services at session entry](0094-refresh-resident-wayland-session-services.md)
- [ADR-0095: Use KSyntaxHighlighting for editor presentation](0095-use-ksyntaxhighlighting-for-editor-presentation.md)
- [ADR-0096: Package bundled applications with Portage](0096-package-bundled-apps-with-portage.md)
- [ADR-0097: Separate workspace slots from live windows](0097-separate-workspace-slots-from-live-windows.md)
- [ADR-0098: Gate releases on the exact native compositor stack](0098-gate-releases-on-the-exact-native-compositor-stack.md)
- [ADR-0099: Shade containers by hiding member content](0099-shade-whole-containers-by-hiding-member-content.md)
- [ADR-0100: Own desktop essentials in a session process](0100-own-desktop-essentials-in-a-session-process.md)
- [ADR-0101: Launch workspace applications through desktop entries](0101-launch-workspace-apps-through-desktop-entries.md)
- [ADR-0102: Adopt restored layouts atomically](0102-adopt-restored-layouts-atomically.md)
- [ADR-0103: Preserve the compositor session during shell recovery](0103-paced-shell-recovery.md)
- [ADR-0104: Serialize production shell rendering](0104-serialize-shell-rendering.md)
- [ADR-0105: Delegate idle display-off to PowerDevil](0105-delegate-idle-display-off-to-powerdevil.md)
- [ADR-0106: Accept an equivalent Gentoo Power Profiles provider](0106-accept-equivalent-power-profiles-provider.md)
- [ADR-0107: Delegate Print to Spectacle](0107-delegate-print-to-spectacle.md) (superseded by ADR-0289)
- [ADR-0108: Compose System Monitor from detachable views](0108-compose-system-monitor-from-detachable-views.md)
- [ADR-0109: Pearl and Smoked Plum materials](0109-use-pearl-and-smoked-plum-app-materials.md)
- [ADR-0110: Ordinary editor windows](0110-own-editor-documents-in-ordinary-windows.md)
- [ADR-0111: bound file previews and consume public icons](0111-bound-file-previews-and-consume-public-icons.md)
- [ADR-0112: terminal protocol palette](0112-terminal-protocol-palette.md)
- [ADR-0114: actionable status notifier menus](0114-status-notifier-actionable-menus.md)
- [ADR-0115: share appearance through Qt platform theme](0115-share-appearance-through-qt-platform-theme.md)
- [ADR-0116: build bundled applications on stock Qt 6](0116-build-bundled-applications-on-stock-qt6.md)
- [ADR-0117: veto native resize for container members](0117-veto-native-resize-for-container-members.md)
- [ADR-0118: user task-order overlay and panel quick settings](0118-user-task-order-overlay-and-panel-quick-settings.md)
- [ADR-0119: authenticated window-preview channel](0119-authenticated-window-preview-channel.md)
- [ADR-0120: panel translucency and blur](0120-panel-translucency-and-blur.md)
- [ADR-0121: real iconography in the Settings Customize route](0121-real-iconography-in-the-settings-customize-route.md)
- [ADR-0122: adopt saved layout preferences live](0122-adopt-saved-layout-preferences-live.md)
- [ADR-0123: a Voicemeeter-class audio graph on PipeWire primitives](0123-voicemeeter-class-audio-graph-on-pipewire.md)
- [ADR-0124: add the QindaQt Bliss Luna option set](0124-add-qindaqt-bliss-luna-option-set.md)
- [ADR-0125: host desktop-zone applets on the desktop surface](0125-host-desktop-zone-applets.md)
- [ADR-0126: ignore user-override entries the schema cannot normalize](0126-ignore-user-overrides-the-schema-cannot-normalize.md)
- [ADR-0127: preview window chrome and the Qt toolkit through one painter](0127-preview-window-chrome-and-toolkit-through-one-painter.md)
- [ADR-0128: add the Settings Accessibility route](0128-accessibility-settings-route.md)
- [ADR-0129: configure window and container chrome through Appearance](0129-configure-window-and-container-chrome.md)
- [ADR-0130: attach menus to windows when the layout has no global menu](0130-window-attached-menus-without-a-global-menu.md)
- [ADR-0131: contained windows keep a handlebar; the wheel rolls chrome up](0131-contained-window-handlebar-and-wheel-roll-up.md)
- [ADR-0132: finish session locking on KWin's locker and PowerDevil's actions](0132-finish-session-locking.md)
- [ADR-0133: route every portal family explicitly](0133-route-every-portal-family.md)
- [ADR-0134: own input and shortcut settings through KWin and kglobalaccel](0134-input-and-shortcut-settings.md)
- [ADR-0135: gnome-keyring is the Secret Service provider](0135-gnome-keyring-secret-service.md)
- [ADR-0136: night light through KWin and knighttimed](0136-night-light-through-kwin.md)
- [ADR-0137: File Manager network-location browsing (S5)](0137-file-manager-network-location-browsing.md)
- [ADR-0139: identity borders, focus emphasis, and the rolled-up badge](0139-identity-borders-focus-and-rolled-up-badge.md)
- [ADR-0148: admit internal-panel brightness through Power1](0148-admit-internal-panel-brightness-through-power1.md)
- [ADR-0150: admit immediate external-output brightness through Display1](0150-admit-immediate-external-output-brightness-through-display1.md)
- [ADR-0151: authenticated SMB/SFTP browsing through KIO's standard UI delegate](0151-file-manager-authenticated-network-browsing.md)
- [ADR-0152: remote regular-file opening through KIO's OpenUrlJob](0152-file-manager-remote-file-opening.md)
- [ADR-0153: same-folder remote Rename through KIO's rename()](0153-file-manager-remote-rename.md)
- [ADR-0154: remote New Folder through KIO's mkdir()](0154-file-manager-remote-new-folder.md)
- [ADR-0155: remote Copy To through KIO's copy()](0155-file-manager-remote-copy-to.md)
- [ADR-0156: remote Move To through KIO's move()](0156-file-manager-remote-move-to.md)
- [ADR-0157: remote write-in-place through the session KIOFuse service](0157-file-manager-remote-write-in-place.md)
- [ADR-0158: bootstrap one session bus before the compositor](0158-bootstrap-one-session-bus-before-the-compositor.md)
- [ADR-0159: author distinct decoration presets for every built-in theme](0159-author-distinct-decoration-presets-for-every-builtin-theme.md)
- [ADR-0160: select installed KWin window decorations explicitly](0160-select-installed-kwin-window-decorations.md)
- [ADR-0161: persist and mutate desktop icons behind owned boundaries](0161-persist-and-mutate-desktop-icons.md)
- [ADR-0162: container aspect-ratio lock](0162-container-aspect-ratio-lock.md)
- [ADR-0163: generated container names for the rolled-up badge](0163-generated-container-names-for-the-rolled-up-badge.md)
- [ADR-0164: one shared application catalog behind the file manager applications browser](0164-shared-application-catalog-and-file-manager-applications-browser.md)
- [ADR-0165: workspace picker slots replaced by launched applications](0165-workspace-picker-slots-replaced-by-launched-applications.md)
- [ADR-0166: announce a StatusNotifier host, not only a watcher](0166-announce-a-status-notifier-host.md)
- [ADR-0167: one desktop across every output](0167-one-desktop-across-every-output.md)
- [ADR-0168: a generated container name never displaces a real title](0168-a-generated-name-never-displaces-a-real-title.md)
- [ADR-0169: report the program behind an opaque window class](0169-report-the-program-behind-an-opaque-window-class.md)
- [ADR-0170: judge the KDE portal backend's start by exec, not by a bus name](0170-survive-a-private-session-bus-for-dbus-units.md)
- [ADR-0171: one gain law for the audio console](0171-one-gain-law-for-the-audio-console.md)
- [ADR-0172: Applications is a place, and a docked window can replace itself](0172-applications-is-a-place-and-a-docked-window-can-replace-itself.md)
- [ADR-0173: the mixing-console slice of Audio1](0173-the-mixing-console-slice-of-audio1.md)
- [ADR-0174: meters are a stream, not a snapshot](0174-meters-are-a-stream-not-a-snapshot.md)
- [ADR-0175: virtual strips and buses are nodes the console owns](0175-virtual-strips-and-buses-are-nodes-the-console-owns.md)
- [ADR-0176: the console remembers itself](0176-the-console-remembers-itself.md)
- [ADR-0177: pan is balance on the send](0177-pan-is-balance-on-the-send.md)
- [ADR-0178: a pin is a name, not a handle](0178-a-pin-is-a-name-not-a-handle.md)
- [ADR-0179: the rack is one value per strip](0179-the-rack-is-one-value-per-strip.md)
- [ADR-0180: a bus has a rack too, and a strip hears clean](0180-a-bus-has-a-rack-too-and-a-strip-hears-clean.md)
- [ADR-0181: the tray rides the console](0181-the-tray-rides-the-console.md)
- [ADR-0182: a preset is the console under a name](0182-a-preset-is-the-console-under-a-name.md)
- [ADR-0183: a macro button is a list of console operations](0183-a-macro-button-is-a-list-of-console-operations.md)
- [ADR-0184: the recorder is a stream and a writer thread](0184-the-recorder-is-a-stream-and-a-writer-thread.md)
- [ADR-0185: VBAN is a document and two threads](0185-vban-is-a-document-and-two-threads.md)
- [ADR-0191: write internal brightness through logind](0186-write-internal-brightness-through-logind.md)
- [ADR-0187: Smart lights speak to luminaires from the shell process](0187-smart-lights-speak-to-luminaires-from-the-shell-process.md)
- [ADR-0188: serve the panel start zone first](0188-serve-the-panel-start-zone-first.md)
- [ADR-0189: paint the rolled-up badge label, and size the badge to it](0189-size-the-rolled-up-badge-to-its-label.md)
- [ADR-0190: mirroring is one field on the mirrored output](0190-mirroring-is-one-field-on-the-mirrored-output.md)
- [ADR-0191: a control survives reprojection and owns its value](0191-a-control-survives-reprojection.md)
- [ADR-0192: the KDE portal drop-in must not try to clear `BusName=`](0192-portal-dropin-busname-cannot-be-cleared.md)
- [ADR-0193: a finger is the left button, and a held finger the right](0193-a-finger-is-the-left-button-and-a-held-finger-the-right.md)
- [ADR-0194: a saved network location is a name and a canonical address](0194-saved-network-locations-are-canonical-addresses.md)
- [ADR-0195: one owner per transfer, and a queue for the ones that cross the network boundary](0195-one-owner-per-transfer-and-a-queue-for-the-network.md)
- [ADR-0196: network sign-in belongs to the platform, not to QindaQt](0196-network-sign-in-belongs-to-the-platform.md)
- [ADR-0197: pen displays map themselves and ask once](0197-pen-displays-map-themselves-and-ask-once.md)
- [ADR-0198: File Manager preferences are app-local, exact, and every one of them does something](0198-file-manager-preferences-are-app-local.md)
- [ADR-0199: mount at login is a systemd user unit the file manager writes and nothing more](0199-mount-at-login-is-a-systemd-user-unit-the-app-writes.md)
- [ADR-0200: nearby servers are advisory, opt-in, and only what can be opened](0200-nearby-servers-are-advisory-and-opt-in.md)
- [ADR-0201: one obs-websocket client for the desktop](0201-one-obs-websocket-client-for-the-desktop.md)
- [ADR-0202: QindaQt provisions OBS and owns one secret](0202-qindaqt-provisions-obs-and-owns-one-secret.md)
- [ADR-0203: an ordinary window rolls up to its icon](0203-an-ordinary-window-rolls-up-to-its-icon.md)
- [ADR-0204: the on-screen keyboard is the compositor's input method](0204-the-on-screen-keyboard-is-the-compositors-input-method.md)
- [ADR-0205: touch edges and touch preferences belong to the compositor](0205-touch-edges-and-touch-preferences-belong-to-the-compositor.md)
- [ADR-0206: a theme authors surfaces, radii and motion, not only colors](0206-theme-schema-v2-surfaces-motion-and-decoration-themes.md)
- [ADR-0207: a decoration theme is its own document](0207-decoration-themes-are-their-own-documents.md)
- [ADR-0208: console buses are OBS sources](0208-console-buses-are-obs-sources.md)
- [ADR-0209: `windowManagement.*` is bridged into kwinrc by the session, live](0209-bridge-window-management-settings-into-kwinrc.md)
- [ADR-0210: add the Windows & workspaces Settings route over the live keys only](0210-windows-and-workspaces-settings-route.md)
- [ADR-0211: the clock and region page acts on the platform's own services](0211-the-clock-and-region-page-acts-on-the-platforms-own-services.md)
- [ADR-0212: quiet hours are a window the settings service owns](0212-quiet-hours-are-a-window-the-service-owns.md)
- [ADR-0213: host the customization editor live in the shell](0213-host-the-customization-editor-live-in-the-shell.md)
- [ADR-0214: the startup applications route shadows, never edits, system entries](0214-startup-applications-route.md)
- [ADR-0215: the idle screensaver is decoration, and never a lock](0215-the-idle-screensaver-is-decoration-not-a-lock.md)
- [ADR-0216: the locker draws the screensaver, so a locked session keeps showing it](0216-the-locker-draws-the-screensaver.md)
- [ADR-0226: configure the screen saver](0226-configure-the-screen-saver.md)
- [ADR-0218: use QindaTK and Poppler for the image/PDF viewer](0218-use-qindatk-and-poppler-for-the-viewer.md)
- [ADR-0219: share completed work through qinda](0219-share-completed-work-through-qinda.md)
- [ADR-0220: Rebuild the System Monitor on QindaTK as a dock dashboard](0220-rebuild-the-system-monitor-on-qindatk.md)
- [ADR-0221: One owner for panel popup placement](0221-one-owner-for-panel-popup-placement.md)
- [ADR-0222: QQ_Term is the desktop terminal](0222-qq-term-is-the-desktop-terminal.md)
- [ADR-0223: One stock profile per distinct feel](0223-one-stock-profile-per-distinct-feel.md)
- [ADR-0224: Name the presentations a layout asks for](0224-name-the-presentations-a-layout-asks-for.md)
- [ADR-0225: configure the login screen from Settings through a polkit-gated helper](0225-configure-the-login-screen.md)
- [ADR-0227: The audio console on QindaTK](0227-the-audio-console-on-qindatk.md)
- [ADR-0228: bundled wallpapers resolve beyond PNG](0228-bundled-wallpapers-resolve-beyond-png.md)
- [ADR-0229: proxy the legacy XEmbed tray into StatusNotifier items](0229-proxy-the-xembed-tray-into-status-notifier-items.md)
- [ADR-0230: name and picture the game behind a launcher class](0230-name-and-picture-the-game-behind-a-launcher-class.md) — superseded in part by ADR-0384 (thread confinement)
- [ADR-0231: QindaLutris is the desktop's game library](0231-qindalutris-the-game-library.md)
- [ADR-0232: The gather overview replaces KWin's upper-left corner](0232-the-gather-overview-replaces-the-upper-left-corner.md)
- [ADR-0233: own voice input as a contract, not an implementation](0233-own-voice-input-as-a-contract-not-an-implementation.md)
- [ADR-0234: Qt and the compositor measure output scale with different rulers](0234-qt-and-compositor-measure-output-scale-differently.md)
- [ADR-0235: escrow panels whose output is absent instead of failing the editor](0235-escrow-panels-whose-output-is-absent.md)
- [ADR-0236: Fade the scene root, because Wayland has no window opacity](0236-fade-the-scene-root-not-the-panel-window.md)
- [ADR-0237: The visibility snapshot stays atomic, and says what it rejected](0237-the-visibility-snapshot-stays-atomic.md) — superseded in part by ADR-0384
- [ADR-0238: the audio applet's device picker sets the system default](0238-the-output-picker-sets-the-default.md)
- [ADR-0239: Publish fullscreen in the shell visibility snapshot](0239-publish-fullscreen-in-shell-visibility.md)
- [ADR-0240: Encode the KWin overview edge with KConfig semantics](0240-encode-the-kwin-overview-edge-with-kconfig-semantics.md)
- [ADR-0241: Capture Gather window previews through KWin's restricted interface](0241-capture-gather-window-previews-through-kwin.md)
- [ADR-0242: Adapt and balance KWin's pointer-corner callback](0242-adapt-and-balance-the-kwin-pointer-corner.md)
- [ADR-0244: Gate desktop Voice use on confirmed Settings1 opt-in](0244-gate-desktop-voice-use-on-confirmed-settings.md)
- [ADR-0245: Write only supported default-application associations](0245-write-only-supported-default-application-associations.md)
- [ADR-0246: Configure manual audio peers through Audio1](0246-configure-manual-audio-peers-through-audio1.md)
- [ADR-0247: Run XDG autostart in the session supervisor](0247-run-xdg-autostart-in-the-session-supervisor.md)
- [ADR-0248: Confirm Streaming preferences before OBS consumption](0248-confirm-streaming-preferences-before-obs-consumption.md)
- [ADR-0249: Confirm week-start writes against Settings1](0249-confirm-week-start-writes-against-settings1.md)
- [ADR-0250: Require an active Loader witness for every Settings route](0250-require-active-loader-witness-for-every-settings-route.md)
- [ADR-0251: Expose admitted radio switches through Network1](0251-expose-admitted-radio-switches-through-network1.md)
- [ADR-0252: Transfer manual stereo peers with a connection code](0252-transfer-manual-stereo-peers-with-connection-code.md)
- [ADR-0254: Separate saved window preferences from session apply truth](0254-separate-window-settings-from-session-apply-truth.md)
- [ADR-0255: Persist per-application notification policies through Settings1](0255-persist-per-application-notification-policies-through-settings1.md)
- [ADR-0256: Refresh Audio1 after package upgrades at session entry](0256-refresh-audio1-after-package-upgrades.md)
- [ADR-0257: Search Settings routes through a QindaTK command palette](0257-search-settings-routes-through-a-qindatk-command-palette.md)
- [ADR-0258: Network panel applet over public Network1](0258-network-panel-applet-over-public-network1.md)
- [ADR-0259: Preview screen savers without the lock screen](0259-preview-screen-savers-without-the-lock-screen.md)
- [ADR-0260: Show the File Manager's menu when no application is active](0260-show-the-file-managers-menu-when-no-application-is-active.md)
- [ADR-0261: Lay desktop icons out inside the panels' work area](0261-lay-desktop-icons-out-inside-the-panel-work-area.md)
- [ADR-0262: Applications is browsed in the File Manager's ordinary views](0262-applications-is-browsed-in-the-file-managers-ordinary-views.md)
- [ADR-0263: The Mac-style layout is the default](0263-the-mac-style-layout-is-the-default.md)
- [ADR-0264: Window button styles are data, with title-bar options](0264-window-button-styles-are-data.md)
- [ADR-0265: Keep the dock's items in one structured Settings1 value](0265-keep-dock-items-in-one-structured-settings-value.md)
- [ADR-0266: Edit mode drags applets across panels and displays](0266-edit-mode-drags-applets-across-panels-and-displays.md)
- [ADR-0267: Settings switches layout presets; editing happens on the panels](0267-settings-switches-layout-presets-and-editing-happens-on-the-panels.md)
- [ADR-0268: Familiar desktop experiences are layout and theme pairs](0268-familiar-desktop-experiences-are-layout-and-theme-pairs.md)
- [ADR-0269: Open With widens the bounded launch, and KArchive backs Compress and Extract](0269-open-with-widens-the-bounded-launch-and-karchive-backs-archives.md)
- [ADR-0270: File Manager views move to QindaTK](0270-file-manager-views-move-to-qindatk.md)
- [ADR-0271: File Manager styles are presets over per-tab navigation](0271-file-manager-styles-are-presets-over-per-tab-navigation.md)
- [ADR-0272: Quick Look and a Recents place read existing authorities](0272-quick-look-and-recents-in-the-file-manager.md)
- [ADR-0273: Integrate the File Manager with the desktop like Finder](0273-integrate-the-file-manager-with-the-desktop-like-finder.md)
- [ADR-0274: Display1 reads mirroring and modes from the compositor inventory](0274-display1-reads-mirroring-and-modes-from-the-compositor-inventory.md)
- [ADR-0275: QindaLutris installs Windows games and manages pinned Proton builds](0275-qindalutris-installs-games-and-manages-pinned-proton.md)

- [ADR-0276: Isolate private desktops from host activation](0276-isolate-private-desktops-from-host-activation.md)
- [ADR-0277: One theme choice and a real corner-tab input cutout](0277-theme-choice-and-corner-tab-input.md)

- [ADR-0278: Retain dock delegates by presentation identity](0278-retain-dock-delegates-by-presentation-identity.md)

- [ADR-0280: Independently select an installed icon theme](0280-independent-installed-icon-theme-choice.md)

- [ADR-0281: Split-deck container title row, and a container is titled by its own name](0281-split-deck-container-title-and-container-names.md)

- [ADR-0282: Containers never lock up, and speak one set of modifier chords](0282-containers-never-lock-and-speak-modifier-chords.md)

- [ADR-0283: True-color places, file types and Qinda app marks from one shared catalog](0283-true-color-places-types-and-qinda-app-marks.md)

- [ADR-0284: Themes name their light and dark twins](0284-themes-name-their-light-and-dark-twins.md)


- [ADR-0285: Desk tablets keep the screen's up; pen displays turn with their screen](0285-desk-tablets-keep-the-screens-up-and-pen-displays-turn-with-their-screen.md)

- [ADR-0286: Per-display and per-desktop wallpapers](0286-per-display-and-per-desktop-wallpapers.md)

- [ADR-0287: Pass tablet proximity through window decorations](0287-pass-tablet-proximity-through-window-decorations.md)

- [ADR-0288: Per-device latency offsets through Audio1, and a compact Audio page](0288-per-device-latency-offsets-and-a-compact-audio-page.md)
- [ADR-0289: A native screenshot and record tool replaces Spectacle](0289-native-screenshot-and-record-tool.md)


- [ADR-0293: Store native power policy in Settings1 and import PowerDevil once](0293-settings1-native-power-policy-and-powerdevil-import.md)

- [ADR-0297: Preserve power preference precision and disabled actions](0297-preserve-power-preference-precision.md)
- [ADR-0290: Native QindaQt polkit agent, and a single-agent autostart rule](0290-native-polkit-agent-and-single-agent-rule.md)
- [ADR-0291: Run QindaQt on qindaqt-kwin, its own co-installable KWin fork](0291-run-on-qindaqt-kwin.md)
- [ADR-0292: Own a bounded native keyring storage core](0292-native-keyring-storage.md)

- [ADR-0298: Native application window placement](0298-native-application-window-placement.md)
- [ADR-0296: Own a native Secret Service daemon and session boundary](0296-native-keyring-daemon-boundary.md)

- [ADR-0300: Authenticate native PAM token delivery through the system owner](0300-trusted-native-keyring-pam.md)

- [ADR-0302: Native Passwords & Keys client and prompt policy](0302-native-passwords-keys-client-and-policy.md)
- [ADR-0301: Share semantic window management with voice](0301-share-semantic-window-management-with-voice.md)
- [ADR-0303: Resolve window application identity through the neutral catalog](0303-resolve-window-identity-through-application-catalog.md)
- [ADR-0308: Store native lock preferences in Settings1 and import once](0308-native-lock-preferences-and-atomic-import.md)


- [ADR-0305: Share ordinary compositor attachment identity and lifetime](0305-public-ordinary-compositor-attachment.md)
- [ADR-0306: Keep idle-inhibitor scopes and policy in Power1](0306-power1-idle-inhibitors-and-stage-policy.md)
- [ADR-0316: Authenticate Power1 idle state with a targeted receipt](0316-power-idle-state-receipt-authority.md)
- [ADR-0307: Share readonly idle observation on an admitted ordinary display FD](0307-public-ordinary-fd-idle-observation.md)

- [ADR-0314: Authenticate native lock state through targeted receipts](0314-native-lock-receipt-authentication.md)


- [ADR-0309: Build QindaQt without Plasma Activities](0309-build-qindaqt-without-plasma-activities.md) (superseded by ADR-0311)
- [ADR-0311: Remove Plasma runtime dependencies from the QindaQt compositor](0311-remove-plasma-runtime-from-qindaqt-compositor.md)

- [ADR-0310: Native per-application Secret portal](0310-native-per-application-secret-portal.md)

- [ADR-0312: Import complete legacy stores and preserve exact portal secrets](0312-preserve-exact-legacy-portal-secrets.md)
- [ADR-0313: Native night-light schedule authority and Settings1 preferences](0313-native-night-light.md)

- [ADR-0317: Own the native global shortcut registry](0317-native-global-shortcut-registry.md)


- [ADR-0315: Session-owned removable media through UDisks](0315-session-owned-removable-media-through-udisks.md)

- [ADR-0319: Compose native idle display policy in the session supervisor](0319-supervisor-owned-native-idle-display-policy.md)
- [ADR-0320: Gate notification disclosure on native compositor receipts](0320-native-notification-lock-observation.md)

- [ADR-0321: Supervisor-owned native sleep admission](0321-supervisor-owned-native-sleep-admission.md)

- [ADR-0322: Keep native portal choosers outside the resident](0322-native-portal-choosers.md)

- [ADR-0324: Separate native portal capture authority, consent and stream lifetime](0324-native-portal-capture-boundaries.md) — bounded native source slice accepted; installed/full PF19 delivery remains

- [ADR-0325: Add bounded native sleep modes to Sleep1](0325-additive-native-sleep-modes.md)

- [ADR-0330: Gate native source profile holds behind exclusive authority](0330-gate-native-source-profile-holds.md)

- [ADR-0331: Fence native critical-battery countdowns and public actions](0331-fence-native-critical-battery-countdowns.md)

- [ADR-0332: Own native lid handling before authenticated edge dispatch](0332-own-native-lid-handling-before-edge-dispatch.md)

- [ADR-0333: Authenticate complete shared idle-consumer registration](0333-authenticate-shared-idle-consumer-registration.md)

- [ADR-0334: Adapt the live shortcut authority and its native consumers](0334-native-shortcut-authority-and-consumers.md) — Proposed candidate

- [ADR-0335: Native remote input through the compositor EIS engine](0335-native-remote-input-portal.md)

- [ADR-0336: Own native monitor batches and cursor modes](0336-native-monitor-batches-and-cursor-modes.md)

- [ADR-0337: Adapt the remaining standard portal families](0337-native-independent-portal-families.md)

- [ADR-0338: Own scoped display power and complete shared idle consumers](0338-own-scoped-display-power-and-shared-idle-composition.md)

- [ADR-0339: Manage portal grants through the frontend PermissionStore](0339-use-frontend-permission-store-for-settings-revocation.md)
- [ADR-0340: Use native privileged compositor identities](0340-use-native-privileged-compositor-identities.md)

- [ADR-0341: Unify protected capture and input sessions](0341-unify-protected-capture-and-input-sessions.md) — coordinated source candidate; genuine combined/restore gates pending
- [ADR-0342: Route native portals to their owning process](0342-route-native-portals-to-their-owning-process.md)
- [ADR-0343: Unlock matching keyring collections with one password](0343-unlock-matching-keyring-collections-with-one-password.md)
- [ADR-0344: Provide an XDG menu for KWin application permissions](0344-provide-xdg-menu-for-kwin-application-permissions.md)
- [ADR-0345: Hold physical native power cutover until its receipts pass](0345-hold-physical-native-power-cutover-until-receipts-pass.md)
- [ADR-0346: Consolidate unlocked keyring collections inside the resident](0346-consolidate-unlocked-keyring-collections.md) — Proposed
- [ADR-0347: Controller desktop input yields to games](0347-controller-desktop-integration.md) — Accepted

- [ADR-0348: Reattach keyring after native owner replacement](0348-reattach-keyring-after-owner-replacement.md)
- [ADR-0349: Package the native lock authentication policy](0349-package-native-lock-authentication-policy.md)

- [ADR-0350: Share removable media with file consumers](0350-share-removable-media-with-file-consumers.md) — Accepted

- [ADR-0351: Collect agent usage through bounded metadata sources](0351-collect-agent-usage-through-bounded-metadata-sources.md) — Accepted

- [ADR-0352: Separate foreign application identity, runtime authority and package ownership](0352-foreign-runtime-identity-and-installation.md) — Proposed

- [ADR-0353: Scope desktop agent context through provider-owned grants](0353-scoped-desktop-agent-context.md) — Proposed

- [ADR-0354: Join hidden personal Wi-Fi through Network1](0354-join-hidden-personal-wifi-through-network1.md) — Accepted optional metadata-only join with unchanged v1 receipts and secret authority.

- [ADR-0357: Preserve failed copy output without cleanup authority](0357-preserve-failed-copy-output-without-cleanup-authority.md) — Accepted

- [ADR-0355: Preserve source bytes during cross-device moves](0355-preserve-source-bytes-during-cross-device-moves.md) — Accepted
- [ADR-0356: Delegate printer and scanner Settings to installed tools](0356-delegate-printer-and-scanner-settings-to-installed-tools.md) — Accepted

| [ADR-0358](0358-authenticate-native-clipboard-privacy-at-use.md) | Accepted | Authenticate native clipboard privacy at every disclosure and publication |

- [ADR-0361: Guard owned send gain and producer lifetime](0361-guard-owned-send-gain-and-producer-lifetime.md) — Proposed; guarded source is default-off pending fixed PipeWire image and actual PCM.
- [ADR-0362: Present Audio devices with two lines and disclosed details](0362-present-audio-devices-with-two-lines-and-disclosed-details.md) — Accepted; supersedes only ADR-0288's device presentation.

- [ADR-0363: Admit per-volume Trash without following payload links](0363-admit-per-volume-trash-without-following-payload-links.md) — Accepted; supersedes only home-only Trash admission and final-link refusal portions of0064.
- [ADR-0364: Configure Voice credentials through provider-owned secure storage](0364-configure-voice-credentials-through-provider-owned-secure-storage.md) — Accepted; same-owner optional extension, secure reload and effective fallback truth.

- [ADR-0367: Use one D-Bus owner for the resident portal](0367-use-one-dbus-owner-for-the-resident-portal.md) — Proposed; source and installed fresh-login checks pending.

- [ADR-0365: Publish peripheral batteries through Power1 receipts](0365-publish-peripheral-batteries-through-power1-receipts.md) — Accepted; separate inventory preserves system-battery policy and authenticates sender-bound nonce receipts.

- [ADR-0366: Coordinate ordinary Windows launches through public ports](0366-coordinate-ordinary-windows-launches-through-public-ports.md)
- [ADR-0368: Merge managed applications without desktop-key authority](0368-merge-managed-applications-without-desktop-key-authority.md) — Accepted catalog values only; runtime producer/dispatch remains open.

- [ADR-0369: Manage Android applications through a borrowed runtime port](0369-manage-android-applications-through-a-borrowed-runtime-port.md) — Accepted UI/public port only; production adapter remains unavailable.
- [ADR-0370: Admit user-selected Windows programs through leased PE files](0370-admit-user-selected-windows-programs-through-leased-pe-files.md)

- [ADR-0371: Delegate Android package setup to QindaPortage](0371-delegate-android-package-setup-to-qindaportage.md) — Accepted closed graphical planning handoff; no guest authority.

- [ADR-0372: Bind private Android producers to kernel lifetimes](0372-bind-private-android-producers-to-kernel-lifetimes.md) — Accepted protocol/transport only; guest/supervisor/compositor admission remains separate.

- [ADR-0373: Separate Android renderer origin from guest app identity](0373-separate-android-renderer-origin-from-guest-app-identity.md) — Accepted renderer evidence boundary only; production/bootstrap and guest association remain gated.

- [ADR-0374: Bind separate Android renderers to held lifetimes](0374-bind-separate-android-renderers-to-held-lifetimes.md) — Accepted split collector/renderer lifetime and native extraction only; live bootstrap/guest association stay gated.

- [ADR-0375: Bootstrap the package-owned Android collector](0375-bootstrap-the-package-owned-android-collector.md) — Accepted concrete native helper/session/recipe composition and dependency-qualified setup menu; guest facts remain unavailable.
- [ADR-0376: Ship a complete printing stack](0376-ship-a-complete-printing-stack.md) — Accepted Portage dependency and activation default; physical-device qualification remains separate.
- [ADR-0377: Keep the session bus alive through helper OOM kills](0377-keep-the-session-bus-alive-through-helper-oom-kills.md) — Accepted OOMPolicy=continue drop-in; measured why queue limits are not lowered.
- [ADR-0378: Ship battery-safe platform power defaults](0378-ship-battery-safe-platform-power-defaults.md) — Accepted logind/sleep defaults: power key suspends, lid suspend-then-hibernate, no user-session freeze.
- [ADR-0379: Make session liveness event-driven and self-healing](0379-make-session-liveness-event-driven-and-self-healing.md) — Accepted watcher/kernel liveness, bounded retry and automatic re-attachment for the lock, sleep and session-supervision path; amends ADR-0305 and ADR-0094.
- [ADR-0382: Start native lock authentication on user input](0382-start-native-lock-authentication-on-user-input.md) — Accepted: no PAM at lock time, ready field in every state, kill-before-close deadline ordering, locker that survives recoverable conditions.
- [ADR-0383: Coalesce compositor change signals and repaint titles in the title band](0383-coalesce-compositor-change-signals-and-repaint-titles-in-the-title-band.md) — Accepted; 4 Hz caption/WindowsChanged/TaskListSnapshotChanged budget with trailing flush, cached task facts and credentials.
- [ADR-0384: Degrade the visibility snapshot per window and rescue stranded windows](0384-degrade-the-visibility-snapshot-per-window-and-rescue-stranded-windows.md) — Accepted; supersedes ADR-0237 in part (transient window conditions only).
- [ADR-0385: Keep the compositor non-dumpable without lowering session core limits](0385-keep-the-compositor-non-dumpable-without-lowering-session-core-limits.md) — Accepted fork source; amends ADR-0299, installed delivery pending.
- [ADR-0386: Supervise the compositor-owned locker and capture broker](0386-supervise-compositor-owned-locker-and-capture-broker.md) — Accepted fork source; relaunch with bounded backoff, amends ADR-0299 and ADR-0324.
- [ADR-0387: Resolve privileged desktop entries by basename and local paths only](0387-resolve-privileged-desktop-entries-by-basename-and-local-paths.md) — Accepted fork source; amends ADR-0340, installed delivery pending.
- [ADR-0388: Fail the build when a QindaQt header resolves outside the tree](0388-fail-the-build-when-a-qindaqt-header-resolves-outside-the-tree.md) — Accepted: link what you include; `QINDAQT_HEADER_ISOLATION` stubs every public header after `-I` so an unlinked include fails instead of using an installed copy.
- [ADR-0390: Keep snapshot revisions out of retained task-list rows](0390-keep-snapshot-revisions-out-of-retained-task-rows.md) — Accepted `volatileRoles` on `KeyedRowModel` and a facade-level `generationRevision`; a title change is one row, one `dataChanged`.
- [ADR-0391: Present shell search and dock controllers only while visible or changed](0391-present-shell-search-and-dock-controllers-only-while-visible.md) — Accepted counted presentation lease for command search and skip-if-unchanged Quick Launch and Active Application.
- [ADR-0392: Memoise icon availability beside the uncached locator](0392-memoise-icon-availability-beside-the-uncached-locator.md) — Accepted bounded expiring yes/no memo for presentation hints only; the locator and the image provider stay uncached.
- [ADR-0393: Merge every XDG data directory for shell catalogs](0393-merge-every-xdg-data-directory-for-shell-catalogs.md) — Accepted low-to-high merge of theme, applet and applet-policy catalogs; user overrides by id, base strict, overrides lenient.
- [ADR-0394: Lease the audio meter stream and back off snapshot retries](0394-lease-the-audio-meter-stream-and-back-off-snapshot-retries.md) — Accepted refcounted Levels lease held only by visible meters, OBS retry backoff, and the QtDBus read-watch stall root cause; service-side metering stop deferred to an Audio1 contract change.
- [ADR-0395: Destroy the Settings scene before its models and return from main on early exits](0395-destroy-the-settings-scene-before-its-models-and-return-from-main.md) — Accepted `QmlTeardown` ordering guard and a non-exiting launch parser.
- [ADR-0396: Create per-tile popups on demand and release their windows on close](0396-create-per-tile-popups-on-demand-and-release-their-windows.md) — Accepted Loader-created tile menus and tooltips destroyed after they close, so an idle strip owns no popup window.
- [ADR-0397: Observe controller consumers off the compositor thread](0397-observe-controller-consumers-off-the-compositor-thread.md) — Accepted one coalesced worker, invalidation fencing and direct FD-link reads without blocking frame delivery.
- [ADR-0398: Reconcile failed automatic locks before retry](0398-reconcile-failed-automatic-locks-before-retry.md)
- [ADR-0399: Share owned idle leases with the ScreenSaver facade](0399-share-owned-idle-leases-with-the-screensaver-facade.md)
- [ADR-0400: Discover packaged screensaver scenes and options](0400-discover-packaged-saver-scenes-and-options.md)
- [ADR-0401: Gate native power ownership on real consumers](0401-gate-native-power-ownership-on-real-consumers.md)
- [ADR-0402: Select decoration shape independently](0402-select-decoration-shape-independently.md)
- [ADR-0403: Edit personal themes and reload valid definitions](0403-edit-personal-themes-and-reload-valid-definitions.md)
- [ADR-0404: Sample aggregate telemetry off the render thread](0404-sample-aggregate-telemetry-off-the-render-thread.md)
- [ADR-0405: Confirm single-value preferences after readback](0405-confirm-single-value-preferences-after-readback.md)
- [ADR-0406: Render the kinetic observatory with bounded 3D](0406-render-the-kinetic-observatory-with-bounded-3d.md)
- [ADR-0407: Author native animation with bounded scores and painted cels](0407-author-native-animation-with-bounded-scores-and-painted-cels.md)
- [ADR-0408: Place live saver instruments in directed world scenes](0408-place-live-saver-instruments-in-directed-world-scenes.md)
- [ADR-0409: Retain ready scene assets and prefetch the directed successor](0409-retain-ready-scene-assets-and-prefetch-the-directed-successor.md)
- [ADR-0410: Edit drawing exposures and registration in the local workbench](0410-edit-drawing-exposures-and-registration-in-the-local-workbench.md)
- [ADR-0411: Follow current power truth and project honest scene instruments](0411-follow-current-power-truth-and-project-honest-scene-instruments.md)
- [ADR-0412: Review native animation with a clean readiness-gated preview](0412-review-native-animation-with-a-clean-readiness-gated-preview.md)
- [ADR-0413: Direct registered limb motion and coherent exposure inspection](0413-direct-registered-limb-motion-and-coherent-exposure-inspection.md)
- [ADR-0414: Reuse painted parts with parented joints and facial exposures](0414-reuse-painted-parts-with-parented-joints-and-facial-exposures.md)
- [ADR-0415: Bend registered limbs with canonical attachment art](0415-bend-registered-limbs-with-canonical-attachment-art.md)
- [ADR-0416: Use mannequin blocking for reusable screen art](0416-use-mannequin-blocking-for-reusable-screen-art.md)
- [ADR-0417: Separate people from scene environments](0417-separate-people-from-scene-environments.md)
- [ADR-0418: Project saver battery readings from the power service](0418-project-saver-battery-from-power-service.md)
- [ADR-0426: DualSense desktop layout and held actions](0426-dualsense-desktop-layout-and-held-actions.md) — Accepted separate family defaults, persistent gyro toggle, voice commands and ordered Meta+Shift mouse holds.

- [ADR-0427: Share programmable input actions and controller layers](0427-share-programmable-input-actions-and-controller-layers.md) — Accepted shared action/macro values and execution, LED pages and held layers, contact gyro and fullscreen media control.
- [ADR-0428: Pause controller desktop input only for the focused application](0428-pause-controller-desktop-input-only-for-the-focused-application.md) — Accepted focus-owner rule: a holder of a controller node pauses desktop control only when it is not a passive web-engine host and belongs to the focused window's application; supersedes ADR-0347's any-same-user-open clause.

- [ADR-0429: Give containers and tabs their own identity](0429-container-and-tab-identity.md) — Accepted container names and accents in taskbar/Alt+Tab and durable numbered, renameable pages.

- [ADR-0430: Advertise the notification capabilities this host implements](0430-advertise-implemented-notification-capabilities.md) — Accepted `body`, `actions` and `persistence` as the default advertised capabilities; markup, images, icons and sound stay unadvertised until implemented.

- [ADR-0431: Firewall panel applet over public Firewall1](0431-firewall-panel-applet-over-public-firewall1.md) — Accepted `qindaqt.applets.firewall` as a read-only Firewall1 consumer with the `security.read` token and no control capability.

- [ADR-0432: Review keyring requester before credentials](0432-review-keyring-requester-before-credentials.md) — Accepted request review, bounded process context and explicit shared unlock scope.

- [ADR-0433: QindaLink phone companion architecture](0433-qindalink-phone-companion-architecture.md) — Accepted Java engine + QML/QindaTK phone UI, shell-uid mirror server over ADB, `qindaqt-link-service` with `Link1`, portal-only desktop input, phone-only vault.
- [ADR-0434: QindaLink pinned TLS transport and code-comparison pairing](0434-qindalink-pinned-tls-transport-and-sas-pairing.md) — Accepted TLS 1.3 with SPKI-pinned P-256 keys on every path, committed six-digit code pairing, loopback/USB always on and LAN opt-in.
- [ADR-0435: Decode QindaLink phone streams with FFmpeg in qindaqt-link-mirror](0435-decode-qindalink-streams-with-ffmpeg.md) — Accepted libavcodec with VA-API first and software fallback, untrusted bitstream parsing confined to the per-app mirror process with size and backlog caps, `media-video/ffmpeg[vaapi]` packaging obligation or `-DQINDAQT_BUILD_LINK_MIRROR=OFF`.
- [ADR-0436: QindaLink macros reuse the InputActions library](0436-qindalink-macros-reuse-the-input-actions-library.md) — Accepted one macro library (InputActions1) and one shared runner over a single portal session; the phone sees only ids and names.
- [ADR-0437: QindaLink panel applet and phone capability tokens](0437-qindalink-panel-applet-and-phone-capability-tokens.md) — Accepted `qindaqt.applets.link` over the public Link1 client with `phone.read` and `phone.control` tokens.
- [ADR-0438: Authorize Link1 callers by executable](0438-qindalink-link1-caller-authority.md) — Accepted one `CallerPolicy` for every Link1 adaptor; content reads and actions need a trusted executable.
- [ADR-0439: QindaLink phone password vault](0439-qindalink-phone-password-vault.md) — Accepted Keystore-wrapped AES-GCM vault, encrypted PBKDF2 backup and the typing seam for part 2.
- [ADR-0440: QindaLink secret typing and shell focus relay](0440-qindalink-secret-typing-focus-relay.md) — Accepted shell-published focus facts, `desktop.focus`/`vault.type` with target tokens, abort-on-change typing.
- [ADR-0441: QindaLink LAN listener, mDNS advert and phone discovery](0441-qindalink-lan-listener-and-discovery.md) — Accepted per-address LAN listeners behind a protected setting, an Avahi `_qindalink._tcp` advert, USB-first phone connection order with TXT-id filtering and a manual address.
- [ADR-0442: Leave fully transparent windows out of shell visibility](0442-leave-fully-transparent-windows-out-of-shell-visibility.md) — Accepted opacity-0 windows (xwaylandvideobridge) neither cover nor dodge panels; tracking stays structural and the active-window identity shares the projection.
- [ADR-0445: Recover every session component without ending the session](0445-recover-every-session-component-without-ending-the-session.md) — Accepted unlimited paced restarts for every session child, independent recovery of the notification host and shell (a host crash no longer ends the session), units that systemd cannot park and that a main-loop watchdog restarts when they hang, services that exit with a failure status when their session bus is lost, and a shell whose event loop stops being aborted and replaced.
- [ADR-0446: Keep GlobalShortcuts sessions across locks and remember approved sets](0446-keep-shortcut-sessions-across-locks-and-remember-approvals.md) — Accepted: a lock suppresses presses but never ends bound sessions; approvals persist per app and exact set in the PermissionStore `qindaqt-global-shortcuts` table, revocable in Settings; supersedes ADR-0334's lock clause.
- [ADR-0447: Separate programs started across a session boundary](0447-separate-programs-started-across-a-session-boundary.md) — Accepted: a process the other started through `setsid()` (a terminal tab, an agent shell, a detached launch) is a separate program that only a shared Wine prefix can relate, and ancestry counts only within one session; a focused terminal no longer owns games launched from its tabs, while gamescope and same-session launchers keep priority.
- [ADR-0448: Keep lock keyboard focus steady across outputs](0448-keep-lock-keyboard-focus-steady-across-outputs.md) — Accepted: a lock window takes keyboard focus once on first map and then only on pointer entry, keyboard focus follows the active lock window, and every output's greeter edits one shared credential entry, so two displays no longer flip focus on every frame or split the password.
- [ADR-0449: Draw monitor graphs with one chart component and persisted display preferences](0449-draw-monitor-graphs-with-one-chart-component-and-persisted-preferences.md) — Accepted: System Monitor history lives in C++ ring buffers feeding one painted chart item (line, area, stacked, bars, step, mirrored, heatmap); display preferences are a validated C++ model stored in QSettings beside the dock layout; sensors get a catalog with hwmon-derived thresholds; panel sizes derive from the window.
- [ADR-0450: Show File Manager bookmarks in the portal file chooser](0450-show-file-manager-bookmarks-in-the-portal-file-chooser.md) — Accepted: the chooser reads File Manager's bookmarks through a public read-only reader library that reuses the store's validation and size caps, plus GTK bookmarks as a deduplicated fallback; no second schema and no private header access.
- [ADR-0451: Read local folders off the GUI thread and copy listings into QML once](0451-read-local-folders-off-the-gui-thread-and-copy-listings-once.md) — Accepted: File Manager reads a local folder on a worker thread with a 50 ms synchronous budget (Loading otherwise, generation-fenced), resolves icon names there into a shared memo, marshals `entries()` once per change, copies it into a plain JavaScript array once (never holding the live `QVariantList` reference), and caches Columns/tree glimpses by folder stat stamp.
- [ADR-0452: Restrict the Compositor1 window inventory to the shell](0452-restrict-the-compositor-window-inventory-to-the-shell.md) — Accepted: `Compositor1.Windows()` is admitted only in development/test sessions or to the shell panel owner and otherwise returns AccessDenied before any registry work, enforcing ADR-0073's rejection of exposing titles and topology to every peer.
- [ADR-0453: Admit dock panels only from the installed shell executable](0453-admit-dock-panels-only-from-the-installed-shell-executable.md) — Accepted: only layer surfaces whose client runs the installed `qindaqt-shell` (resolved via /proc/<pid>/exe) count toward the CompositorShell1 panel authority; impostor `dock` surfaces are ignored, so they can neither jam nor capture it. Refines ADR-0061.
- [ADR-0454: Keep QQ_Term assistant suggestions outside the PTY](0454-keep-qqterm-assistant-suggestions-outside-the-pty.md) — QQ_Term owns separate prompt and completion editors, provider requests, and explicit insertion into the shell.
- [ADR-0455: Add the Qind Qompany option set and a cut-corner chrome vocabulary](0455-add-the-qind-qompany-option-set-and-cut-corner-chrome.md) — Accepted: an opt-in appearance from the owner's game; theme and decoration documents may author `cornerStyle: chamfer`, a decoration may author a `livery` title dressing, a sixteenth `keycaps` button style, three painted cut-corner primitives in Controls, theme-following plate dressing for panels, `tape`/`rungs`/`roster` applet presentations, a `chapter-card` desktop applet, two themes, one layout and seven wallpapers. Every default is unchanged.
- [ADR-0456: Add interface density, text size presets and the `Tokens.size` group](0456-add-interface-density-and-text-size-presets.md) — Accepted: `appearance.density` (compact/standard/comfortable/spacious, default standard) scales the QST-1 space grid and a new `Tokens.size` control-metric group, set through a new `TokenFacade::setDensity` so frozen public layouts never change; read on its own purpose-scoped client by apps, the shell and the Qt platform theme; Settings gains a Text and size section with Small to Largest presets.
- [ADR-0457: Chrome typography follows the interface font](0457-chrome-typography-follows-the-interface-font.md) — Accepted: window titles and container chrome (split deck, badge, icon chip) use the confirmed `fonts.family` x `fonts.pointSize` x `accessibility.textScale` typeface, window title bars grow to hold it, container text is fitted to its fixed row, and a contained window's handlebar follows the effective button style (the dot family keeps stoplights). Refines ADR-0131.
- [ADR-0458: Make shell text and geometry follow the font preference](0458-make-shell-text-and-geometry-follow-the-font-preference.md) — Accepted: shell QML takes text sizes from the QST-1 type ramp, the application font scales with the preference so unsized text follows, panels are solved and reserved at authored thickness × `max(1, body / 10)` in one place with live update, shell furniture scales by the same factor, Passive tray items are hidden and an unresolved tray icon draws the theme's neutral application icon.
- [ADR-0459: Version the desktop SDK ABI with a Portage sub-slot](0459-version-the-desktop-sdk-abi-with-a-portage-sub-slot.md) — Accepted: the desktop declares `SLOT="0/<sdk-abi>"` (1 = the r55 ThemeSpec layout); packages that link its shared libraries depend with `:=`; public structs crossing the boundary grow by new functions, not new fields; a guard test pins their layout.
- [ADR-0460: Publish QST tokens from every QindaTK first-party app](0460-publish-qst-tokens-from-every-qindatk-first-party-app.md) — Accepted: QindaTK apps compose one `ApplicationTokenSession` that publishes the desktop theme, font and text-scale preferences into their `QindaQt.Tokens` singleton, because the Qt platform theme (ADR-0115) cannot reach QindaTK controls.
- [ADR-0455: Map controller controls from device pictures](0455-map-controller-controls-from-device-pictures.md) — Proposed controller picture overrides and bounded raw joystick bindings.
- [ADR-0461: QindaTK text follows the platform theme font](0461-qindatk-text-follows-the-platform-theme-font.md) — Accepted: QindaTK sizes its type ramp and picks its families from the application font the Qt platform theme publishes, so every QindaTK application follows Settings' font size and text scale without wiring; the token session of ADR-0460 remains the path for colours and density.
- [ADR-0462: Describe the scene to the voice command provider](0462-describe-the-scene-to-the-voice-command-provider.md) — Accepted: the enabled Voice1 provider may read a bounded, read-only scene listing through the authority that already lets it mutate that scene, so composable spoken commands can name tabs and containers; no new disclosure class, no listing while locked or after opt-out, snapshot only.
- [ADR-0464: Dropped container title rows hang from the top of the screen](0464-dropped-title-rows-hang-from-the-top.md) — Accepted: a container row dropped over the content is the attached row turned upside down; a split-deck row hangs its two pieces from a rail along the top instead of standing on the body's edge, and nothing is painted below the row. The overlay's band alone takes the placement.
- [ADR-0463: Auto-hide maximized title bars](0463-auto-hide-maximized-title-bars.md) — Accepted: two Appearance options let a maximized window or container give its title rows to the content; the bar drops down over the content, never above it, while the pointer rests at the top of the screen. A window's bar is its own decoration painted and addressed by the compositor; a container's row lies above the maximize area and is painted and hit-tested lower while it drops.
- [ADR-0465: Add the Urushi option set, lacquer-inlay chrome, multi-input applets, and split-pane focus clarity](0465-add-the-urushi-option-set-inlay-chrome-and-multi-input-applets.md) — Accepted: opt-in Japanese lacquer / smoked-glass / burnished-gold appearance (`qinda-urushi` and `qinda-urushi-washi` themes, `lacquer-inlay` decoration with 17th `medallions` button style, `InlayPlate`/`InlayDivider` Controls primitives, `urushi-atelier` three-zone layout with upper-left global menu, `atelier-card` desktop widget, five 2560×1440 wallpapers, `urushi-kintsugi` screensaver), multi-input applet upgrades (interactive Clock Calendar + Focus Timer/Stopwatch, Gather Overview 4-way D-pad/touch nav, Roster member menu/popover, ActiveApplication raise/ungroup, SystemStatus expanded controls, wheel workspace stepping), and unmistakable split-pane/multi-window container focus emphasis.
- [ADR-0466: Add the Kinetica option set, graphic-press chrome, Bauhaus stamps, and floating island panels](0466-add-the-kinetica-option-set-graphic-press-chrome-and-floating-islands.md) — Accepted: opt-in Swiss-Risograph / Bauhaus graphic-press appearance (`qinda-kinetica-night` and `qinda-kinetica-press` themes, `chroma-press` decoration with 18th `stamps` button style, `PressPlate`/`PressDivider` Controls primitives, `kinetica-press` floating dual-island layout with upper-left global menu, `kinetica-card` desktop poster widget, five 2560×1440 graphic-art wallpapers, and `kinetica-orbit` screensaver).
- [ADR-0467: One always-open keyring with explained, windowed requests](0467-one-always-open-keyring-with-explained-windowed-requests.md) — Accepted: ordinary movable keyring prompt window; DeclareReason and qindaqt-keyringctl let requesters (agents) state why in English; recognised agents are named; one default keyring with automatic backup-first merging; a rejected sign-in token is adopted as the keyring password after the first unlock; no idle or screen-lock auto-lock; top-bar keyring applet.
