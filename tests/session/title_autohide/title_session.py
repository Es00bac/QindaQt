# SPDX-License-Identifier: GPL-3.0-or-later
"""The shade session for a compositor whose memory cannot be read (ADR-0385).

qindaqt-kwin makes itself non-dumpable, so the shade session's two /proc
reads fail there: the mapped-library list and the swapchain memfds. This
subclass keeps every other helper and replaces only those two:

- captures come from the compositor's own ScreenShot2 interface on the
  private bus. The runner authorizes this interpreter through a desktop entry
  in the private XDG_DATA_HOME, the same permission path a screenshot
  application uses, and selects the OpenGL compositor ScreenShot2 requires.
  The fork's capture authority still refuses when its capture broker is not
  running, which is the case in these private sessions today; a capture is
  then recorded as unavailable and no pixel verdict is claimed;
- the mapped-library list is recorded when it can be read and left null when
  it cannot. The runner then accepts the verdicts themselves as the load
  proof: only this build's decoration and compositor plugins implement the
  option under test.
"""

from __future__ import annotations

import os
import threading
import time
from pathlib import Path

import dbus

from shade_control import PointerDriver, connect, wait_for
from shade_fixtures import BACKDROP_COLOUR, BACKDROP_TITLE
from shade_framebuffer import CaptureError, Frame, encode_png
from shade_session import ShadeSession

SCREENSHOT = "org.qindaqt.KWin.ScreenShot2"
SCREENSHOT_PATH = "/org/qindaqt/KWin/ScreenShot2"
# QImage::Format values ScreenShot2 hands out for an opaque output.
_BGRA_FORMATS = {4, 5, 6}        # RGB32, ARGB32, ARGB32_Premultiplied
_RGBA_FORMATS = {16, 17, 18}     # RGBX8888, RGBA8888, RGBA8888_Premultiplied


def _read_all(descriptor: int, sink: list[bytes]) -> None:
    with os.fdopen(descriptor, "rb") as stream:
        sink.append(stream.read())


def screenshot(scale: float) -> Frame:
    """One native-resolution capture of the active output, without the cursor."""
    interface = dbus.Interface(dbus.SessionBus().get_object(SCREENSHOT, SCREENSHOT_PATH),
                               SCREENSHOT)
    read_end, write_end = os.pipe()
    chunks: list[bytes] = []
    reader = threading.Thread(target=_read_all, args=(read_end, chunks), daemon=True)
    reader.start()
    try:
        results = interface.CaptureActiveScreen(
            dbus.Dictionary({"native-resolution": dbus.Boolean(True),
                             "include-cursor": dbus.Boolean(False)}, signature="sv"),
            dbus.types.UnixFd(write_end))
    finally:
        os.close(write_end)
    reader.join(timeout=20)
    if reader.is_alive() or not chunks:
        raise CaptureError("ScreenShot2 never finished writing the capture")
    width, height = int(results["width"]), int(results["height"])
    stride, image_format = int(results["stride"]), int(results["format"])
    data = chunks[0]
    if len(data) < stride * height:
        raise CaptureError(f"ScreenShot2 wrote {len(data)} bytes for {width}x{height}")
    if stride != width * 4:
        data = b"".join(data[row * stride: row * stride + width * 4] for row in range(height))
    else:
        data = data[: width * height * 4]
    if image_format in _RGBA_FORMATS:
        swapped = bytearray(data)
        swapped[0::4], swapped[2::4] = data[2::4], data[0::4]
        data = bytes(swapped)
    elif image_format not in _BGRA_FORMATS:
        raise CaptureError(f"ScreenShot2 returned unsupported QImage format {image_format}")
    return Frame(data, width, height, scale, f"screenshot2-format-{image_format}")


class TitleSession(ShadeSession):
    _capture_refusal: str | None = None

    def start(self) -> None:
        self._control = connect()
        self._pointer = PointerDriver(self._control)
        try:
            maps = Path(f"/proc/{os.getppid()}/maps").read_text(encoding="utf-8")
            self.evidence["mappedQindaqtLibraries"] = sorted(
                {line.split()[-1] for line in maps.splitlines()
                 if "qindaqt" in line and ".so" in line})
        except PermissionError:
            self.evidence["mappedQindaqtLibraries"] = None
        capabilities = self.control.capabilities()
        self.step("capabilities", controlMode=capabilities.get("controlMode"),
                  developmentInput=capabilities.get("developmentInput"))
        self._backdrop = self.fixtures.gtk(BACKDROP_TITLE, BACKDROP_COLOUR, "maximized", 800, 600)
        wait_for("backdrop", lambda: BACKDROP_TITLE in self.control.windows(), 15)
        time.sleep(1.0)

    def capture(self, name: str, *,
                hover_point: tuple[float, float] | None = None) -> Frame | None:
        """Capture the output with the pointer parked or resting at `hover_point`.

        Returns None, and records why, when the compositor refuses captures:
        qindaqt-kwin's capture authority does in a session without its capture
        broker. Flows treat pixels as supplementary; every verdict that has to
        hold is judged from real input, geometry and diagnostics.
        """
        if hover_point is None:
            width, height = self.config.logical_size
            self.pointer.move(width - 1, height - 1)
        else:
            self.pointer.move(*hover_point)
        time.sleep(0.75)
        if self._capture_refusal is None:
            try:
                frame = screenshot(self.config.scale)
                expected = (self.config.pixel_width, self.config.pixel_height)
                if (frame.width, frame.height) != expected:
                    raise CaptureError(
                        f"capture is {frame.width}x{frame.height}, expected {expected}")
            except (CaptureError, dbus.exceptions.DBusException) as error:
                self._capture_refusal = str(error)
                self.evidence["pixelCaptures"] = f"unavailable: {error}"
        if self._capture_refusal is not None:
            self.evidence["captures"].append({"name": name, "unavailable": True})
            return None
        (self.config.output / f"{name}.png").write_bytes(encode_png(frame))
        self.evidence["captures"].append({"name": name, "method": frame.method,
                                          "sha256": frame.sha256})
        return frame

    def presses(self, label: str, point: tuple[float, float]) -> list[dict[str, float | str]]:
        """Click `point`; the fixture clients that received the press, with
        the press position in each client's own surface coordinates."""
        before = len(self.client_events())
        self.pointer.click(*point)
        time.sleep(0.3)
        received = [{"title": event["title"], "x": event["x"], "y": event["y"]}
                    for event in self.client_events()[before:] if event["event"] == "press"]
        self.step(f"press-{label}", point=list(point), received=received)
        return received

    def title_reveal(self) -> dict:
        """The compositor's own account of the bar it is presenting."""
        return self.control.hybrid().get("titleReveal") or {}
