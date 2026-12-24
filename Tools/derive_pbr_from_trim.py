#!/usr/bin/env python3
"""Derive PBR maps from the reference trim sheet + palette swatches.

Sources (in AssetsGenerated/Ship/Textures/Source/, copied from the user's D:\\Testing):
  trim_sheet_reference.webp   - 1024x1024 albedo atlas, horizontal strips
  pbr_palette_reference.webp  - 1344x756 material spheres + flat swatches (bottom row)

Method (documented approximation, NOT a Substance bake):
  H    = contrast-stretched luminance of BC (seams/grain), metal hardware lifted in H
  N    = Sobel normal from H (wrap gradients, Unreal/OpenGL Y+ green-up)
  ORM  = R:AO from H, G:Roughness per strip/swatch, B:Metallic (1 only on iron)
BC is tagged sRGB on import in Unreal; N/ORM/H must be imported as linear (no sRGB).
"""
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "AssetsGenerated" / "Ship" / "Textures" / "Source"
OUT = ROOT / "AssetsGenerated" / "Ship" / "Textures"

# Trim strips top->bottom measured on the 1024px reference: (y0f, y1f, roughness, metallic_mode)
# metallic_mode: "iron_mask" = derive from dark low-saturation pixels in this strip.
TRIM_STRIPS = [
    ("planks_weathered", 0.000, 0.205, 208, 0),
    ("planks_worn",      0.205, 0.366, 202, 0),
    ("wood_iron_hw",     0.366, 0.502, 172, "iron_mask"),
    ("rope",             0.502, 0.592, 232, 0),
    ("moulding",         0.592, 0.660, 185, 0),
    ("planks_damaged",   0.660, 0.838, 218, 0),
    ("planks_tarred",    0.838, 1.001, 212, 0),
]

# Palette swatches (bottom row of palette image): x0f, x1f, y0f, y1f, roughness, metallic
# Right/bottom crop trimmed to exclude the little preview cubes.
# Measured on the 1344x756 reference: swatch columns at px
# [27,257] [291,522] [555,787] [820,1051] [1084,1316], top y=444, bottom y=678.
# x1 trimmed to 80% of each swatch to exclude the small preview cubes bottom-right.
SWATCHES = [
    ("T_Ship_WoodWeathered", 0.020, 0.157, 0.587, 0.897, 210, 0),
    ("T_Ship_WoodTarred",    0.217, 0.354, 0.587, 0.897, 145, 0),
    ("T_Ship_IronRusty",     0.413, 0.551, 0.587, 0.897, 165, 255),
    ("T_Ship_Rope",          0.610, 0.748, 0.587, 0.897, 235, 0),
    ("T_Ship_Canvas",        0.807, 0.945, 0.587, 0.897, 240, 0),
]


def normal_from_height(harr, strength):
    gx = (np.roll(harr, -1, axis=1) - np.roll(harr, 1, axis=1)) / 255.0
    gy = (np.roll(harr, -1, axis=0) - np.roll(harr, 1, axis=0)) / 255.0
    nx, ny, nz = -gx * strength, gy * strength, np.ones_like(gx)
    norm = np.sqrt(nx * nx + ny * ny + nz * nz)
    return np.dstack([(nx / norm * 0.5 + 0.5) * 255,
                      (ny / norm * 0.5 + 0.5) * 255,
                      (nz / norm * 0.5 + 0.5) * 255]).astype(np.uint8)


def save_pbr(name, bc_img, rough, metal, strength=2.4, metal_mask=None):
    """bc_img: PIL RGB. metal: int constant or None (use metal_mask array 0/255)."""
    bc_img.save(OUT / f"{name}_BC.png")
    arr = np.asarray(bc_img).astype(np.float32)
    lum = arr @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
    h = np.clip(128 + (lum - 128) * 1.45, 0, 255)
    if metal_mask is not None:
        h = np.where(metal_mask > 0, np.maximum(h, 200), h)
    h_img = Image.fromarray(h.astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7))
    h_img.save(OUT / f"{name}_H.png")
    Image.fromarray(normal_from_height(np.asarray(h_img).astype(np.float32), strength)).save(OUT / f"{name}_N.png")
    ao = np.clip(150 + np.asarray(h_img).astype(np.float32) * 0.4, 0, 255).astype(np.uint8)
    g = np.full(ao.shape, rough, dtype=np.uint8)
    if metal_mask is not None:
        b = metal_mask.astype(np.uint8)
        g = np.where(metal_mask > 0, 145, g).astype(np.uint8)
    else:
        b = np.full(ao.shape, metal, dtype=np.uint8)
    Image.fromarray(np.dstack([ao, g, b])).save(OUT / f"{name}_ORM.png")
    print(f"saved {name}_BC/_H/_N/_ORM")


def derive_trim():
    img = Image.open(SRC / "trim_sheet_reference.webp").convert("RGB")
    img = img.resize((2048, 2048), Image.LANCZOS)
    img.save(OUT / "T_Galleon_Trim_BC.png")
    arr = np.asarray(img).astype(np.float32)
    lum = arr @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
    sat = arr.max(axis=2) - arr.min(axis=2)
    h = np.clip(128 + (lum - 128) * 1.45, 0, 255)
    orm_r = np.clip(150 + h * 0.4, 0, 255)
    orm_g = np.zeros(h.shape, dtype=np.float32)
    orm_b = np.zeros(h.shape, dtype=np.float32)
    H, W = h.shape
    for name, y0f, y1f, rgh, met in TRIM_STRIPS:
        y0, y1 = int(y0f * H), min(H, int(y1f * H))
        orm_g[y0:y1, :] = rgh
        if met == "iron_mask":
            mask = (lum[y0:y1] < 115) & (sat[y0:y1] < 45)
            orm_b[y0:y1][mask] = 255
            orm_g[y0:y1][mask] = 145
            h[y0:y1][mask] = np.maximum(h[y0:y1][mask], 205)
        else:
            orm_b[y0:y1, :] = met
    h_img = Image.fromarray(h.astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7))
    h_img.save(OUT / "T_Galleon_Trim_H.png")
    Image.fromarray(normal_from_height(np.asarray(h_img).astype(np.float32), 2.4)).save(OUT / "T_Galleon_Trim_N.png")
    orm = np.dstack([orm_r.astype(np.uint8), orm_g.astype(np.uint8), orm_b.astype(np.uint8)])
    Image.fromarray(orm).save(OUT / "T_Galleon_Trim_ORM.png")
    print("saved T_Galleon_Trim_BC/_H/_N/_ORM (strips: " + ", ".join(s[0] for s in TRIM_STRIPS) + ")")


def derive_swatches():
    img = Image.open(SRC / "pbr_palette_reference.webp").convert("RGB")
    W, H = img.size
    for name, x0f, x1f, y0f, y1f, rgh, met in SWATCHES:
        box = (int(x0f * W), int(y0f * H), int(x1f * W), int(y1f * H))
        crop = img.crop(box).resize((1024, 1024), Image.LANCZOS)
        save_pbr(name, crop, rgh, met, strength=3.0 if name == "T_Ship_Rope" else 2.2)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    derive_trim()
    derive_swatches()
