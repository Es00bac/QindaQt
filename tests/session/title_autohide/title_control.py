# SPDX-License-Identifier: GPL-3.0-or-later
"""Helpers for the title-autohide rows (ADR-0463) over the shade session."""

from __future__ import annotations

import time
from typing import Any

import dbus

from shade_control import Rect, button, pointer, rect
from shade_framebuffer import Frame, area_mismatch, parse_colour
from shade_session import ShadeSession

SETTINGS_SERVICE = "org.qindaqt.Settings1"
SETTINGS_PATH = "/org/qindaqt/Settings1"
WINDOW_KEY = "appearance.windowMaximizedTitleBar"
CONTAINER_KEY = "appearance.containerMaximizedTitleBar"

# The policy's dwell (140 ms) plus the slide (130 ms), with margin for the
# private compositor's own frame pacing.
REVEAL_SETTLE = 0.7
# The linger (320 ms) plus the slide out.
HIDE_SETTLE = 1.0
# A decoration or container chrome change needs a configure round trip.
OPTION_SETTLE = 1.2


def commit(key: str, value: str) -> dict[str, Any]:
    """One user-value write through the real Settings1 on the private bus."""
    settings = dbus.Interface(dbus.SessionBus().get_object(SETTINGS_SERVICE, SETTINGS_PATH),
                              SETTINGS_SERVICE)
    snapshot = settings.GetSnapshot(dbus.Array([key], signature="s"))
    if int(snapshot["status"]) != 0:
        raise RuntimeError(f"GetSnapshot refused {key}: {dict(snapshot)}")
    operation = dbus.Dictionary({"key": key, "kind": "set", "value": dbus.String(value)},
                                signature="sv")
    reply = settings.CommitUserTransaction(
        str(snapshot["epoch"]), dbus.UInt64(int(snapshot["revision"])),
        dbus.Array([operation], signature="a{sv}"))
    if int(reply["status"]) != 0:
        raise RuntimeError(f"CommitUserTransaction refused {key}: {dict(reply)}")
    time.sleep(OPTION_SETTLE)
    return {"key": key, "value": str(reply["values"][key]),
            "revisionAfter": int(reply["revisionAfter"])}


def double_click(session: ShadeSession, point: tuple[float, float]) -> None:
    """Two presses well inside the double-click interval."""
    control = session.control
    control.inject([pointer(*point)])
    time.sleep(0.05)
    for _ in range(2):
        control.inject([button("left", True)])
        time.sleep(0.04)
        control.inject([button("left", False)])
        time.sleep(0.08)
    time.sleep(0.3)


def park(session: ShadeSession) -> None:
    """Send the pointer where a capture parks it and let any bar leave."""
    width, height = session.config.logical_size
    session.pointer.move(width - 1, height - 1)
    time.sleep(HIDE_SETTLE)


def rest_at_top(session: ShadeSession, x: float) -> None:
    """Push the pointer against the top of the screen until the bar is down."""
    session.pointer.move(x, 0.0)
    time.sleep(REVEAL_SETTLE)


def onto_bar(session: ShadeSession, point: tuple[float, float]) -> None:
    """Drop the bar, then move down onto it the way a hand does."""
    rest_at_top(session, point[0])
    session.pointer.move(*point)
    time.sleep(0.25)


def fills_output(session: ShadeSession, geometry: dict[str, float],
                 tolerance: float = 1.5) -> bool:
    width, height = session.config.logical_size
    x, y, w, h = rect(geometry)
    return (abs(x) <= tolerance and abs(y) <= tolerance
            and abs(w - width) <= tolerance and abs(h - height) <= tolerance)


def rows_not(frame: Frame, x: float, colour: str, limit: int = 120) -> int:
    """Logical rows from the top of the output at column `x` that are not `colour`."""
    target = parse_colour(colour)
    column = int(x * frame.scale)
    rows = 0
    while rows < limit:
        value = frame.rgb(column, int(rows * frame.scale))
        if all(abs(value[index] - target[index]) <= 3 for index in range(3)):
            break
        rows += 1
    return rows


def rows_are(frame: Frame, area: Rect, colour: str) -> bool:
    return area_mismatch(frame, area, None, colour)["mismatched"] == 0


def area_difference(first: Frame, second: Frame, area: Rect, step: int = 2) -> dict[str, Any]:
    """Sampled device pixels in a logical area that differ between two captures."""
    ax, ay, aw, ah = (value * first.scale for value in area)
    left, top = max(0, int(ax)), max(0, int(ay))
    right, bottom = min(first.width, int(ax + aw)), min(first.height, int(ay + ah))
    differing = sampled = 0
    for y in range(top, bottom, step):
        for x in range(left, right, step):
            sampled += 1
            a, b = first.rgb(x, y), second.rgb(x, y)
            if any(abs(a[index] - b[index]) > 3 for index in range(3)):
                differing += 1
    return {"differing": differing, "sampled": sampled,
            "fraction": (differing / sampled) if sampled else 0.0}
