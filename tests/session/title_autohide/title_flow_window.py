# SPDX-License-Identifier: GPL-3.0-or-later
"""An ordinary window's auto-hidden maximized title bar (ADR-0463).

A real server-decorated GTK client is maximized with the option on. Every
verdict that has to hold is judged from real input, geometry and the
compositor's diagnostics, so the row does not depend on pixel capture:

- the client reports each press in its own surface coordinates, which says
  where the client's surface starts: a press 200 px down the screen lands
  200 px down a client that owns the title rows, and one bar-height less down
  a client that sits under a title bar;
- a press on the dropped bar reaches no client at all;
- the dropped bar's own gestures act on the window: double-click restores,
  a drag pulls it out of maximize, the wheel rolls it up;
- `hybrid.titleReveal` says the bar's scene image is visible, where it is and
  how much of it the decoration painted.

Captured pixels are checked as well whenever the compositor grants a capture.
"""

from __future__ import annotations

import time

from iconify_control import WHEEL_AWAY, iconified_windows, wait_iconified, wheel
from shade_control import button, pointer, rect, wait_for
from shade_fixtures import MEMBER_A_COLOUR
from shade_framebuffer import pixel_matches
from title_control import (WINDOW_KEY, commit, double_click, fills_output, onto_bar, park,
                           rest_at_top, rows_are, rows_not)
from title_session import TitleSession

TITLE = "Autohide window"
COLOUR = MEMBER_A_COLOUR
# Where presses probe the client's position: well below any title bar.
PROBE_Y = 200.0


def run(session: TitleSession) -> None:
    control = session.control
    width, _height = session.config.logical_size
    mid = width / 2
    pixel_x = mid - 240

    def geometry() -> dict[str, float]:
        return control.windows()[TITLE]["geometry"]

    def maximized() -> bool:
        return fills_output(session, geometry())

    def client_offset(label: str) -> float | None:
        """Rows between the top of the screen and the client's surface, from
        one real press; None when no client received it."""
        received = session.presses(label, (mid, PROBE_Y))
        mine = [press for press in received if press["title"] == TITLE]
        return PROBE_Y - float(mine[0]["y"]) if len(mine) == 1 and len(received) == 1 else None

    session.fixtures.gtk(TITLE, COLOUR, "ssd", 720, 480)
    wait_for("window mapped", lambda: TITLE in control.windows(), 30)
    session.wait_frames_settled([TITLE])
    window = control.windows()[TITLE]
    session.step("mapped", window={key: window.get(key) for key in (
        "id", "geometry", "serverDecorated", "decorationClass")})
    session.verdict("windowIsServerDecorated", bool(window["serverDecorated"]))

    x, y, w, _h = rect(window["geometry"])
    double_click(session, (x + w / 2, y + 12))
    wait_for("window maximized", maximized, 8)
    time.sleep(0.6)
    bar_rows = client_offset("default-client-position")
    session.step("default-title-bar", rows=bar_rows)
    session.verdict("titleBarReservesItsRowsByDefault",
                    bar_rows is not None and 16.0 <= bar_rows <= 64.0)
    bar_rows = bar_rows or 28.0
    title_y = bar_rows / 2
    shown = session.capture("01-maximized-title-shown")
    if shown is not None:
        session.verdict("pixelsTitleBarShownByDefault",
                        abs(rows_not(shown, pixel_x, COLOUR) - bar_rows) <= 2)

    session.step("option-on", **commit(WINDOW_KEY, "auto-hide"))
    offset = client_offset("auto-hidden-client-position")
    session.verdict("clientFillsTitleRows", offset is not None and abs(offset) <= 1.0)
    session.verdict("frameStillFillsTheOutput", maximized())
    title_rows = (0.0, 0.0, width, bar_rows + 8.0)
    hidden = session.capture("02-auto-hidden")
    if hidden is not None:
        session.verdict("pixelsClientFillsTitleRows", rows_are(hidden, title_rows, COLOUR))

    received = session.presses("hidden-rows", (mid, title_y))
    session.verdict("hiddenRowsBelongToTheClient",
                    [press["title"] for press in received] == [TITLE]
                    and abs(float(received[0]["y"]) - title_y) <= 1.0)
    wheel(session, (mid, title_y), WHEEL_AWAY)
    time.sleep(0.5)
    session.verdict("wheelOverHiddenRowsDoesNotRollUp",
                    not iconified_windows(session) and not control.windows()[TITLE]["hidden"])
    session.verdict("nothingPresentedWhileThePointerIsAway",
                    not session.title_reveal().get("kind"))

    # Across the top and away again inside the dwell: nothing may drop.
    session.pointer.move(mid, 300)
    time.sleep(0.4)
    session.pointer.move(mid, 0.0)
    time.sleep(0.03)
    session.pointer.move(mid, 300)
    time.sleep(0.5)
    session.verdict("quickCrossingShowsNothing", not session.title_reveal().get("kind"))

    # A drag that began in the client and rests at the top edge is the
    # client's (a text selection): no bar may drop under a held button.
    control.inject([pointer(mid, 300)])
    time.sleep(0.05)
    control.inject([button("left", True)])
    session.pointer.move(mid, 0.0)
    time.sleep(0.7)
    during_drag = session.title_reveal().get("kind")
    control.inject([button("left", False)])
    time.sleep(0.3)
    session.verdict("clientDragToTheTopDropsNothing", not during_drag)
    session.pointer.move(mid, 300)
    time.sleep(0.6)

    # Resting against the top of the screen drops the bar over the client.
    rest_at_top(session, mid)
    reveal = session.title_reveal()
    session.step("dropped-bar", titleReveal=reveal)
    session.verdict("barDropsAtTheScreenTop",
                    reveal.get("kind") == "window" and reveal.get("id") == window["id"]
                    and float(reveal.get("progress") or 0.0) >= 0.999)
    session.verdict("barIsPaintedIntoAVisibleSceneItem",
                    bool(reveal.get("sceneItemVisible"))
                    and float(reveal.get("paintedInkFraction") or 0.0) >= 0.9
                    and abs(float(reveal.get("titleHeight") or 0.0) - bar_rows) <= 1.0)
    session.verdict("barCoversTheClientsFirstRows",
                    abs(float(reveal.get("y", -1.0))) <= 0.5
                    and abs(float(reveal.get("width") or 0.0) - width) <= 1.5
                    and abs(float(reveal.get("height") or 0.0) - bar_rows) <= 1.0)
    revealed = session.capture("04-revealed", hover_point=(mid, 0.0))
    if revealed is not None:
        dropped_rows = rows_not(revealed, pixel_x, COLOUR)
        session.step("dropped-bar-pixels", rows=dropped_rows)
        session.verdict("pixelsBarDropsOverTheClient",
                        bar_rows - 2 <= dropped_rows <= bar_rows + 10
                        and pixel_matches(revealed, (pixel_x, dropped_rows + 24), COLOUR))

    # Down onto the bar: it stays, and its rows are no longer the client's.
    session.pointer.move(mid, title_y)
    time.sleep(0.9)
    session.verdict("barStaysUnderThePointer", session.title_reveal().get("kind") == "window")
    received = session.presses("dropped-bar", (mid, title_y))
    session.verdict("barPressIsNotTheClients", received == [])
    # Over the client, not above it: the client is neither moved nor resized.
    time.sleep(0.6)
    rest_at_top(session, mid)
    session.pointer.move(mid, title_y)
    time.sleep(0.2)
    still = session.title_reveal().get("kind") == "window"
    session.pointer.move(mid, PROBE_Y)
    under = client_offset("client-under-the-dropped-bar")
    session.verdict("clientKeepsItsPlaceUnderTheBar",
                    still and maximized() and under is not None and abs(under) <= 1.0)

    # The press on the client already dismissed the bar; so does plain leaving.
    rest_at_top(session, mid)
    session.pointer.move(mid, 420)
    park(session)
    session.verdict("barLeavesAfterThePointer", not session.title_reveal().get("kind"))
    received = session.presses("rows-after-the-bar-left", (mid, title_y))
    session.verdict("rowsReturnToTheClient", [press["title"] for press in received] == [TITLE])
    gone = session.capture("06-bar-gone")
    if gone is not None:
        session.verdict("pixelsBarLeaves", rows_are(gone, title_rows, COLOUR))

    session.step("option-off", **commit(WINDOW_KEY, "shown"))
    back = client_offset("option-off-client-position")
    session.verdict("optionOffBringsTheBarBack", back is not None and abs(back - bar_rows) <= 1.0)
    session.step("option-on-again", **commit(WINDOW_KEY, "auto-hide"))

    # The dropped bar is the window's own title bar: double-click restores.
    time.sleep(0.6)
    onto_bar(session, (mid, title_y))
    double_click(session, (mid, title_y))
    wait_for("restored by the dropped bar", lambda: not maximized(), 8)
    session.verdict("barDoubleClickRestores", True)
    session.wait_frames_settled([TITLE])
    session.verdict("barIsPutAwayWhenTheWindowRestores", not session.title_reveal().get("kind"))
    fx, fy, fw, _fh = rect(geometry())

    double_click(session, (fx + fw / 2, fy + 12))
    wait_for("maximized again", maximized, 8)
    time.sleep(0.6)
    again = client_offset("maximized-again-client-position")
    session.verdict("maximizingAgainHidesTheBar", again is not None and abs(again) <= 1.0)

    # Its drag pulls the window out of maximize, as a real title bar's does.
    time.sleep(0.6)
    onto_bar(session, (mid, title_y))
    session.pointer.drag((mid, title_y), (mid - 160, 330))
    wait_for("dragged out of maximize", lambda: not maximized(), 8)
    session.wait_frames_settled([TITLE])
    gx, gy, gw, gh = rect(geometry())
    session.step("dragged", geometry=[gx, gy, gw, gh])
    session.verdict("barDragRestoresAndMovesTheWindow", gy > 150 and gw < width - 4)

    # Its wheel rolls the window up to its icon (ADR-0203).
    time.sleep(0.6)
    double_click(session, (gx + gw / 2, gy + 12))
    wait_for("maximized for roll-up", maximized, 8)
    time.sleep(0.6)
    onto_bar(session, (mid, title_y))
    wheel(session, (mid, title_y), WHEEL_AWAY)
    chip = wait_iconified(session, window["id"], 6)
    session.step("rolled-up", chip=list(chip))
    session.verdict("wheelOnTheBarRollsTheWindowUp", chip is not None)
    park(session)
    session.verdict("barIsPutAwayWhenTheWindowRollsUp", not session.title_reveal().get("kind"))
    session.capture("10-rolled-up")
