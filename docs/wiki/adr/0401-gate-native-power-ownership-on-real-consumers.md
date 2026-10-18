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
