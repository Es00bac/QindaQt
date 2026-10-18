#!/usr/bin/env python3
"""A broken nested QML Loader or score must not export a successful filmstrip."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


with tempfile.TemporaryDirectory(prefix="saver-studio-failure-") as temporary:
    root=Path(temporary)
    package=root/"broken-scene"
    package.mkdir()
    (package/"manifest.json").write_text(json.dumps({
        "schemaVersion":1,"id":"broken-scene","name":"Broken scene fixture",
        "description":"Offline failure fixture","scene":"Scene.qml",
        "telemetryRequired":True,"lockScreen":True,"configuration":[]}))
    (package/"Scene.qml").write_text("import QtQuick\nItem { DeliberatelyMissingType {} }\n")
    score={"schemaVersion":1,"cadence":24,"shots":[{
        "id":"failure","scene":"fixture","name":"Failure fixture","duration":1,"tracks":{}}]}
    env=os.environ.copy()
    env.update(QT_QPA_PLATFORM="offscreen",QT_QUICK_BACKEND="software",
               DBUS_SESSION_BUS_ADDRESS="unix:path=/nonexistent",
               DBUS_SYSTEM_BUS_ADDRESS="unix:path=/nonexistent",
               XDG_CONFIG_HOME=str(root/"config"),XDG_DATA_HOME=str(root/"data"),
               XDG_CACHE_HOME=str(root/"cache"))
    for name,document,expected in [("qml",json.dumps(score),3),("score","{invalid",2)]:
        (package/"score.json").write_text(document)
        output=root/("export-"+name)
        result=subprocess.run([sys.argv[1],"--package",str(package),"--filmstrip",str(output),
                               "--frames","0","--quit-after","3000"],
                              env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=12)
        if result.returncode != expected or (output/"frame-00000.png").exists():
            raise AssertionError(f"{name}: expected exit {expected} and no frame; got {result.returncode}\n{result.stdout}")
    print("Broken scene and malformed score correctly refused without review frames")
    (package/"score.json").write_text(json.dumps(score))
    for name,qml,expected,limit in [
        ("pending","import QtQuick\nItem { property real seconds: 0; property bool reducedMotion: false; property var configuration: ({}); property bool assetsReady: false }",4,3000),
        ("delayed","import QtQuick\nRectangle { property real seconds: 0; property bool reducedMotion: false; property var configuration: ({}); property bool assetsReady: false; color: '#123456'; Timer { interval: 1800; running: true; onTriggered: parent.assetsReady = true } }",0,6000)]:
        (package/"Scene.qml").write_text(qml)
        output=root/("export-"+name)
        start=time.monotonic()
        result=subprocess.run([sys.argv[1],"--package",str(package),"--filmstrip",str(output),
                               "--frames","0","--quit-after",str(limit)],
                              env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=12)
        frame=(output/"frame-00000.png").exists()
        if result.returncode != expected or frame != (name == "delayed"):
            raise AssertionError(f"{name}: bad readiness/export result {result.returncode}\n{result.stdout}")
        if name == "delayed" and time.monotonic()-start < 1.7:
            raise AssertionError("Export did not wait for declared artwork readiness")
    print("Delayed artwork awaited; interrupted incomplete export correctly failed")
    for name,delay,expected in [("never-play",None,4),("ready-play",1800,0)]:
        qml="import QtQuick\nRectangle { property real seconds: 0; property bool reducedMotion: false; property var configuration: ({}); property bool assetsReady: false; color: '#123456'; "
        if delay is not None:
            qml+=f"Timer {{ interval: {delay}; running: true; onTriggered: parent.assetsReady = true }}"
        (package/"Scene.qml").write_text(qml+" }")
        report=root/(name+".json")
        result=subprocess.run([sys.argv[1],"--package",str(package),"--preview-only","--play",
                               "--quit-after","3000","--report",str(report)],
                              env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,timeout=12)
        if result.returncode!=expected or report.exists()!=(delay is not None):
            raise AssertionError(f"{name}: playback started without artwork or omitted ready evidence: {result.returncode}\n{result.stdout}")
        if report.exists() and json.loads(report.read_text())["reviewCaptureEnabled"]:
            raise AssertionError("Clean playback unexpectedly captured screenshots")
    print("Clean playback waits for readiness and never-ready playback fails")
