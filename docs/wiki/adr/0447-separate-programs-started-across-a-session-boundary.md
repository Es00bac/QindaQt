# ADR-0447: Separate programs started across a session boundary

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** Controller input (Platform)
- **Supersedes:** None (amends the relation rules of [ADR-0428](0428-pause-controller-desktop-input-only-for-the-focused-application.md))
- **Superseded by:** None

## Context

[ADR-0428](0428-pause-controller-desktop-input-only-for-the-focused-application.md)
pauses a controller's desktop output (pointer, keys, dictation) only while a
process holding its nodes belongs to the application that owns the focused
window. A holder belonged to that application through any of these:

- the same process;
- unbounded ancestry in either direction (32 parent hops);
- a shared non-compositor session;
- a shared private cgroup;
- one Wine prefix.

On 2026-11-07 the owner's DualSense stopped driving the pointer and the
dictation buttons whenever QQTerm was focused, but kept working with Firefox
focused. Power-cycling the pad did not help.

- The holder was a headless `qinda-origin` test game that an agent session ran
  inside a virtual `qindaqt-kwin --virtual` compositor, with no visible window.
- One QQTerm process hosts every tab, so its process tree reached every agent's
  test game: `qqterm → zsh (tab) → claude → zsh (agent shell) → python3 →
  dbus-run-session → qindaqt-kwin --virtual → session.sh → qinda-origin`.
- Because QQTerm was an ancestor of the holder, the focused terminal "owned" the
  game.
- Agents start such runs continuously, so the pad kept pausing and recovering as
  runs came and went.

The same shape blocks the pad for any program started from a terminal tab while
the terminal, not the program, is focused. That program is not in the foreground.
QQTerm currently runs in the login `session-*.scope`, which the cgroup rule
ignores. A terminal launched into its own `app-*.scope` would share that private
cgroup with everything its tabs start, so the same pause would return through the
cgroup rule even after ancestry was fixed.

## Decision

A program that another process started through a session boundary is a separate
program.

1. **Separation.** If either the holder or the focused window's process descends
   from the other (the bounded walk below) and their session ids (`getsid`) are
   both readable and differ, a `setsid()` boundary lies between them. A terminal
   tab, an agent shell or a detached launch creates one. In that case no ancestry,
   shared-session or shared-cgroup relation joins them. Only one Wine prefix
   still does, because Wine spans sessions by design (`winedevice.exe` holds the
   HID nodes and the game's `.exe` owns the window), and a terminal is never a
   Wine process.
2. **Ancestry within one session.** Ancestry relates the two processes only when
   both have the same readable, positive session id. The walk is unchanged: at
   most 32 hops, stopping at pid 1, the compositor and other users' processes.
   An unreadable session id establishes no ancestry.

A session id is inherited and a new one starts only at `setsid()`. Equal
endpoints therefore mean that no boundary lies between them, and different
endpoints mean that one does. Outside the compositor's own session, two processes
in one session are already related by the private-session rule. Ancestry
therefore still adds a relation only inside the compositor's session, or when the
compositor's identity is unknown. gamescope, a launcher and their games are
related through the shared session: a desktop launch leads its own session, and
its children inherit it.

A rule based on the compositor or display was rejected. gamescope is a nested
compositor whose games must keep priority when its window is focused, and
`WAYLAND_DISPLAY` differs for gamescope children exactly as it does for a
virtual compositor. Only the session separates "this application started its own
helper" from "a shell started an unrelated program".

## Consequences

- An ordinary focused window (a terminal, browser or editor) keeps desktop
  control while a background or headless game holds the pad. This applies
  whatever cgroup the terminal runs in.
- When the game is in the foreground, it keeps priority. That covers the game's
  own window, a window in the game's session, gamescope hosting it, a Wine game's
  `.exe` and Steam.
- A launcher that detaches its game into a new session no longer pauses the pad
  while the launcher's own window is focused, even if both share a private scope.
  The game's window still pauses it. This follows the owner's rule: only a game
  in the foreground takes the controller from the desktop.
- `qindaqt.controller-focus-ownership` reconstructs the reported process tree,
  both in the measured login scope and in a shared app scope. It also covers a
  terminal-launched game, a detached launcher and Wine across sessions. The test
  fails on the ADR-0428 rule (incident) and on an ancestry-only fix (shared app
  scope). The ancestry fixtures place their processes in the compositor's
  session, so the private-session rule cannot relate them by itself.
- Headless test harnesses should still hide physical pads from SDL
  (`SDL_GAMECONTROLLER_IGNORE_DEVICES`, `SDL_HIDAPI_IGNORE_DEVICES`). They no
  longer pause desktop control, but otherwise the owner's presses leak into
  automated runs.

## Revisit when

- a supported launcher is found whose game must keep priority while only the
  launcher's window is focused, across a session boundary; or
- the compositor can report the client process of every surface on a display, so
  a holder can be tied to a visible window directly instead of through process
  facts.
