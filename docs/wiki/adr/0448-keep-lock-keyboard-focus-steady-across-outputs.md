# ADR-0448: Keep lock keyboard focus steady across outputs

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** Native session lock (Platform)
- **Supersedes:** None (amends the focus rules under [ADR-0294](0294-native-session-lock-authority.md) and the greeter of [ADR-0382](0382-start-native-lock-authentication-on-user-input.md))
- **Superseded by:** None

## Context

With two displays connected, the owner could not unlock. Keyboard focus flipped
between the two outputs' lock greeters many times a second, so typed characters
landed in alternating password fields. Unplugging the second display was the
only way in.

- The compositor (`qindaqt-kwin`, `SessionLockWindow::committed`) activated a
  lock window on **every** valid surface commit, not just its first map.
- Activation raises the window, and while locked the keyboard went to the
  topmost lock window in the stacking order.
- Every greeter commits continuously: the clock ticks, the caret blinks, and the
  animated screen saver draws every frame. Two outputs therefore took focus from
  each other on every frame.
- Each output's greeter had its own password field, so any focus change while
  typing split the password, even one the user caused by moving the pointer.

## Decision

**Compositor (`qindaqt-kwin`).**
- A lock window activates itself once, on its first map. It does so only when no
  other live lock window is active, or when it sits on the active output.
- After that, lock focus moves only when the pointer enters another output's
  lock window (`LockScreenFilter`, unchanged), or when the focused lock window
  goes away.
- While locked, keyboard focus follows the active lock window. The topmost lock
  window is used only when none is active, so stacking churn cannot move focus.

**Greeter (`src/lock_greeter`).**
- One `CredentialDraft`, owned by `NativeWindows`, backs every output's password
  field. Each field writes its text there and mirrors it back.
- A greeter created later, for example on an output plugged in while locked,
  starts from what has already been typed.
- Clearing stays with the controller: `clearFields` clears every field, and so
  the draft.

## Consequences

- Typing keeps going into one entry whichever output has focus. Enter submits
  the whole password from any output.
- The draft holds the typed secret only while the greeter process lives. That is
  no change in exposure: each QML field already held the same text.
- Regression evidence: `testNativeSessionLock multiOutputKeyboardFocusStable`
  in the fork, which runs two outputs with frame churn and checks pointer
  handoff, and `lock.greeter-ui` with two views sharing one draft.
- The fork change ships in a new `gui-wm/qindaqt-kwin` revision. The greeter
  change ships in the next QindaQt revision. The shared entry alone already
  stops a split password even on an unfixed compositor.
