# SPDX-License-Identifier: GPL-3.0-or-later
"""Shared deterministic drawing primitives for the Kinetica graphic-press wallpapers.

Generates 2560x1440 Swiss-Risograph, Bauhaus, Isometric Monolith, and Op-Art
compositions using pure Pillow + NumPy with real halftone dot-screen shading,
hard-edge offset graphic shadows, architectural coordinate grids, and printshop
registration marks.
"""
from __future__ import annotations

import math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

WIDTH = 2560
HEIGHT = 1440

# Kinetica Cobalt (dark) and Kinetica Risograph (light) signature inks
COBALT_VOID = (9, 14, 41)
COBALT_DEEP = (16, 23, 66)
COBALT_MID = (26, 39, 108)
COBALT_INK = (21, 37, 143)
KLEIN_BLUE = (29, 66, 245)
PERIWINKLE = (108, 128, 255)
SIGNAL_CORAL = (255, 61, 104)
RISO_CORAL = (224, 33, 74)
ACID_VOLT = (210, 255, 58)
RISO_VOLT = (184, 240, 0)
ELECTRIC_CYAN = (44, 246, 255)
RISO_CYAN = (0, 174, 214)
BRISTOL_BG = (238, 242, 250)
BRISTOL_CARD = (250, 251, 253)
STUDIO_CHALK = (247, 248, 252)
SHADOW_DARK = (3, 5, 22)


def make_paper_base(color: tuple[int, int, int], grain: float = 3.2, seed: int = 1) -> Image.Image:
    """Create a subtle print-stock base with deterministic fine paper/press grain."""
    rng = np.random.default_rng(seed)
    base = np.empty((HEIGHT, WIDTH, 3), dtype=np.float32)
    base[:, :, 0] = color[0]
    base[:, :, 1] = color[1]
    base[:, :, 2] = color[2]
    # Gentle diagonal studio light sweep
    yy, xx = np.mgrid[0:HEIGHT, 0:WIDTH].astype(np.float32)
    sweep = ((xx / WIDTH) * 0.55 + (1.0 - yy / HEIGHT) * 0.45 - 0.5) * 14.0
    noise = rng.normal(0.0, grain, size=(HEIGHT, WIDTH)).astype(np.float32)
    for ch in range(3):
        base[:, :, ch] = np.clip(base[:, :, ch] + sweep + noise, 0, 255)
    return Image.fromarray(base.astype(np.uint8), mode="RGB")


def draw_swiss_grid(
    img: Image.Image,
    line_rgba: tuple[int, int, int, int],
    step: int = 160,
    cross_rgba: tuple[int, int, int, int] | None = None,
) -> Image.Image:
    """Overlay an architectural Swiss coordinate grid with micro crosshair intersections."""
    overlay = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    for x in range(step, WIDTH, step):
        draw.line([(x, 0), (x, HEIGHT)], fill=line_rgba, width=1)
    for y in range(step, HEIGHT, step):
        draw.line([(0, y), (WIDTH, y)], fill=line_rgba, width=1)
    if cross_rgba is not None:
        for x in range(step, WIDTH, step):
            for y in range(step, HEIGHT, step):
                draw.line([(x - 7, y), (x + 7, y)], fill=cross_rgba, width=2)
                draw.line([(x, y - 7), (x, y + 7)], fill=cross_rgba, width=2)
    return Image.alpha_composite(img.convert("RGBA"), overlay).convert("RGB")


def composite_halftone_disc(
    img: Image.Image,
    cx: float,
    cy: float,
    radius: float,
    color: tuple[int, int, int],
    pitch: int = 18,
    angle_deg: float = 22.0,
    min_ratio: float = 0.08,
    max_ratio: float = 0.46,
    alpha: int = 235,
    grad_angle_deg: float = -35.0,
) -> Image.Image:
    """Stamp a crisp mathematical Risograph halftone dot-screen circle."""
    overlay = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    rad = math.radians(angle_deg)
    ca, sa = math.cos(rad), math.sin(rad)
    grad_rad = math.radians(grad_angle_deg)
    gx, gy = math.cos(grad_rad), math.sin(grad_rad)

    span = int(radius + pitch * 2)
    steps = span // pitch + 2
    fill = (color[0], color[1], color[2], alpha)
    for iu in range(-steps, steps + 1):
        u = iu * pitch
        for iv in range(-steps, steps + 1):
            v = iv * pitch
            px = cx + u * ca - v * sa
            py = cy + u * sa + v * ca
            dx = px - cx
            dy = py - cy
            dist = math.hypot(dx, dy)
            if dist > radius - 2:
                continue
            # Directional halftone tonal ramp + radial edge taper
            proj = ((dx * gx + dy * gy) / max(radius, 1.0)) * 0.5 + 0.5
            edge = min(1.0, (radius - dist) / (pitch * 1.4))
            ratio = (min_ratio + (max_ratio - min_ratio) * proj) * edge
            dot_r = pitch * ratio
            if dot_r >= 1.1:
                draw.ellipse(
                    (px - dot_r, py - dot_r, px + dot_r, py + dot_r),
                    fill=fill,
                )
    return Image.alpha_composite(img.convert("RGBA"), overlay).convert("RGB")


def composite_halftone_band(
    img: Image.Image,
    x0: int,
    y0: int,
    x1: int,
    y1: int,
    color: tuple[int, int, int],
    pitch: int = 16,
    fade_axis: str = "x",
    alpha: int = 220,
) -> Image.Image:
    """Stamp a rectangular risograph halftone screen fading along x or y."""
    overlay = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    fill = (color[0], color[1], color[2], alpha)
    w = max(1, x1 - x0)
    h = max(1, y1 - y0)
    for y in range(y0 + pitch // 2, y1, pitch):
        row_shift = (pitch // 2) if ((y - y0) // pitch) % 2 else 0
        for x in range(x0 + row_shift, x1, pitch):
            t = (x - x0) / w if fade_axis == "x" else 1.0 - (y - y0) / h
            dot_r = pitch * (0.07 + 0.36 * max(0.0, min(1.0, t)))
            if dot_r >= 1.0:
                draw.ellipse((x - dot_r, y - dot_r, x + dot_r, y + dot_r), fill=fill)
    return Image.alpha_composite(img.convert("RGBA"), overlay).convert("RGB")


def draw_registration_marks(
    img: Image.Image,
    ink: tuple[int, int, int],
    accents: tuple[tuple[int, int, int], tuple[int, int, int], tuple[int, int, int]],
) -> Image.Image:
    """Draw printshop corner crop marks, bullseye targets, and tri-color ink bars."""
    draw = ImageDraw.Draw(img)
    margin = 54
    arm = 28
    # Four corner crop brackets
    corners = [
        (margin, margin, 1, 1),
        (WIDTH - margin, margin, -1, 1),
        (margin, HEIGHT - margin, 1, -1),
        (WIDTH - margin, HEIGHT - margin, -1, -1),
    ]
    for cx, cy, sx, sy in corners:
        draw.line([(cx, cy), (cx + sx * arm, cy)], fill=ink, width=3)
        draw.line([(cx, cy), (cx, cy + sy * arm)], fill=ink, width=3)

    # Registration targets at top-center and bottom-left-clear
    for tx, ty in [(WIDTH // 2, 74), (WIDTH // 2, HEIGHT - 74)]:
        r = 14
        draw.ellipse((tx - r, ty - r, tx + r, ty + r), outline=ink, width=2)
        draw.line([(tx - 24, ty), (tx + 24, ty)], fill=ink, width=2)
        draw.line([(tx, ty - 24), (tx, ty + 24)], fill=ink, width=2)

    # Tri-color CMYK/Kinetica press density swatch bar near right margin
    bx = WIDTH - 86
    by = HEIGHT // 2 - 90
    for idx, col in enumerate(accents):
        ry = by + idx * 44
        draw.rectangle((bx + 5, ry + 5, bx + 27, ry + 35), fill=SHADOW_DARK)
        draw.rectangle((bx, ry, bx + 22, ry + 30), fill=col, outline=ink, width=2)
    return img


def draw_offset_rect(
    draw: ImageDraw.ImageDraw,
    box: tuple[int, int, int, int],
    fill: tuple[int, int, int],
    outline: tuple[int, int, int],
    shadow: tuple[int, int, int],
    offset: int = 12,
    width: int = 4,
) -> None:
    """Draw a graphic press rectangle with a solid hard-edge diagonal offset shadow."""
    x0, y0, x1, y1 = box
    draw.rectangle((x0 + offset, y0 + offset, x1 + offset, y1 + offset), fill=shadow)
    draw.rectangle(box, fill=fill, outline=outline, width=width)


def save_png(img: Image.Image, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    img.save(path, format="PNG", optimize=True)
