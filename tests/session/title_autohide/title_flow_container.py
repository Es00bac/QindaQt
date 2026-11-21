# SPDX-License-Identifier: GPL-3.0-or-later
"""A container's auto-hidden maximized title row (ADR-0463).

Two real clients are grouped and the container is maximized from its shared
title row. With the option on, the published outer frame starts the row's
height above the work area so the members fill the whole area. As in the
window flow, every verdict that has to hold comes from real input, published
geometry and diagnostics: presses say whose input the content's first rows
are in each state, and the dropped row's own gestures (double-click, drag,
wheel) still restore, move and roll up the container. Pixels are compared as
well whenever the compositor grants a capture.
"""

from __future__ import annotations

import time
from typing import Any

from iconify_control import WHEEL_AWAY, WHEEL_TOWARD, wheel
from shade_control import SHARED_ROW_HEIGHT, rect, wait_for
from shade_fixtures import (MEMBER_A_COLOUR, MEMBER_A_TITLE, MEMBER_B_COLOUR,
                            MEMBER_B_TITLE)
from title_control import (CONTAINER_KEY, area_difference, commit, double_click, onto_bar, park,
                           rest_at_top)
from title_session import TitleSession
from touch_flow_chrome import _container, _free_row_x

MEMBERS = (MEMBER_A_TITLE, MEMBER_B_TITLE)
# Inside the rows the title row drops into, below a member's own handlebar.
ROW_PROBE_Y = 22.0


def _close(actual: float, expected: float, tolerance: float = 1.5) -> bool:
    return abs(actual - expected) <= tolerance


def run(session: TitleSession) -> None:
    control = session.control
    width, height = session.config.logical_size
    # Maximize from the shared row: its double-click is inert by default.
    session.step("double-click-maximizes",
                 **commit("appearance.containerTitleDoubleClick", "maximize"))

    session.fixtures.gtk(MEMBER_A_TITLE, MEMBER_A_COLOUR, "ssd", 560, 380)
    session.fixtures.gtk(MEMBER_B_TITLE, MEMBER_B_COLOUR, "ssd", 560, 380)
    wait_for("members mapped", lambda: all(t in control.windows() for t in MEMBERS), 45)
    session.wait_frames_settled(MEMBERS)
    session.dock(MEMBER_A_TITLE, MEMBER_B_TITLE)

    def grouped() -> str | None:
        current = control.windows()
        left = current[MEMBER_A_TITLE].get("containerId")
        return left if left and left == current[MEMBER_B_TITLE].get("containerId") else None

    container_id = wait_for("members grouped", grouped, 10)
    session.wait_frames_settled(MEMBERS)

    def entry() -> dict[str, Any]:
        return wait_for("container published",
                        lambda: (c := _container(session, container_id))
                        and c.get("outerFrame") and c.get("outerTitleBar") and c, 5)

    def outer() -> tuple[float, float, float, float]:
        return rect(entry()["outerFrame"])

    def row_point(dropped: bool = False) -> tuple[float, float]:
        current = entry()
        bar = current["outerTitleBar"]
        y = bar["y"] + bar["height"] / 2.0 + (SHARED_ROW_HEIGHT if dropped else 0.0)
        return (_free_row_x(bar, current["tabs"]), y)

    def members_top() -> float:
        current = control.windows()
        return min(rect(current[title]["targetGeometry"])[1] for title in MEMBERS)

    def frame_is(expected: tuple[float, float, float, float]):
        return lambda: all(_close(a, e) for a, e in zip(outer(), expected))

    def member_press(label: str, x: float) -> list[str]:
        return [str(press["title"]) for press in session.presses(label, (x, ROW_PROBE_Y))]

    inside = (0.0, 0.0, width, height)
    above = (0.0, -SHARED_ROW_HEIGHT, width, height + SHARED_ROW_HEIGHT)

    double_click(session, row_point())
    wait_for("container maximized", frame_is(inside), 8)
    session.wait_frames_settled(MEMBERS)
    session.step("maximized", outerFrame=list(outer()), membersTop=members_top())
    session.verdict("rowReservesItsRowsByDefault", _close(members_top(), SHARED_ROW_HEIGHT))
    session.capture("01-maximized-row-shown")

    session.step("option-on", **commit(CONTAINER_KEY, "auto-hide"))
    wait_for("row above the work area", frame_is(above), 8)
    session.wait_frames_settled(MEMBERS)
    session.step("hidden", outerFrame=list(outer()), membersTop=members_top())
    session.verdict("rowMovesAboveTheWorkArea", frame_is(above)())
    session.verdict("membersFillTheWorkArea", _close(members_top(), 0.0))
    session.verdict("nothingPresentedWhileThePointerIsAway",
                    not session.title_reveal().get("kind"))
    hidden = session.capture("02-row-hidden")

    # While hidden the content's first rows are the members' own.
    drop_x, drop_y = row_point(dropped=True)
    receivers = member_press("hidden-rows", drop_x)
    session.verdict("hiddenRowLeavesMembersTheirInput",
                    len(receivers) == 1 and receivers[0] in MEMBERS)

    time.sleep(0.6)
    rest_at_top(session, drop_x)
    reveal = session.title_reveal()
    session.step("dropped-row", titleReveal=reveal)
    session.verdict("rowDropsAtTheScreenTop",
                    reveal.get("kind") == "container" and reveal.get("id") == container_id
                    and float(reveal.get("progress") or 0.0) >= 0.999
                    and bool(reveal.get("sceneItemVisible")))
    session.verdict("rowCoversTheMembersFirstRows",
                    abs(float(reveal.get("y", -1.0))) <= 0.5
                    and _close(float(reveal.get("height") or 0.0), SHARED_ROW_HEIGHT)
                    and _close(float(reveal.get("width") or 0.0), width))
    # Over the members, not above them: nothing was shifted or resized.
    session.verdict("membersKeepTheirPlace", _close(members_top(), 0.0) and frame_is(above)())
    revealed = session.capture("04-row-dropped", hover_point=(drop_x, 0.0))
    if hidden is not None and revealed is not None:
        change = area_difference(hidden, revealed, (0.0, 0.0, width, SHARED_ROW_HEIGHT))
        below = area_difference(hidden, revealed, (0.0, SHARED_ROW_HEIGHT + 30.0, width, 200.0))
        session.step("row-dropped-pixels", changed=change, below=below)
        session.verdict("pixelsRowDropsOverTheMembers",
                        change["fraction"] > 0.5 and below["fraction"] < 0.01)

    session.pointer.move(drop_x, drop_y)
    time.sleep(0.9)
    session.verdict("rowStaysUnderThePointer", session.title_reveal().get("kind") == "container")
    receivers = member_press("dropped-row", drop_x)
    session.verdict("droppedRowTakesItsOwnInput", receivers == [])

    session.pointer.move(drop_x, 420)
    park(session)
    session.verdict("rowLeavesAfterThePointer", not session.title_reveal().get("kind"))
    receivers = member_press("rows-after-the-row-left", drop_x)
    session.verdict("rowsReturnToTheMembers", len(receivers) == 1 and receivers[0] in MEMBERS)

    # The dropped row is the container's own: double-click restores it.
    time.sleep(0.6)
    onto_bar(session, (drop_x, drop_y))
    double_click(session, (drop_x, drop_y))
    wait_for("restored by the dropped row", lambda: outer()[1] >= -0.5 and outer()[3] < height, 8)
    session.wait_frames_settled(MEMBERS)
    restored = outer()
    session.step("restored", outerFrame=list(restored))
    session.verdict("droppedRowDoubleClickRestores", restored[2] < width)

    time.sleep(0.6)
    double_click(session, row_point())
    wait_for("maximized again", frame_is(above), 8)
    session.wait_frames_settled(MEMBERS)
    session.verdict("maximizingAgainHidesTheRow", _close(members_top(), 0.0))

    # Its drag pulls the container out of maximize with the row under the pointer.
    time.sleep(0.6)
    drop_x, drop_y = row_point(dropped=True)
    onto_bar(session, (drop_x, drop_y))
    end = (drop_x - 140, 320.0)
    session.pointer.drag((drop_x, drop_y), end)
    wait_for("dragged out of maximize", lambda: outer()[3] < height, 8)
    session.wait_frames_settled(MEMBERS)
    dragged = outer()
    session.step("dragged", outerFrame=list(dragged), pointer=list(end))
    session.verdict("droppedRowDragRestoresUnderThePointer",
                    dragged[1] <= end[1] <= dragged[1] + SHARED_ROW_HEIGHT + 1.0)

    # Rolled up from the dropped row, the strip lies inside the work area.
    time.sleep(0.6)
    double_click(session, row_point())
    wait_for("maximized for roll-up", frame_is(above), 8)
    session.wait_frames_settled(MEMBERS)
    drop_x, drop_y = row_point(dropped=True)
    onto_bar(session, (drop_x, drop_y))
    wheel(session, (drop_x, drop_y), WHEEL_AWAY)
    strips = wait_for("rolled up",
                      lambda: session.hybrid_summary().get("shadedStripFrames") or None, 8)
    strip = strips[0]
    session.step("rolled-up", strip=strip)
    session.verdict("rolledUpStripStaysInsideTheWorkArea", strip["y"] >= -0.5)
    park(session)
    session.capture("06-rolled-up")
    wheel(session, (strip["x"] + strip["width"] * 0.3, strip["y"] + strip["height"] / 2),
          WHEEL_TOWARD)
    wait_for("unrolled", lambda: not session.hybrid_summary().get("shadedStripFrames"), 8)
    wait_for("unrolled into the hidden-row frame", frame_is(above), 8)
    session.verdict("unrollReturnsToTheHiddenRowFrame", _close(members_top(), 0.0))

    session.step("option-off", **commit(CONTAINER_KEY, "shown"))
    wait_for("row back inside", frame_is(inside), 8)
    session.verdict("optionOffPutsTheRowBackInside", _close(members_top(), SHARED_ROW_HEIGHT))
    park(session)
    session.capture("07-option-off")
