r"""Precompute the seabed / island heightmap for build_deck_test_scene.py.

Run with system Python (needs numpy):
  python Tools/gen_seabed_heightmap.py

Output: Content/Python/Data/seabed_heightmap.f64
  raw little-endian float64, row-major (index = Y * Resolution + X), world-space heights in cm.
  Resolution = 16 components * 1 section * 63 quads + 1 = 1009, one quad = 400 cm -> 4.03 x 4.03 km.

Why a file: Unreal's commandlet Python has no numpy, so the scene builder loads this binary
with the stdlib `array` module and hands it to LandscapeEditorSubsystem.set_heightmap_data().

Layout of the terrain (sea surface is at Z = -570 cm):
  - 12 m deep shelf around the galleon, falling to a ~34 m deep basin towards the map edge,
  - rolling dunes / ridges / rubble relief on the seabed,
  - two reef shoals that rise to ~1 m below the surface (visible shallows / breakers),
  - a rocky island 360 m ahead of the bow (+X) rising ~12 m above the waterline.
"""
import os
import numpy as np

COMPS, SECTIONS, QUADS, QUAD_SIZE = 16, 1, 63, 400.0
RESOLUTION = COMPS * SECTIONS * QUADS + 1
SIDE = COMPS * QUADS * QUAD_SIZE          # 403,200 cm
SEA_Z = -570.0
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   "Content", "Python", "Data", "seabed_heightmap.f64")


def build_heights():
    rng = np.random.default_rng(7)
    xs = np.linspace(-SIDE * 0.5, SIDE * 0.5, RESOLUTION)
    X, Y = np.meshgrid(xs, xs)

    def smooth_noise(cells):
        g = rng.standard_normal((cells + 1, cells + 1))
        t = np.linspace(0.0, float(cells), RESOLUTION)
        i0 = np.minimum(np.floor(t).astype(int), cells - 1)
        f = t - i0
        f = f * f * (3.0 - 2.0 * f)
        rows = g[i0, :] * (1.0 - f)[:, None] + g[i0 + 1, :] * f[:, None]
        return rows[:, i0] * (1.0 - f)[None, :] + rows[:, i0 + 1] * f[None, :]

    def smoothstep(a, b, v):
        t = np.clip((v - a) / (b - a), 0.0, 1.0)
        return t * t * (3.0 - 2.0 * t)

    def bump(cx, cy, radius, power):
        d = np.sqrt((X - cx) ** 2 + (Y - cy) ** 2)
        t = np.clip(1.0 - d / radius, 0.0, 1.0)
        s = t * t * (3.0 - 2.0 * t)
        return s ** power

    # Rolling seabed relief: broad dunes + medium ridges + fine rubble (about -1..+1).
    relief = 0.62 * smooth_noise(5) + 0.27 * smooth_noise(13) + 0.11 * smooth_noise(37)

    # Shallow shelf around the ship (seabed ~12 m down), dropping to a deep basin (~34 m).
    r_ship = np.sqrt(X * X + Y * Y)
    shelf = 1.0 - smoothstep(70000.0, 300000.0, r_ship)
    depth = -3400.0 + 2200.0 * shelf
    h = depth + 300.0 * relief * (0.35 + 0.65 * shelf)

    # Rocky island ahead of the bow (+X): beach ring, cliff slopes, summit well above the sea.
    island = bump(36000.0, 0.0, 11000.0, 1.5)
    h = np.maximum(h, depth + 1900.0 * island + 220.0 * relief * island)

    # Two reef shoals that come close to the surface (shallows / breakers in the open sea).
    h = np.maximum(h, -3600.0 + 2920.0 * bump(-24000.0, -19000.0, 9000.0, 1.25))
    h = np.maximum(h, -3600.0 + 2850.0 * bump(-12000.0, 26000.0, 7500.0, 1.25))
    h = np.clip(h, -3500.0, 1500.0)
    return h.astype('<f8')


def main():
    h = build_heights()
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    h.tofile(OUT)
    total = h.size
    land = float((h > SEA_Z).sum()) / total * 100.0
    shallow = float(((h > SEA_Z - 400.0) & (h <= SEA_Z)).sum()) / total * 100.0
    shelf = float((h > -1600.0).sum()) / total * 100.0
    print(f"wrote {OUT}")
    print(f"  {RESOLUTION}x{RESOLUTION} = {total} verts, {os.path.getsize(OUT) / 1e6:.1f} MB")
    print(f"  Z range {h.min():.0f} .. {h.max():.0f} cm (sea {SEA_Z:.0f})")
    print(f"  land {land:.2f}%  shallow 0-4m {shallow:.2f}%  above -16m {shelf:.2f}%")
    # Island summit and reef peaks for the log / docs.
    iy, ix = np.unravel_index(int(np.argmax(h)), h.shape)
    print(f"  summit at ({-SIDE / 2 + ix * QUAD_SIZE:.0f}, {-SIDE / 2 + iy * QUAD_SIZE:.0f}) Z={h.max():.0f}")
    # Height right under the ship and at SwimTest drop (0, 1500).
    c = RESOLUTION // 2
    print(f"  seabed under ship (0,0): Z={h[c, c]:.0f}; at (0,1500): Z={h[c + int(1500 / QUAD_SIZE), c]:.0f}")


if __name__ == "__main__":
    main()
