#!/usr/bin/env python3
"""Draw registered walk breakdown guides, not finished character artwork.

The SVG is a direction/reference asset for drawing. JSON records the same pins
for later registration. Rendering to PNG is an optional local librsvg command;
this tool never edits a painted image or installs software.
"""
import argparse
import json
import math
from pathlib import Path
import shutil
import subprocess


def joint(origin, target, upper, lower, bend):
    dx, dy = target[0] - origin[0], target[1] - origin[1]
    distance = math.hypot(dx, dy)
    if not abs(upper - lower) < distance < upper + lower:
        raise ValueError("Drawing guide target exceeds its fixed bone lengths")
    angle = math.atan2(dy, dx) + bend * math.acos(
        (upper**2 + distance**2 - lower**2) / (2 * upper * distance))
    return origin[0] + math.cos(angle) * upper, origin[1] + math.sin(angle) * upper


def line(points, color, width):
    return f'<polyline points="{" ".join(f"{x:.2f},{y:.2f}" for x,y in points)}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linejoin="round" stroke-linecap="round"/>'


def guide(index):
    # Contact, down, passing and up, followed by the opposite support leg.
    # An explicit drawing plan makes a failed repeated-pose sheet detectable.
    positions = [(62,680,-60,670,405), (35,680,-60,625,419),
                 (0,680,-20,605,405), (-35,680,40,630,391)]
    a,b,c,d,hip_y = positions[index % 4]
    near, far = ((a,b),(c,d)) if index < 4 else ((c,d),(a,b))
    hip, shoulder = (0,hip_y), (5,hip_y-180)
    swing = 55 * math.cos(index * math.pi / 4)
    far_hand = (swing,hip_y-15)
    near_hand = (-swing,hip_y-15)
    def limb(end, color, width, arm=False):
        start = shoulder if arm else hip
        elbow = joint(start,end,100 if arm else 145,102 if arm else 155,1 if arm else -1)
        return line([start,elbow,end],color,width)
    parts = [limb(far,"#7697a4",34),limb(far_hand,"#7697a4",25,True),
             line([hip,(0,hip_y-75),shoulder],"#273e52",68),
             '<ellipse cx="15" cy="%s" rx="32" ry="41" fill="#273e52"/>' % (hip_y-241),
             '<path d="M37 %s l18 11 -18 7" fill="#273e52"/>' % (hip_y-253),
             limb(near,"#c95e47",36),limb(near_hand,"#c95e47",27,True)]
    for foot,color in [(far,"#7697a4"),(near,"#c95e47")]:
        parts.append(line([(foot[0]-12,foot[1]+13),(foot[0]+35,foot[1]+16)],color,20))
    for p in [hip,shoulder,near,far]:
        parts.append(f'<circle cx="{p[0]}" cy="{p[1]}" r="5" fill="#fff"/>')
    return "".join(parts), {"nearAnkle":near,"farAnkle":far,"hip":hip,"shoulder":shoulder}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,required=True,help="New output directory")
    parser.add_argument("--render",action="store_true",help="Also render with installed rsvg-convert")
    parser.add_argument("--phases",default="0,1,2,3,4,5,6,7",help="Eight guide phase indices, 0..7")
    args = parser.parse_args()
    try:
        phases = [int(p) for p in args.phases.split(',')]
        if len(phases) != 8 or any(p < 0 or p > 7 for p in phases):
            raise ValueError()
    except ValueError:
        parser.error("Exactly eight integer phases in 0..7 are required")
    if args.output.exists():
        parser.error("Output must be a new directory; existing work is retained")
    renderer = shutil.which("rsvg-convert") if args.render else None
    if args.render and not renderer:
        parser.error("Install librsvg through your package manager, or omit --render")
    args.output.mkdir(parents=True)
    labels = ["LEFT CONTACT","LEFT DOWN","LEFT PASSING","LEFT UP",
              "RIGHT CONTACT","RIGHT DOWN","RIGHT PASSING","RIGHT UP"]
    cells, pins = [], []
    for i in range(8):
        phase = phases[i]
        drawing, landmarks = guide(phase)
        x,y = (i % 4)*360,(i//4)*680
        cells.append(f'<g transform="translate({x+150},{y-75})">{drawing}</g>')
        cells.append(f'<text x="{x+18}" y="{y+647}" font-size="18" fill="#273e52">{i+1}: {labels[phase]}</text>')
        cells.append(f'<path d="M{x+20},{y+626} h320" stroke="#b5c1c6"/>')
        pins.append({"frame":i,"phase":phase,"label":labels[phase],
                     "cellRect":[x,y,360,680],
                     "pins":{name:[p[0]+150,p[1]-75] for name,p in landmarks.items()}})
    svg = '<svg xmlns="http://www.w3.org/2000/svg" width="1440" height="1360" viewBox="0 0 1440 1360"><rect width="1440" height="1360" fill="#f4f1e8"/>'+"".join(cells)+'</svg>'
    path = args.output/"walk-breakdowns.svg"
    path.write_text(svg)
    (args.output/"pins.json").write_text(json.dumps({"cellSize":[360,680],"drawnCadence":24,"framesPerDrawing":3,"drawings":pins},indent=2)+"\n")
    if renderer:
        subprocess.run([renderer,str(path),"-o",str(args.output/"walk-breakdowns.png")],check=True)
    print(f"Wrote eight distinct walk guides and registration pins to {args.output}")


if __name__ == "__main__":
    main()
