# ADR-0453: Admit dock panels only from the installed shell executable

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** Compositor
- **Supersedes:** The "same positive Wayland client PID" binding rule of [ADR-0061](0061-authenticate-shell-window-actions-by-panel-owner.md); every other ADR-0061 rule stands
- **Superseded by:** None

## Context

[ADR-0061](0061-authenticate-shell-window-actions-by-panel-owner.md) binds the
`CompositorShell1` authority (ActivateWindow, CloseWindow, TaskListSnapshot,
and the Compositor1 inventory of [ADR-0452](0452-restrict-the-compositor-window-inventory-to-the-shell.md))
to the one Wayland client that owns every committed layer-shell surface with
scope `dock`. Layer-shell is open to every client on the socket and the scope
is a client-chosen string, so that rule trusted any client:

- a second client committing a `dock` surface made the owner set ambiguous and
  denied the real shell every action and task-list read (a denial of service);
- if the real dock was absent or late, the impostor's PID became the authority
  and could read titles and close, minimize or raise any window.

ADR-0061 listed this exact case as its revisit trigger.

## Decision

1. A layer surface contributes to the panel authority only when its client's
   executable is the installed shell. At surface creation the compositor
   resolves `/proc/<pid>/exe` for the Wayland peer-credential PID and compares
   it with `${CMAKE_INSTALL_FULL_BINDIR}/qindaqt-shell`, compiled into the
   plugin. This is the same exact-path rule already used for the ScreenShot2
   grant in `org.qindaqt.Shell.desktop`, and it matches how the session
   supervisor starts the shell (a `bin` sibling). The executable name alone is
   never enough. A trailing ` (deleted)` (a running shell replaced by a package
   upgrade) is stripped before the comparison.
2. A surface from any other executable is ignored, not counted: it can neither
   jam the single-owner rule nor become the owner. With no admitted dock, the
   authority is unbound and every shell call is denied.
3. A development/test session (the launcher gate `QINDAQT_DEVELOPMENT_CONTROL`
   plus `QINDAQT_TEST_SCENARIO`, the same gate as the Compositor1 mutators)
   admits every client, because the nested harness maps panels from probe and
   build-tree binaries. Production never sets the gate.
4. The remaining ADR-0061 behaviour is unchanged: all admitted live dock
   surfaces must share one positive PID, and credential lookup failure denies.
5. The policy is the pure `ShellPanelClientPolicy` plus `selectShellPanelOwner`
   in `QindaQt::CompositorShellActions`; the KWin adapter only supplies the pid
   and the committed surfaces.

## Consequences

- An unrelated client can no longer deny or capture shell authority in a
  production session. Tests: `compositor.shell-panel-client-policy`.
- A shell started from outside the install prefix (a build-tree run in the real
  session) is not honored; use the development gate for that.
- Residual: a same-user process that can run the installed shell binary with
  injected code is the shell. Same-user code injection or ptrace remains
  outside this boundary, as ADR-0061 states.
- The verdict is taken once at surface creation, not on every commit, so a
  per-frame commit costs no `/proc` read.

## Revisit when

The shell and panels split into separate processes, or the compositor launches
the shell itself and can hold a descriptor-provisioned capability instead.
