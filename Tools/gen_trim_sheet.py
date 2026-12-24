#!/usr/bin/env python3
"""Procedural trim-sheet PBR set for the galleon (fallback for the AI-generated atlas).

Strip layout (top->bottom, fractions of height) mirrors the reference trim sheet:
  0.00-0.20 weathered grey-brown planks + nails
  0.20-0.37 lighter worn planks
  0.37-0.52 dark wood + iron hardware (straps, hinges, rings, latch)
  0.52-0.62 rope strands + knots
  0.62-0.69 carved moulding / balusters
  0.69-0.85 damaged burnt planks
  0.85-1.00 near-black tarred planks + vertical iron straps + mould

Outputs into AssetsGenerated/Ship/Textures/:
  T_Galleon_Trim_BC.png  (2048x2048 albedo)
  T_Galleon_Trim_H.png   (height, drawn in sync with albedo features)
  T_Galleon_Trim_N.png   (normal, Sobel-derived from height, wrap edges; Unreal/OpenGL Y+)
  T_Galleon_Trim_ORM.png (R=AO-ish from height, G=Roughness, B=Metallic)
  T_Ship_Canvas_BC.png   (sailcloth, from the palette reference: beige woven canvas)

Replace _BC with a generated atlas of the same strip layout and the N/ORM/H maps
stay roughly aligned. Deterministic (fixed seed).
"""
import math
import random
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SIZE = 2048
OUT = Path(__file__).resolve().parent.parent / "AssetsGenerated" / "Ship" / "Textures"
assert OUT.parent.parent.parent.exists()

STRIPS = [
    # name, y0f, y1f, roughness(0-255), metallic(0-255)
    ("planks_weathered", 0.00, 0.20, 208, 0),
    ("planks_worn",      0.20, 0.37, 202, 0),
    ("wood_iron_hw",     0.37, 0.52, 168, 0),
    ("rope",             0.52, 0.62, 232, 0),
    ("moulding",         0.62, 0.69, 185, 0),
    ("planks_damaged",   0.69, 0.85, 218, 0),
    ("planks_tarred",    0.85, 1.00, 212, 0),
]


class Painter:
    def __init__(self):
        self.bc = Image.new("RGB", (SIZE, SIZE), (90, 75, 60))
        self.h = Image.new("L", (SIZE, SIZE), 140)
        self.rgh = Image.new("L", (SIZE, SIZE), 200)
        self.met = Image.new("L", (SIZE, SIZE), 0)
        self.d_bc = ImageDraw.Draw(self.bc)
        self.d_h = ImageDraw.Draw(self.h)
        self.d_r = ImageDraw.Draw(self.rgh)
        self.d_m = ImageDraw.Draw(self.met)

    def rect(self, box, bc, h=140, rgh=None, met=None):
        self.d_bc.rectangle(box, fill=bc)
        self.d_h.rectangle(box, fill=h)
        if rgh is not None:
            self.d_r.rectangle(box, fill=rgh)
        if met is not None:
            self.d_m.rectangle(box, fill=met)

    def line(self, pts, bc, h=100, width=2, rgh=None, met=None):
        self.d_bc.line(pts, fill=bc, width=width)
        self.d_h.line(pts, fill=h, width=width)
        if rgh is not None:
            self.d_r.line(pts, fill=rgh, width=width)
        if met is not None:
            self.d_m.line(pts, fill=met, width=width)

    def ellipse(self, box, bc, h=180, outline=None, ow=2, rgh=None, met=None):
        self.d_bc.ellipse(box, fill=bc, outline=outline, width=ow)
        self.d_h.ellipse(box, fill=h, outline=h, width=max(1, ow - 1))
        if rgh is not None:
            self.d_r.ellipse(box, fill=rgh, outline=rgh, width=max(1, ow - 1))
        if met is not None:
            self.d_m.ellipse(box, fill=met, outline=met, width=max(1, ow - 1))


def shade(rgb, f):
    return tuple(max(0, min(255, int(c * f))) for c in rgb)


def plank_strip(p, y0, y1, base, seed, planks=5, dark_patches=False, straps=False):
    rnd = random.Random(seed)
    x = 0
    # vertical seams between plank columns (planks also break mid-strip)
    p.rect([0, y0, SIZE, y1], base, h=138)
    ph_h = (y1 - y0) // planks
    for i in range(planks):
        py0 = y0 + i * ph_h
        py1 = py0 + ph_h
        tone = rnd.uniform(0.82, 1.12)
        p.rect([0, py0, SIZE, py1], shade(base, tone), h=int(138 * tone))
        # grain: wavy horizontal lines
        for _ in range(26):
            gy = rnd.randint(py0 + 4, py1 - 4)
            pts = []
            xx = 0
            while xx <= SIZE:
                pts.append((xx, gy + int(2 * math.sin(xx * 0.01 + rnd.random()))))
                xx += rnd.randint(90, 220)
            light = rnd.random() > 0.5
            p.line(pts, shade(base, tone * (1.18 if light else 0.72)), h=165 if light else 105, width=rnd.randint(1, 3))
        # knots
        for _ in range(rnd.randint(1, 3)):
            kx, ky = rnd.randint(60, SIZE - 60), rnd.randint(py0 + 14, py1 - 14)
            r = rnd.randint(6, 14)
            p.ellipse([kx - r, ky - r // 2, kx + r, ky + r // 2], shade(base, 0.55), h=70)
        # seam + butt joints + nails
        p.line([(0, py1 - 2), (SIZE, py1 - 2)], shade(base, 0.35), h=45, width=5)
        bx = rnd.randint(500, 1500)
        p.line([(bx, py0), (bx, py1)], shade(base, 0.4), h=60, width=4)
        for nx in (bx - 26, bx + 26, 70, SIZE - 70):
            for ny in (py0 + 16, py1 - 16):
                p.ellipse([nx - 6, ny - 6, nx + 6, ny + 6], (52, 48, 44), h=210)
                p.ellipse([nx - 2, ny - 2, nx + 2, ny + 2], (120, 112, 100), h=200)
        if dark_patches:
            for _ in range(9):
                cx, cy = rnd.randint(0, SIZE), rnd.randint(py0, py1)
                for k in range(6):
                    rx, ry = rnd.randint(40, 170), rnd.randint(14, 42)
                    x0, y_0 = cx + rnd.randint(-70, 70), cy + rnd.randint(-16, 16)
                    p.ellipse([x0 - rx, y_0 - ry, x0 + rx, y_0 + ry], (28, 22, 18), h=70)
            # cracks
            for _ in range(7):
                cx, cy = rnd.randint(0, SIZE), rnd.randint(py0 + 8, py1 - 20)
                pts = [(cx, cy)]
                for _s in range(6):
                    cx += rnd.randint(-50, 90); cy += rnd.randint(-8, 14)
                    pts.append((cx, cy))
                p.line(pts, (12, 10, 8), h=35, width=4)
    if straps:
        for sx in (int(SIZE * 0.12), int(SIZE * 0.88)):
            p.rect([sx - 42, y0, sx + 42, y1], (58, 52, 48), h=200, rgh=150, met=255)
            for ny in range(y0 + 26, y1 - 10, 56):
                p.ellipse([sx - 9, ny - 9, sx + 9, ny + 9], (95, 88, 80), h=230, rgh=130, met=255)
        # mould spots low
        for _ in range(46):
            cx, cy = rnd.randint(0, SIZE), rnd.randint(y0 + (y1 - y0) * 2 // 3, y1 - 6)
            r = rnd.randint(8, 34)
            p.ellipse([cx - r, cy - r // 3, cx + r, cy + r // 3], (122, 126, 104), h=120)


def hardware_strip(p, y0, y1):
    # dark wood base in 2 plank rows
    plank_strip(p, y0, y1, (92, 70, 48), seed=13, planks=2)
    rnd = random.Random(17)
    mid = (y0 + y1) // 2
    iron, iron_h, iron_r = (62, 58, 55), 205, 145
    # long strap rows
    for sy in (y0 + 34, mid + 26):
        p.rect([30, sy, SIZE - 30, sy + 26], iron, h=iron_h, rgh=iron_r, met=255)
        for sx in range(90, SIZE - 60, 150):
            p.ellipse([sx - 8, sy + 5, sx + 8, sy + 21], (110, 102, 92), h=235, rgh=120, met=255)
        # strap clamps
        for sx in (300, 900, 1500):
            p.rect([sx - 16, sy - 22, sx + 16, sy + 48], (48, 44, 42), h=215, rgh=140, met=255)
    # pointed hinge left
    hx, hy = 60, y0 + 66
    p.rect([hx, hy, hx + 330, hy + 30], iron, h=iron_h, rgh=iron_r, met=255)
    p.d_bc.polygon([(hx + 330, hy), (hx + 420, hy + 15), (hx + 330, hy + 30)], fill=iron)
    p.d_h.polygon([(hx + 330, hy), (hx + 420, hy + 15), (hx + 330, hy + 30)], fill=iron_h)
    p.rect([hx + 14, hy - 16, hx + 44, hy + 46], (48, 44, 42), h=220, rgh=135, met=255)
    # latch right + ring
    lx = int(SIZE * 0.72)
    p.rect([lx, hy - 8, lx + 150, hy + 22], iron, h=iron_h, rgh=iron_r, met=255)
    p.rect([lx + 40, hy - 30, lx + 68, hy + 52], iron, h=iron_h, rgh=iron_r, met=255)
    rx, ry = int(SIZE * 0.86), mid + 6
    p.rect([rx - 52, ry - 62, rx + 52, ry + 6], iron, h=iron_h, rgh=iron_r, met=255)
    p.ellipse([rx - 34, ry - 6, rx + 34, ry + 64], None, h=210, outline=(70, 66, 62), ow=12, rgh=140, met=255)
    # chain links far right
    for i in range(3):
        cx = int(SIZE * 0.93) + i * 52
        p.ellipse([cx - 26, mid + 52, cx + 26, mid + 96], None, h=205, outline=iron, ow=9, rgh=140, met=255)


def rope_strip(p, y0, y1):
    rnd = random.Random(23)
    p.rect([0, y0, SIZE, y1], (128, 106, 74), h=120)
    strands = 5
    sh = (y1 - y0) // strands
    for s in range(strands):
        sy0 = y0 + s * sh
        sy1 = sy0 + sh
        tone = rnd.uniform(0.9, 1.08)
        p.rect([0, sy0, SIZE, sy1], shade((140, 116, 82), tone), h=int(150 * tone))
        # twisted fibre diagonals
        step = 26
        for x0 in range(-sh, SIZE, step):
            light = ((x0 // step) % 2) == 0
            p.line([(x0, sy1 - 4), (x0 + sh, sy0 + 4)], shade((140, 116, 82), tone * (1.22 if light else 0.62)),
                   h=205 if light else 85, width=9)
        p.line([(0, sy1 - 3), (SIZE, sy1 - 3)], (84, 66, 42), h=55, width=5)
    # knots / whippings
    for kx in (int(SIZE * 0.18), int(SIZE * 0.47), int(SIZE * 0.63), int(SIZE * 0.84)):
        for dx in range(-30, 32, 12):
            p.line([(kx + dx, y0 + 14), (kx + dx + 10, y1 - 14)], (110, 88, 56), h=200, width=8)
        p.ellipse([kx - 52, (y0 + y1) // 2 - 34, kx + 52, (y0 + y1) // 2 + 34], (122, 98, 64), h=195)


def moulding_strip(p, y0, y1):
    p.rect([0, y0, SIZE, y1], (104, 80, 56), h=145)
    p.line([(0, y0 + 14), (SIZE, y0 + 14)], (70, 52, 34), h=90, width=8)
    p.line([(0, y1 - 14), (SIZE, y1 - 14)], (70, 52, 34), h=90, width=8)
    p.rect([0, y0 + 22, SIZE, y0 + 34], (128, 100, 70), h=185)
    p.rect([0, y1 - 34, SIZE, y1 - 22], (128, 100, 70), h=185)
    n = 16
    for i in range(n):
        cx = int((i + 0.5) * SIZE / n)
        # baluster: post + bulb + scroll ends
        p.rect([cx - 9, y0 + 40, cx + 9, y1 - 40], (118, 92, 62), h=190)
        p.ellipse([cx - 20, (y0 + y1) // 2 - 26, cx + 20, (y0 + y1) // 2 + 26], (124, 96, 66), h=205)
        p.ellipse([cx - 13, y0 + 44, cx + 13, y0 + 66], (124, 96, 66), h=195)
        p.ellipse([cx - 13, y1 - 66, cx + 13, y1 - 44], (124, 96, 66), h=195)
    for ex in (70, SIZE - 70):
        p.ellipse([ex - 44, (y0 + y1) // 2 - 30, ex + 44, (y0 + y1) // 2 + 30], None, h=185, outline=(122, 94, 64), ow=7)


def build_trim():
    p = Painter()
    rnd = random.Random(99)
    # base ORM per strip first
    for name, y0f, y1f, rgh, met in STRIPS:
        p.d_r.rectangle([0, int(y0f * SIZE), SIZE, int(y1f * SIZE)], fill=rgh)
        p.d_m.rectangle([0, int(y0f * SIZE), SIZE, int(y1f * SIZE)], fill=met)
    ys = [(int(a * SIZE), int(b * SIZE)) for _, a, b, _, _ in STRIPS]
    plank_strip(p, *ys[0], base=(118, 104, 88), seed=1, planks=5)
    plank_strip(p, *ys[1], base=(146, 124, 98), seed=2, planks=4)
    hardware_strip(p, *ys[2])
    rope_strip(p, *ys[3])
    moulding_strip(p, *ys[4])
    plank_strip(p, *ys[5], base=(104, 78, 52), seed=5, planks=4, dark_patches=True)
    plank_strip(p, *ys[6], base=(66, 56, 44), seed=6, planks=3, straps=True)

    OUT.mkdir(parents=True, exist_ok=True)
    bc = p.bc.filter(ImageFilter.GaussianBlur(0.5))
    himg = p.h.filter(ImageFilter.GaussianBlur(0.7))
    # gentle noise
    arr = np.asarray(bc).astype(np.int16)
    noise = np.random.default_rng(7).normal(0, 7, arr.shape[:2])[..., None]
    bc = Image.fromarray(np.clip(arr + noise, 0, 255).astype(np.uint8))
    bc.save(OUT / "T_Galleon_Trim_BC.png")
    himg.save(OUT / "T_Galleon_Trim_H.png")

    # ORM: R from height (crevices darker), G roughness map, B metallic map
    harr = np.asarray(himg).astype(np.float32)
    ao = np.clip(165 + harr * 0.35, 0, 255).astype(np.uint8)
    orm = np.dstack([ao, np.asarray(p.rgh), np.asarray(p.met)])
    Image.fromarray(orm).save(OUT / "T_Galleon_Trim_ORM.png")

    # Normal from height (wrap gradients for horizontal tiling, Unreal Y+ green-up)
    strength = 3.0
    gx = (np.roll(harr, -1, axis=1) - np.roll(harr, 1, axis=1)) / 255.0
    gy = (np.roll(harr, -1, axis=0) - np.roll(harr, 1, axis=0)) / 255.0
    nx, ny, nz = -gx * strength, gy * strength, np.ones_like(gx)
    norm = np.sqrt(nx * nx + ny * ny + nz * nz)
    nmap = np.dstack([(nx / norm * 0.5 + 0.5) * 255,
                      (ny / norm * 0.5 + 0.5) * 255,
                      (nz / norm * 0.5 + 0.5) * 255]).astype(np.uint8)
    Image.fromarray(nmap).save(OUT / "T_Galleon_Trim_N.png")
    print(f"Trim sheet saved to {OUT}")


def build_canvas():
    S = 1024
    img = Image.new("RGB", (S, S), (188, 172, 140))
    d = ImageDraw.Draw(img)
    rnd = random.Random(31)
    for y in range(0, S, 6):  # weave
        tone = 0.92 if (y // 6) % 2 else 1.05
        d.line([(0, y), (S, y)], fill=shade((188, 172, 140), tone), width=2)
    for x in range(0, S, 6):
        d.line([(x, 0), (x, S)], fill=shade((188, 172, 140), 0.95), width=1)
    # seams + stains
    for sx in (200, 512, 830):
        d.line([(sx, 0), (sx, S)], fill=(150, 134, 102), width=5)
        for sy in range(12, S, 26):
            d.line([(sx - 10, sy), (sx + 10, sy + 8)], fill=(120, 106, 78), width=3)
    for _ in range(26):
        cx, cy = rnd.randint(0, S), rnd.randint(0, S)
        rx, ry = rnd.randint(40, 190), rnd.randint(30, 120)
        d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=shade((188, 172, 140), rnd.uniform(0.82, 0.94)))
    img = img.filter(ImageFilter.GaussianBlur(0.6))
    OUT.mkdir(parents=True, exist_ok=True)
    img.save(OUT / "T_Ship_Canvas_BC.png")
    print("Canvas saved")


if __name__ == "__main__":
    build_trim()
    build_canvas()
