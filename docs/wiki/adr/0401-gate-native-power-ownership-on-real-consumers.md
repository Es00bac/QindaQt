# ADR-0401: Gate native power ownership on real consumers

Status: Accepted; candidate implementation, release gates pending.

Date: 2026-10-17

## Context and decision

Absence of PowerDevil does not establish a working native idle/sleep stack.
Taking a logind hardware inhibitor before real consumers exist can suppress the
only effective policy. Polling asynchronous readiness inside startup can instead
tear down a usable desktop when activation is merely slow.

Assemble native consumers asynchronously. Only an authenticated declaration by
the current Session1 owner enables Power1's complete three-scope receipt. Keep
registration across temporary sleep dispatch unavailability; distinguish the
continued presence of a consumer from whether it may dispatch right now.
Withdraw on actual authority/attachment/settings loss. A failed declaration
retries with bounded backoff, never a 25 ms readiness poll or nested event loop.

Local hardware policy admission requires both native authority and the complete
consumer receipt. A confirmed lid policy retains its own logind inhibitor while
Sleep1 is busy or preparing, and cannot cancel an expected pending sleep merely
because CanSuspend temporarily becomes false. Real owner/preferences/admission
loss still retires dispatch. Fresh capability is required for each new action.

Native battery policy acts at UPower **Critical**. UPower retains **Action** as
its independent emergency fallback; Action retires an undelivered native
countdown instead of starting one at the same time. Cancellation affects the
native countdown only. This amends ADR-0331/0332/0334's cutover consequences.

The package default remains gated until all source/UI/activation acceptance
checks pass. This decision does not assert a successful physical suspend or
hibernate, or identify the hardware source of the observed short wakes.

## Preferred and explicit sleep handoff

`power.sleep.<source>.mode` is consumed by one read-only PreferredSleepMode
policy. Its source identity is injected by the supervisor using the public
Power1 client and shared idle source classification; the library does not
reach into another module's transport. Unknown settings/source authority
selects no mode. Source/owner/epoch/mode changes retire a pending preferred
intent, cancelling only its exact owned coordinator token. Explicit mode
requests keep their original meaning.

Sleep1 adds `Sleep`/`CanSleep` for this preference and `GetCapabilities` for a
fixed five-boolean map (preferred sleep plus four explicit modes). A batch uses
one bounded authenticated query slot and four asynchronous read-only logind
checks. It never dispatches or locks. Unique per-request ids fence delayed
caller authentication, including a retired pending mutation replaced by a new
one. Public readiness changes only with actual admission or source-policy
changes; there is no polling.

SessionActions appends explicit HybridSleep/SuspendThenHibernate and preferred
Sleep intents without changing existing enum values. New owners are queried
with one bounded capability batch; only UnknownMethod/UnknownInterface permits
legacy Suspend/Hibernate probing. Malformed maps, owner changes and timeouts
remain unavailable. Every actual request repeats its exact-owner admission and
uses the protected Sleep1 handoff. The primary UI action uses preferred Sleep;
expandable choices retain all four explicit operations. Native idle Sleep
uses the same selected mode. Native lid UI/cutover remains a separate gate.

## External logind deadline

The selected logind adapter reads the current root owner's constant
`InhibitDelayMaxUSec` asynchronously. The external protection attempt fits
within that budget with a 250 ms delivery margin and the runtime's 15-second
upper bound. Unknown/malformed budgets require immediate protection. Expiry
retires the callback and never releases the inhibitor on late protection; it
does not veto a privileged caller after logind's finite delay. Manual Sleep1
requests retain their pre-dispatch 15-second protection allowance.

## Preserve effective policy during activation

Per-source `power.lid.<source>.nativeEnabled` defaults false. Imported actions
remain readable but cannot take logind's lid ownership without this explicit
switch. Disabling it releases only the native owned inhibitor; enabling while
already closed cannot manufacture a lid edge. A native Sleep lid action uses
the same preferred Sleep1 mode as the main Sleep button.

`power.profile.enabled` independently defaults false, preserving the current
manual profile while imported automatic rules become executable. Source
automation uses owned holds only and still respects manual cancellation.
The native Settings route replaces its production PowerDevil adapters with
confirmed rule editing, exposes these switches and critical-stage preferences,
and labels saved idle settings separately from a current complete consumer
receipt. It offers no inactive native power-button control.
