# ADR-0399: Share owned idle leases with the ScreenSaver facade

- **Status:** Accepted
- **Date:** 2026-10-17
- **Owners:** Power client, native lock service, portal, session composition

## Context

The standard ScreenSaver facade refused Inhibit unconditionally, while Preview
required it. The portal separately implemented the Power1 lease lifecycle.
That duplication left preview unavailable and made cancellation/owner changes
harder to reason about across automatic lock, display-off and idle sleep.

## Decision

PowerClient owns a reusable IdleInhibitorClient over its dedicated borrowed
PowerTransport. Complete current-owner scope consumption is required. Portal
and ScreenSaver use the same acquisition, cancellation and late-success cleanup.
Facade cookies belong to the actual unique D-Bus caller; foreign release is
refused and caller disappearance retires pending and accepted leases. A
facade reply means the actual Power1 lease was accepted, not a synthetic cookie.

Acquisition requires the current unique provider. A late original-peer reply
may carry a handle solely for cleanup; release addresses that original unique
peer even after well-known name replacement. No lease acquisition is replayed.
The supervisor's facade transport has a separate unique bus connection, so
shutdown disconnects its lease owner even if an acquisition reply was lost.

Manual lock and explicit sleep do not consult automatic idle leases. Native
assembly/consumer receipts and policy readiness remain separately enforced;
this adapter cannot manufacture absent consumers.

## Consequences

Preview can use the standard API once actual consumers are admitted. Private
bus tests exercise complete/partial support, caller ownership, caller exit,
shutdown and late acquisition. Portal cancellation and provider replacement
use the same implementation rather than a second copy of the policy.
