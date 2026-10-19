#!/usr/bin/env python3
"""Measure a drawing against a stable patch; emit registration metadata, never pixels."""
import argparse
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image


def bounded_image(path):
    with Image.open(path) as image:
        if image.format != 'PNG' or max(image.size) > 4096 or min(image.size) < 2:
            raise ValueError('Expected a PNG no larger than4096 pixels on either side')
        return np.asarray(image.convert('RGBA'), dtype=np.float32) / 255


def sample(image, x, y):
    """Bilinear numerical samples for analysis; no resampled asset is produced."""
    h, w = image.shape[:2]
    valid = (x >= 0) & (y >= 0) & (x < w-1) & (y < h-1)
    x = np.clip(x, 0, w-2)
    y = np.clip(y, 0, h-2)
    ix, iy = x.astype(np.int32), y.astype(np.int32)
    fx, fy = (x-ix)[:, None], (y-iy)[:, None]
    result = ((1-fy)*((1-fx)*image[iy, ix]+fx*image[iy, ix+1])
              + fy*((1-fx)*image[iy+1, ix]+fx*image[iy+1, ix+1]))
    return result * valid[:, None]


def points(reference, region):
    x, y, w, h = region
    height, width = reference.shape[:2]
    if min(x, y) < 0 or min(w, h) < 8 or x+w > width or y+h > height:
        raise ValueError('Stable region must be at least8x8 and inside the reference')
    # AGENT-NOTE: A joint, planted shoe, or costume seam can be stable while
    # fingers/cloth elsewhere change. Only the chosen patch contributes to fit.
    yy, xx = np.mgrid[y:y+h:2, x:x+w:2]
    rgba = reference[yy, xx]
    keep = rgba[:, :, 3] >= .8
    xx, yy, rgba = xx[keep], yy[keep], rgba[keep]
    if len(xx) < 32:
        raise ValueError('Stable region needs at least32 opaque sample points')
    stride = max(1, math.ceil(len(xx)/2048))
    return xx[::stride], yy[::stride], rgba[::stride]


def fit(reference, drawing, region, pin, radius=32, scale_radius=.04, initial_scale=1.):
    if any(image.ndim != 3 or image.shape[2] != 4 or min(image.shape[:2]) < 2
           for image in (reference, drawing)):
        raise ValueError('Registration needs two RGBA arrays of at least2x2')
    if not 0 <= radius <= 64 or not 0 <= scale_radius <= .1:
        raise ValueError('Search is bounded to64px and10 percent uniform scale')
    if not math.isfinite(initial_scale) or not .1 <= initial_scale <= 4:
        raise ValueError('Initial drawing scale must be between.1 and4')
    xx, yy, expected = points(reference, region)
    pin = np.asarray(pin, dtype=np.float64)
    if pin.shape != (2,) or not np.isfinite(pin).all():
        raise ValueError('Pin must contain two finite coordinates')
    # Alpha is part of the score. Sampling empty space cannot win by matching
    # the black RGB commonly stored under transparent pixels.
    target = expected[:, :3]*expected[:, 3:4]

    def error(dx, dy, scale):
        measured = sample(drawing, (pin[0]+dx+(xx-pin[0])/scale)/initial_scale,
                          (pin[1]+dy+(yy-pin[1])/scale)/initial_scale)
        rgb = measured[:, :3]*measured[:, 3:4]
        color = np.mean(np.minimum((rgb-target)**2, .12), axis=1)
        alpha = (measured[:, 3]-expected[:, 3])**2
        return float(np.mean(color+.5*alpha))

    best = (float('inf'), 0., 0., 1.)

    def search(dx_values, dy_values, scale_values):
        nonlocal best
        for scale in scale_values:
            if abs(scale-1) > scale_radius+1e-8:
                continue
            for dy in dy_values:
                for dx in dx_values:
                    if max(abs(dx), abs(dy)) > radius+1e-8:
                        continue
                    value = error(dx, dy, scale)
                    if value < best[0]:
                        best = value, float(dx), float(dy), float(scale)

    search(np.arange(-radius, radius+1, 4), np.arange(-radius, radius+1, 4),
           np.linspace(1-scale_radius, 1+scale_radius, 5))
    _, dx, dy, scale = best
    # Revisit the full scale interval after refining translation. A coarse
    # translation error can otherwise pull the first scale estimate off target.
    search(np.arange(dx-4, dx+4.01, 1), np.arange(dy-4, dy+4.01, 1),
           np.linspace(1-scale_radius, 1+scale_radius, max(1, math.ceil(2*scale_radius/.005)+1)))
    _, dx, dy, scale = best
    search(np.arange(dx-1, dx+1.01, .25), np.arange(dy-1, dy+1.01, .25),
           np.linspace(scale-.005, scale+.005, 5))
    score, dx, dy, scale = best
    if not .1 <= scale*initial_scale <= 4:
        raise ValueError('Suggested uniform scale would leave supported cel bounds')
    alpha = drawing[:, :, 3] >= 8/255
    y, x = np.nonzero(alpha)
    if not len(x):
        raise ValueError('Drawing has no visible alpha')
    x0, y0 = max(0, int(x.min())-3), max(0, int(y.min())-3)
    x1, y1 = min(drawing.shape[1], int(x.max())+4), min(drawing.shape[0], int(y.max())+4)
    return {
        'cel': {'crop': [x0, y0, x1-x0, y1-y0],
                'pin': [round(float((pin[0]+dx)/initial_scale-x0), 4), round(float((pin[1]+dy)/initial_scale-y0), 4)],
                'scale': round(scale*initial_scale, 6)},
        'measurement': {'region': list(region), 'referencePin': pin.tolist(),
                        'drawingPin': [float((pin[0]+dx)/initial_scale), float((pin[1]+dy)/initial_scale)],
                        'initialScale': initial_scale,
                        'error': round(score, 7), 'samples': len(xx),
                        'translationAtLimit': max(abs(dx), abs(dy)) >= radius-.25,
                        'scaleAtLimit': abs(scale-1) >= scale_radius-.00125},
        'scope': 'Uniform registration suggestion only; inspect contact, anatomy and silhouette in the native shot. Source PNGs are unchanged.'
    }


def numbers(value, count, kind):
    result = [kind(n) for n in value.split(',')]
    if len(result) != count or not all(math.isfinite(n) for n in result):
        raise argparse.ArgumentTypeError(f'Expected{count} comma-separated finite numbers')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', required=True, type=Path)
    parser.add_argument('--drawing', required=True, type=Path)
    parser.add_argument('--region', required=True, type=lambda v: numbers(v, 4, int),
                        help='Stable reference patch: x,y,width,height; exclude moving fingers/cloth')
    parser.add_argument('--pin', required=True, type=lambda v: numbers(v, 2, float))
    parser.add_argument('--radius', type=int, default=32)
    parser.add_argument('--scale-radius', type=float, default=.04)
    parser.add_argument('--initial-scale', type=float, default=1., help='Known source-to-reference scale, e.g.2 for half-resolution atlas cels')
    parser.add_argument('--drawing-crop', type=lambda v: numbers(v, 4, int), help='Analyze one atlas cell: x,y,width,height')
    args = parser.parse_args()
    try:
        drawing = bounded_image(args.drawing)
        ox,oy=0,0
        if args.drawing_crop:
            ox,oy,w,h=args.drawing_crop
            if min(ox,oy)<0 or min(w,h)<2 or ox+w>drawing.shape[1] or oy+h>drawing.shape[0]:
                raise ValueError('Atlas crop leaves its source')
            drawing=drawing[oy:oy+h,ox:ox+w]
        result = fit(bounded_image(args.reference), drawing, args.region, args.pin,
                     args.radius, args.scale_radius, args.initial_scale)
        result['cel']['crop'][0]+=ox
        result['cel']['crop'][1]+=oy
    except (ValueError, OSError) as error:
        parser.error(str(error))
    print(json.dumps(result, indent=2, allow_nan=False))


if __name__ == '__main__':
    main()
