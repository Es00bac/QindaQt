#!/usr/bin/env python3
"""Validate Neon scene assets and build the bounded native index/edit. No images are edited."""
from pathlib import Path
import argparse
import json
import math
import re
import struct
import sys
from neon_vector_assets import validate_walker
from neon_people_assets import validate_people

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / 'data/screensavers/neon-confluence'


def image_size(name):
    if not isinstance(name, str) or not re.fullmatch(r'[a-z0-9-]+(?:/[a-z0-9-]+)*\.png', name):
        raise ValueError(f'Unconfined image name: {name!r}')
    path=(PACKAGE / 'city' / name).resolve()
    if not path.is_relative_to((PACKAGE / 'city').resolve()):
        raise ValueError('Asset symlink leaves the scene package')
    with path.open('rb') as stream:
        header = stream.read(24)
    if len(header)!=24 or header[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(f'Not a PNG: {name}')
    return struct.unpack('>II', header[16:24])


def finite(values):
    return all(type(v) in (int, float) and math.isfinite(v) and abs(v) < 100000 for v in values)


def plane(q, width, height):
    if len(q) != 4 or any(len(p) != 2 or not finite(p) for p in q):
        raise ValueError('Instrument requires four finite corners')
    if any(not 0 <= p[0] <= width or not 0 <= p[1] <= height for p in q):
        raise ValueError('Instrument leaves its painting')
    for i in range(4):
        a, b, c = q[i], q[(i+1)%4], q[(i+2)%4]
        if (b[0]-a[0])*(c[1]-b[1])-(b[1]-a[1])*(c[0]-b[0]) <= 0:
            raise ValueError('Instrument must be convex and clockwise')


def crop(values, size):
    if len(values) != 4 or not finite(values):
        raise ValueError('Expected four finite crop coordinates')
    x, y, w, h = values
    if min(x,y)<0 or min(w,h)<=0 or x+w>size[0] or y+h>size[1]:
        raise ValueError('Drawing/prop crop leaves its source')


def performance(action, duration):
    if action.get('cutout'):
        cutout(action['cutout'],duration)
    channels=action.get('channels',{})
    if not isinstance(channels,dict) or any(k not in ('x','y','scale','rotation','bend') or not isinstance(v,str) or not re.fullmatch(r'[a-zA-Z0-9_.-]{1,80}',v) for k,v in channels.items()):
        raise ValueError('Invalid bounded performer channel mapping')
    if action.get('deformation'):
        d=action['deformation']; pivot=d['pivot']; transition=d['transition']
        if action.get('cutout') or action.get('animatedRegion') or len(pivot)!=2 or len(transition)!=4 or not finite(pivot+transition) or not transition[0]<transition[1] or not transition[2]<transition[3]:
            raise ValueError('Invalid or conflicting local joint deformation')
        replacement=d.get('replacement',[-10000,-9999])
        if len(replacement)!=2 or not finite(replacement) or not replacement[0]<replacement[1]:
            raise ValueError('Invalid registered drawing replacement interval')
    if not finite([action.get('rotation',0)]) or abs(action.get('rotation',0))>180:
        raise ValueError('Invalid performer orientation')
    cels, sheet = action['cels'], action['exposures']
    if not 1 <= len(cels) <= 64 or not 1 <= len(sheet) <= 256:
        raise ValueError('Unbounded drawing/exposure sheet')
    for cel in cels:
        crop(cel['crop'],image_size(cel.get('source',action.get('source'))))
        if len(cel['pin']) != 2 or not finite(cel['pin']+[cel.get('scale',1)]) or not 0.1 <= cel.get('scale',1) <= 4:
            raise ValueError('Invalid drawing registration')
    if not finite([action['x'],action['y'],action['scale']]) or not 0.05 <= action['scale'] <= 4:
        raise ValueError('Invalid performance placement')
    previous = -1
    for frame, drawing in sheet:
        if type(frame) is not int or type(drawing) is not int or frame<=previous or frame<0 or frame>duration*24 or not 0<=drawing<len(cels):
            raise ValueError('Invalid exposure sheet')
        previous = frame
    if sheet[0][0] != 0:
        raise ValueError('Drawing performance must start at frame0')


def cutout(rig,duration):
    size=image_size(rig['source'])
    parts=rig['parts']
    if not 1<=len(parts)<=8 or len({p['name'] for p in parts})!=len(parts):
        raise ValueError('Cutout needs1–8 uniquely named parts')
    cel_count=1
    for index,part in enumerate(parts):
        parent=part.get('parent',-1)
        if type(parent) is not int or not -1<=parent<index:
            raise ValueError('Cutout parent must precede its child; cycles are refused')
        for path in [part['path']]+([part['hole']] if 'hole' in part else []):
            if not isinstance(path,str) or not 1<=len(path)<=4096 or not re.fullmatch(r'[MmLlHhVvCcSsQqTtAaZz0-9eE+.,\s-]+',path):
                raise ValueError('Invalid bounded cutout path')
            for value in re.findall(r'[-+]?(?:\d*\.\d+|\d+)(?:[eE][-+]?\d+)?',path):
                if not math.isfinite(float(value)) or abs(float(value))>8192:
                    raise ValueError('Cutout path exceeds source coordinate bounds')
        details=[part]+part.get('patches',[])
        if len(details)>9:
            raise ValueError('At most8 facial patches per joint')
        for detail in details:
            pin=detail['pivot']
            if len(pin)!=2 or not finite(pin) or any(not 0<=pin[i]<=size[i] for i in range(2)):
                raise ValueError('Cutout pivot leaves its source')
            channel=detail.get('channel','')
            if channel and (not isinstance(channel,str) or not re.fullmatch(r'[a-zA-Z0-9_.-]{1,80}',channel)):
                raise ValueError('Invalid cutout motion channel')
        for patch in part.get('patches',[]):
            cels=patch['cels']; sheet=patch['exposures']; previous=-1
            if not 1<=len(cels)<=8 or not 1<=len(sheet)<=256:
                raise ValueError('Unbounded facial patch')
            cel_count+=len(cels)
            for cel in cels:
                crop(cel['crop'],image_size(cel['source']))
                if len(cel['at'])!=2 or not finite(cel['at']) or any(abs(v)>8192 for v in cel['at']):
                    raise ValueError('Invalid facial patch registration')
            for frame,drawing in sheet:
                if type(frame) is not int or type(drawing) is not int or not previous<frame<=duration*24 or not 0<=drawing<len(cels):
                    raise ValueError('Invalid facial exposure sheet')
                previous=frame
            if sheet[0][0]!=0:
                raise ValueError('Facial exposure must start at frame0')
    if cel_count>64:
        raise ValueError('Cutout exceeds64 resident drawings')


def picture(row, duration):
    validate_people(row,image_size)
    validate_walker(row.get('walker'),PACKAGE/'city')
    if row.get('instrument','crt') not in ('crt','trace','meters','dispatch','matrix','banks'):
        raise ValueError('Unknown scene instrument design')
    width, height = image_size(row['image'])
    if not 320<=width<=4096 or not 180<=height<=4096 or width*height>16777216:
        raise ValueError('Layout exceeds320–4096 by180–4096 raster bounds')
    canvas = row.get('canvas',[width,height])
    if len(canvas)!=2 or not finite(canvas) or any(abs(canvas[i]-[width,height][i])>1 for i in range(2)):
        raise ValueError('Canvas must retain source image registration')
    plane(row['corners'],*canvas)
    if 'clean' in row and any(abs(image_size(row['clean'])[i]-[width,height][i])>1 for i in range(2)):
        raise ValueError('Clean plate must retain source registration (at most1px raster rounding)')
    if row.get('foregroundImage'):
        size=image_size(row['foregroundImage'])
        if any(abs(size[i]-[width,height][i])>1 for i in range(2)):
            raise ValueError('Foreground must retain layout registration')
    actions=([row['action']] if row.get('action') else [])+row.get('performances',[])
    if len(actions)>8:
        raise ValueError('At most8 drawing levels per layout')
    for action in actions:
        performance(action,duration)
    for kind in ('rotatingProps','hingedProps','travellingProps'):
        props=row.get(kind,[])
        if len(props)>8:
            raise ValueError('At most8 props of each type per layout')
        for prop in props:
            crop(prop['crop'],image_size(prop['source']))
            if kind=='rotatingProps':
                plane(prop['corners'],*canvas)
                if not finite([prop['rate']]) or abs(prop['rate'])>720:
                    raise ValueError('Unbounded machine rotation')
            elif kind=='hingedProps':
                if not finite([prop['x'],prop['y'],prop['scale'],prop['amplitude'],prop['period'],*prop['pivot']]) or len(prop['pivot'])!=2 or not 0.05<=prop['scale']<=4 or not 0.5<=prop['period']<=120 or abs(prop['amplitude'])>10:
                    raise ValueError('Invalid hinged prop')
            else:
                points=prop['path']
                if len(points)!=4 or any(len(p)!=2 or not finite(p) for p in points) or len(prop['widths'])!=2 or not finite(prop['widths']) or min(prop['widths'])<=0 or max(prop['widths'])>width or not 1<=prop['period']<=120:
                    raise ValueError('Invalid travelling prop')


def validate(scenes):
    if not 20<=len(scenes)<=31:
        raise ValueError('Neon requires20–31 distinct locations; All scenes consumes one of32 choices')
    for key in ('id','title','image'):
        if len({s[key] for s in scenes})!=len(scenes):
            raise ValueError(f'Duplicate scene {key}; cuts do not count as distinct places')
    for scene in scenes:
        if not re.fullmatch(r'[0-9]{2}-[a-z0-9-]+',scene['id']) or len(scene['title'])>64:
            raise ValueError('Invalid scene identity')
        duration=scene.get('duration',14)
        if not finite([duration]) or not 8<=duration<=90:
            raise ValueError('Scene duration exceeds native bounds')
        picture(scene,duration)
        layouts=scene.get('layouts',[])
        if len(layouts)>8 or len({p['id'] for p in layouts})!=len(layouts):
            raise ValueError('At most8 uniquely named layouts per place')
        for layout in layouts:
            if not re.fullmatch(r'[a-z0-9-]{1,64}',layout['id']):
                raise ValueError('Invalid layout identity')
            picture(layout,duration)


def track(start, end, duration):
    return {'clock': 'continuous', 'keys': [[0, start, 'linear'], [duration, end, 'hold']]}


def outputs(scenes):
    # Score is the director's source of truth, editable in Studio. Asset-index
    # regeneration preserves its text/keys and only seeds newly added settings.
    score_path = PACKAGE / 'score.json'
    score_text = score_path.read_text() if score_path.exists() else None
    score = json.loads(score_text) if score_text else dict(schemaVersion=1, cadence=24, shots=[])
    shots = score['shots']
    known = {scene['id'] for scene in scenes}
    if any(shot['scene'] not in known for shot in shots):
        raise ValueError('Score names a removed/unknown location; reconcile it before rebuilding the index')
    layouts={s['id']:{p['id'] for p in s.get('layouts',[])} for s in scenes}
    if any(shot.get('layout') and shot['layout'] not in layouts[shot['scene']] for shot in shots):
        raise ValueError('Score names an unknown layout')
    present = {shot['scene'] for shot in shots}
    for index, scene in enumerate(scenes):
        if scene['id'] in present:
            continue
        duration=scene.get('duration',14)
        shots.append(dict(id=f'NC{index+1:02d}-W',scene=scene['id'],name=scene['title'],duration=duration,
            tracks={'scene.seconds':track(0,duration,duration),'camera.zoom':track(1.02,1.02,duration),
                'camera.x':track(836,836,duration),'camera.y':track(470.5,470.5,duration)}))
    if len(shots)>64 or sum(shot['duration'] for shot in shots)>600:
        raise ValueError('Edit exceeds the native score bounds')
    score_changed = len(present) != len(known) or score_text is None
    manifest = json.loads((PACKAGE / 'manifest.json').read_text())
    manifest['description'] = ('Native dark cyberpunk production study: twenty distinct city locations, '
        'drawn performances and native environment motion. Real system and monitor readings inhabit '
        'the painted equipment. Excluded from ordinary installation pending artistic acceptance.')
    manifest['configuration'] = [
        dict(key='quality', label='Animation rate', type='choice', choices=['automatic','quiet','balanced','smooth'], default='automatic'),
        dict(key='setting', label='Location', type='choice', choices=['All scenes']+[s['title'] for s in scenes], default='All scenes'),
        dict(key='animatedRain', label='Animate rainfall', type='boolean', default=True),
        dict(key='cityActivity', label='City movement', type='choice', choices=['busy','quiet'], default='busy'),
        dict(key='instrumentDesign', label='Equipment display', type='choice', choices=['Scene equipment','Service CRT','Trace','Meters','Dispatch','Status board','Memory banks'], default='Scene equipment'),
        dict(key='instrumentColor', label='Instrument phosphor', type='choice', choices=['Scene palette','Amber','Mint','Ice'], default='Scene palette')]
    dump = lambda value: json.dumps(value, ensure_ascii=False, indent=2)+'\n'
    assets={}
    for scene in scenes:
        base={k:v for k,v in scene.items() if k!='layouts'}
        base.setdefault('canvas',list(image_size(scene['image'])))
        assets[scene['id']+'/']=base
        for layout in scene.get('layouts',[]):
            asset=dict(layout,id=scene['id'],title=scene['title'])
            asset.setdefault('canvas',list(image_size(layout['image'])))
            assets[scene['id']+'/'+layout['id']]=asset
    return {
        PACKAGE / 'city/SceneIndex.js': '// GENERATED by tools/build-neon-scene-index.py; edit city/scenes.json.\n.pragma library\nvar scenes = '+json.dumps(scenes, ensure_ascii=False, separators=(',',':'))+'\nvar assets = '+json.dumps(assets,ensure_ascii=False,separators=(',',':'))+'\n',
        PACKAGE / 'score.json': dump(score) if score_changed else score_text,
        PACKAGE / 'manifest.json': dump(manifest)}


def main():
    global PACKAGE
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--package', type=Path, help='Explicit trusted local package to author')
    parser.add_argument('--candidate', type=Path, help='Unsaved source candidate; requires --bundle')
    parser.add_argument('--bundle', action='store_true', help='Validate and emit a JSON file bundle without writing')
    args = parser.parse_args()
    if args.package:
        PACKAGE=args.package.resolve()
    if args.candidate and not args.bundle:
        raise ValueError('An unsaved candidate requires the read-only bundle mode')
    source=args.candidate or PACKAGE / 'city/scenes.json'
    if source.stat().st_size>4*1024*1024:
        raise ValueError('Scene source exceeds4MiB')
    scenes = json.loads(source.read_text())
    validate(scenes)
    result=outputs(scenes)
    if args.bundle:
        files={str(path.relative_to(PACKAGE)):content for path,content in result.items()}
        files['city/scenes.json']=json.dumps(scenes,ensure_ascii=False,indent=2)+'\n'
        print(json.dumps(files,ensure_ascii=False))
        return
    stale = []
    for path, content in result.items():
        if args.check:
            if not path.exists() or path.read_text() != content:
                stale.append(str(path.relative_to(PACKAGE)))
        else:
            path.write_text(content)
    if stale:
        raise ValueError('Regenerate: '+', '.join(stale))
    print(f'{len(scenes)} distinct locations; assets/planes/exposures validated; existing direction preserved')


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, KeyError, TypeError, IndexError) as error:
        print(error, file=sys.stderr)
        sys.exit(1)
