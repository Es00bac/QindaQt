"""Validate registered people masks; this cannot establish visual art acceptance."""
import math
import re


def validate_people(row, image_size):
    layers = row.get('people', [])
    if not isinstance(layers, list) or len(layers) > 32:
        raise ValueError('At most32 explicitly separated people/crowd layers per layout')
    names = set()
    size = image_size(row['image'])
    for layer in layers:
        if set(layer)-{'name','source','path','depth'}:
            raise ValueError('Registered people masks cannot independently move, rescale or change camera')
        name = layer.get('name')
        if not isinstance(name, str) or not re.fullmatch(r'[a-z0-9-]{1,64}', name) or name in names:
            raise ValueError('People layers need unique bounded names')
        names.add(name)
        source = layer.get('source')
        if image_size(source) != size:
            raise ValueError('People must retain the original scene canvas and scale')
        if source == row.get('clean', row['image']):
            raise ValueError('A people texture cannot also be its environment plate')
        path = layer.get('path')
        if not isinstance(path, str) or not 1 <= len(path) <= 32768 or not re.fullmatch(r'[MmLlHhVvCcSsQqTtAaZz0-9eE+.,\s-]+', path):
            raise ValueError('Invalid bounded people silhouette')
        if not re.search(r'[Zz]\s*$', path) or not re.match(r'\s*[Mm]', path):
            raise ValueError('People silhouettes must be closed source-coordinate paths')
        for value in re.findall(r'[-+]?(?:\d*\.\d+|\d+)(?:[eE][-+]?\d+)?', path):
            if not math.isfinite(float(value)) or abs(float(value)) > 8192:
                raise ValueError('People silhouette exceeds source coordinate bounds')
        depth = layer.get('depth')
        if type(depth) not in (int, float) or not math.isfinite(depth) or not -5 <= depth <= 24:
            raise ValueError('People depth must remain inside the scene composition')
    if row.get('peopleReview') not in (None, 'pending', 'separated'):
        raise ValueError('Unknown people separation review state')
    if row.get('foregroundSubject','prop') not in ('person','prop'):
        raise ValueError('Foreground must distinguish held objects from environment props')
    if row.get('peopleReview') == 'separated' and not row.get('clean'):
        raise ValueError('Separated art requires an explicitly reviewed environment plate')
    for actor in ([row['action']] if row.get('action') else []) + row.get('performances', []):
        if actor.get('subject', 'person') not in ('person', 'prop', 'animal'):
            raise ValueError('Drawing subject must distinguish people from props/animals')
        depth=actor.get('depth',0)
        if type(depth) not in (int,float) or not math.isfinite(depth) or not -5<=depth<=24:
            raise ValueError('Invalid drawing depth')
    if row.get('foregroundMask'):
        mask=row['foregroundMask']
        if not row.get('foregroundImage') or not isinstance(mask,str) or len(mask)>32768 or not re.fullmatch(r'[MmLlHhVvCcSsQqTtAaZz0-9eE+.,\s-]+',mask):
            raise ValueError('Invalid foreground occlusion mask')
        for value in re.findall(r'[-+]?(?:\d*\.\d+|\d+)(?:[eE][-+]?\d+)?',mask):
            if not math.isfinite(float(value)) or abs(float(value))>8192:
                raise ValueError('Foreground occlusion exceeds source coordinate bounds')
