#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Deterministic procedural renderer for the Urushi wallpaper suite (ADR-0465).

Produces five 2560x1440 studio-grade architectural lacquer and washi plates:
  - urushi-kintsugi-night  : smoked obsidian lacquer with branching gold-leaf veins
  - urushi-washi-gold      : handmade warm washi silk paper with sumi wash & gold arcs
  - urushi-vermilion-moon  : vermilion & obsidian moon-gate reflected on rippled water
  - urushi-celadon-mist    : nocturnal celadon mountain ridges emerging from gold mist
  - urushi-obsidian-rings  : satin brushed lacquer with engraved concentric gold rings

Every composition keeps the left rail and top ledger calm so panels and windows
remain effortless to read.
"""

from __future__ import annotations

import argparse
import hashlib
import math
from pathlib import Path

import cairo
import numpy as np
from PIL import Image, ImageFilter

W, H = 2560, 1440


def value_noise(w: int, h: int, grid_x: int, grid_y: int, rng: np.random.Generator) -> np.ndarray:
    """Smooth bicubic-interpolated 2D value noise in [0, 1]."""
    base = rng.random((grid_y + 1, grid_x + 1), dtype=np.float32)
    img = Image.fromarray((base * 255.0).astype(np.uint8), mode="L")
    up = img.resize((w, h), resample=Image.Resampling.BICUBIC)
    return np.asarray(up, dtype=np.float32) / 255.0


def fbm(w: int, h: int, octaves: list[tuple[int, int, float]], seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    acc = np.zeros((h, w), dtype=np.float32)
    total = 0.0
    for gx, gy, weight in octaves:
        acc += value_noise(w, h, gx, gy, rng) * weight
        total += weight
    return acc / max(total, 1e-6)


def make_grid(w: int, h: int) -> tuple[np.ndarray, np.ndarray]:
    xs = np.linspace(0.0, 1.0, w, dtype=np.float32)
    ys = np.linspace(0.0, 1.0, h, dtype=np.float32)
    return np.meshgrid(xs, ys)


def radial_glow(xx: np.ndarray, yy: np.ndarray, cx: float, cy: float,
                rx: float, ry: float, power: float = 2.0) -> np.ndarray:
    d2 = ((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2
    return np.exp(-np.power(d2, power * 0.5)).astype(np.float32)


def add_dither_and_save(rgb: np.ndarray, path: Path, seed: int) -> str:
    """Applies subtle triangular-PDF dither to prevent 8-bit gradient banding."""
    rng = np.random.default_rng(seed)
    noise = (rng.random(rgb.shape, dtype=np.float32)
             - rng.random(rgb.shape, dtype=np.float32)) * (1.1 / 255.0)
    out = np.clip((rgb + noise) * 255.0 + 0.5, 0, 255).astype(np.uint8)
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(out, mode="RGB").save(path, format="PNG", optimize=True)
    return hashlib.sha256(path.read_bytes()).hexdigest()


def cairo_to_rgba(surface: cairo.ImageSurface) -> np.ndarray:
    buf = np.frombuffer(surface.get_data(), dtype=np.uint8).reshape((H, W, 4)).copy()
    # Cairo ARGB32 little-endian is BGRA premultiplied
    a = buf[:, :, 3:4].astype(np.float32) / 255.0
    safe_a = np.maximum(a, 1e-5)
    r = np.clip(buf[:, :, 2:3].astype(np.float32) / 255.0 / safe_a, 0.0, 1.0)
    g = np.clip(buf[:, :, 1:2].astype(np.float32) / 255.0 / safe_a, 0.0, 1.0)
    b = np.clip(buf[:, :, 0:1].astype(np.float32) / 255.0 / safe_a, 0.0, 1.0)
    return np.concatenate([r, g, b, a], axis=2)


def alpha_over(dst: np.ndarray, src_rgba: np.ndarray) -> np.ndarray:
    a = src_rgba[:, :, 3:4]
    return dst * (1.0 - a) + src_rgba[:, :, :3] * a


def blur_channel(arr: np.ndarray, radius: float) -> np.ndarray:
    img = Image.fromarray(np.clip(arr * 255.0, 0, 255).astype(np.uint8), mode="L")
    img = img.filter(ImageFilter.GaussianBlur(radius=radius))
    return np.asarray(img, dtype=np.float32) / 255.0


def build_fracture_polyline(start: tuple[float, float], angle: float,
                            steps: int, step_len: float,
                            rng: np.random.Generator,
                            wobble: float = 0.24) -> list[tuple[float, float]]:
    pts = [start]
    x, y = start
    cur = angle
    for _ in range(steps):
        cur += float(rng.normal(0.0, wobble))
        # Gently pull toward graceful curves
        step = step_len * float(rng.uniform(0.72, 1.28))
        x += math.cos(cur) * step
        y += math.sin(cur) * step
        pts.append((x, y))
    return pts


def draw_polyline(ctx: cairo.Context, pts: list[tuple[float, float]]) -> None:
    if len(pts) < 2:
        return
    ctx.move_to(pts[0][0], pts[0][1])
    for i in range(1, len(pts) - 1):
        mx = (pts[i][0] + pts[i + 1][0]) * 0.5
        my = (pts[i][1] + pts[i + 1][1]) * 0.5
        ctx.curve_to(pts[i][0], pts[i][1], pts[i][0], pts[i][1], mx, my)
    ctx.line_to(pts[-1][0], pts[-1][1])


def render_kintsugi_night(out_path: Path) -> str:
    xx, yy = make_grid(W, H)
    # Deep smoked obsidian lacquer base with warm plum-charcoal atmospheric falloff
    base = np.zeros((H, W, 3), dtype=np.float32)
    base[:, :, 0] = 0.042 + 0.048 * xx + 0.032 * yy
    base[:, :, 1] = 0.035 + 0.034 * xx + 0.024 * yy
    base[:, :, 2] = 0.048 + 0.052 * xx + 0.030 * yy

    # Organic lacquer depth clouds + brushed satin micro-grain
    cloud = fbm(W, H, [(4, 3, 0.52), (10, 6, 0.28), (24, 14, 0.14), (64, 36, 0.06)], seed=101)
    grain = fbm(W, H, [(120, 8, 0.65), (260, 18, 0.35)], seed=102)
    base += (cloud[:, :, None] - 0.5) * np.array([0.045, 0.035, 0.055], dtype=np.float32)
    base += (grain[:, :, None] - 0.5) * 0.014

    # Warm amber lantern aura radiating from lower right + subtle violet twilight upper-right
    glow1 = radial_glow(xx, yy, 0.74, 0.62, 0.42, 0.48, 1.8)
    glow2 = radial_glow(xx, yy, 0.86, 0.28, 0.34, 0.38, 2.0)
    glow3 = radial_glow(xx, yy, 0.52, 0.78, 0.36, 0.30, 1.7)
    base += glow1[:, :, None] * np.array([0.16, 0.095, 0.038], dtype=np.float32)
    base += glow2[:, :, None] * np.array([0.068, 0.040, 0.088], dtype=np.float32)
    base += glow3[:, :, None] * np.array([0.085, 0.052, 0.032], dtype=np.float32)

    # Keep top-left calm and dark for global menu & left rail
    calm = radial_glow(xx, yy, 0.12, 0.18, 0.55, 0.55, 1.6)
    base *= (1.0 - 0.38 * calm[:, :, None])

    # Generate branching kintsugi gold-leaf fracture network anchored at right-center
    rng = np.random.default_rng(20261122)
    veins: list[tuple[list[tuple[float, float]], float]] = []
    hubs = [
        ((W * 0.68, H * 0.54), -2.55, 22, 62.0, 5.2),
        ((W * 0.68, H * 0.54), -0.68, 18, 56.0, 4.6),
        ((W * 0.68, H * 0.54),  0.42, 16, 54.0, 4.4),
        ((W * 0.68, H * 0.54),  1.72, 16, 52.0, 4.0),
        ((W * 0.82, H * 0.34),  2.42, 18, 50.0, 3.4),
        ((W * 0.56, H * 0.74), -1.15, 15, 48.0, 3.0),
    ]
    for start, ang, steps, slen, width in hubs:
        pts = build_fracture_polyline(start, ang, steps, slen, rng, wobble=0.22)
        veins.append((pts, width))
        # Branch delicate capillaries off main fractures
        for idx in range(3, len(pts) - 2, 3):
            side = 1.0 if (idx % 2 == 0) else -1.0
            dx = pts[idx][0] - pts[idx - 1][0]
            dy = pts[idx][1] - pts[idx - 1][1]
            b_ang = math.atan2(dy, dx) + side * float(rng.uniform(0.45, 1.05))
            b_pts = build_fracture_polyline(pts[idx], b_ang, int(rng.integers(6, 13)),
                                            slen * 0.62, rng, wobble=0.26)
            veins.append((b_pts, width * 0.46))

    # Paint gold glow mask + multi-pass metallic kintsugi veins with Cairo
    glow_surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    gctx = cairo.Context(glow_surf)
    gctx.set_line_cap(cairo.LINE_CAP_ROUND)
    gctx.set_line_join(cairo.LINE_JOIN_ROUND)
    for pts, w in veins:
        draw_polyline(gctx, pts)
        gctx.set_source_rgba(1.0, 0.78, 0.35, 0.65)
        gctx.set_line_width(w * 2.6)
        gctx.stroke()
    glow_mask = cairo_to_rgba(glow_surf)[:, :, 3]
    bloom_wide = blur_channel(glow_mask, 34.0)
    bloom_tight = blur_channel(glow_mask, 9.0)
    base += bloom_wide[:, :, None] * np.array([0.28, 0.17, 0.05], dtype=np.float32)
    base += bloom_tight[:, :, None] * np.array([0.42, 0.28, 0.09], dtype=np.float32)

    vein_surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    ctx = cairo.Context(vein_surf)
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)
    ctx.set_line_join(cairo.LINE_JOIN_ROUND)

    # Pass 1: Recessed obsidian crevice shadow
    for pts, w in veins:
        draw_polyline(ctx, pts)
        ctx.set_source_rgba(0.02, 0.015, 0.025, 0.85)
        ctx.set_line_width(w + 5.5)
        ctx.stroke()

    # Pass 2: Burnished antique bronze shoulder
    for pts, w in veins:
        draw_polyline(ctx, pts)
        ctx.set_source_rgba(0.62, 0.42, 0.14, 0.92)
        ctx.set_line_width(w + 1.4)
        ctx.stroke()

    # Pass 3: Radiant kintsugi gold core with shimmer variation
    gold_grad = cairo.LinearGradient(W * 0.35, 0, W * 0.95, H)
    gold_grad.add_color_stop_rgba(0.0, 0.86, 0.64, 0.25, 0.95)
    gold_grad.add_color_stop_rgba(0.45, 0.99, 0.85, 0.48, 1.0)
    gold_grad.add_color_stop_rgba(0.75, 0.90, 0.68, 0.28, 0.98)
    gold_grad.add_color_stop_rgba(1.0, 0.98, 0.82, 0.45, 0.95)
    for pts, w in veins:
        draw_polyline(ctx, pts)
        ctx.set_source(gold_grad)
        ctx.set_line_width(max(1.2, w * 0.72))
        ctx.stroke()

    # Pass 4: Crisp specular filament along major veins
    for pts, w in veins:
        if w < 2.2:
            continue
        draw_polyline(ctx, pts)
        ctx.set_source_rgba(1.0, 0.95, 0.78, 0.62)
        ctx.set_line_width(max(0.8, w * 0.24))
        ctx.stroke()

    # Delicate gold-leaf dust motes floating near the primary nexus
    for _ in range(130):
        px = float(rng.normal(W * 0.70, W * 0.22))
        py = float(rng.normal(H * 0.55, H * 0.26))
        if px < W * 0.12 or py < H * 0.06:
            continue
        r = float(rng.uniform(0.9, 3.2))
        a = float(rng.uniform(0.18, 0.78))
        ctx.arc(px, py, r, 0, math.tau)
        ctx.set_source_rgba(0.98, 0.83, 0.46, a)
        ctx.fill()

    base = alpha_over(base, cairo_to_rgba(vein_surf))
    return add_dither_and_save(base, out_path, seed=109)


def render_washi_gold(out_path: Path) -> str:
    xx, yy = make_grid(W, H)
    # Warm sunlit handmade washi silk paper base
    base = np.zeros((H, W, 3), dtype=np.float32)
    base[:, :, 0] = 0.962 - 0.045 * yy - 0.015 * (1.0 - xx)
    base[:, :, 1] = 0.938 - 0.052 * yy - 0.014 * (1.0 - xx)
    base[:, :, 2] = 0.892 - 0.060 * yy - 0.012 * (1.0 - xx)

    # Fine handmade silk paper fiber texture + subtle deckle warmth
    fiber_h = fbm(W, H, [(140, 14, 0.55), (320, 32, 0.45)], seed=201)
    fiber_v = fbm(W, H, [(18, 120, 0.55), (44, 240, 0.45)], seed=202)
    mottle = fbm(W, H, [(5, 3, 0.6), (14, 9, 0.4)], seed=203)
    base += (fiber_h[:, :, None] - 0.5) * 0.018
    base += (fiber_v[:, :, None] - 0.5) * 0.012
    base += (mottle[:, :, None] - 0.5) * np.array([0.024, 0.022, 0.028], dtype=np.float32)

    # Warm sunlight bloom around upper-right
    sun = radial_glow(xx, yy, 0.76, 0.34, 0.34, 0.40, 1.7)
    base += sun[:, :, None] * np.array([0.055, 0.036, 0.008], dtype=np.float32)

    # Four crisp sumi-e ink mountain ranges sweeping from right to lower-center
    rng = np.random.default_rng(20262)
    mist = fbm(W, H, [(6, 4, 0.55), (18, 10, 0.30), (42, 22, 0.15)], seed=204)
    x_1d = np.linspace(0.0, 1.0, W, dtype=np.float32)
    ridges = [
        (0.64, 0.15, 0.82, 0.8, 0.14, np.array([0.78, 0.74, 0.69], dtype=np.float32), 0.52),
        (0.71, 0.16, 0.74, 2.3, 0.18, np.array([0.62, 0.58, 0.54], dtype=np.float32), 0.60),
        (0.79, 0.15, 0.68, 4.0, 0.24, np.array([0.42, 0.38, 0.37], dtype=np.float32), 0.70),
        (0.87, 0.13, 0.78, 5.7, 0.32, np.array([0.24, 0.21, 0.22], dtype=np.float32), 0.78),
    ]
    profiles = []
    for base_y, amp, pk, phase, sx, ink_col, a_max in ridges:
        prof = (base_y
                - amp * np.exp(-((x_1d - pk) / 0.32) ** 2)
                - 0.050 * np.exp(-((x_1d - (pk - 0.28)) / 0.20) ** 2)
                - 0.022 * np.sin(x_1d * 9.0 + phase)
                - 0.008 * np.sin(x_1d * 24.0 + phase * 1.4))
        profiles.append((prof, sx))
        mask = np.clip((yy - prof[None, :]) / 0.004, 0.0, 1.0)
        fade_x = np.clip((xx - sx) / 0.38, 0.0, 1.0)
        # Soft valley mist lifts the lower slopes like real sumi-e wash
        depth = np.clip((yy - prof[None, :]) / 0.22, 0.0, 1.0)
        wash_falloff = (1.0 - 0.52 * depth) * (0.80 + 0.28 * mist)
        wash = mask * fade_x * a_max * wash_falloff
        base = base * (1.0 - wash[:, :, None]) + ink_col[None, None, :] * wash[:, :, None]

    # Crisp gilded sun seal, astrolabe arcs, and delicate gold ridge crests via Cairo
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H)
    ctx = cairo.Context(surf)
    ctx.set_line_cap(cairo.LINE_CAP_ROUND)

    cx, cy = W * 0.76, H * 0.34
    # Crisp luminous warm gold-vermilion sun disc (like a Kyoto lacquer sun emblem)
    disc = cairo.RadialGradient(cx - 28, cy - 28, 12, cx, cy, 138)
    disc.add_color_stop_rgba(0.0, 0.96, 0.76, 0.34, 0.85)
    disc.add_color_stop_rgba(0.62, 0.88, 0.56, 0.22, 0.78)
    disc.add_color_stop_rgba(1.0, 0.80, 0.36, 0.20, 0.68)
    ctx.set_source(disc)
    ctx.arc(cx, cy, 132, 0, math.tau)
    ctx.fill()
    # Delicate gold double ring around the sun
    ctx.set_source_rgba(0.68, 0.44, 0.08, 0.75)
    ctx.set_line_width(1.8)
    ctx.arc(cx, cy, 144, 0, math.tau)
    ctx.stroke()

    for rad, lw, alpha, a0, a1 in [
        (210, 1.8, 0.58, -0.45 * math.pi, 0.68 * math.pi),
        (315, 1.2, 0.38,  0.10 * math.pi, 1.15 * math.pi),
        (455, 0.9, 0.24, -0.30 * math.pi, 0.75 * math.pi),
    ]:
        ctx.set_source_rgba(0.60, 0.38, 0.08, alpha)
        ctx.set_line_width(lw)
        ctx.arc(cx, cy, rad, a0, a1)
        ctx.stroke()

    # Gold crest glints along the two foremost sumi mountain ridges
    for prof, sx in profiles[2:]:
        ctx.move_to(sx * W, float(prof[int(sx * W)]) * H)
        for xi in range(int(sx * W) + 8, W, 8):
            ctx.line_to(float(xi), float(prof[xi]) * H)
        grad = cairo.LinearGradient(sx * W, 0, W, 0)
        grad.add_color_stop_rgba(0.0, 0.72, 0.48, 0.12, 0.0)
        grad.add_color_stop_rgba(0.55, 0.76, 0.52, 0.14, 0.62)
        grad.add_color_stop_rgba(1.0, 0.88, 0.68, 0.26, 0.45)
        ctx.set_source(grad)
        ctx.set_line_width(1.7)
        ctx.stroke()

    # Branching gold kintsugi filament in the lower-right foreground
    pts = build_fracture_polyline((W * 0.46, H * 0.90), -0.28, 18, 66.0, rng, wobble=0.16)
    draw_polyline(ctx, pts)
    ctx.set_source_rgba(0.68, 0.44, 0.08, 0.78)
    ctx.set_line_width(2.8)
    ctx.stroke()
    draw_polyline(ctx, pts)
    ctx.set_source_rgba(0.98, 0.84, 0.46, 0.68)
    ctx.set_line_width(1.1)
    ctx.stroke()

    base = alpha_over(base, cairo_to_rgba(surf))
    return add_dither_and_save(base, out_path, seed=209)


