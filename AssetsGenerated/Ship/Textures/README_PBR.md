# Galleon PBR set (trim sheet + palette)

Sources copied from `D:\Testing` into `Source/` (originals untouched):
- `trim_sheet_reference.webp` — albedo trim atlas 1024² (user/Gemini generated)
- `pbr_palette_reference.webp` — 5 material spheres + swatches 1344×756
- `galleon_concept_reference.webp` — ship concept sheet (side/cutaway/top + 18-pdr cannon)

Derived maps (`Tools/derive_pbr_from_trim.py`, deterministic): H from BC luminance
(contrast-stretched, iron hardware lifted), N via Sobel from H (Unreal/OpenGL Y+),
ORM = R:AO-from-H, G:Roughness, B:Metallic. This is a luminance-derived approximation,
not a Substance bake — replace BC with a cleaner atlas later and re-run the script.

## Trim atlas `T_Galleon_Trim_*` (2048², strips top→bottom)

| # | Strip | Roughness G | Metallic B |
|---|-------|-------------|------------|
| 0 | weathered grey-brown planks, nails | 208 (0.82) | 0 |
| 1 | lighter worn planks | 202 (0.79) | 0 |
| 2 | dark wood + iron hardware (straps/hinges/rings) | 172 wood / 145 on iron pixels | 255 on iron mask |
| 3 | rope strands + knots | 232 (0.91) | 0 |
| 4 | carved moulding / balusters | 185 (0.73) | 0 |
| 5 | damaged burnt planks | 218 (0.86) | 0 |
| 6 | near-black tarred planks + iron straps + mould | 212 (0.83) | 255 on straps (in mask rows) |

UV note: strips are horizontal — map beams/planks/carriage parts so the long axis
samples along U. V coordinate selects the strip.

## Palette swatches `T_Ship_*` (1024² each, cropped from swatch row, cubes excluded)

| Texture | Roughness | Metallic |
|---------|-----------|----------|
| WoodWeathered (vertical nailed planks) | 210 | 0 |
| WoodTarred (dark glossy tarred wood) | 145 | 0 |
| IronRusty | 165 | 255 |
| Rope | 235 | 0 |
| Canvas (sailcloth) | 240 | 0 |

Swatch columns measured on the reference: px [27,257] [291,522] [555,787] [820,1051]
[1084,1316], top y=444, bottom y=678. Tiny preview-cube corners may remain in the
bottom-right ~5% of BCs.

## Unreal import settings

- `_BC`: sRGB ON, compression Default (DXT1/BC1 or BC7), mipmaps ON.
- `_N`, `_ORM`, `_H`: sRGB OFF, compression BC5/BC7 (Normal/ORM) — never sRGB.
- Trim atlas: Texture Group World, LOD bias 0 for hero ship.

## Master material plan `M_Ship_Master` (to build in editor Python once UE project compiles)

1. Base: TextureSample `T_Galleon_Trim_BC` (param: TrimStripV scales V per instance)
   or swatch BCs for hull/deck tiles; WorldAlignedTexture for deck planks (2×2 m tile).
2. ORM unpack: Roughness = G, Metallic = B, AO = R (multiply).
3. Vertex paint layers (mesh vertex colors):
   - R = wet/salt at waterline: albedo ×0.55, roughness → 0.15–0.25
   - G = powder soot near gunports: albedo darkened toward black, roughness +0.1
   - B = mould in hold/below waterline: albedo shifted green-brown
4. Normal from `_N`, parallax/displacement from `_H` only on hero modules.

## Modules status (vs. the 8-piece list)

- `SM_Cannon_18pdr` — **done**: `../Modules/SM_Cannon_18pdr.{fbx,glb,blend}`,
  separate barrel (BarrelPivot at trunnions), 4 truck wheels (own pivots), wedge, eye rings.
- Hull/deck/gunport/damaged/mast/beam pieces — currently the v2 blockout objects
  (`Deck_*`, `Hull_*`, `PortPlate_*` + `CannonPort_*` boolean markers in the .blend,
  torn sails, broken masts, deck furniture in hold). Port holes are plates+markers,
  not boolean-cut yet; damaged state is geometry debris + trim strip 5/6.
