# ADR-0447: Relate controller holders by ancestry only within one session

- **Status:** Accepted
- **Date:** 2026-11-07
- **Owners:** Controller input (Platform)
- **Supersedes:** None (amends the ancestry rule of [ADR-0428](0428-pause-controller-desktop-input-only-for-the-focused-application.md))
- **Superseded by:** None

## Context

[ADR-0428](0428-pause-controller-desktop-input-only-for-the-focused-application.md)
pauses a controller's desktop output (pointer, keys, dictation) only while a
process holding its nodes belongs to the application that owns the focused
window. One relation was unbounded process ancestry in either direction, up to
32 parent hops.

On 2026-11-07 the owner's DualSense stopped driving the pointer and the
dictation buttons whenever QQTerm was focused, but kept working with Firefox
focused. Power-cycling the pad did not help. The holder was a headless
`qinda-origin` test game that an agent session ran inside a virtual
`qindaqt-kwin --virtual` compositor, on no visible display. One QQTerm process
hosts every tab, so its process tree reached every agent's test game:
`qqterm → zsh (tab) → claude → zsh (agent shell) → python3 → dbus-run-session →
qindaqt-kwin --virtual → session.sh → qinda-origin`. Because QQTerm was an ancestor
of the holder, the focused terminal "owned" the game. Agents start such runs
continuously, so the pad kept pausing and recovering as runs came and went.

The same shape blocks the pad for any program started from a terminal tab while
the terminal, not the program, is focused. That program is not in the foreground.

## Decision

Ancestry relates the holder and the focused window's process only when both
are in the same session (`getsid`). The parent walk is unchanged (32 hops; it
stops at pid 1, the compositor and other users' processes), but it applies only
to two processes that share a readable, positive session id. An unreadable
session id establishes no ancestry.

A session id is inherited and a new one starts only at `setsid()`. Equal
endpoints therefore mean that no session boundary lies between them. Terminal
tabs and agent shells are session leaders, and so are desktop launches, so:

- a focused terminal never owns games launched from its tabs, on any display;
- gamescope or a launcher keeps the games it starts in its own session, so
  focusing gamescope or the launcher window still yields the pad;
- the private-session, private-cgroup and Wine-prefix rules are unchanged.

A rule based on the compositor or display was rejected. gamescope is a nested
compositor whose games must keep priority when its window is focused, and
`WAYLAND_DISPLAY` differs for gamescope children exactly as it does for a
virtual compositor. Only the session separates "this application started its own
helper" from "a shell started an unrelated program".

## Consequences

- With an ordinary window (terminal, browser, editor) focused, a background or
  headless game never pauses desktop control. With the game's own window, its
  same-session launcher or its gamescope focused, the game keeps priority.
- Ancestry now adds a relation only inside the compositor's own session (or when
  the compositor's identity is unknown). Outside it, two related processes in
  one session are already joined by the private-session rule.
- A launcher that deliberately starts its game in a new session, and is the
  focused window while the game holds the pad, no longer pauses control. The
  game's own window still does, and so does a `systemd-run` scope through the
  cgroup rule.
- `qindaqt.controller-focus-ownership` reconstructs the reported process tree.
  The test fails on the ADR-0428 rule and passes with this one. The ancestry
  fixtures now place their processes in one session, as real launchers do.
- Headless test harnesses should still hide physical pads from SDL
  (`SDL_GAMECONTROLLER_IGNORE_DEVICES`, `SDL_HIDAPI_IGNORE_DEVICES`). Otherwise
  the owner's button presses leak into automated runs, though they no longer
  pause the desktop.

## Revisit when

- a supported launcher is found that both owns the focused window and runs its
  game in a separate session without a private cgroup or Wine prefix; or
- the compositor can report the client process of every surface on a display, so
  a holder can be tied to a visible window directly instead of through process
  facts.
