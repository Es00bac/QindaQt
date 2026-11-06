# ADR-0442: Leave fully transparent windows out of shell visibility

- **Status:** Accepted
- **Date:** 2026-11-05
- **Owners:** Compositor plugin (shell visibility, active-window identity)
- **Supersedes:** None
- **Superseded by:** None

## Context

On both of the owner's machines the dock did not reveal in a new session.
Edge hover, `Meta+Space` and popups all failed to bring it up, and the owner
had to middle-click the desktop to start an application. Once an application
had started, the dock auto-hid and revealed normally.

The live laptop session (2026-11-05, package r46) showed why.
`Compositor1.ShellVisibilitySnapshot` held one window besides the terminal the
owner had just started: xwaylandvideobridge's "Wayland to X Recording bridge",
1920x1080 at the output origin, fullscreen and maximized. xwaylandvideobridge
0.5.0 is autostarted from `/etc/xdg/autostart`. At startup it creates this
window so that X11 screen-sharing clients can find it. The window is an X11
`NORMAL` window that spans every screen, with `_NET_WM_WINDOW_OPACITY` 0, input
transparency, and the states `KeepBelow | FullScreen | SkipTaskbar | SkipPager
| SkipSwitcher`. Its `WM_HINTS` refuse input, but Qt always advertises
`WM_TAKE_FOCUS`, so KWin's `wantsInput()` returns true. No window is active at
login, so `X11Window::manage()` allows the activation and
`Workspace::requestFocus()` marks the bridge active.

The visibility producer admitted the bridge as an ordinary user window. The
policy therefore saw an active window whose frame covers the whole output. That
rule hides every panel on the output except `never` panels, and it overrides
reveals and holds ([ADR-0239](0239-publish-fullscreen-in-shell-visibility.md)).
When another application took focus, the bridge became an inactive maximized
window. Reveals worked again, but the `intelligent` dock now hid even over an
empty desktop. The session on qinda has the same window on its main output,
where it is currently maximized instead of fullscreen.

## Decision

1. A window whose KWin opacity is 0 takes no part in shell visibility. KWin's
   opacity comes from the client's `_NET_WM_WINDOW_OPACITY` or from a window
   rule. Effects never change it, and KWin's own decrease-opacity action stops
   at 0.1, so a value of 0 means that the window asked to be invisible. Like a
   dock or desktop window, it is left out silently. Its exclusion is not a
   degradation.
2. Tracking stays structural. The producer keeps watching every ordinary
   managed window, including a transparent one. An opacity change schedules a
   new generation, so a window that becomes visible joins the next snapshot.
3. The visibility snapshot and the active-window identity share one KWin
   projection, so the identity never names a window that the snapshot leaves
   out. While KWin holds activation on an invisible window, the identity
   reports no active window.
4. The policy is unchanged. A visible active fullscreen window still hides the
   panels on its output and overrides reveals.

## Consequences

- From the first moment of a session, an `intelligent` dock is visible over an
  empty desktop and every hide mode reveals.
- The bridge no longer counts as a maximized window, so it cannot keep a dock
  hidden over an empty desktop.
- KWin still activates the invisible bridge at login, so keyboard focus stays
  on it until the user chooses a window. That belongs to KWin fork focus
  policy, not to panel visibility.
- Only the compositor plugin changes. A machine gets the new behavior after the
  plugin is packaged and a new session starts.
- Test: `compositor.shell-visibility-window-admission`. It covers four cases:
  the bridge's projection is tracked but not admitted, translucent windows
  stay admitted, an unreadable opacity stays admitted, and separating tracking
  from admission does not make the producer watch any additional window.

## Revisit when

KWin starts to change `Window::opacity()` for its own transitions, which would
make a visible window briefly read 0, or a supported client turns out to need
participation while its opacity is 0.
