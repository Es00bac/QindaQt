#!/usr/bin/env python3
"""Validate Neon scene assets and build the bounded native index/edit. No images are edited."""
from pathlib import Path
import argparse
import json
import math
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = ROOT / 'data/screensavers/neon-confluence'


def image_size(name):
    if not isinstance(name, str) or not re.fullmatch(r'[a-z0-9-]+\.png', name):
        raise ValueError(f'Unconfined image name: {name!r}')
    with (PACKAGE / 'city' / name).open('rb') as stream:
        header = stream.read(24)
    if header[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(f'Not a PNG: {name}')
    return struct.unpack('>II', header[16:24])


def finite(values):
    return all(isinstance(v, (int, float)) and math.isfinite(v) and abs(v) < 100000 for v in values)


def validate(scenes):
    if not 20 <= len(scenes) <= 31:
        raise ValueError('Neon requires20–31 distinct locations; All scenes consumes one of32 choices')
    for key in ('id', 'title', 'image'):
        if len({s[key] for s in scenes}) != len(scenes):
            raise ValueError(f'Duplicate scene {key}; cuts do not count as distinct places')
    for scene in scenes:
        if not re.fullmatch(r'[0-9]{2}-[a-z0-9-]+', scene['id']) or len(scene['title']) > 64:
            raise ValueError('Invalid scene identity')
        width, height = image_size(scene['image'])
        # The garden source is one scanline shorter. Quick maps both original
        # rasters into the same authored1672x941 stage; no bitmap is resized.
        if width != 1672 or height not in (940, 941):
            raise ValueError(f'Layout registration changed: {scene["image"]}')
        q = scene['corners']
        if len(q) != 4 or any(len(p) != 2 or not finite(p) for p in q):
            raise ValueError('Instrument requires four finite corners')
        if any(not 0 <= p[0] <= width or not 0 <= p[1] <= height for p in q):
            raise ValueError('Instrument leaves its painting')
        for i in range(4):
            a, b, c = q[i], q[(i + 1) % 4], q[(i + 2) % 4]
            if (b[0]-a[0])*(c[1]-b[1])-(b[1]-a[1])*(c[0]-b[0]) <= 0:
                raise ValueError('Instrument must be a convex clockwise screen plane')
        if 'clean' in scene and image_size(scene['clean']) != (width, height):
            raise ValueError('Clean plate must retain source registration')
        if not 8 <= scene.get('duration', 14) <= 18:
            raise ValueError('Scene duration outside the directed edit bounds')
        action = scene.get('action')
        if not action:
            continue
        aw, ah = image_size(action['source'])
        if not 1 <= len(action['cels']) <= 64 or not 1 <= len(action['exposures']) <= 256:
            raise ValueError('Unbounded drawing/exposure sheet')
        for cel in action['cels']:
            x, y, w, h = cel['crop']
            if not finite([x, y, w, h, *cel['pin']]) or min(x, y) < 0 or min(w, h) <= 0 or x+w > aw or y+h > ah:
                raise ValueError('Drawing crop or registration leaves its atlas')
        previous = -1
        for frame, drawing in action['exposures']:
            if frame <= previous or frame < 0 or frame > scene.get('duration', 14)*24 or not 0 <= drawing < len(action['cels']):
                raise ValueError('Invalid exposure sheet')
            previous = frame
        if action['exposures'][0][0] != 0:
            raise ValueError('Drawing performance must start at frame0')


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
        dict(key='quality', label='Animation rate', type='choice', choices=['quiet','balanced','smooth'], default='smooth'),
        dict(key='setting', label='Location', type='choice', choices=['All scenes']+[s['title'] for s in scenes], default='All scenes'),
        dict(key='animatedRain', label='Animate rainfall', type='boolean', default=True),
        dict(key='cityActivity', label='City movement', type='choice', choices=['busy','quiet'], default='busy'),
        dict(key='instrumentColor', label='Instrument phosphor', type='choice', choices=['Scene palette','Amber','Mint','Ice'], default='Scene palette')]
    dump = lambda value: json.dumps(value, ensure_ascii=False, indent=2)+'\n'
    return {
        PACKAGE / 'city/SceneIndex.js': '// GENERATED by tools/build-neon-scene-index.py; edit city/scenes.json.\n.pragma library\nvar scenes = '+json.dumps(scenes, ensure_ascii=False, separators=(',',':'))+'\n',
        PACKAGE / 'score.json': dump(score) if score_changed else score_text,
        PACKAGE / 'manifest.json': dump(manifest)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    scenes = json.loads((PACKAGE / 'city/scenes.json').read_text())
    validate(scenes)
    stale = []
    for path, content in outputs(scenes).items():
        if args.check:
            if not path.exists() or path.read_text() != content:
                stale.append(str(path.relative_to(ROOT)))
        else:
            path.write_text(content)
    if stale:
        raise ValueError('Regenerate: '+', '.join(stale))
    print(f'{len(scenes)} distinct locations; assets/planes/exposures validated; existing direction preserved')


if __name__ == '__main__':
    try:
        main()
    except (ValueError, OSError, KeyError) as error:
        print(error, file=sys.stderr)
        sys.exit(1)
