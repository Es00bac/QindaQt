# Authentication overlay platform boundary

`QindaQt::AuthenticationOverlay` owns only the Wayland keyboard-exclusive
authentication surface. The [Polkit agent](../apps/polkit-agent.md) is its only
consumer; requester policy, credentials, persistence, layout and appearance
remain in that consumer.

The native keyring password prompt is **not** a consumer any more.
[ADR-0467](../adr/0467-one-always-open-keyring-with-explained-windowed-requests.md)
moved `qindaqt-keyring-prompt` to an ordinary, decorated, movable window with
its own app ID, so this module neither configures nor links into that helper.
Its contract is described under
[Prompt and memory boundaries](keyring-daemon.md#prompt-and-memory-boundaries).

`initializePlatform()` must run before QGuiApplication. On the GUI thread,
`configure(QQuickWindow&,scope,error)` borrows a hidden window that has not
created its native handle. It retains no pointer. It configures a full-output
layer-shell overlay with exclusive keyboard interactivity before any show.
Invalid lifetime/thread/order, unsupported platform or unavailable role returns
false and an owned non-secret error; callers must not show a fallback window.
Compatibility is source-level; consumers must preserve the pre-show ordering.

Output selection uses the screen under Qt's global cursor, otherwise primary.
Wayland can report an unavailable cursor as(0,0), so exact multi-output pointer
placement remains unqualified until native output selection is tested.
This platform module does not prove a consumer's requester, authenticate a
password, manage Qt text allocations or suppress process dumps; each consumer
owns those contracts.

See [Polkit agent](../apps/polkit-agent.md),
[native keyring daemon](keyring-daemon.md) (for the former consumer) and
[ADR-0296](../adr/0296-native-keyring-daemon-boundary.md), whose keyring
presentation choice ADR-0467 supersedes.

The keyring helper keeps the [requester review](keyring-daemon.md#request-identity-and-informed-approval)
before password entry and the daemon's validated display connection. It gives up
this module's keyboard exclusivity: another same-user client can cover or imitate
an ordinary window, which the overlay never prevented either (ADR-0432). Its
process metadata and review gate therefore remain request transparency, not a
secure-attention or executable-attestation boundary.
