#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""CTest entry for one auto-hidden maximized title bar row (ADR-0463).

Same hermetic shape as the shade, iconify and touch runners: HOME/XDG/D-Bus
roots below --output-root, qindaqt-wm on KWin's virtual backend, a real
resident Settings1 on the private bus (the option travels the production
path), title_session_driver.py as the session program, and a verdict
judgement of the evidence it writes. Exit 0 passes, 1 fails, 77 skips
(dbus-daemon is unavailable).

Captures come from the compositor's ScreenShot2 interface, because
qindaqt-kwin is non-dumpable (ADR-0385) and its framebuffer memfds and
/proc/<pid>/maps are unreadable; see title_session.py. ScreenShot2 needs the
OpenGL compositor, so these rows run on software GL, and it authorizes its
caller through a desktop entry, which this runner writes into the private
XDG_DATA_HOME for the interpreter that runs the session driver.

AGENT-GUARD: never point this at the live desktop. Every socket, bus and
runtime directory lives under --output-root; input comes only from the
private compositor's development device, never from host uinput.
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
sys.path.insert(0, str(HERE.parent / "shade_visibility"))
sys.path.insert(0, str(HERE.parent / "touch_chrome"))
sys.path.insert(0, str(HERE.parent / "iconify_visibility"))
sys.path.insert(0, str(HERE))

from nested_session_scenario import (  # noqa: E402
    isolated_environment,
    load_virtual_spec,
    running_private_session_bus,
    write_virtual_output_config,
)
from run_iconify_visibility import runtime_root  # noqa: E402
from run_shade_visibility import capability_free_kwin  # noqa: E402
from run_touch_chrome import _start_settings_service  # noqa: E402

SKIP_CODE = 77
MINIMUM_VERDICTS = {"window": 23, "container": 18}


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--launcher", type=Path, required=True)
    parser.add_argument("--plugin-root", type=Path, required=True)
    parser.add_argument("--kwin", type=Path, required=True)
    parser.add_argument("--scenario", type=Path, required=True)
    parser.add_argument("--flow", choices=sorted(MINIMUM_VERDICTS), required=True)
    parser.add_argument("--settings-service", type=Path, required=True)
    parser.add_argument("--settings-schema-dir", type=Path, required=True)
    parser.add_argument("--output-root", type=Path, required=True)
    parser.add_argument("--name")
    return parser.parse_args()


def evaluate(evidence: dict[str, Any], flow: str, plugin_root: Path) -> list[str]:
    """Reasons the evidence fails; empty means the row passes."""
    failures: list[str] = []
    if evidence.get("result") != "completed":
        failures.append(f"flow did not complete: {evidence.get('result')}")
    verdicts = evidence.get("verdicts", {})
    if len(verdicts) < MINIMUM_VERDICTS[flow]:
        failures.append(f"only {len(verdicts)} verdicts recorded, expected at least "
                        f"{MINIMUM_VERDICTS[flow]}")
    failures.extend(f"verdict failed: {name}" for name, value in sorted(verdicts.items())
                    if value is not True)
    # The bar is painted by the compositor plugin from the decoration plugin's
    # own paint(); both must be the build tree's, never an installed copy.
    # AGENT-NOTE: a non-dumpable compositor (ADR-0385) reports null here. The
    # verdicts are then the load proof: an installed plugin pair without
    # ADR-0463 ignores the option, so "clientFillsTitleRows" /
    # "rowMovesAboveTheWorkArea" cannot pass on it.
    libraries = evidence.get("mappedQindaqtLibraries")
    if libraries is not None:
        mapped = set(libraries)
        for relative in ("plugins/qindaqt_compositor.so", "decorations/org.qindaqt.so"):
            candidates = {str((plugin_root / namespace / relative).resolve())
                          for namespace in ("kwin", "qindaqt-kwin")}
            if not candidates.intersection(mapped):
                failures.append("private compositor did not map the build tree's " + relative)
    return failures


def authorize_captures(environment: dict[str, str]) -> None:
    """Let the session driver's interpreter call ScreenShot2 in the private session."""
    applications = Path(environment["XDG_DATA_HOME"]) / "applications"
    applications.mkdir(parents=True, exist_ok=True)
    (applications / "org.qindaqt.test.title-autohide-capture.desktop").write_text(
        "[Desktop Entry]\nType=Application\nName=QindaQt title-autohide capture\n"
        f"Exec={os.path.realpath(sys.executable)}\nNoDisplay=true\n"
        "X-KDE-DBUS-Restricted-Interfaces=org.qindaqt.KWin.ScreenShot2\n", encoding="utf-8")


def main() -> int:
    arguments = parse_arguments()
    dbus_daemon = shutil.which("dbus-daemon")
    if not dbus_daemon:
        print("title-autohide rows require dbus-daemon", file=sys.stderr)
        return SKIP_CODE
    spec = load_virtual_spec(arguments.scenario)
    name = arguments.name or f"title-autohide-{arguments.flow}-{arguments.scenario.stem}"
    output = arguments.output_root / "evidence" / name
    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)
    root = runtime_root(arguments.output_root)
    environment = isolated_environment(root)
    write_virtual_output_config(Path(environment["XDG_CONFIG_HOME"]), spec)
    # The shade session helpers read SHADE_* names; the values are ours.
    environment.update({
        "SHADE_OUT": str(output), "SHADE_KIND": "gtk-ssd", "SHADE_FLOW": arguments.flow,
        "SHADE_PIXEL_WIDTH": str(spec.pixel_width), "SHADE_PIXEL_HEIGHT": str(spec.pixel_height),
        "SHADE_SCALE": f"{spec.scale:.12g}", "PYTHONDONTWRITEBYTECODE": "1",
        # ScreenShot2 requires KWin's OpenGL backend; software GL keeps the
        # row independent of the host's GPU.
        "KWIN_COMPOSE": "O2", "LIBGL_ALWAYS_SOFTWARE": "1"})
    authorize_captures(environment)
    driver = HERE / "title_session_driver.py"
    # The launcher execs the session driver; a driver that lost its
    # executable bit would leave the compositor idle until the timeout.
    if not os.access(driver, os.X_OK):
        print(f"session driver is not executable: {driver}", file=sys.stderr)
        return 1
    command = [
        str(arguments.launcher), "--plugin-root", str(arguments.plugin_root),
        "--kwin", str(capability_free_kwin(arguments.kwin, arguments.output_root)),
        "--virtual", "--width", str(spec.logical_width), "--height", str(spec.logical_height),
        "--scale", f"{spec.scale:.12g}", "--output-count", str(spec.output_count),
        "--test-scenario", str(arguments.scenario), "--no-lockscreen", "--no-global-shortcuts",
        "--session", str(driver)]
    with running_private_session_bus(root, Path(dbus_daemon), environment):
        service = _start_settings_service(arguments, environment, output)
        try:
            completed = subprocess.run(command, env=environment, text=True, capture_output=True,
                                       timeout=420, check=False)
        except subprocess.TimeoutExpired as expired:
            # Keep whatever the private compositor said; a traceback hides it.
            (output / "session-stdout.log").write_bytes(expired.stdout or b"")
            (output / "session-stderr.log").write_bytes(expired.stderr or b"")
            print(f"private session timed out after 420 s; see {output}", file=sys.stderr)
            return 1
        finally:
            service.terminate()
            try:
                service.wait(timeout=5)
            except subprocess.TimeoutExpired:
                service.kill()
    (output / "session-stdout.log").write_text(completed.stdout, encoding="utf-8")
    (output / "session-stderr.log").write_text(completed.stderr, encoding="utf-8")
    evidence_path = output / "evidence.json"
    if not evidence_path.exists():
        print(f"no evidence written (session exit {completed.returncode}); see {output}",
              file=sys.stderr)
        return 1
    evidence = json.loads(evidence_path.read_text(encoding="utf-8"))
    failures = evaluate(evidence, arguments.flow, arguments.plugin_root)
    summary = {"row": name, "sessionExit": completed.returncode, "output": str(output),
               "verdictCount": len(evidence.get("verdicts", {})),
               "passedVerdicts": sum(1 for v in evidence.get("verdicts", {}).values() if v is True),
               "failures": failures}
    print("QINDAQT_TITLE_AUTOHIDE=" + json.dumps(summary, sort_keys=True))
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
