# QindaQt Settings — Network route

`qindaqt-settings --page network` is the first-party, secret-free Network
settings surface. It is a modular Settings Center route composed exclusively
through the public Network1 client boundary. The route observes bounded
network truth and offers only actions that the current authoritative snapshot
admits. [ADR-0055](../adr/0055-compose-network-settings-through-network1.md)
records this composition choice; [ADR-0251](../adr/0251-expose-admitted-radio-switches-through-network1.md)
authorizes typed radio changes.

## Truth shown by the route

The route presents the current public snapshot in four groups:

| Group | Public truth | Interaction |
| --- | --- | --- |
| Radio state | Wi-Fi and WWAN software/hardware state, capability, pending and denial truth | Switch each present, unblocked radio when the public service admits the change |
| Devices | Bounded interface, type, state, active known-network id, and capabilities | Disconnect when that active device is currently admitted |
| Saved networks | Derived known-network id, presentation name, security, and capabilities | Connect the existing stored profile when currently admitted |
| Wi-Fi access points | Presentation-safe SSID, signal (percentage text plus a bar), security, saved-network relation, scan freshness, and secret-agent presence truth | Connect a supported visible unsaved network when currently admitted |

Mobile broadband appears when NetworkManager reports a modem. On systemd
hosts using NetworkManager with modem support, ModemManager must be running
to recognize the modem. If Linux sees the device but the Mobile broadband
switch is missing, check `systemctl is-active ModemManager`, `mmcli -L`, and
`nmcli device`. An administrator can enable and start an installed service with
`sudo systemctl enable --now ModemManager.service`.

Connectivity and scan state remain visible alongside the inventory. The route
model retains the exact owner, epoch, and revision for lineage gating and
focused diagnostics; the ordinary page does not render the broker's technical
owner identifier. Empty states distinguish no observed values from loading,
service unavailability, retained stale truth, and a failed operation. The
route never exposes NetworkManager object paths, hardware addresses, private
service values, or unbounded backend diagnostics.

## Owner, freshness, and operation lifecycle

One process-lifetime route model projects one public `NetworkClient`:

- Loading has no authoritative inventory and offers only reload.
- Ready inventory is tied to the exact public owner, epoch, and revision.
- A validated degraded snapshot may retain inventory, labels it stale, and
  makes all mutation controls read-only.
- Public-owner loss clears inventory immediately. Replacement truth appears
  only after the new exact owner publishes an accepted snapshot; a late reply
  from a retired owner cannot repopulate or complete the route.
- A duplicate snapshot does not disturb current truth. Retired epochs remain
  fenced across A→B→A owner sequences.

Reload asks the public client for authoritative truth. Wi-Fi and mobile radio
switches carry only typed kind and desired software state through public
NetworkClient admission. The switch stays at confirmed snapshot state during a
request. After Applied, the route requires a newer same-owner/epoch snapshot
confirming the requested value. Stale readback is retried for a bounded time;
contradictory readback, hardware denial, owner replacement, or timeout remains
visible and never replays the write. Scan, saved-network
connect, visible-network connect, and disconnect carry only public typed
identifiers and the initiating lineage. The first-use action carries an opaque
access-point id derived from public device/BSSID truth; it carries no SSID or
credential.
The route relies on public intent admission and disables an action when the
snapshot lacks the corresponding capability, the target is not eligible,
truth is stale, another operation is pending, or an authoritative snapshot
refresh is scheduled or in flight. Both displayed availability and dispatch
consume the same projected row predicate. The visible-network invokable
revalidates that row and returns a typed rejection without calling Network1
when route-owned secret-agent presence or any public admission fact disables
Connect. During a short passive refresh the page retains the previous control appearance
for up to 100 ms while action dispatch reads current admission. A longer
refresh shows disabled controls, and owner loss still clears the page
immediately. A successful reply triggers a refresh and does not optimistically
edit any list. Timeout, owner replacement, or another uncertain result stays
visible and is never automatically replayed.

## Credential and authority boundary

The route has no password, passphrase, certificate, private-key, secret-agent,
profile-editor, or arbitrary radio-operation API. Its only radio mutation is
typed `setRadio(kind, enabled)` through Network1. Connecting a saved network activates its
existing profile. Connecting a visible unsaved Open, WPA2 Personal, or WPA3
Personal network asks Network1 to create and activate a minimal profile. Hidden
WPA2/WPA3 personal joins use explicit SSID/device/security metadata through the
optional method. WEP and enterprise first-use connections remain unsupported.

NetworkManager may separately consult `qindaqt-network-secret-agent`; Network1
and this route never receive that exchange. The route observes only ownership
of the agent's presence-only session-bus name. Beside each unsaved network it
states either “No password is required”, “A password prompt will appear”, or
“No secret agent running — secured networks cannot prompt”. A secured Connect
action is disabled when the agent is absent; Open connection remains available
when all public Network1 admission checks pass.

Neither QML nor the route model imports private Network service headers, libnm,
or NetworkManager. One private presence observer uses Qt D-Bus name-owner
truth; it has no object path or callable interface and never receives a
credential. See [Network service architecture](../architecture/network-service.md)
and [Network secret agent](../architecture/network-secret-agent.md).

## Responsive interaction and accessibility

The page uses QST-1 semantic roles and QindaQt.Controls. The only QindaTK
controls are each access point's signal `Tk.Meter` and the `Tk.ToolTip` it
shows on hover. The meter sits beside the unchanged percentage text, for example
"61%", which keeps its own accessible name. It fills in the neutral accent
rather than QindaTK's load ramp, because high signal is good, and exposes a
progress-bar role named "Signal strength bar, N percent". Every row gives the
meter, the percentage text (measured on "100%") and the trailing area ("Saved",
or the wrapping prompt above Connect) the same fixed widths, so all bars start
at one x and only the network-name column absorbs differences between rows.
The section instantiates the `QindaQtTheme` bridge so the bar follows the
session theme even before any other QindaTK surface has opened. At compact sizes,
the same ordered content remains vertically scrollable. Refreshes update
existing inventory rows by identity, retaining the current controls and
leaving the viewport at its current position within the available range.
Page Up/Page Down and Ctrl+Home/Ctrl+End move through it, and changing
keyboard focus reveals the focused control. The page declares its first eligible action—Scan or Reload—as
the Settings host entry target and keeps forward and reverse Tab navigation
within the route. Closing Settings remains a single window-level action; the
route does not duplicate it with a page button.

Inventory cards expose accessible names, descriptions, roles, current state,
and disabled state. Radio switches expose accessible names and blocked or
pending reasons, retain confirmed state after keyboard admission refusal, and
settle only on service readback. Scan, reload, connect, and disconnect have explicit
accessible action names. Stale, unavailable, pending, and error notices use
truthful visible text rather than color alone. When the service is unavailable,
the route hides stale inventory, password-prompt guidance, and scan controls;
one top-anchored Network unavailable notice and its **Try again** recovery action remain.

## Composition and package boundary

The closed Settings route registry maps only the canonical `network` id to the
compiled Network component. Unknown and path-like startup values exit before
the Network transport or model is constructed. `qindaqt-settings` owns one
public Qt Network transport, client, and route model on the session bus for its
process lifetime; only the QObject route projection crosses into QML.

The `SettingsAppearanceRuntime` install component includes the Network QML
module, linked public Network client/transport modules, and the executable's
relative runtime paths. The relocated-package fixture withholds the installed
Network module while the developer tree remains present and requires startup
to fail, then restores it and proves all registered routes from only the staged
prefix. The disk fallback keeps all seven Network components under `qml/`,
matching the generated `qmldir` entries and compiled resource aliases; this
includes the access-point action helper used by the row section. Flat source
copies do not satisfy this fallback contract.

## Verification and stopping point

Focused selection:

```sh
ctest --test-dir build/dev --output-on-failure --no-tests=error --parallel 1 \
  -R '^qindaqt\.(network-(settings-model|radio-outcomes|settings-agent-gate|settings-model-adversarial|page|hidden-join|settings-boundary|settings-boundary-poison|installed-qml)|settings-(route-registry|navigation-controller|navigation-page))$'
```

- the model row proves bounded projection, exact lineage, public capability and
  secret-agent-presence admission, one-shot scan/saved-connect/visible-connect/
  disconnect dispatch, and secret-free errors;
- the agent-gate row proves a secured unsaved network with absent-agent
  `connectAvailable=false` cannot dispatch through the invokable and returns
  the typed `secret-agent-unavailable` rejection;
- the radio-outcomes row proves Wi-Fi/mobile write admission, hardware/capability
  refusal, confirmed newer readback, bounded uncertainty, owner fencing, and no replay;
- the adversarial row proves malformed/stale handling, owner loss and A→B→A
  replacement, ignored late replies, mismatched operation lineage, redaction,
  and absence of credential or widened radio mutation APIs;
- the page row runs under fatal QML warnings and proves accessible controls,
  visible-network prompt truth/action wiring, each access point's signal meter
  (bound 0–100 value, accent colour, accessible name, the percentage text
  still beside it, and one shared x and width across rows whose digits, saved
  state and prompt lengths differ, wide and compact), stale/owner-loss fail-closed
  behavior, compact focus reveal, and keyboard cycling; and
- the hidden-join row proves exact spaced/hostile-looking SSID metadata and
  absent-agent refusal without a password editor;
- boundary and poison rows reject private service headers, Qt D-Bus outside
  the exact presence observer/model seam, callable D-Bus from that observer, a
  widened radio invokable, credential text input, or a private service dependency.

The installed-QML row stages the owning module in a disposable prefix and uses
a standalone consumer linked only to Qt. It first loads all seven types through
the normal preferred compiled module, withholds the module to reject fallback
to the installed or developer Network, then removes `prefer` and loads every
physical path named by `qmldir`. Withholding each of the seven files in turn must
fail the disk probe; restoration must recover disk and compiled loads. Only
installed public dependency modules are supplied in its isolated import roots,
and both host bus addresses are unavailable. This proves component loading,
not hardware interaction or full-session package closure.

The same selector runs in strict Debug and Release builds. Settings Center's
route and installed-package rows additionally prove canonical startup,
complete relocated construction, withheld-module failure, and hostile route
rejection. Tests use fake public transports or absent private buses and never
touch host networking.

This route still does not claim credential payload handling, arbitrary profile
creation/editing, persistence control, a shell applet,
physical network/radio qualification, or session-runtime integration. Its only
profile-creation requests are fixed supported visible-network and hidden-personal
metadata intents. The
separate process owns the bounded credential-entry claim.

## Recovery presentation

Fresh limited snapshots no longer say the connection information is stale.
The route reports stale information only after the client loses currentness.
Normal AP truncation does not disable connection controls. The password-prompt
notice is shown only when prompts are unavailable, and connection instructions
use user-facing language. Model fixtures inject a disconnected presence bus so
a running host credential agent cannot change their expected admission results.

## Hidden personal Wi-Fi extension

[ADR-0354](../adr/0354-join-hidden-personal-wifi-through-network1.md) defines the
optional metadata-only `ConnectHiddenNetwork(t,t,s,s,u)->ay` method. Its exact SSID
is printable valid UTF-8, 1..32 octets with spaces preserved; the selected Wi-Fi
interface and WPA2Personal/WPA3Personal security values are explicit. Existing
ConnectKnownNetwork operation kind 1, snapshot/result codecs, capability bits
and existing methods remain unchanged. Old services produce a definite local
Unsupported result; no fallback or automatic retry occurs.

Admission requires current ready lineage, an available selected Wi-Fi device,
enabled hardware/software radio, profile-control capability and no duplicate
saved SSID/security identity. Hidden WPA2/WPA3 profiles pin RSN/CCMP; WPA3 uses
SAE and required PMF, with no downgrade. Device RSN/CCMP admission does not
claim SAE support: NetworkManager owns its authoritative refusal and actual
connection state. Successful dispatch never fabricates connectivity.

Settings offers only network name/device/security, with plain metadata text and
a separate registered password prompt. Secret-agent presence is admission only;
current NM owner, ListConnections membership and ALLOW_INTERACTION still govern
GetSecrets. Password bytes never enter Network1 or Settings. The existing agent
supports bounded credentials up to 64 UTF-8 bytes, including SAE.

The owning installed SDK gates use ordinary CMake build invocation without a
hardcoded two-job limit. They preserve caller generator/build defaults. Native
parent verification declares its configured parallelism separately; receipts
record each child invocation rather than inferring identical load limits.

Hidden adapter fixtures publish the real NetworkManager Device.StateReason
(uu) tuple consistently with State, and assert libnm observes the modeled
state/reason before dispatch. They cover exact selected device, unavailable or
unmanaged device, RSN/CCMP refusal, authoritative NetworkManager refusal and
credential-free WPA2/WPA3 serialization. Private fixtures do not qualify a
physical hidden-network connection.
