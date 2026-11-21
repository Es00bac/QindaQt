#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""KWin --exit-with-session program for the title-autohide rows (ADR-0463).

Started by run_title_autohide.py through qindaqt-wm inside a private virtual
session. Writes evidence.json (steps, verdicts, captures) and exits nonzero
only when the flow itself could not complete; the runner judges.
"""

from __future__ import annotations

import sys
import traceback
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "shade_visibility"))
sys.path.insert(0, str(HERE.parent / "iconify_visibility"))
sys.path.insert(0, str(HERE.parent / "touch_chrome"))
sys.path.insert(0, str(HERE))

import title_flow_container  # noqa: E402
import title_flow_window  # noqa: E402
from shade_session import SessionConfig  # noqa: E402
from title_session import TitleSession  # noqa: E402

FLOWS = {"window": title_flow_window.run, "container": title_flow_container.run}


def main() -> int:
    config = SessionConfig.from_environment()
    config.output.mkdir(parents=True, exist_ok=True)
    session = TitleSession(config)
    status = 0
    try:
        session.start()
        FLOWS[config.flow](session)
        session.evidence["result"] = "completed"
    except Exception as error:  # noqa: BLE001 - recorded as evidence for the runner
        session.evidence["result"] = f"failed: {error}"
        session.evidence["traceback"] = traceback.format_exc()
        status = 1
    finally:
        session.write_evidence()
        session.close()
    return status


if __name__ == "__main__":
    raise SystemExit(main())
