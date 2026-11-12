# Global application menu

The global menu applet presents the focused window's application menu in the
panel; while no application is active it presents the shell-owned desktop
menu, the File Manager's menu, as Finder's is on macOS
([ADR-0260](../adr/0260-show-the-file-managers-menu-when-no-application-is-active.md),
[below](#desktop-menu-when-no-application-is-active)). QindaQt builds it on a
bounded, toolkit-neutral canonical menu/action
model with proof-bound authenticated ownership. G1 provides compatibility with
the standard AppMenu registrar and dbusmenu transports without inheriting the
registrar protocol's unauthenticated authority model. The durable choices are
in [ADR-0033](../adr/0033-canonical-menu-model-and-authenticated-menu-ownership.md)
and [ADR-0056](../adr/0056-adopt-standard-appmenu-dbusmenu-transports.md).
The local/global visibility handoff is defined by
[ADR-0077](../adr/0077-acknowledge-global-menu-hosting-before-hiding-local-menus.md).
Layouts without the applet keep menus in application windows under
[ADR-0130](../adr/0130-window-attached-menus-without-a-global-menu.md).

## Milestone boundary

G0 delivered the pure model, policy, exporter, Qt Widgets adapter, and applet
facade. G1 delivered the AppMenu registrar, asynchronous dbusmenu transport,
and shell-neutral composition coordinator. G2 now composes those accepted
boundaries in `qindaqt-shell`: the audited built-in resolves in top-panel
profiles, the shell owns the registrar on its injected session bus while the
adopted layout resolves a global-menu applet, consumes
authenticated active-window identity through its existing exact-owner
window-actions client, and hosts the compiled `QindaQt.Shell.GlobalMenu`
module with bounded submenu popups. `GlobalMenuAppletRuntime` is the narrow
installed component.

This milestone does not claim GTK/foreign-toolkit exporters or an installed
nested-session qualification. The full-tree snapshot protocol remains the
authority; payload-bearing deltas are still deferred.

## Canonical model

`QindaQt::Shell::GlobalMenu::Protocol` (module `QindaQt::GlobalMenuProtocol`)
owns the only menu representation that crosses any boundary. `MenuItem` is a
bounded value with kind `Action`, `Separator`, or `Submenu`; `MenuTree` adds
the owner/epoch/revision lineage used by Display1, Audio1, and Settings1.

- Text, ids, shortcut text, and radio-group names have fixed UTF-8 byte
  ceilings (menu_limits.h); a tree that exceeds any bound is invalid as a
  whole.
- Text must be well-formed Unicode: embedded NULs and isolated (unpaired)
  UTF-16 surrogate code units are rejected, because they are not
  representable scalar values.
- `text` never contains a toolkit mnemonic character. The mnemonic position is
  `mnemonicIndex`, a UTF-16 offset into `text`, or -1. Toolkit escaping
  ('&', '_', ...) exists only inside adapters.
- Ids are unique across a tree and stable across snapshots; they are the
  only trusted invocation key.
- Separators carry no content, actions have no children, `checked` requires
  `checkable`, and a radio group admits at most one checked member per
  parent. A kind outside the three known values rejects the node — its
  children are never traversed.
- `validateMenuTree` rejects hostile input as a whole rather than admitting a
  partial tree, matching every other QindaQt wire model.
- G0 keeps snapshot-only truth: a full-tree delta contract (payload-bearing
  operations with safe application order) is deferred to the transport
  milestone, where it will be designed and proven with an
  apply-to-next-tree test before any consumer exists.

## One authoritative lineage

The ownership selector is the single lineage authority. It mints the
`epoch` (only when the owning window identity changes) and advances the
`revision` (on every adoption within one epoch); the exporter stamps
exactly that epoch/revision into each accepted tree through an injected
`ExportLineageSource` seam, and shell composition backs that seam with the
selector. Owner, epoch, revision, and the invocation guard's expectations
therefore share one source of truth, and an ordinary public-API flow —
authenticate, adopt the returned proof, export, invoke — is coherent by
construction. The exporter never mints lineage itself; a pull whose owner
has no current authority is rejected without publishing. Publication
enforces the lineage/content binding at the accepted-publication authority:
within one epoch, changed content is accepted only when the revision
strictly advances, and regressed revisions or null epochs are rejected
outright as `RejectedStaleLineage` with the last accepted tree retained, so
a replay that re-pushes changed content under a consumer-observed revision
cannot become truth.

## Proof-bound authentication

`QindaQt::Shell::GlobalMenu::Ownership` (module `QindaQt::GlobalMenuOwnership`)
decides which provider may become authoritative:

- The active-window seam reports compositor-authenticated observations
  carrying a monotonic `focusGeneration` that changes on every focus move.
- Authentication reads focus, performs the bus-daemon credential lookup,
  then re-reads focus: both observations must agree on window and focus
  generation, or the attempt fails with `focus-changed`. This closes the
  sample-lookup race where focus moves mid-check.
- The registering peer must present a syntactically valid D-Bus unique name
  (the `:1.42` shape: leading colon, at least two dot-separated
  `[A-Za-z0-9_-]` elements, at most 255 bytes per the D-Bus bus-name
  maximum). Well-known names are refused at the ownership boundary
  even when the credential seam resolves them, because a well-known name can
  be re-owned later and silently change who a proof names.
- An accepted authentication returns an `AuthenticatedProvider` proof — an
  opaque, non-aggregate capability whose constructor only
  `ProviderAuthenticator` can call. It carries exactly the verified window
  identity, unique name, and focus generation. `ActiveProviderSelector::
  adopt` accepts only this proof, so the verified identity and the adopted
  identity cannot diverge and no caller can mint accepted ownership.
- `applyFocusGeneration` is the fail-closed invalidation seam: a generation
  other than the adopted proof's drops the adoption. Shell composition
  calls it on every observed focus change before any export or invocation.
- Only the currently active window can become authoritative. G1 accepts
  arbitrary bounded registrar entries for protocol compatibility, but an entry
  is only a cache claim: the composition coordinator joins the numeric id to
  an independently authenticated focused-window identity and re-runs the G0
  PID/unique-name proof before adopting it.
- `InvocationGuard` requires the request's (windowId, epoch, revision), the
  presented tree's lineage, and the selector's current lineage to agree
  exactly; any mismatch is `stale-owner` before any action lookup. It then
  rejects unknown ids, non-actions, and disabled/invisible items.

## Export lifecycle

`QindaQt::Shell::GlobalMenu::Exporter` (module `QindaQt::GlobalMenuExporter`)
pulls `MenuSnapshot` values through the toolkit-neutral `MenuSource`
interface. A snapshot carries an explicit completeness verdict: when a
source detects overflow (depth, siblings, or total items), a submenu cycle,
or the loss of its observed widget, it marks the snapshot incomplete with a
stable defect code (`too-deep`, `too-many-children`, `too-many-items`,
`submenu-cycle`, `source-destroyed`) and the exporter rejects it whole — a
bounded prefix or an authoritative empty menu is never published. A
destroyed source is a lifetime defect, not an empty application menu. Valid
snapshots are validated against the canonical bounds, stamped with the
authoritative lineage, and stored; a rejected or incomplete pull keeps the
last accepted tree, so a transiently malformed source can never regress a
previously good menu. Content that is identical under a re-advanced lineage
reports `Unchanged` but is re-stamped, so the published tree never drifts
stale against the selector.

## AppMenu registrar transport

`QindaQt::GlobalMenuRegistrar` owns the standard
`com.canonical.AppMenu.Registrar` object at
`/com/canonical/AppMenu/Registrar`. Its explicit `AppMenuRegistrar::start()`
composition root registers the object and requests the well-known name on an
injected session-bus connection; construction alone has no global side effect,
and partial startup rolls back.

- `RegisterWindow`, `UnregisterWindow`, `GetMenuForWindow`, `GetMenus`,
  `WindowRegistered`, and `WindowUnregistered` retain their standard wire
  signatures.
- The registrar stores at most 1,024 windows and caps object paths at 4,096
  UTF-8 bytes. Window zero, malformed or oversized paths, malformed caller
  identities, cross-owner replacement, and capacity or generation exhaustion
  fail closed.
- The D-Bus message's caller unique name is the owner. Only that exact peer may
  update or unregister its window; a well-known name is never stored as owner.
- Owner generations and registration generations are monotonic. A delayed
  owner-loss callback must carry the current owner generation or it cannot
  retire anything. When a unique connection disappears, all and only its
  registrations are removed and standard unregistration signals are emitted.
  Removal retains an owned registration value through index cleanup and signal
  delivery; it must never read the erased hash entry. This prevents application
  menu disconnection from corrupting the shell heap.
- The registry is not an authentication authority. Numeric window ids become
  meaningful only through the injected `RegistrarWindowIdSource`, which maps a
  compositor-authenticated opaque identity or returns no match.

## dbusmenu transport

`QindaQt::GlobalMenuDbusMenu` owns both sides of the standard v4 protocol. Its
server accepts only validated lineage-free canonical content, assigns bounded
stable numeric wire IDs, and owns the remote revision. It implements
`GetLayout`, `GetGroupProperties`, `GetProperty`, `Event`, `EventGroup`,
`AboutToShow`, and `AboutToShowGroup`; layout depth and property-name filters
are applied rather than discarded. The standard empty-ID
`GetGroupProperties` form returns every published non-root item in stable
layout order, with the requested property filter still applied. Invalid content
and revision/ID exhaustion retain the last complete snapshot. An admitted
click emits the stable action ID once to the application-owned current-action
gate. The server never issues the authenticated owner/epoch/revision used by
shell invocation.

The client binds one injected connection to one exact
provider unique name and object path. All method calls are asynchronous and
bounded to a two-second default timeout. `LayoutUpdated` and
`ItemsPropertiesUpdated` are invalidation hints: publication always waits for
a complete `GetLayout` reply, while `GetGroupProperties` and `AboutToShow`
can request a revisioned reread. `Version`, `Status`, and `TextDirection` are
read through the standard properties interface and published only as one
validated metadata value.

`AboutToShow(0)` prepares an exported root, while `Event` still requires a
positive action ID. `isLayoutCurrent()` and `layoutCurrentChanged()` let
consumers retain a menu during refresh while refusing stale action dispatch.
Currentness is false during layout reads and root/submenu preparation, and
after failed reads; an accepted complete layout and completed preparation
restore it. These additive observations support the tray's exact-owner menu
binding in [ADR-0114](../adr/0114-status-notifier-actionable-menus.md) without
changing the global menu ownership or publication contracts.

The decoder accepts the recursive `(ia{sv}av)` layout and converts it to the
canonical tree as one atomic operation. It enforces the canonical depth,
children, total-item, label, id, shortcut, and per-item property-count limits,
plus a 256-byte icon-name and 256-KiB icon-data ceiling. Known properties have
exact types and closed values; unknown properties are ignored within the bounded
map. Underscore mnemonics become the
canonical UTF-16 mnemonic index, and the first bounded shortcut sequence is
normalized (`Control` to `Ctrl`, `Super` to `Meta`) without importing Qt Gui.
An invalid child, duplicate/nonpositive id, oversized icon, invalid Unicode,
or malformed known property rejects the whole layout and retains the prior
accepted snapshot.

Remote revisions form a per-owner high-water mark. A lower reply is stale; an
equal revision carrying different content is contradictory; neither can
replace accepted truth. Owner loss retires pending replies and the snapshot.
`Event` is sent at most once per admitted intent. Timeout or error is uncertain
and reported without retry, preventing duplicate application activation.

## Compositor identity consumption contract

G2 consumes `CompositorShell1.ActiveWindowIdentity` through the existing
exact-owner shell window-actions client; it must not construct another
compositor connection or treat `Compositor1.Windows` as a PID source. The
identity `revision` is the ownership model's `focusGeneration`. The client
withdraws the snapshot on its directed change signal, then publishes only a
complete monotonic reread. Composition samples identity, resolves credentials,
and samples identity again; both reads must retain the same epoch, revision,
active UUID, and action fence before `ProviderAuthenticator` may issue a proof.

For XWayland, composition selects the registrar entry whose numeric id equals
the compositor-projected `appMenuWindowId`, then requires the registrar entry's
exact unique owner to have the compositor-projected PID. For native Wayland,
the numeric id is deliberately `null`; composition uses only the paired
service name/object path announced on that credentials-owned surface, resolves
the name to one exact unique bus owner, and applies the same PID check. Sloom
Studio is the narrow packaged compatibility case: when KWin has no appmenu
address and identifies the focused window as Sloom Studio, its identity
publisher projects the documented `org.signalloom.PanelMenu` /
`/org/signalloom/menus/active` standard dbusmenu endpoint. A normal KDE
announcement, including a partial one, always takes priority or fails closed;
the shell still requires the endpoint owner PID to equal the active window PID.
A null PID, missing X11 id, half/malformed Wayland address, owner replacement,
PID mismatch, revision movement, or action-fence mismatch publishes unavailable.
Registrar contents never fill a missing compositor fact.

The client also rejects the complete identity reply unless its epoch and
`actionRevision` satisfy the public compositor action-generation rule. A
nonempty but whitespace-padded or otherwise invalid epoch must never surface as
`identityAvailable`; composition does not add a more permissive lineage parser.

This join prevents an arbitrary registrar claim from becoming authoritative,
but it does not authenticate the standard registrar itself: any local peer can
still register bogus window ids. It also does not prove an announced bus name's
owner until the shell performs the exact-owner credential lookup, prevent a
compromised application from exporting a malicious menu for its own window, or
support a legitimate exporter delegated to another PID. Those cases fail
closed under [ADR-0063](../adr/0063-project-authenticated-active-window-identity.md).

## Transport composition

`QindaQt::GlobalMenuTransportComposition` is instantiated by the production
shell through `GlobalMenuAppletComposition`. For XWayland, an injected focus
refresh resolves the projected numeric id, selects the exact registrar entry,
asks the bus daemon for that unique peer's PID, and runs
`ProviderAuthenticator`. For native Wayland, the same coordinator resolves the
projected service to its current exact owner and uses the projected object
path; owner replacement invalidates and rebinds through the same proof. Each
newly accepted dbusmenu layout is authenticated again, adopted into
`ActiveProviderSelector`, pulled through the unchanged `MenuExporter`, and
published to `GlobalMenuAppletAccess`. Thus remote dbusmenu revisions never
become invocation authority; the existing selector epoch/revision remains the
only accepted lineage. A same-window observation whose generation merely moved
(a visibility change that is not a focus move) renews the binding in place:
the coordinator re-authenticates, re-adopts, and re-stamps without tearing
down the client. An export that comes back content-`Unchanged` is not
republished to the facade, so the publication generation, the open popup, and
every rendered delegate survive. A bind to a new provider likewise never
publishes unavailable ahead of the async tree; it opens a facade transition
that keeps the previous projection visible but inert until the replacement's
first tree lands. If that replacement's first `GetLayout` errors or fails to
decode — the registrar proved an endpoint that never delivers a menu — the
client's `initialLayoutFailed` signal clears the retained placeholder to the
truthful unavailable state immediately (fenced by client generation and bound
endpoint, with no grace window and no automatic rebind, so an unservable path
cannot spin); only a fresh registrar or focus signal binds again. A rejected
re-read after an accepted snapshot still retains the last complete menu, per
the dbusmenu contract.

An applet activation synchronously captures the published tree, runs the
existing `InvocationGuard`, converts the canonical numeric action id back to
the dbusmenu item id, and submits one `clicked` event. Missing focus mappings,
registration replacement, PID/name mismatch, focus movement, owner loss, or
stale lineage publishes unavailable and admits no event. Registrar startup
collision publishes the explicit `degraded` phase with reason
`registrar-name-owned`; missing policy/catalog authority is `unavailable`. A
layout without a ready global-menu instance publishes `unavailable` with reason
`global-menu-not-hosted` and owns no registrar.
Stop, owner loss, and replacement clear all items before any refresh.

`ShellRuntimeApplication` constructs exactly one
`QtShellWindowActionsTransport`/`ShellWindowActionsClient` pair and lends that
client to the composition. The global-menu runtime neither discovers nor owns
a second compositor connection. `identityChanged` drives focus refresh, and
the client's owner-loss and monotonic reread rules remain the menu's
stale-truth withdrawal boundary for invocation authority.
Because the snapshot's canonical state carries the action fence, the
compositor also invalidates on visibility changes that are not focus moves
(for example a geometry change of any visible window, or the menu popup's own
surface appearing). The coordinator therefore separates authority from
presentation: every withdrawal revokes invocation authority synchronously
(the selector is cleared, so the invocation guard can never match and no
dbusmenu `Event` crosses while the reread is uncertain), but the facade keeps
the last published presentation fully available for a bounded grace window
(500 ms) — dropping `available` on each transient withdraw/reread cycle would
close the open popup and disable delegates between press and release, which
is the user-visible "menu items are dead" regression. A reread that re-proves
the same window and endpoint resumes the binding in place with no facade
signal at all; a reread that presents a different window or endpoint binds it
through `beginTransition()`, so the old menu stays painted but inert until
the replacement's first tree lands; and a grace expiry without any proof
publishes the truthful unavailable state. An activation that lands inside the
uncertain reread window itself (bounded to one identity round trip) is
rejected by the invocation guard with `no-active-provider` and emits no
`Event`; the intent is dropped rather than queued, so a withdrawn action is
never replayed against a provider that re-proves later, and never against a
different target.

## Registrar residency and window-attached menus

The registrar name is a session-wide signal, not only a transport endpoint:
Qt's platform theme hides each new `QMenuBar` while the name has an owner. The
shell therefore owns it only while the active layout hosts a renderer
([ADR-0130](../adr/0130-window-attached-menus-without-a-global-menu.md)).
`GlobalMenuAppletComposition::layoutHostsGlobalMenu` resolves every
`global-menu` panel or desktop instance through `AppletInstanceResolver`, the
same path the panel dispatcher and desktop surface render from, so an instance
rejected by placement (a zone or panel edge its manifest does not admit), host,
implementation, or policy never claims the name. `ShellRuntimeApplication`
calls `followLayout` at startup and after every live layout adoption
([ADR-0122](../adr/0122-adopt-saved-layout-preferences-live.md)): a hosting
layout starts residency unless it is already ready, and any other layout stops
it, releases the name, and publishes `unavailable` with reason
`global-menu-not-hosted`. Re-adopting a hosting layout keeps the same owner.
Of the stock layouts, QindaQt, macOS-inspired, and Unity-inspired host the
applet; the other eight keep menus in windows.

Applications follow the name in two ways. AppShell exports watch the exact
registrar owner: owner loss restores the local menu at once, and a returning
hosting owner hides it again only after its acknowledgment. Ordinary Qt
applications use the QindaQt Qt platform theme, which decides at each
`QMenuBar` creation: it asks the bus daemon whether the registrar name has an
owner and returns Qt's D-Bus menubar only then, otherwise no platform menubar,
so the menubar stays in its window. Qt's generic theme caches its own
registrar answer for the whole process and does not export its D-Bus menubar,
so the QindaQt theme consults the generic theme only after a positive live
check; a registrar that vanishes between the two synchronous checks leaves
Qt's cache negative, which fails safe to in-window menus for that process.

A menubar keeps the mode it was created with until the application recreates
it or restarts. After a live switch away from a global-menu layout, an
already-open Qt Widgets application without AppShell export keeps its hidden
menubar until restarted; after a switch to one, it keeps its in-window
menubar. Desktop controls that read this facade (command palette and HUD menu
actions) find it unavailable in layouts without the applet.

## First-party AppShell export

`QindaQt::AppShell::MenuExport` composes the deterministic AppShell action
snapshot into lineage-free canonical content and the accepted transport-owned
standard dbusmenu server. It
borrows the application's session-bus connection and primary `QWindow`; no
global lookup exists inside the module. The application issues no local owner,
epoch, or revision and never invokes `MenuExporter`; the production shell's
authenticated selector remains the single authority that stamps lineage after
wire decoding. A shell `clicked` request crosses once into
`ApplicationCoordinator::activateAction()`, where current enabled/action
consent is checked identically to the local menu.

Registration is exact and platform-specific. On `xcb`, the real
`QWindow::winId()` is registered asynchronously with the current exact owner
of `com.canonical.AppMenu.Registrar`. On native Wayland, no numeric id is
fabricated: one confined Qt 6.11 platform adapter uses the KDE appmenu hook to
associate that surface with the application's unique bus name and
`/org/qindaqt/AppShell/Menu`. The production G2 shell then performs the actual
PID/window or PID/announced-address authentication described above. Registrar
owner loss/replacement withdraws the prior association and retries against the
new owner. An accepted close withdraws after the surface retires; a rejected
close retains the association, and composition/window destruction always
withdraws it. Publication alone does not prove that the shell renders the
menu. The QindaQt registrar therefore adds a bounded
`IsMenuHosted(service, path)` query and
`MenuHostedChanged(service, path, hosted)` notification. Here `service` is the
menu exporter's **unique D-Bus connection name** (for example `:1.42`), not its
well-known service name and not a separate observer connection's name. Consumers
use that same unique name in queries and signal matching. The shell acknowledges
an endpoint only after a live panel renderer exists and the exact active
provider has passed focus/PID authentication, dbusmenu decoding, and canonical
export. First-party applications hide their in-window menu only after that
same-owner acknowledgment. Registrar loss or replacement, endpoint withdrawal,
renderer destruction, and rejected or unavailable queries restore the local
menu immediately. A foreign standard registrar without this additive contract
never suppresses local actions.

Acknowledgments are retained per endpoint while a renderer remains live, so
ordinary focus changes do not resize inactive application content. Renderer
teardown clears the complete bounded set.

Native-surface recreation is part of the same exact-identity lifecycle. A
Wayland window's surface can be destroyed and recreated without destroying the
`QWindow`, so on `QEvent::PlatformSurface` `SurfaceAboutToBeDestroyed` the
export withdraws synchronously — the registrar association is unregistered and
the platform identity withdrawn while the surface still exists — and on
`SurfaceCreated` it obtains a fresh identity from the publisher and republishes
against the current registrar owner. Until the new surface exists the export
reports `WaitingForRegistrar` with failure code `window-surface-destroyed`
(the status enum deliberately gains no new member: the smallest public
boundary keeps `WaitingForRegistrar` as the single "no live export" waiting
state, with the failure code carrying the reason), and a registrar that
appears or is replaced in that window republishes only the fresh identity —
the dead one is never re-registered. Recreation while no registrar owner
exists stays withdrawn and fails closed, republishing once an owner returns.
The republish runs on a queued turn because `SurfaceCreated` can itself be
delivered synchronously inside identity publication.

The withdrawal covers the registration attempt that has not been answered yet.
The exporter records the attempted window id and request serial from the
moment `RegisterWindow` is sent, because a registrar can accept the call and
mutate its registry before the exporter ever sees the reply. Every withdrawal
path — surface destruction, accepted close, stop/quit, and registrar owner
replacement, each of which invalidates the outstanding serial — sends
`UnregisterWindow` for the attempted id against the exact owner it was sent
to, exactly once whether or not that reply has arrived, and a superseded
attempt's late reply is ignored on arrival so it can neither publish the dead
id nor double the compensation. Completion is classified fail-closed: only a
`ReplyMessage` with the exact empty signature confirms the standard void call;
an explicit registrar method error such as `AccessDenied` or `UnknownMethod`
proves refusal and clears the debt; and local `NoReply`/timeout, connection or
owner loss, and a success reply with any payload remain uncertain. An uncertain
attempt stays owed until a withdrawal compensates it. The reply-confirmed id
remains the only value `registeredWindowId()` reports.

The exact X11 registrar lifecycle and its executable evidence are:

| Transition | Export state and compensation rule | Focused row |
| --- | --- | --- |
| Send `RegisterWindow(id)` | Enter `Registering`; retain `id`, request serial, and exact owner as owed from send time. | `ApplicationMenuExportInFlightTest::surfaceDestructionCompensatesInFlightRegistrationExactlyOnce` |
| Receive exact empty reply | Transfer the owed attempt to reply-confirmed `registeredWindowId`; enter `Published`. | `ApplicationMenuExportSurfaceTest::recreatedSurfaceSwapsExactRegistrarIdentity` |
| Receive explicit registrar error | Enter `WaitingForRegistrar`; clear the refused attempt without `UnregisterWindow`. | `ApplicationMenuExportInFlightTest::rejectedInFlightRegistrationNeedsNoUnregisterAndDoesNotCrash` (`AccessDenied`) |
| Reach local timeout/`NoReply` | Enter fail-closed `WaitingForRegistrar`; retain the uncertain attempted id until withdrawal. | `ApplicationMenuExportInFlightTest::acceptedButNeverRepliedTimeoutIsCompensatedExactlyOnce` |
| Receive non-empty or unexpected success signature | Enter fail-closed `WaitingForRegistrar`; retain the uncertain attempted id until withdrawal. | `ApplicationMenuExportInFlightTest::malformedSuccessPayloadRemainsUncertainUntilWithdrawal` |
| Destroy native surface | Invalidate the serial, compensate the attempted or confirmed id once, withdraw the platform identity, and wait without a live export. | `ApplicationMenuExportInFlightTest::surfaceDestructionCompensatesInFlightRegistrationExactlyOnce` |
| Create native surface | On a queued turn obtain a fresh identity and start a fresh registration only when the current owner still exists. | `ApplicationMenuExportSurfaceTest::surfaceRecreationWithoutRegistrarStaysFailClosedThenRebinds` |
| Reject close | Keep the live association and debt unchanged. | `ApplicationMenuExportTest::rejectedCloseKeepsLiveMenuPublished` |
| Accept close | After visibility retires, invalidate the serial and compensate once before disabling. | `ApplicationMenuExportTest::retriesOnRegistrarReplacementAndTearsDownOnClose` |
| Stop, quit, window destruction | Invalidate the serial, compensate once, withdraw identity, and unregister the endpoint; repeated teardown is inert. | `ApplicationMenuExportInFlightTest::acceptedButNeverRepliedTimeoutIsCompensatedExactlyOnce`; `TerminalMenuExportTest::shellFencesRealTerminalIdentity(matching-pid-and-window)` |
| Registrar owner loss/change during an attempt | Compensate the old attempted id against its exact unique owner once; a late old reply is inert. | `ApplicationMenuExportInFlightTest::ownerChangeMidRegistrationCompensatesSupersededAttempt` |
| Registrar owner restart | Remain withdrawn while absent, then publish a fresh identity and register only with the new exact owner. | `ApplicationMenuExportTest::retriesOnRegistrarReplacementAndTearsDownOnClose`; `ApplicationMenuExportSurfaceTest::surfaceRecreationWithoutRegistrarStaysFailClosedThenRebinds` |

File Manager, Text Editor, and Terminal are the first-party consumers. Each
executable retains one composition object beside its coordinator and window
through the shared fail-closed entry
`QindaQt::AppShell::MenuExport::composeFirstPartyMenuExport`, which takes the
application's coordinator, primary `QWindow`, and an injected session-bus
connection; no application imports another application's or shell runtime
code. The private-bus integration rows run each real application process and
production `GlobalMenuAppletComposition`, inject the exact child PID/window
id as the compositor snapshot, activate one application action through
dbusmenu, and require provider exit through the real close path to clear the
applet. The same real-process rows supply a wrong PID and a wrong registrar
window ID separately; both keep the facade unavailable/empty and produce zero
application activations. Companion rows prove each application keeps running
with its local menu while no registrar exists and binds when one appears, and
fails closed — then rebinds — when a hostile registrar refuses `RegisterWindow`
with a D-Bus error.

A platform theme may independently announce a native Wayland appmenu address,
but a foreign-toolkit application launched under a non-KDE platform theme (for
example `QT_QPA_PLATFORMTHEME=lxqt`) has no such contract: its registrar entry
never appears and the panel must say **Menu unavailable**. Qualification that
claims a menu for any application requires either the explicit first-party
`composeFirstPartyMenuExport` composition in that application or a proven KDE
appmenu platform adapter with non-empty authenticated
`applicationMenuServiceName`/`applicationMenuObjectPath` facts. The presence
of `com.canonical.AppMenu.Registrar`, an application window, or a local menu
bar is not that evidence. The result is independent of whether the compositor
backend is virtual, DRM, or nested/windowed.

## Qt Widgets adapter

`QMenuBarMenuSource` (module `QindaQt::GlobalMenuQtWidgetsAdapter`) walks a
real `QMenuBar`/`QMenu`/`QAction` tree into the canonical model. This is the
exact shape the integrated Text Editor exposes per
[ADR-0022](../adr/0022-keep-text-documents-local-and-atomic.md): persistent
`QAction` object names become ids, '&' mnemonics split into display text plus
offset, exclusive `QActionGroup` membership becomes a radio group, and
`QKeySequence` text is carried as bounded shortcut text. Visibility is
carried verbatim so presentation can omit hidden entries honestly. It is the
only target in `global_menu` that links `Qt6::Widgets`; the QtQuick shell
never gains that dependency. Apps that want stable ids across menu edits
must set persistent object names; the positional fallback is only stable
while sibling structure does not change. The observed widget tree must
outlive the source, snapshots must run on the Qt GUI thread, and menus must
not be mutated during a snapshot; violations degrade to an incomplete
snapshot, never to wrong complete truth.

## Applet facade and presentation

`GlobalMenuAppletAccess` mirrors
`NotificationCenterAppletAccess`: shell composition publishes authoritative
state, and QML reads its recursive projection and requests an activation. The
projection is honest by construction: entries carry their `kind` ("action",
"submenu", or nested "separator"), children, shortcut, and checked state;
hidden items are omitted, while nested separators are retained for popup
layout. `activate()` admits only enabled visible actions. `publishTree` is
fail-closed: invalid input publishes the unavailable state instead of any
part of its content. The facade is GUI-thread-confined, and its G1 consumer
must capture the observed window/epoch/revision at request time and run
`InvocationGuard` on that captured lineage before executing anything;
looking up a "current" tree by id at execution time would recreate the
request/content race the guard exists to close.
`GlobalMenuApplet.qml` projects top-level submenus into a Qt Quick Controls
`MenuBar`; `GlobalMenuNativeMenu` recursively projects the facade's immutable
tree into `Menu`, `MenuItem`, and `MenuSeparator` objects. Rare top-level
actions remain focusable buttons (the `GlobalMenuActionEntry` component) in
the same measured layout because a `MenuBar` accepts menus only. Those buttons activate on the accepted press
edge, matching `MenuBarItem` and remaining usable while another native popup
owns the release grab. Both paths carry provider-owned checked state in their
accessible attributes and never toggle it locally: activation requests the
action and the provider republishes new truth. The single layout maps the same
entry sequence horizontally or vertically. Overflow follows a
measured geometry contract: the fit loops consume strict upper bounds built
from real `FontMetrics` measurements plus the same explicit seven-pixel left
and eight-pixel right control padding used by the menu-bar label, plus one
measurement safety pixel, for the labels and the "+N" indicator; both labels
and indicator bind the exact same font used by the metrics. The safety pixel
covers a fractional glyph advance that `Text` can retain after `FontMetrics`
rounds its bound. The manually positioned native items bind their actual width
to that measured implicit width so the control's internal layout cannot narrow
the final label. Fit loops iterate against the assigned width
(horizontal) or height (vertical), and reserve the indicator inside the
extent — so no real label or affordance can ever be clipped by the limit.
Hosts below the documented minimum extent degrade to indicator-only (and
the indicator hides itself when even it cannot fit) rather than painting
partial content inside the clipped root. A clamped
`maximumVisibleEntries` acts as the count cap on top of the measured fit. Its
default is the protocol's own per-item child limit
(`menu_limits.h` `kMaxChildrenPerItem`, 128), not a presentation choice: width
pressure alone decides what folds, so an application's ninth top-level menu is
not hidden on a panel with room to spare
([ADR-0188](../adr/0188-serve-the-panel-start-zone-first.md)). A host may still
pass a smaller value deliberately, and the "+N" indicator then appears at that
count.
The `+N` affordance opens a keyboard-accessible native menu containing every
folded entry. It uses the same generation-bound projection and activation
path as the visible bar; its synthetic wrapper does not consume a provider's
submenu-depth allowance.
Provider-owned top-level names intentionally remain visible because they are
the menu affordances. Width pressure moves complete entries behind the `+N`
indicator; an admitted entry never independently elides its provider-owned
name. This avoids Qt text-layout rounding shortening a label that the shared
font metrics already admitted within the measured extent. Unavailable and
empty phases occupy no panel extent and
paint no “unavailable” label; their exact truth remains in the applet's
accessible description. This prevents a missing exporter from turning the
global bar into diagnostic text. The loading phase is the exception by design:
`beginTransition()` retains the last accepted projection so the panel slot
keeps its extent and delegate identities while the shell proves a genuinely
different provider (a focus switch to another exporting window or a registrar
endpoint replacement), but drops `available`, so the retained entries render
dimmed and are inert to pointer, keyboard, and assistive-technology
activation — a retained menu is never actionable for a new focus.
`publishTree()` (the replacement's first tree), `publishUnavailable()`, and
`publishDegraded()` each end the transition on their own. Transient identity
withdrawals do not enter the loading phase at all: the transport coordinator
revokes execution authority at the ownership selector without touching the
facade, so an open popup and armed delegates survive same-provider churn.
Only genuinely empty state collapses to zero extent. Provider loss dismisses
every open native menu and disables the retained tree. Re-publication may reuse
a same-index top-level `Menu` delegate, so a changed `menuData` value first
dismisses that menu, removes its dynamic descendants, and synchronously
rebuilds them from the new snapshot. A publication that removes entries
instead retires their delegates from the bar immediately: a popup left open on
a removed top-level entry closes synchronously with the republish — the
obsolete generation is detached and undispatchable before any later gesture
can reach it — and an empty publication collapses the bar to zero entries.
Either shape leaves a queued gesture against a retired item inert, while the
facade generation check remains the cross-boundary fallback against stale
invocation.

Each projected `Menu` uses `Popup.Window`. The customized native controls
explicitly derive from `QtQuick.Controls.Basic`, so an inherited desktop
platform theme cannot inject different hover/focus policy or popup transitions
into QindaQt's keyboard behavior. Dynamic descendants bind their theme and
colors to the owning menu, so replacing appearance tokens updates an open
tree without rebuilding it or changing its invocation generation. The production layer-shell panel
retains `Qt.WindowDoesNotAcceptFocus`/`KeyboardInteractivityNone`, while the
native transient is the independently focusable keyboard surface. Qt Quick
Controls owns focus, open/close state, parent/submenu lifetime and submenu
cascade placement, Up/Down traversal, Right/Left submenu traversal, Escape
dismissal, outside-press dismissal, hover switching, and checkable
presentation. QindaQt only supplies the immutable content tree, styling, the
six-level cap, the top-level popup origin described below, and the one
leaf-action callback. Reaching the cap leaves the excess submenu disabled.
Every leaf callback passes the facade publication generation; the facade then
applies the existing invocation guard and no-replay dbusmenu rule.

The native controller is also the Wayland switching contract. KWin's popup
input filter admits a press on another surface owned by the popup application,
so a press can reach the layer-shell panel while its menu is open. Qt's
`MenuBarItem` emits `triggered` from that press, and `MenuBar` closes the old
menu, highlights the new item, and opens its menu before release. QindaQt does
not mirror that state or defer a competing focus-loss close. Qt's parent
control geometry and platform-specific constraint adjustment stay in place,
and the former private `_q_waylandPopupAnchor*` bridge stays removed.

Top-level popups open adjacent to the triggering menu-bar item for every panel
edge. Qt's `MenuBar` requests an origin directly below its `MenuBarItem`, which
put a bottom panel's menu past the output (off Wayland, Qt's client-side
fitting then pushed it back over the bar) and a vertical bar's menu below the
item instead of beside it. Each top-level `GlobalMenuNativeMenu` therefore
replaces only that requested origin in `aboutToShow`, using the same pure
placement contract as desktop controls' `ControlPopupFrame`
([desktop controls](desktop-controls.md#popup-placement)): flush with the item's
leading edge and below it on a top panel, above it on a bottom panel, and
beside it on left and right panels, then slid along the panel axis to stay on
the output, keeping the start edge on the output when the popup is larger. The
edge comes from the hosting `RuntimePanel` model; the applet's explicit
`panelEdge` overrides it, and hosts without a panel model open away from the
nearer output edge across the bar. The anchor position is window-local, so the
compositor's popup positioner remains the backstop, and submenus keep Qt's
cascade placement. The manifest admits horizontal and vertical panels, so a
user-authored left or right panel resolves the same compiled entry point and
hosts the vertical layout with this placement; stock profiles still place the
applet only on top panels.

Menu widths follow the natural widths of the command label, check column,
shortcut or submenu arrow, and padding, with a 240-pixel minimum. Both the
implicit and actual popup width are capped to the output width; submenus
inherit that limit. Font and entry changes update these measurements. Labels
use the available space instead of a fixed 148-pixel column, so long commands
such as Books' local-agent grants remain fully readable on ordinary outputs.
If the output itself is too narrow, the label elides, its hover tooltip reveals
the full command, and its accessible name remains complete. The
`global-menu-native-width-qml-offscreen` row covers complete grant labels,
shortcuts, font changes and constrained-output layout.

A menu with more entries than the output can show scrolls instead of running
off the screen. Qt's Wayland positioner slides a popup but never resizes it, so
each `GlobalMenuNativeMenu` caps its implicit and actual height at the output height, minus the
bar's thickness on top and bottom panels; submenus receive the parent menu's
room because their parent item lives in the parent popup window. The capped
list compares its content with its actual viewport, so the wheel scrolls it and
keyboard traversal keeps the current item visible, and holding the pointer
within 24 pixels of the top or bottom edge scrolls toward that edge until the
list ends.
The implicit cap is essential on Qt 6.11: a native popup window reapplies
`implicitHeight` when its list changes, which can undo an actual-height-only
cap. The repository's `docs/diagnostics/2026-09-19-ui-overflow.md` records the
September 19 diagnosis and the final delivery evidence.

The `qindaqt.global-menu-popup-placement-qml-offscreen` row hosts the compiled
applet in frameless panel windows at exact output positions. It proves
adjacency to the exact triggering item on all four edges, panel-axis sliding on
every edge, an oversized popup capped to the output and left scrollable,
re-opening after the anchor moves, the explicit
edge override and the model-less fallback, and that switching, keyboard
submenu traversal, Escape, outside-press dismissal, and single activation stay
Qt-owned in a placed popup. Its contract case reuses the desktop-controls
placement vectors. The production-panel keyboard row also requires the popup
to open directly below the exact item through the real panel dispatcher. These
are offscreen proofs; live panel adoption is not claimed.

The offscreen production-composition path hosts the real `PanelAppletRow` →
`AppletChip` → `BuiltinAppletContent` chain: **Tab** reaches the native menu
bar, **Down** opens the first popup and selects its first item, **Down** selects
the nested submenu, **Right** enters it, and **Space** activates exactly once
and closes; **Escape** closes without activation. The small Down-key adapter
selects the first enabled, non-separator public `Menu.itemAt(index)` after
opening because a panel menu bar
is part of Tab traversal, while all popup state remains native. That row runs
with `QT_FATAL_WARNINGS=1` and requires `Popup.Window`.

The `global-menu-native-switch-qml-offscreen` row exercises the production
failure order directly: open Edit, press File, verify File has replaced Edit
before release, then verify release leaves File open. It also proves hover
switching only occurs while a menu is open and File/New calls the facade once.
With `available` unchanged, the same row republishes the top-level projection
with fewer and then with no entries while a real `Popup.Window` menu is open:
the obsolete popup must retire synchronously with the republish, the retired
generation must not dispatch, a queued Down-press focus callback — re-minted
in the same turn because offscreen key delivery itself drains the deferred
queue — must flush only after that retirement and leave the fresh projection
closed, and the
fresh projection must dispatch exactly
once. The `global-menu-native-submenu-qml-offscreen` row pins recursive tree
projection, separators, disabled and checked state, the depth cap, provider
loss, keyboard traversal, and single activation.

`BuiltinAppletContent.qml` hosts this compiled module like Launcher, Audio,
Bluetooth, and Power. The panel factory injects only the facade; panel rows
never receive a bus object or transport.

Top-level entry geometry is total over retired entries. When the admitted
entry list shrinks (focus moves to an application with fewer menus, an
unavailable publication clears the items, width pressure admits fewer, or the
facade goes away), Qt Quick Controls can re-evaluate a retiring `MenuBarItem`
before its menu is removed; offsets are clamped to the admitted entries and an
absent entry measures as empty text, so no binding reads past the list.

## Desktop menu when no application is active

[ADR-0260](../adr/0260-show-the-file-managers-menu-when-no-application-is-active.md)
fills the bar's empty state with the File Manager's menu. The module
`src/shell/desktop_menu` owns the pure builder (`buildDesktopMenu`), the
selection and activation controller (`DesktopMenuController`), the
`DesktopMenuTargets` port, and the desktop-icons command channel
(`DesktopSurfaceCommands`). Shell runtime composes it over the existing
controllers (`DesktopMenuComposition`, `ShellDesktopMenuTargets`).

**Two channels, one presentation.** `GlobalMenuAppletAccess` has an
application channel (`publishTree`, `publishUnavailable`, `publishDegraded`,
`beginTransition`, written only by the transport coordinator) and a desktop
channel (`publishDesktopTree`, `retainDesktopTreeInert`, `withdrawDesktopTree`,
written only by the desktop menu controller). `items`, `available`, `phase`,
and `reasonCode` are the presented state: the application channel whenever it
has anything to show, including a retained inert projection during a provider
transition; otherwise the desktop tree; otherwise the application channel's
unavailable or degraded truth. The desktop menu therefore never flashes
between two application menus. An activation goes to the presented channel:
desktop ids leave through `desktopActivationRequested`, never through the
dbusmenu `Event` path, and one counter mints every projection generation so a
delegate from one channel cannot match the other. The coordinator reads only
`applicationAvailable()` and `applicationProjectionRetained()`, so ownership,
authentication, invocation guarding, and the hosting acknowledgment
([ADR-0077](../adr/0077-acknowledge-global-menu-hosting-before-hiding-local-menus.md))
are exactly as described above. `desktopMenuShown`, `desktopMenuTitle`, and
`desktopMenuIconName` tell the active-application indicator whose menu is
shown.

**Selection.** The desktop menu controller follows a presence derived from the
same exact-owner identity client: an available identity without an active
window shows the menu. The compositor admits only ordinary application
windows as active, so the desktop surface, docks, and shell popups being
focused read the same way. An active application window turns a shown desktop
menu inert at once; the application's first tree replaces it as soon as it
lands, and a menu-less application's inert copy is withdrawn after 500 ms,
the transport's own presentation grace. A withdrawn or rereading identity
keeps a shown menu actionable (its own popup opening invalidates the
identity) for at most that grace. Focus handed back to the desktop shows the
menu again once the application's retained presentation expires. The desktop
menu exists exactly while the adopted layout hosts a granted global menu:
`ShellRuntimeApplication::followDesktopMenuLayout` follows the same adoption
as registrar residency, so ADR-0130 layouts never show it.

**Contents.** "File Manager" (About This Computer, System Settings…,
Keyboard Shortcuts…, Lock Screen, Log Out…, Suspend, Restart…, Shut Down…),
File (New File Manager Window, New Folder, Find…), Edit (Paste, Select All,
Show Clipboard History), View (Show Desktop, Gather Overview, Clean Up, Edit
Panels, which toggles panel edit mode, ADR-0266), Go
(Home Folder, Desktop, Documents, Downloads, Music, Pictures, Videos,
Computer), Window (the workspaces as one radio group), and Help (QindaQt Help,
Keyboard Shortcuts). Menu titles and every entry backed by a File Manager
action come from File Manager's public menu catalog
([File Manager](../apps/file-manager.md#public-menu-catalog)); no shortcut
text is shown because the focus-less desktop honours none of the window's
keys. Absent owners omit their entries (desktop-icon entries need an attached
primary desktop-icons surface; Find… and Show Clipboard History need a hosted
launcher or clipboard applet); refusing owners disable them. Every command
reaches one existing controller: see the routing table in the ADR.

**Confirmation.** Log Out…, Restart…, and Shut Down… ask the system menu's
questions first. The controller posts `requestConfirmation(token, title,
text)`; each renderer hosts a `GlobalMenuConfirmation` dialog
(`Popup.Window`, modal, Cancel/OK), and exactly one renderer claims the token
(`claimConfirmation`) and opens it. `resolveConfirmation` answers the current
token once; any other close declines, a new question declines the unanswered
one, and the controller re-checks the owner's admission before dispatching.

## Manifest, policy, and packaging

The existing `global-menu` manifest requests `global-menu.read` and
`windows.activate`. The audited built-in policy grants only
`global-menu.read`; it explicitly denies `windows.activate` because menu
events do not activate arbitrary windows. The compiled built-in registry maps
`QindaQt.Shell.GlobalMenu` to the in-process host. The manifest admits the
start, center, and fill panel zones on horizontal and vertical panels, so a
user-authored left or right panel resolves the same entry point with the same
`global-menu.read` grant; the end zone and unknown edges stay rejected. Stock
placement remains limited to QindaQt, macOS, and Unity families, each on a top
panel and only when `workflow.globalMenu` is true.

`GlobalMenuAppletRuntime` installs the production shell, global-menu module
library/plugin/QML metadata and sources, the embedded registrar/transport
implementation, manifest, policy, QindaQt profile, default theme, and the shared
Controls/Tokens/Launcher closure. Every other shell-carrying component also
installs the global-menu module library because the shell has a direct runtime
dependency. The component-closure gate authenticates that relocation.

## Remaining boundaries

- No general application framework, foreign-application injection, or
  arbitrary command execution: the model carries menu values, never launch
  payloads, and invocation authorization never executes anything itself.
- No private KWin/KDE ABI: the runtime consumes only the public exact-owner
  shell window-actions client and its authenticated identity snapshot.
- No GTK/foreign-toolkit exporter, arbitrary exporter injection, or
  payload-bearing canonical delta contract is part of G2. First-party export
  composition covers File Manager, Text Editor, and Terminal through the one
  shared AppShell entry; every other application still needs its own
  opt-in composition.
- The registrar/dbusmenu tests use private `dbus-run-session` connections only;
  the installed-package row uses offscreen source poison. Neither qualifies a
  real login session, foreign toolkit, or nested installed desktop.

## Verification

Focused gates: `qindaqt.global-menu-protocol`,
`qindaqt.global-menu-ownership` (authentication and proof issuance),
`qindaqt.global-menu-ownership-lineage` (selector lineage and guarded
invocation), `qindaqt.global-menu-exporter`,
`qindaqt.global-menu-qt-widgets-adapter` (offscreen),
`qindaqt.global-menu-applet-access`,
`qindaqt.global-menu-composition` (authenticate → adopt → export → invoke
over the public seams), `qindaqt.global-menu-applet-qml-offscreen`
(behavior/activation cases),
`qindaqt.global-menu-applet-qml-accessibility-offscreen` (real accessible
press and provider-owned checked state), and
`qindaqt.global-menu-applet-qml-overflow-offscreen` (measured-geometry
overflow, vertical layout, and below-minimum host cases). Transport rows are
`qindaqt.global-menu-registrar-private-bus`,
`qindaqt.global-menu-dbusmenu-decoder`,
`qindaqt.global-menu-dbusmenu-private-bus`,
`qindaqt.global-menu-transport-registration-private-bus`,
`qindaqt.global-menu-transport-churn-private-bus`, and
`qindaqt.global-menu-transport-boundary-poison`. G2 adds
`qindaqt.global-menu-runtime-composition-private-bus`,
`qindaqt.file-manager-global-menu-shell-private-bus`,
`qindaqt.terminal-global-menu-shell-private-bus`,
`qindaqt.terminal-global-menu-registrar-absent-private-bus`,
`qindaqt.terminal-global-menu-hostile-registrar-private-bus`,
`qindaqt.editor-global-menu-shell-private-bus`,
`qindaqt.editor-global-menu-registrar-absent-private-bus`,
`qindaqt.editor-global-menu-hostile-registrar-private-bus`,
`qindaqt.global-menu-runtime-boundary-poison`,
`qindaqt.global-menu-native-switch-qml-offscreen` and
`qindaqt.global-menu-native-submenu-qml-offscreen` under
`QT_FATAL_WARNINGS=1`,
`qindaqt.global-menu-production-panel-keyboard-qml-offscreen` through the real
panel dispatcher,
`qindaqt.global-menu-panel-hit-targets-qml-offscreen` (the real module hosted
through `PanelContent` at the default profile's 30px panel thickness, opened
by clicking the lower edge and lower trailing corner of a rendered menu word,
with a separate assertion that no zone scroll bar owns those points; see
[panel surfaces](panel-surfaces.md#panel-hit-targets)),
`qindaqt.global-menu-installed-package`, and the shared
`qindaqt.shell-runtime-component-closure`. ADR-0260 adds
`qindaqt.global-menu-applet-access-desktop` (desktop channel, routing,
generations, and confirmations), `qindaqt.desktop-menu-model` (canonical
bounds, File Manager catalog parity, absent and refused capabilities, hostile
workspace names), `qindaqt.desktop-menu-controller` (selection, hand-back,
grace, activation, confirmation against the real facade),
`qindaqt.desktop-menu-surface-commands`, `qindaqt.desktop-menu-targets`
(every command reaches its real controller over the desktop-controls
doubles), `qindaqt.desktop-menu-selection-private-bus` (the production
composition and the desktop menu over one facade and identity client, plus
every stock profile), and `qindaqt.desktop-menu-keyboard-qml-offscreen`
(keyboard traversal, single activation, and confirmation through the compiled
renderer under `QT_FATAL_WARNINGS=1`). ADR-0130 residency is covered by
`GlobalMenuRuntimeCompositionTest::layoutHostingFollowsResolvedGlobalMenuInstances`
(every stock layout, a hosting side-edge layout, and an unsupported-zone
rejection) and
`::registrarResidencyFollowsLayoutAdoption` (claim, no churn on re-adoption,
release, reclaim over the live adoption catalog reload) in the
runtime-composition row,
`ApplicationMenuExportTest::localMenuReturnsOnRegistrarLossAndHidesForReturningHost`
in `qindaqt.app-shell-menu-export-private-bus`, the per-creation menubar
decision in `qindaqt.qt-platform-theme-services` and
`qindaqt.qt-platform-theme-menubar-private-bus` (Qt's real generic theme on a
private bus, starting with no owner), and
`test_shrinkingEntriesNeverMeasureRetiredIndices` in
`qindaqt.global-menu-applet-qml-offscreen`. The first-party application rows
add the `qindaqt.(terminal|editor)-global-menu-identity-variants-source-policy`
registrations that keep their hostile variants and live child-PID boundary in
the test graph. Live installed-session
qualification remains unbuilt and unclaimed; see the
[testing harness](../development/testing-harness.md).

Natural menu size is measured from the bounded source entries independently
of the assigned width or height. Hosts that size from the implicit extent
therefore show complete menus; an explicitly smaller host still uses the
existing measured overflow limits.

## Sloom native acceptance checkpoint

The separately packaged Sloom candidate `f459b0fd` consumes the hosting
acknowledgment using its exporter connection’s unique bus name. Private run
`a20d3aed75694d879a0a1cfab499c033` verifies that the global Help menu opens
About through pointer input while the duplicate local menu is absent. The
manager inspected the capture and matched the three packaged production
files to the independently reviewed source. This is staged-package evidence;
host installation remains outstanding. Owner-loss fallback has focused
lifecycle test coverage, but was not exercised in that native run.

Submenu delegates bind to the explicit `nativeMenu` root id. `MenuItem.menu`
is not assigned until Qt inserts a new delegate, so naming the root `menu`
would shadow that id and dereference null during construction.
