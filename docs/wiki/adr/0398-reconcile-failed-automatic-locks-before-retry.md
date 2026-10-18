# ADR-0398: Reconcile failed automatic locks before retry

- **Status:** Accepted
- **Date:** 2026-10-17
- **Owners:** Session lock runtime

## Context

Audit A2 reproduced an automatic request that was queued successfully but then
rejected by the compositor. The idle-cycle latch treated local dispatch as
success and prevented another attempt until user activity or settings refresh.
An unattended session could remain unlocked. Blind replay of an uncertain
request would violate the native admission contract.

## Decision

Failed automatic attempts schedule bounded exponential recovery, using the
shared 250 ms to 30 s backoff. Before another acquisition, resolve the current
native owner and PID again and await authenticated state. Unknown state cannot
request a lock. Confirmed Unlocked may reattempt; Locking/Locked consumes the
cycle without replay. Protected acquisition remains distinct from admission.

Activity, stop and preference changes retire the schedule and its pending
readback. Idle leases and all normal eligibility checks still apply. An
accepted/protected cycle cannot automatically relock merely because it later
unlocks. Manual and protected sleep requests retain their separate semantics.

## Consequences

Automatic locking recovers after a transient rejection without input, without a
busy loop or replay from uncertain cached state. Focused tests cover refusal,
fresh authority/readback, uncertain-but-protected completion and activity
canceling recovery. The runtime public header is installed under the expanded
include directory rather than a literal CMake variable directory.
