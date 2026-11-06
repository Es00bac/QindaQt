"""Bounds for the authored vector rig, world-pose clip and scene placement."""
import json
import math
from pathlib import Path
import re
import struct

JOINTS={side+joint for side in ("left","right") for joint in
        ("Shoulder","Elbow","Wrist","Hip","Knee","Foot","Heel","Toe")}|{"head","neck"}


def numbers(values, count, bound=100000):
    return isinstance(values,list) and len(values)==count and all(type(v) in (int,float) and math.isfinite(v) and abs(v)<bound for v in values)


def load(path):
    if path.is_symlink() or path.stat().st_size>300000:
        raise ValueError("Unbounded or symlinked vector metadata")
    return json.loads(path.read_text())


def validate_cast(cast):
    rig=load(cast/"rig.json");motion=load(cast/"walk.json")
    if rig.get("schema")!=1 or not isinstance(rig.get("parts"),list) or not 1<=len(rig["parts"])<=24:
        raise ValueError("Expected 1–24 vector parts")
    if rig.get("material") not in ("painted","vector-cache"):
        raise ValueError("Unknown vector drawing material")
    header=(cast/'nao/source.png').read_bytes()[:24]
    if header[:8]!=b'\x89PNG\r\n\x1a\n':raise ValueError("Missing source atlas")
    sw,sh=struct.unpack('>II',header[16:24])
    def endpoint(value):
        if isinstance(value,str):return value in JOINTS|{"hip","shoulder","knees"}
        return isinstance(value,list) and len(value)==3 and value[0] in JOINTS and numbers(value[1:],2,100)
    for part in rig["parts"]:
        source=part.get("source","")
        if not re.fullmatch(r"nao/[a-z-]+\.svg",source):
            raise ValueError("Unconfined vector source")
        path=cast/source
        if path.is_symlink() or not path.resolve().is_relative_to(cast.resolve()) or not path.is_file():
            raise ValueError("Vector source leaves its cast")
        if not numbers(part.get("pin"),2,1024) or not numbers(part.get("tip"),2,1024) or math.dist(part["pin"],part["tip"])<1:
            raise ValueError("Invalid vector registration")
        if not endpoint(part.get("from")) or not endpoint(part.get("to")):
            raise ValueError("Unknown vector joint endpoint")
        crop=part.get("crop")
        if not numbers(crop,4,4096) or min(crop)<0 or min(crop[2:])<1 or crop[0]+crop[2]>sw or crop[1]+crop[3]>sh:
            raise ValueError("Part crop leaves its source atlas")
        if part.get("width")!="shoulderSpan" and not (type(part.get("across")) in (int,float) and math.isfinite(part["across"]) and .01<=part["across"]<=1):
            raise ValueError("Unbounded vector width")
        if not numbers([part.get("zBias",0)],1,10):
            raise ValueError("Unbounded vector depth bias")
    if motion.get("schema")!=1 or motion.get("fps")!=24 or motion.get("duration")!=8 or motion.get("advance")!=[0,0,516]:
        raise ValueError("Unexpected walk cadence/root advance")
    names=motion.get("names",[]);frames=motion.get("frames",[])
    if len(names)!=len(JOINTS) or set(names)!=JOINTS or len(frames)!=193:
        raise ValueError("Walk requires 193 frames and exactly the named joints")
    for frame in frames:
        if not isinstance(frame,list) or len(frame)!=len(names) or not all(numbers(p,3,2000) for p in frame):
            raise ValueError("Invalid bounded world pose")
        for side in ("left","right"):
            for a,b,length in (("Shoulder","Elbow",32),("Elbow","Wrist",28),("Hip","Knee",43),("Knee","Foot",43)):
                if abs(math.dist(frame[names.index(side+a)],frame[names.index(side+b)])-length)>.002:
                    raise ValueError("World pose changes a limb length")
    for i in range(len(names)):
        delta=[frames[-1][i][j]-frames[0][i][j] for j in range(3)]
        if math.dist(delta,motion["advance"])>.002:
            raise ValueError("World pose loop/root travel is discontinuous")
    return rig,motion


def validate_walker(placement, city):
    if placement is None:return
    if not isinstance(placement,dict) or placement.get("character")!="nao" or placement.get("motion")!="walk":
        raise ValueError("Unsupported vector character/motion")
    if not numbers(placement.get("camera"),3,5000) or min(placement["camera"])<=0 or not numbers(placement.get("center"),2,4096):
        raise ValueError("Invalid walk camera/vanishing point")
    if not numbers([placement.get("focal")],1) or not 300<=placement["focal"]<=3000:
        raise ValueError("Unbounded walk lens")
    validate_cast(city/"cast")
