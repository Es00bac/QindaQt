#!/usr/bin/env python3
"""Run the local, noninstalled mannequin reference and export projected poses."""

import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys
import re


ROOT = Path(__file__).resolve().parent
SOURCE = ROOT / "neon-motion-reference"
ACTIONS = {"counter": 0, "terminal": 1, "walk": 2}
LINKS = [("leftShoulder", "rightShoulder"), ("leftShoulder", "leftElbow"),
         ("leftElbow", "leftWrist"), ("rightShoulder", "rightElbow"),
         ("rightElbow", "rightWrist"), ("leftShoulder", "leftHip"),
         ("rightShoulder", "rightHip"), ("leftHip", "rightHip"),
         ("leftHip", "leftKnee"), ("leftKnee", "leftFoot"),
         ("rightHip", "rightKnee"), ("rightKnee", "rightFoot"), ("neck", "head")]


def qml_executable():
    for candidate in (shutil.which("qml6"), "/usr/lib64/qt6/bin/qml", shutil.which("qml")):
        if candidate and Path(candidate).is_file():
            return candidate
    raise ValueError("Qt 6 qml is unavailable; install authoring dependencies through Portage.")


def references(log):
    result = []
    for line in log.splitlines():
        marker = "POSE_REFERENCE "
        if marker not in line:
            continue
        record = json.loads(line.split(marker, 1)[1])
        for view in record["views"].values():
            if view["width"] < 1 or view["height"] < 1:
                raise ValueError("A reference camera has no rendering extent.")
            for point in view["joints"].values():
                if len(point) != 3 or not all(math.isfinite(v) for v in point) or point[2] <= 0:
                    raise ValueError("Invalid or behind-camera projected joint.")
        result.append(record)
    return result


def guide_svg(view):
    points = view["joints"]
    paths = []
    for a, b in LINKS:
        paths.append(f'<path d="M {points[a][0]:.3f},{points[a][1]:.3f} '
                     f'L {points[b][0]:.3f},{points[b][1]:.3f}"/>')
    for name, p in points.items():
        if name != "prop":
            paths.append(f'<circle cx="{p[0]:.3f}" cy="{p[1]:.3f}" r="3"/>')
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {view["width"]} '
            f'{view["height"]}"><g fill="none" stroke="#37aebf" stroke-width="2">'
            + "".join(paths) + "</g></svg>\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--action", choices=ACTIONS, default="counter")
    parser.add_argument("--check", action="store_true", help="Run numerical rig checks without a GPU.")
    parser.add_argument("--illustration", action="store_true", help="Show the vector motion study over projected joints.")
    parser.add_argument("--export", type=Path, help="Create a NEW directory of 193 poses and SVG guides.")
    parser.add_argument("--snapshot", type=Path, help="Save a native three-camera PNG to a NEW file.")
    parser.add_argument("--at", type=float, default=0, help="Reference seconds, from 0 through 8.")
    parser.add_argument("--quit-after", type=int, default=0, help="Close the interactive reference after milliseconds.")
    args = parser.parse_args()
    if not math.isfinite(args.at) or not 0 <= args.at <= 8:
        parser.error("--at must be finite and between 0 and 8")
    if args.export and args.snapshot:
        parser.error("Choose --export or --snapshot")
    if args.check and (args.export or args.snapshot):
        parser.error("--check cannot export artwork")
    if not 0 <= args.quit_after <= 300000:
        parser.error("--quit-after must be between 0 and 300000 milliseconds")
    destination = args.export or args.snapshot
    if destination:
        destination = destination.absolute()
        if destination.exists() or destination.is_symlink():
            parser.error("Output must be a new path")
        if not destination.parent.is_dir():
            parser.error("Output parent directory must exist")

    env = os.environ.copy()
    if args.check:
        env["QT_QPA_PLATFORM"] = "offscreen"
        env["QT_QUICK_BACKEND"] = "software"
        for script in ("Verify.qml","VerifyCast.qml"):
            result=subprocess.run([qml_executable(),str(SOURCE/script)],env=env,timeout=15)
            if result.returncode:return result.returncode
        return 0
    command = [qml_executable(), str(SOURCE / "Blocking.qml"), "--", "--action", str(ACTIONS[args.action])]
    if args.illustration:
        command += ["--illustration", "yes"]
    if args.export:
        command += ["--bake", "yes"]
    elif args.snapshot:
        command += ["--snapshot", str(destination), "--at", str(args.at)]
    elif args.at:
        command += ["--at", str(args.at)]
    if args.quit_after:
        command += ["--quit-after", str(args.quit_after)]
    if not destination:
        return subprocess.run(command, env=env).returncode

    completed = subprocess.run(command, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               text=True, timeout=45)
    if completed.returncode:
        sys.stderr.write(completed.stdout)
        return completed.returncode
    if re.search(r"ReferenceError:|TypeError:|Cannot open|Error parsing|Unable to (?:load|open)|not functional", completed.stdout, re.IGNORECASE):
        sys.stderr.write(completed.stdout)
        raise ValueError("Native reference reported a loading or rendering failure.")
    poses = references(completed.stdout)
    if args.snapshot:
        if len(poses) != 1 or "CAPTURE_SAVED true" not in completed.stdout or not destination.is_file():
            raise ValueError("Native reference capture did not succeed.")
        print(destination)
        return 0
    if len(poses) != 193 or any(abs(p["seconds"]-i/24) > 1e-8 for i,p in enumerate(poses)):
        raise ValueError("Pose export is incomplete or out of order.")
    hashes = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(SOURCE.iterdir()) if p.is_file()}
    payload = {"schema": 1, "purpose": "authoring-reference", "action": args.action,
               "framesPerSecond": 24, "duration": 8, "sourceHashes": hashes, "poses": poses}
    destination.mkdir()
    (destination / "motion.json").write_text(json.dumps(payload, separators=(",", ":"))+"\n")
    for frame in (0, 24, 48, 60, 106, 153, 180, 192):
        for view_id, view in poses[frame]["views"].items():
            (destination / f"{view_id}-{frame:03}.svg").write_text(guide_svg(view))
    print(f"Exported {len(poses)} poses and 24 joint guides to {destination}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (ValueError, OSError, subprocess.TimeoutExpired) as error:
        sys.exit(str(error))
