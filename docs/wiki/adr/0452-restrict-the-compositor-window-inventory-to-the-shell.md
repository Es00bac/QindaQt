# ADR-0452: Restrict the Compositor1 window inventory to the shell

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** Compositor
- **Supersedes:** None (enforces the rejection recorded in [ADR-0073](0073-publish-atomic-authenticated-task-facts.md))
- **Superseded by:** None

## Context

`org.qindaqt.Compositor1.Windows()` returned captions, resource classes,
geometry, active state and container ids to any peer on the user session bus.
[ADR-0073](0073-publish-atomic-authenticated-task-facts.md) rejected extending
that method because it would expose titles and topology to every peer, and
moved the production Task List to the authenticated `CompositorShell1`
`TaskListSnapshot`. The old method nevertheless stayed open and unauthenticated,
and every call also ran `registry.synchronize()` and the action-fence refresh.
A repository search found no production consumer of `Windows()`: only the
development harness, live probes and session proofs call it.

## Decision

1. `Windows()` admits a D-Bus caller only when the launcher created an isolated
   development/test session (the existing `QINDAQT_DEVELOPMENT_CONTROL` plus
   test-scenario gate that enables the `Compositor1` mutators), or when the bus
   daemon's credentials put the caller in the process that owns the production
   shell panels (the `CompositorShell1` authority).
2. Any other caller receives the standard D-Bus error
   `org.freedesktop.DBus.Error.AccessDenied`. The check runs before the
   registry is synchronized, so a denied peer cannot drive that work.
3. The policy is the small `WindowInventoryAccess` class, injected into the
   endpoint. An unset policy denies every D-Bus caller (fail closed).
4. The method list, reply schema and `WindowsChanged` hint are unchanged.

## Consequences

- Production unprivileged peers lose the inventory; `busctl` checks of a
  production session must run as the shell or use a development session.
- Nested and development sessions, the harness and the probes work unchanged.
- `WindowsChanged` is still a no-payload hint, so it leaks only timing.
- Test: `compositor.window-inventory-access`.

## Revisit when

A first-party unprivileged consumer needs window state; give it a redacted,
caption-free view rather than reopening this method.
