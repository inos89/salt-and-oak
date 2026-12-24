#!/usr/bin/env python3
"""Procedural placeholder textures (no internet / no API key needed).

Creates simple tileable-ish PNGs in AssetsGenerated/ so the level is not pure grey
even before Gemini quota/billing works. Import them in Unreal as textures and make
materials from them (Base Color), or drop them into a material's TextureCoordinate setup.
"""
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parent.parent / "AssetsGenerated"
SIZE = 512

def noise_image(base, amp, seed):
    rnd = random.Random(seed)
    img = Image.new("RGB", (SIZE, SIZE), base)
    px = img.load()
    for y in range(SIZE):
        for x in range(SIZE):
            n = rnd.uniform(-amp, amp) + 10 * math.sin(x * 0.05) + 8 * math.cos(y * 0.07)
            r, g, b = base
            px[x, y] = (max(0, min(255, int(r + n))), max(0, min(255, int(g + n))), max(0, min(255, int(b + n))))
    return img

def concrete():
    img = noise_image((128, 128, 126), 22, 1)
    d = ImageDraw.Draw(img)
    rnd = random.Random(2)
    for _ in range(3000):  # pits
        x, y = rnd.randrange(SIZE), rnd.randrange(SIZE)
        d.ellipse([x, y, x + rnd.randrange(1, 5), y + rnd.randrange(1, 5)], fill=(95, 95, 92))
    for _ in range(14):  # cracks
        x, y = rnd.randrange(SIZE), rnd.randrange(SIZE)
        pts = [(x, y)]
        for _ in range(8):
            x += rnd.randint(-18, 18); y += rnd.randint(-6, 22)
            pts.append((x, y))
        d.line(pts, fill=(70, 70, 68), width=1)
    # panel seams (1024-tiling friendly)
    for p in (0, 256):
        d.line([(p, 0), (p, SIZE)], fill=(85, 85, 82), width=3)
        d.line([(0, p), (SIZE, p)], fill=(85, 85, 82), width=3)
    img.save(OUT / "placeholder_concrete.png")

def crate():
    img = noise_image((112, 88, 55), 14, 3)
    d = ImageDraw.Draw(img)
    plank = SIZE // 4
    for i in range(4):
        y = i * plank
        d.rectangle([0, y, SIZE, y + plank], outline=(60, 44, 24), width=4)
        for _ in range(22):  # grain
            gy = y + random.Random(i * 100 + _).randrange(plank)
            d.line([(0, gy), (SIZE, gy + random.Random(_).randint(-3, 3))], fill=(96, 74, 44), width=1)
    d.rectangle([8, 8, SIZE - 8, SIZE - 8], outline=(45, 45, 48), width=14)
    for cx, cy in [(26, 26), (SIZE - 26, 26), (26, SIZE - 26), (SIZE - 26, SIZE - 26)]:
        d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=(70, 70, 74), outline=(30, 30, 32))
    img.save(OUT / "placeholder_crate.png")

def metal_floor():
    img = noise_image((84, 88, 94), 12, 4)
    d = ImageDraw.Draw(img)
    cell = 170
    for gy in range(0, SIZE, cell):
        for gx in range(0, SIZE, cell):
            d.rectangle([gx, gy, gx + cell, gy + cell], outline=(52, 56, 62), width=4)
            for rx, ry in [(gx + 12, gy + 12), (gx + cell - 12, gy + 12), (gx + 12, gy + cell - 12), (gx + cell - 12, gy + cell - 12)]:
                d.ellipse([rx - 4, ry - 4, rx + 4, ry + 4], fill=(110, 114, 120))
    img.save(OUT / "placeholder_metal_floor.png")

if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    concrete(); crate(); metal_floor()
    print(f"saved placeholder textures to {OUT}")
