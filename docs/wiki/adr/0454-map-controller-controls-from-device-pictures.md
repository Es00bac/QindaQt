# ADR-0454 — Map controller controls from device pictures

**Status**: Proposed

**Date**: 2026-11-10

## Context

Settings receives logical SDL gamepad controls. Receivers can report a
different controller shape, and many flight sticks have numbered inputs that
do not fit SDL's standard gamepad layout. A visual mapper needs both the
physical layout and the actual inputs that a particular device reports.

## Decision

Settings owns an offline picture catalog and normalized callout coordinates.
A per-controller picture choice is a local Settings presentation preference,
keyed by the opaque Controllers1 profile ID in `qindaqt/controller-pictures.ini`
under the user's configuration directory. It changes display names and
positions in the map. The IDs used for binding writes remain the reported IDs.

The compositor inventories SDL gamepads and joysticks through the same
runtime. Standard gamepad bindings keep their existing IDs. Each unmapped
physical button or hat direction can use the existing action vocabulary and
input sink. Unmapped controls start unassigned. SDL bindings take precedence
when a raw source also drives a standardized input.

Controllers1 keeps schema 2 and adds optional vendor, product, device class,
and motion capability metadata. Raw bindings use bounded `button-1` through
`button-64` and `hat-1-up` through `hat-4-up-left` IDs. The profile reader
continues to accept the existing standard IDs and version-1 saves. A provider
predating this decision cannot read a file that contains raw bindings.

## Consequences

Settings can offer the actual layout for a device that presents as Xbox.
Unpictured inputs remain individually editable. Pictures and layout overrides
do not affect SDL ownership, game priority, the neutral-resume gate, or the
shared macro library. Reported flight-stick controls follow the same context,
release and cancellation rules as gamepad controls.
