// "Salt & Oak" galleon v2 ("Святой Мартин"): bigger 3-deck hull with real walkable passages.
// Built in Baku (Blender 5.3 daemon). Axes: X stern(-) -> bow(+), Y port(-) -> starboard(+), Z up. Metres.
// L=58, BEAM=14.6. Flat decks: hold 0.35, gun 3.05, weather 5.70, quarter/forecastle 8.20, poop 10.65.
// Stairs (<=30 cm rise, 30 cm tread, 1.5-1.8 m wide) connect weather<->gun<->hold (main companionway),
// weather<->quarterdeck, weather<->forecastle, quarterdeck<->poop.
// Run: ba.cmd --session galleon script Tools/baku_galleon_v2.js --root AssetsGenerated/Ship/Baku_v2
// Outputs: Galleon_V2.blend, galleon_v2.glb, preview_sheet.png (+ preview_*.png extra views) in OUT_DIR.

const OUT_DIR = "D:/gamm/AssetsGenerated/Ship/Baku_v2";
ba.session.reset();

// ---------- materials ----------
function makeMat(name, rgb, rough = 0.85, metal = 0.0, emission = null) {
  const m = D.materials.new(name);
  m.use_nodes = true;
  const bsdf = m.node_tree.nodes.get("Principled BSDF");
  bsdf.inputs.get("Base Color").default_value = [rgb[0], rgb[1], rgb[2], 1];
  bsdf.inputs.get("Roughness").default_value = rough;
  bsdf.inputs.get("Metallic").default_value = metal;
  if (emission) {
    bsdf.inputs.get("Emission Color").default_value = [emission[0], emission[1], emission[2], 1];
    bsdf.inputs.get("Emission Strength").default_value = 2.0;
  }
  return m;
}
const MAT = {
  hull: makeMat("HullTarredOak", [0.115, 0.075, 0.045], 0.72, 0),
  deck: makeMat("DeckOak", [0.30, 0.22, 0.13], 0.85, 0),
  woodDark: makeMat("WoodDark", [0.16, 0.11, 0.06], 0.85, 0),
  woodLight: makeMat("WoodLight", [0.38, 0.28, 0.16], 0.85, 0),
  iron: makeMat("IronDark", [0.045, 0.045, 0.05], 0.5, 0.85),
  bronze: makeMat("BronzeBarrel", [0.16, 0.11, 0.05], 0.45, 0.9),
  canvas: makeMat("SailCanvas", [0.55, 0.48, 0.36], 0.95, 0),
  rope: makeMat("Rope", [0.30, 0.24, 0.15], 0.95, 0),
  brick: makeMat("Brick", [0.32, 0.14, 0.09], 0.9, 0),
  stone: makeMat("BallastStone", [0.16, 0.16, 0.15], 0.95, 0),
  straw: makeMat("Straw", [0.45, 0.36, 0.18], 1.0, 0),
  glass: makeMat("GlassWarm", [0.35, 0.25, 0.10], 0.3, 0.1, [1.0, 0.62, 0.2]),
  black: makeMat("DamageBlack", [0.015, 0.012, 0.01], 1.0, 0),
  lamp: makeMat("LanternGlow", [0.8, 0.5, 0.15], 0.4, 0, [1.0, 0.6, 0.2]),
  red: makeMat("PortLidRed", [0.30, 0.07, 0.05], 0.85, 0),
};
const RAD = Math.PI / 180;

// ---------- primitives ----------
function finish(o, name, mat) {
  o.name = name;
  if (mat) o.data.materials.append(mat);
  return o;
}
function box(name, loc, dims, mat, rotDeg = [0, 0, 0]) {
  bpy.ops.mesh.primitive_cube_add({ size: 1, location: loc, rotation: rotDeg.map((d) => d * RAD) });
  const o = C.active_object; o.scale = dims; return finish(o, name, mat);
}
function cyl(name, loc, r, depth, mat, rotDeg = [0, 0, 0], verts = 14) {
  bpy.ops.mesh.primitive_cylinder_add({ vertices: verts, radius: r, depth, location: loc, rotation: rotDeg.map((d) => d * RAD) });
  return finish(C.active_object, name, mat);
}
function cone(name, loc, r1, r2, depth, mat, rotDeg = [0, 0, 0], verts = 14) {
  bpy.ops.mesh.primitive_cone_add({ vertices: verts, radius1: r1, radius2: r2, depth, location: loc, rotation: rotDeg.map((d) => d * RAD) });
  return finish(C.active_object, name, mat);
}
function sph(name, loc, r, mat, scaleArr = null) {
  bpy.ops.mesh.primitive_uv_sphere_add({ segments: 14, ring_count: 10, radius: r, location: loc });
  const o = finish(C.active_object, name, mat);
  if (scaleArr) o.scale = scaleArr;
  return o;
}
function torus(name, loc, maj, minr, mat, rotDeg = [0, 0, 0]) {
  bpy.ops.mesh.primitive_torus_add({ major_radius: maj, minor_radius: minr, major_segments: 20, minor_segments: 8, location: loc, rotation: rotDeg.map((d) => d * RAD) });
  return finish(C.active_object, name, mat);
}
function beam(name, p1, p2, r, mat, verts = 8) {
  const dx = p2[0] - p1[0], dy = p2[1] - p1[1], dz = p2[2] - p1[2];
  const len = Math.sqrt(dx * dx + dy * dy + dz * dz);
  const o = cyl(name, [(p1[0] + p2[0]) / 2, (p1[1] + p2[1]) / 2, (p1[2] + p2[2]) / 2], r, len, mat, [0, 0, 0], verts);
  o.rotation_euler = Vector([dx, dy, dz]).to_track_quat('Z', 'Y').to_euler();
  return o;
}
function bulkMesh(name, positions, faces, mat, smooth = true, uvPerVertex = null) {
  const m = D.meshes.new(name);
  const o = D.objects.new(name, m);
  C.collection.objects.link(o);
  const flat = [];
  positions.forEach((p) => flat.push(p[0], p[1], p[2]));
  const fv = [];
  faces.forEach((f) => f.forEach((i) => fv.push(i)));
  const upload = { object: name, positions: new Float32Array(flat), face_vertices: new Int32Array(fv), face_sizes: new Int32Array(faces.map((f) => f.length)) };
  if (uvPerVertex) {
    const uvs = [];
    faces.forEach((f) => f.forEach((i) => uvs.push(uvPerVertex[i][0], uvPerVertex[i][1])));
    upload.uvs = new Float32Array(uvs);
  }
  bulk.mesh_upload(upload);
  if (mat) m.materials.append(mat);
  try { if (smooth) o.data.shade_smooth(); } catch (e) {}
  return o;
}
function meshBuf() {
  const pos = [], uv = [], fc = [];
  return {
    quad(a, b, c, d, uvFn) {
      const i = pos.length;
      [a, b, c, d].forEach((p) => { pos.push(p); uv.push(uvFn ? uvFn(p) : [p[0] / 3, p[1] / 3]); });
      fc.push([i, i + 1, i + 2, i + 3]);
    },
    pos, uv, fc,
  };
}

// ---------- hull form ----------
const L = 58, HALF = 29, BEAM = 14.6;
const HOLD_Z = 0.35, GUN_Z = 3.05, WEATHER_Z = 5.70, QUARTER_Z = 8.20, POOP_Z = 10.65, FCSLE_Z = 8.20;
const MAIN_X = -1.2, FORE_X = 16.0, MIZZEN_X = -17.0;
function clamp(v, a, b) { return Math.max(a, Math.min(b, v)); }
function sstep(u) { u = clamp(u, 0, 1); return u * u * (3 - 2 * u); }
function halfW(t) {
  t = clamp(t, -1, 1);
  if (t >= 0) return Math.max(0.3, (BEAM / 2) * Math.cos(Math.pow(t, 1.35) * Math.PI / 2) * (1 - 0.32 * Math.pow(t, 2.2)));
  const a = Math.abs(t);
  return Math.max(1.55, (BEAM / 2) * Math.cos(Math.pow(a, 1.2) * Math.PI / 2 * 0.60) * (1 - 0.16 * Math.pow(a, 1.8)));
}
function keelZ(t) { return -2.3 + 2.6 * Math.pow(Math.abs(t), 3); }
// Hull top edge (rail) height: low waist, shear up to quarterdeck at the break, flat along the
// quarterdeck bulwark, step up to the poop bulwark at the poop break, higher forecastle bulwark.
function railZ(t) {
  t = clamp(t, -1, 1);
  if (t >= 0) {
    if (t < 0.14) return 6.75;
    if (t < 0.52) return 6.75 + 2.45 * sstep((t - 0.14) / 0.38);
    return 9.20 + 0.85 * ((t - 0.52) / 0.48);
  }
  const a = -t;
  if (a < 0.12) return 6.75;
  if (a < 0.42) return 6.75 + 2.40 * sstep((a - 0.12) / 0.30);
  if (a < 0.46) return 9.15 + 0.10 * ((a - 0.42) / 0.04);
  if (a < 0.70) return 9.25;
  if (a < 0.77) return 9.25 + 2.50 * sstep((a - 0.70) / 0.07);
  return 11.75 + 0.15 * ((a - 0.77) / 0.23);
}
function widthFrac(f) { return 0.46 + 0.58 * Math.pow(clamp(f, 0, 1), 0.7); }
function fracAt(t, z) {
  const zb = keelZ(t), zt = railZ(t);
  return clamp((z - zb) / Math.max(0.001, zt - zb), 0, 1);
}
function halfWAt(t, z) { return halfW(t) * widthFrac(fracAt(t, z)); }
function halfWX(x, z) { return halfWAt(clamp(x / HALF, -1, 1), z); }
function rakeX(t, f) {
  const bow = 1.6 * Math.max(0, (t - 0.72) / 0.28);
  const stern = -1.2 * Math.max(0, (-t - 0.78) / 0.22);
  return t * HALF + (bow + stern) * f * f;
}
function ringPoints(t) {
  const pts = [];
  const levelsDown = [1, 0.85, 0.7, 0.55, 0.4, 0.25, 0.12, 0];
  for (const f of levelsDown) {
    const z = keelZ(t) + (railZ(t) - keelZ(t)) * f;
    pts.push([rakeX(t, f), -halfW(t) * widthFrac(f), z]);
  }
  for (const f of [0.12, 0.25, 0.4, 0.55, 0.7, 0.85, 1]) {
    const z = keelZ(t) + (railZ(t) - keelZ(t)) * f;
    pts.push([rakeX(t, f), halfW(t) * widthFrac(f), z]);
  }
  return pts;
}
// x of the transom/hull surface at height z for station t (used to seat windows / hull hole).
function hullSideX(t, z) { return rakeX(t, fracAt(t, z)); }
function hullSideY(t, z) { return halfWAt(t, z); }

// ---------- deck slab with rectangular cutouts ----------
function deckSlab(name, x0, x1, z, thick, holes, mat, opt) {
  opt = opt || {};
  const margin = opt.margin === undefined ? 0.045 : opt.margin;
  const stepX = opt.step || 0.9;
  const W = (x) => halfWX(x, z) + margin;
  const keySet = {};
  keySet[x0] = 1; keySet[x1] = 1;
  for (let x = x0; x < x1; x += stepX) keySet[+x.toFixed(4)] = 1;
  holes.forEach((h) => { keySet[clamp(h.x0, x0, x1)] = 1; keySet[clamp(h.x1, x0, x1)] = 1; });
  const xs = Object.keys(keySet).map(Number).filter((v) => v >= x0 - 1e-4 && v <= x1 + 1e-4).sort((a, b) => a - b);
  const buf = meshBuf();
  const zt = z, zb = z - thick;
  for (let i = 0; i < xs.length - 1; i++) {
    const xa = xs[i], xb = xs[i + 1];
    if (xb - xa < 0.02) continue;
    const xm = (xa + xb) / 2;
    const Wa = W(xa), Wb = W(xb), Wm = W(xm);
    const hs = holes
      .filter((h) => h.x0 < xm && h.x1 > xm)
      .map((h) => ({ y0: Math.max(h.y0, -Wm), y1: Math.min(h.y1, Wm) }))
      .filter((h) => h.y1 > h.y0 + 0.01)
      .sort((a, b) => a.y0 - b.y0);
    const merged = [];
    hs.forEach((h) => {
      if (merged.length && h.y0 <= merged[merged.length - 1].y1 + 0.001) merged[merged.length - 1].y1 = Math.max(merged[merged.length - 1].y1, h.y1);
      else merged.push({ y0: h.y0, y1: h.y1 });
    });
    const bands = [];
    if (!merged.length) bands.push({ lo: -1, hi: 1, loHull: true, hiHull: true });
    else {
      let cur = -1;
      merged.forEach((h) => { bands.push({ lo: cur, hi: h.y0, loHull: cur === -1 }); cur = h.y1; });
      bands.push({ lo: cur, hi: 1, hiHull: false });
    }
    bands.forEach((b) => {
      const ya0a = b.loHull ? -Wa : b.lo, ya0b = b.hiHull ? Wa : b.hi;
      const ya1a = b.loHull ? -Wb : b.lo, ya1b = b.hiHull ? Wb : b.hi;
      if (ya0b - ya0a < 0.005 || ya1b - ya1a < 0.005) return;
      const S_a = [xa, ya0b, zt], P_a = [xa, ya0a, zt], P_b = [xb, ya1a, zt], S_b = [xb, ya1b, zt];
      buf.quad(S_a, P_a, P_b, S_b);
      buf.quad([S_a[0], S_a[1], zb], [S_b[0], S_b[1], zb], [P_b[0], P_b[1], zb], [P_a[0], P_a[1], zb]);
    });
  }
  holes.forEach((h) => {
    const hx0 = Math.max(h.x0, x0), hx1 = Math.min(h.x1, x1);
    if (hx1 <= hx0) return;
    const y0 = h.y0, y1 = h.y1;
    buf.quad([hx0, y0, zt], [hx1, y0, zt], [hx1, y0, zb], [hx0, y0, zb]);
    buf.quad([hx1, y1, zt], [hx0, y1, zt], [hx0, y1, zb], [hx1, y1, zb]);
    buf.quad([hx0, y0, zt], [hx0, y0, zb], [hx0, y1, zb], [hx0, y1, zt]);
    buf.quad([hx1, y0, zt], [hx1, y1, zt], [hx1, y1, zb], [hx1, y0, zb]);
  });
  return bulkMesh(name, buf.pos, buf.fc, mat, false, buf.uv);
}

// ---------- deck cutouts (stairwells + galley chimney) ----------
const HOLES_GUN = [{ x0: 1.25, x1: 3.70, y0: -0.99, y1: 0.99 }];
const HOLES_WEATHER = [{ x0: 4.85, x1: 7.30, y0: -0.99, y1: 0.99 }];
const HOLES_FORE = [{ x0: 18.15, x1: 18.85, y0: -0.05, y1: 0.65 }];

// ---------- hull loft ----------
{
  const NS = 56;
  const positions = [], faces = [], uvs = [];
  const ringsIdx = [];
  for (let i = 0; i <= NS; i++) {
    const t = -1 + 2 * (i / NS);
    const ring = ringPoints(t);
    const base = positions.length;
    ring.forEach((p, j) => { positions.push(p); uvs.push([(i / NS) * 12, (j / (ring.length - 1)) * 3.5]); });
    ringsIdx.push(base);
    if (i > 0) {
      const prev = ringsIdx[i - 1];
      for (let k = 0; k < ring.length - 1; k++) faces.push([prev + k, base + k, base + k + 1, prev + k + 1]);
    }
  }
  for (const end of [0, NS]) {
    const base = ringsIdx[end];
    const ring = ringPoints(-1 + 2 * (end / NS));
    let cx = 0, cy = 0, cz = 0;
    ring.forEach((p) => { cx += p[0]; cy += p[1]; cz += p[2]; });
    const cen = positions.length;
    positions.push([cx / ring.length, cy / ring.length, cz / ring.length]);
    uvs.push([0, 1.5]);
    for (let k = 0; k < ring.length - 1; k++) faces.push([cen, base + k + 1, base + k]);
  }
  const hull = bulkMesh("Hull", positions, faces, MAT.hull, true, uvs);
  try {
    const mod = hull.modifiers.new("Solidify", "SOLIDIFY");
    mod.thickness = 0.3; mod.offset = 0.0;
    bpy.ops.object.modifier_apply({}, { active_object: hull, selected_objects: [hull] });
  } catch (e) {}
}

// ---------- flat decks with cutouts ----------
deckSlab("Deck_Hold", -28.6, 28.6, HOLD_Z, 0.14, [], MAT.woodDark);
deckSlab("Deck_Gun", -28.6, 28.6, GUN_Z, 0.14, HOLES_GUN, MAT.deck);
deckSlab("Deck_Weather", -28.6, 28.6, WEATHER_Z, 0.14, HOLES_WEATHER, MAT.deck);
deckSlab("Deck_Quarter", -28.6, -13.3, QUARTER_Z, 0.14, [], MAT.deck);
deckSlab("Deck_Poop", -28.6, -22.0, POOP_Z, 0.14, [], MAT.deck);
deckSlab("Deck_Forecastle", 14.6, 28.6, FCSLE_Z, 0.14, HOLES_FORE, MAT.deck);

// ---------- deck beams (hang below each deck; skip stairwells so headroom stays clear) ----------
function deckBeams(tag, z, xFrom, xTo, spacing, holes, skipMargin) {
  const h = 0.28, w = 0.24, th = 0.14;
  let i = 0, x = xFrom;
  while (x <= xTo + 1e-6) {
    const blocked = (holes || []).some((hl) => x > hl.x0 - skipMargin && x < hl.x1 + skipMargin);
    if (!blocked) {
      const hw = halfWX(x, z - 0.2) * 0.97;
      if (hw > 0.5) {
        box(`Beam_${tag}_${i}`, [x, 0, z - th - h / 2], [w, hw * 2, h], MAT.woodDark);
        i++;
      }
    }
    x += spacing;
  }
}
deckBeams("Gun", GUN_Z, -27.6, 27.6, 2.45, HOLES_GUN, 0.4);
deckBeams("Weather", WEATHER_Z, -27.6, 27.6, 2.45, HOLES_WEATHER, 0.35);
deckBeams("Quarter", QUARTER_Z, -27.9, -13.7, 2.45, [], 0);
deckBeams("Poop", POOP_Z, -28.0, -22.25, 2.45, [], 0);
deckBeams("Fore", FCSLE_Z, 15.0, 28.0, 2.4, HOLES_FORE, 0.5);

// ---------- cap rails and wale strakes along the hull ----------
for (const side of [-1, 1]) {
  const sname = side < 0 ? "Port" : "Starboard";
  let prevRail = null, prevWale1 = null, prevWale2 = null;
  for (let i = 0; i <= 28; i++) {
    const t = -1 + 2 * (i / 28);
    const zr = railZ(t);
    const pr = [rakeX(t, 1), side * (halfW(t) * 1.04 + 0.02), zr + 0.06];
    const zw1 = GUN_Z + 1.35;
    const pw1 = [rakeX(t, fracAt(t, zw1)), side * (halfWAt(t, zw1) + 0.05), zw1];
    const zw2 = WEATHER_Z + 0.45;
    const pw2 = [rakeX(t, fracAt(t, zw2)), side * (halfWAt(t, zw2) + 0.05), zw2];
    if (prevRail) beam(`CapRail_${sname}_${i}`, prevRail, pr, 0.085, MAT.woodDark, 8);
    if (prevWale1) beam(`WaleMain_${sname}_${i}`, prevWale1, pw1, 0.10, MAT.woodDark, 8);
    if (prevWale2) beam(`WaleUpper_${sname}_${i}`, prevWale2, pw2, 0.09, MAT.woodDark, 8);
    prevRail = pr; prevWale1 = pw1; prevWale2 = pw2;
  }
}

// ---------- transverse partition walls with door openings (follows hull flare, watertight) ----------
function wallAcross(name, x, z0, z1, holes, mat, thick) {
  thick = thick || 0.14;
  holes = holes || [];
  const t = clamp(x / HALF, -1, 1);
  const Wmax = halfWAt(t, z1) + 0.06;
  const zSet = {}, ySet = {};
  const nz = Math.max(1, Math.ceil((z1 - z0) / 0.7));
  const ny = Math.max(1, Math.ceil((2 * Wmax) / 1.1));
  for (let i = 0; i <= nz; i++) zSet[+(z0 + (z1 - z0) * i / nz).toFixed(4)] = 1;
  for (let i = 0; i <= ny; i++) ySet[+(-Wmax + 2 * Wmax * i / ny).toFixed(4)] = 1;
  holes.forEach((h) => {
    zSet[clamp(h.z0, z0, z1)] = 1; zSet[clamp(h.z1, z0, z1)] = 1;
    ySet[clamp(h.y0, -Wmax, Wmax)] = 1; ySet[clamp(h.y1, -Wmax, Wmax)] = 1;
  });
  const zs = Object.keys(zSet).map(Number).sort((a, b) => a - b);
  const ys = Object.keys(ySet).map(Number).sort((a, b) => a - b);
  const buf = meshBuf();
  let cells = 0;
  for (let zi = 0; zi < zs.length - 1; zi++) {
    const za = zs[zi], zb = zs[zi + 1];
    if (zb - za < 0.005) continue;
    const zm = (za + zb) / 2;
    const Wh = halfWAt(t, zm) + 0.06;
    for (let yi = 0; yi < ys.length - 1; yi++) {
      const ya = ys[yi], yb = ys[yi + 1];
      if (yb - ya < 0.005) continue;
      const ym = (ya + yb) / 2;
      if (Math.abs(ym) > Wh) continue;
      if (holes.some((h) => ym > h.y0 && ym < h.y1 && zm > h.z0 && zm < h.z1)) continue;
      const y0 = Math.max(ya, -Wh), y1 = Math.min(yb, Wh);
      if (y1 - y0 < 0.01) continue;
      const xa = x - thick / 2, xb = x + thick / 2;
      buf.quad([xb, y0, za], [xb, y1, za], [xb, y1, zb], [xb, y0, zb]);
      buf.quad([xa, y0, za], [xa, y0, zb], [xa, y1, zb], [xa, y1, za]);
      buf.quad([xb, y1, za], [xa, y1, za], [xa, y1, zb], [xb, y1, zb]);
      buf.quad([xa, y0, za], [xb, y0, za], [xb, y0, zb], [xa, y0, zb]);
      buf.quad([xa, y1, zb], [xa, y0, zb], [xb, y0, zb], [xb, y1, zb]);
      buf.quad([xa, y0, za], [xa, y1, za], [xb, y1, za], [xb, y0, za]);
      cells++;
    }
  }
  return bulkMesh(name, buf.pos, buf.fc, mat, false, buf.uv);
}

// ---------- stairs (solid steps, <=30 cm rise, 30 cm tread) ----------
function stairFlight(name, xLow, xHigh, zLow, zHigh, yC, width, baseZ, opt) {
  opt = opt || {};
  const mat = opt.mat || MAT.woodDark;
  const dz = zHigh - zLow;
  const N = Math.ceil(dz / 0.30 - 1e-6);
  const rise = dz / N, nt = N - 1, run = nt * 0.30;
  const dir = xHigh > xLow ? 1 : -1;
  for (let k = 1; k <= nt; k++) {
    let xa, xb;
    if (dir > 0) { xa = xHigh - k * 0.30; xb = xHigh - (k - 1) * 0.30; }
    else { xa = xHigh + (k - 1) * 0.30; xb = xHigh + k * 0.30; }
    const zt = zHigh - k * rise;
    box(`${name}_Step${k}`, [(xa + xb) / 2, yC, (baseZ + zt) / 2], [0.30, width, zt - baseZ], mat);
  }
  if (opt.topRiser) {
    const zt1 = zHigh - rise;
    box(`${name}_TopRiser`, [xHigh - dir * 0.035, yC, (zHigh + zt1) / 2], [0.07, width, (zHigh - zt1) + 0.02], mat);
  }
  return { N, rise, run, start: xHigh - dir * run };
}

// ---------- railing (posts + two tube rails) ----------
function railing(name, pts, baseZ, h, mat) {
  mat = mat || MAT.woodDark; h = h || 1.0;
  let pi = 0;
  for (let i = 0; i < pts.length; i++) {
    box(`${name}_Post${pi++}`, [pts[i][0], pts[i][1], baseZ + h / 2], [0.09, 0.09, h], mat);
  }
  for (let i = 0; i < pts.length - 1; i++) {
    const a = pts[i], b = pts[i + 1];
    const dx = b[0] - a[0], dy = b[1] - a[1];
    const len = Math.sqrt(dx * dx + dy * dy);
    const n = Math.max(1, Math.floor(len / 1.35));
    for (let k = 1; k < n; k++) {
      const f = k / n;
      box(`${name}_Post${pi++}`, [a[0] + dx * f, a[1] + dy * f, baseZ + h / 2], [0.09, 0.09, h], mat);
    }
    beam(`${name}_RailTop${i}`, [a[0], a[1], baseZ + h], [b[0], b[1], baseZ + h], 0.045, mat, 8);
    beam(`${name}_RailMid${i}`, [a[0], a[1], baseZ + h * 0.55], [b[0], b[1], baseZ + h * 0.55], 0.035, mat, 8);
  }
}

// ---------- break bulkheads: quarterdeck front, poop front, forecastle front ----------
{
  const doorW = 1.10, doorH = 1.92;
  // Stair arrivals: the twin stairs to the quarterdeck/poop/forecastle land at y = +-3.0 (poop: +-2.95)
  // and pass through the bulkhead plane just below the upper deck top, so each bulkhead needs a slot
  // above the top tread (z from upper deck - 0.62 to the underside of the upper deck slab).
  const stairSlots = (yc, hw, zTop) => [
    { y0: -(yc + hw), y1: -(yc - hw), z0: zTop - 0.62, z1: zTop - 0.14 },
    { y0: yc - hw, y1: yc + hw, z0: zTop - 0.62, z1: zTop - 0.14 },
  ];
  wallAcross("Bulkhead_QuarterFront", -13.3, WEATHER_Z, QUARTER_Z - 0.14,
    [{ y0: -doorW / 2, y1: doorW / 2, z0: WEATHER_Z, z1: WEATHER_Z + doorH }, ...stairSlots(3.0, 0.8, QUARTER_Z)], MAT.woodDark, 0.16);
  wallAcross("Bulkhead_PoopFront", -22.0, QUARTER_Z, POOP_Z - 0.14,
    [{ y0: -doorW / 2, y1: doorW / 2, z0: QUARTER_Z, z1: QUARTER_Z + doorH }, ...stairSlots(2.95, 0.75, POOP_Z)], MAT.woodDark, 0.16);
  // Galley door is shifted to port (y = -1.15) so it opens clear of the foremast on the centreline.
  const foreDoorY = -1.15;
  wallAcross("Bulkhead_ForecastleFront", 14.6, WEATHER_Z, FCSLE_Z - 0.14,
    [{ y0: foreDoorY - doorW / 2, y1: foreDoorY + doorW / 2, z0: WEATHER_Z, z1: WEATHER_Z + doorH }, ...stairSlots(3.0, 0.8, FCSLE_Z)], MAT.woodDark, 0.16);
  function doorSet(tag, xWall, zFloor, swingDir, yC) {
    yC = yC || 0;
    // leaf swung almost flat against the room wall (86 deg): the 1.10 m doorway stays ~0.97 m clear
    const swingDeg = 86;
    const ang = swingDeg * RAD * swingDir;
    const hingeY = yC + 0.52;
    const cx = xWall + Math.sin(ang) * 0.475;
    const cy = hingeY - Math.cos(ang) * 0.475;
    box(`Door_${tag}_Leaf`, [cx, cy, zFloor + 0.95], [0.06, 0.95, 1.88], MAT.hull, [0, 0, swingDeg * swingDir]);
    box(`Door_${tag}_JambL`, [xWall, yC - 0.585, zFloor + 0.98], [0.22, 0.07, 1.96], MAT.woodDark);
    box(`Door_${tag}_JambR`, [xWall, yC + 0.585, zFloor + 0.98], [0.22, 0.07, 1.96], MAT.woodDark);
    box(`Door_${tag}_Lintel`, [xWall, yC, zFloor + 1.90], [0.22, 1.24, 0.09], MAT.woodDark);
    box(`Door_${tag}_Threshold`, [xWall, yC, zFloor + 0.025], [0.36, 1.14, 0.05], MAT.woodDark);
    box(`Door_${tag}_Hinge1`, [xWall + swingDir * 0.06, yC + 0.55, zFloor + 1.68], [0.06, 0.12, 0.09], MAT.iron);
    box(`Door_${tag}_Hinge2`, [xWall + swingDir * 0.06, yC + 0.55, zFloor + 0.34], [0.06, 0.12, 0.09], MAT.iron);
  }
  doorSet("GreatCabin", -13.3, WEATHER_Z, -1);
  doorSet("PoopCabin", -22.0, QUARTER_Z, -1);
  doorSet("FoCastle", 14.6, WEATHER_Z, 1, foreDoorY);
}

// ---------- main companionway: weather <-> gun (upper flight) and gun <-> hold (lower flight) ----------
const STAIR_W = 1.98;
{
  // upper flight: top edge on the weather deck at x=7.30 -> landing on gun deck at x=4.90
  const up = stairFlight("Stair_Upper", 4.90, 7.30, GUN_Z, WEATHER_Z, 0, STAIR_W, GUN_Z, { topRiser: true });
  // lower flight: top edge at the landing (gun deck) x=3.70 -> hold deck at x=1.30
  const lo = stairFlight("Stair_Lower", 1.30, 3.70, HOLD_Z, GUN_Z, 0, STAIR_W, HOLD_Z, { topRiser: true });
  // upper shaft enclosure (hides the space under the upper flight, blocks sideways falls)
  for (const s of [-1, 1]) {
    box(`ShaftWall_Upper_${s < 0 ? "P" : "S"}`, [6.105, s * 1.05, (GUN_Z + WEATHER_Z) / 2], [2.51, 0.12, WEATHER_Z - GUN_Z], MAT.woodDark);
  }
  box("ShaftWall_Upper_Fwd", [7.36, 0, (GUN_Z + 5.56) / 2], [0.12, 2.22, 5.56 - GUN_Z], MAT.woodDark);
  // lower shaft enclosure: side walls rise 1.02 above the gun deck as a guard parapet
  const loTop = GUN_Z + 1.02;
  for (const s of [-1, 1]) {
    box(`ShaftWall_Lower_${s < 0 ? "P" : "S"}`, [2.475, s * 1.05, (HOLD_Z + loTop) / 2], [2.45, 0.12, loTop - HOLD_Z], MAT.woodDark);
    box(`ShaftCap_Lower_${s < 0 ? "P" : "S"}`, [2.475, s * 1.05, loTop + 0.035], [2.49, 0.18, 0.07], MAT.woodLight);
  }
  // guard across the aft edge of the gun deck hole
  box("Guard_Lower_Post", [1.23, 0, GUN_Z + 0.51], [0.09, 0.09, 1.02], MAT.woodDark);
  beam("Guard_Lower_Top", [1.23, -1.05, loTop], [1.23, 1.05, loTop], 0.045, MAT.woodDark, 8);
  beam("Guard_Lower_Mid", [1.23, -1.05, GUN_Z + 0.56], [1.23, 1.05, GUN_Z + 0.56], 0.035, MAT.woodDark, 8);
  // weather deck hatch coaming around the stairwell (open at the forward side x=7.42)
  const cz = WEATHER_Z + 0.09;
  box("Coaming_Main_P", [6.10, -1.10, cz], [2.64, 0.14, 0.18], MAT.woodDark);
  box("Coaming_Main_S", [6.10, 1.10, cz], [2.64, 0.14, 0.18], MAT.woodDark);
  box("Coaming_Main_Aft", [4.78, 0, cz], [0.14, 2.34, 0.18], MAT.woodDark);
  railing("Rail_Main_P", [[4.80, -1.10], [6.10, -1.10], [7.42, -1.10]], WEATHER_Z, 1.04);
  railing("Rail_Main_S", [[4.80, 1.10], [6.10, 1.10], [7.42, 1.10]], WEATHER_Z, 1.04);
  railing("Rail_Main_Aft", [[4.78, -1.10], [4.78, 1.10]], WEATHER_Z, 1.04);
}

// ---------- stairs weather <-> quarterdeck (port + starboard flanking the cabin door) ----------
stairFlight("Stair_Quarter_P", -10.9, -13.3, WEATHER_Z, QUARTER_Z, -3.0, 1.6, WEATHER_Z);
stairFlight("Stair_Quarter_S", -10.9, -13.3, WEATHER_Z, QUARTER_Z, 3.0, 1.6, WEATHER_Z);
// ---------- stairs weather <-> forecastle (port + starboard flanking the forecastle door) ----------
stairFlight("Stair_Fore_P", 12.2, 14.6, WEATHER_Z, FCSLE_Z, -3.0, 1.6, WEATHER_Z);
stairFlight("Stair_Fore_S", 12.2, 14.6, WEATHER_Z, FCSLE_Z, 3.0, 1.6, WEATHER_Z);
// ---------- stairs quarterdeck <-> poop (port + starboard flanking the poop cabin door) ----------
stairFlight("Stair_Poop_P", -19.6, -22.0, QUARTER_Z, POOP_Z, -2.95, 1.5, QUARTER_Z);
stairFlight("Stair_Poop_S", -19.6, -22.0, QUARTER_Z, POOP_Z, 2.95, 1.5, QUARTER_Z);

// ---------- guard rails along raised-deck breaks (leave the stair arrivals open) ----------
railing("Rail_QuarterFront_A", [[-13.38, -6.15], [-13.38, -3.86]], QUARTER_Z, 1.02);
railing("Rail_QuarterFront_B", [[-13.38, -2.14], [-13.38, 2.14]], QUARTER_Z, 1.02);
railing("Rail_QuarterFront_C", [[-13.38, 3.86], [-13.38, 6.15]], QUARTER_Z, 1.02);
railing("Rail_ForeFront_A", [[14.66, -5.35], [14.66, -3.86]], FCSLE_Z, 1.02);
railing("Rail_ForeFront_B", [[14.66, -2.14], [14.66, 2.14]], FCSLE_Z, 1.02);
railing("Rail_ForeFront_C", [[14.66, 3.86], [14.66, 5.35]], FCSLE_Z, 1.02);
railing("Rail_PoopFront_A", [[-22.06, -5.0], [-22.06, -3.76]], POOP_Z, 1.02);
railing("Rail_PoopFront_B", [[-22.06, -2.14], [-22.06, 2.14]], POOP_Z, 1.02);
railing("Rail_PoopFront_C", [[-22.06, 3.76], [-22.06, 5.0]], POOP_Z, 1.02);

// ---------- weather deck furniture (main deck, z=5.70) ----------
function miniBoat(name, cx, cy, cz, len) {
  const positions = [], faces = [], uvs = [];
  const NS = 8;
  for (let i = 0; i <= NS; i++) {
    const t = -1 + 2 * (i / NS);
    const x = cx + t * len / 2;
    const hw = (len * 0.16) * Math.max(0.15, Math.cos(t * Math.PI / 2));
    const ring = [
      [x, cy - hw, cz + 0.62], [x, cy - hw * 0.92, cz + 0.3], [x, cy - hw * 0.4, cz + 0.05],
      [x, cy, cz], [x, cy + hw * 0.4, cz + 0.05], [x, cy + hw * 0.92, cz + 0.3], [x, cy + hw, cz + 0.62],
    ];
    const base = positions.length;
    ring.forEach((p) => { positions.push(p); uvs.push([(p[0] - cx) / 2, (p[1] - cy) / 2]); });
    if (i > 0) {
      const prev = base - ring.length;
      for (let k = 0; k < ring.length - 1; k++) faces.push([prev + k, base + k, base + k + 1, prev + k + 1]);
    }
  }
  return bulkMesh(name, positions, faces, MAT.woodDark, true, uvs);
}
{
  // capstan forward of the mainmast
  const cx = -3.8;
  cone("Capstan_Drum", [cx, 0, WEATHER_Z + 0.58], 0.46, 0.30, 1.16, MAT.woodDark, [0, 0, 0], 14);
  cyl("Capstan_Top", [cx, 0, WEATHER_Z + 1.24], 0.40, 0.14, MAT.woodDark, [0, 0, 0], 14);
  for (let i = 0; i < 4; i++) cyl(`Capstan_Bar${i}`, [cx, 0, WEATHER_Z + 1.1], 0.035, 2.3, MAT.woodLight, [90, 0, i * 45], 8);
  // lifeboat on blocks to port, abreast of the mainmast
  for (const bx of [-8.1, -4.3]) for (const by of [-5.32, -3.88])
    box("BoatBlock", [bx, by, WEATHER_Z + 0.25], [0.35, 0.35, 0.5], MAT.woodDark);
  miniBoat("Lifeboat", -6.2, -4.6, WEATHER_Z + 0.55, 5.6);
  cyl("Lifeboat_Oar1", [-6.6, -4.8, WEATHER_Z + 1.05], 0.035, 3.4, MAT.woodLight, [0, 82, 12], 8);
  cyl("Lifeboat_Oar2", [-5.6, -4.4, WEATHER_Z + 1.02], 0.035, 3.4, MAT.woodLight, [0, 98, -8], 8);
  // bitts between wheel and lifeboat
  for (const sgn of [-1, 1]) box("Bitt_Post", [-9.3, sgn * 0.85, WEATHER_Z + 0.52], [0.22, 0.22, 1.04], MAT.woodDark);
  box("Bitt_Bar", [-9.3, 0, WEATHER_Z + 0.94], [0.18, 2.1, 0.16], MAT.woodDark);
  // coiled ropes on deck
  torus("RopeCoil_0", [0.6, 3.3, WEATHER_Z + 0.07], 0.36, 0.07, MAT.rope, [0, 0, 0]);
  torus("RopeCoil_1", [-0.8, 3.9, WEATHER_Z + 0.07], 0.30, 0.065, MAT.rope, [0, 0, 0]);
  torus("RopeCoil_2", [8.6, -2.8, WEATHER_Z + 0.07], 0.34, 0.065, MAT.rope, [0, 0, 0]);
  torus("RopeCoil_3", [8.6, -2.8, WEATHER_Z + 0.18], 0.30, 0.06, MAT.rope, [0, 0, 0]);
  // ship wheel just forward of the quarterdeck break, on the centreline
  const wx = -11.6, wz = WEATHER_Z;
  box("Wheel_Pedestal", [wx, 0, wz + 0.55], [0.5, 0.7, 1.1], MAT.woodDark);
  box("Wheel_PedestalCap", [wx, 0, wz + 1.12], [0.6, 0.8, 0.08], MAT.woodDark);
  cyl("Wheel_Hub", [wx - 0.02, 0, wz + 1.50], 0.14, 0.36, MAT.woodDark, [0, 90, 0], 12);
  torus("ShipWheel", [wx, 0, wz + 1.50], 0.62, 0.07, MAT.woodDark, [0, 90, 0]);
  for (let i = 0; i < 4; i++) cyl(`WheelSpoke_${i}`, [wx, 0, wz + 1.50], 0.035, 1.9, MAT.woodDark, [i * 45, 0, 0], 8);
}

// ---------- captain's great cabin (under the quarterdeck, floor = weather deck 5.70) ----------
{
  const z = WEATHER_Z;
  // stern gallery: 5 windows across the transom
  for (let i = 0; i < 5; i++) {
    const wy = -1.72 + i * 0.86;
    box(`SternWindow_${i}`, [-29.42, wy, 7.02], [0.12, 0.56, 0.95], MAT.glass);
    cyl(`SternWindowArch_${i}`, [-29.44, wy, 7.495], 0.28, 0.12, MAT.glass, [0, 90, 0], 12);
    box(`SternWindowMullionV_${i}`, [-29.50, wy, 7.02], [0.06, 0.07, 0.95], MAT.iron);
    box(`SternWindowMullionH_${i}`, [-29.50, wy, 7.02], [0.06, 0.56, 0.07], MAT.iron);
  }
  box("SternWindowSill", [-29.38, 0, 6.52], [0.26, 4.9, 0.10], MAT.woodDark);
  for (const wy of [-2.25, 2.25]) {
    cyl("SternLantern", [-29.70, wy, 8.45], 0.17, 0.4, MAT.lamp, [0, 0, 0], 8);
    cone("SternLanternCap", [-29.70, wy, 8.78], 0.24, 0.10, 0.28, MAT.iron);
  }
  // captain's table with chart, compass and two stools
  box("Cabin_Table", [-18.6, 0, z + 0.80], [2.6, 1.4, 0.09], MAT.woodLight);
  for (const lx of [-19.75, -17.45]) for (const ly of [-0.55, 0.55])
    box("Cabin_TableLeg", [lx, ly, z + 0.39], [0.10, 0.10, 0.78], MAT.woodDark);
  box("Cabin_Chart", [-18.6, 0, z + 0.855], [1.7, 1.0, 0.02], MAT.canvas);
  cyl("Cabin_Compass", [-17.95, 0.42, z + 0.90], 0.09, 0.07, MAT.bronze, [0, 0, 0], 12);
  box("Cabin_Logbook", [-19.35, -0.35, z + 0.875], [0.34, 0.26, 0.04], MAT.woodDark, [0, 0, 14]);
  for (const sy of [-0.95, 0.95]) {
    box("Cabin_Stool", [-17.3, sy, z + 0.24], [0.44, 0.44, 0.48], MAT.woodDark);
    box("Cabin_StoolSeat", [-17.3, sy, z + 0.50], [0.48, 0.48, 0.05], MAT.woodLight);
  }
  // sideboard against the front bulkhead, port side of the door
  box("Cabin_Sideboard", [-13.72, -2.3, z + 0.45], [0.55, 1.9, 0.9], MAT.woodDark);
  box("Cabin_SideboardTop", [-13.72, -2.3, z + 0.92], [0.62, 2.0, 0.05], MAT.woodLight);
  cyl("Cabin_Candle", [-13.72, -2.9, z + 1.02], 0.035, 0.15, MAT.lamp, [0, 0, 0], 8);
  // bunks along the hull sides
  for (const s of [-1, 1]) {
    const sname = s < 0 ? "P" : "S";
    box(`Cabin_Bunk_${sname}`, [-21.0, s * 3.45, z + 0.42], [2.3, 1.05, 0.48], MAT.woodDark);
    box(`Cabin_BunkMattress_${sname}`, [-21.0, s * 3.45, z + 0.72], [2.2, 0.95, 0.12], MAT.straw);
    box(`Cabin_BunkPillow_${sname}`, [-21.95, s * 3.45, z + 0.80], [0.45, 0.7, 0.12], MAT.canvas);
  }
  // chart desk in the port quarter, chests by the forward corners
  box("Cabin_ChartDesk", [-26.2, -1.9, z + 0.42], [1.5, 0.8, 0.84], MAT.woodDark);
  box("Cabin_ChartDeskTop", [-26.2, -1.9, z + 0.865], [1.6, 0.9, 0.05], MAT.woodLight);
  box("Cabin_Chart2", [-26.25, -1.9, z + 0.90], [1.05, 0.55, 0.02], MAT.canvas, [0, 0, -8]);
  for (const s of [-1, 1]) {
    const sname = s < 0 ? "P" : "S";
    box(`Cabin_Chest_${sname}`, [-15.4, s * 4.15, z + 0.33], [1.2, 0.7, 0.66], MAT.woodDark);
    box(`Cabin_ChestBandA_${sname}`, [-15.4, s * 4.15, z + 0.35], [1.24, 0.10, 0.68], MAT.iron);
    box(`Cabin_ChestBandB_${sname}`, [-15.4, s * 4.15, z + 0.35], [0.10, 0.74, 0.68], MAT.iron);
  }
}

// ---------- poop cabin (chart / master's cabin under the poop, floor 8.20) ----------
{
  const z = QUARTER_Z;
  for (let i = 0; i < 3; i++) {
    const wy = -1.15 + i * 1.15;
    box(`PoopWindow_${i}`, [-29.72, wy, 9.42], [0.14, 0.80, 0.85], MAT.glass);
    cyl(`PoopWindowArch_${i}`, [-29.76, wy, 9.845], 0.40, 0.14, MAT.glass, [0, 90, 0], 12);
    box(`PoopWindowMullionV_${i}`, [-29.82, wy, 9.42], [0.06, 0.07, 0.85], MAT.iron);
    box(`PoopWindowMullionH_${i}`, [-29.82, wy, 9.42], [0.06, 0.80, 0.07], MAT.iron);
  }
  box("PoopWindowSill", [-29.66, 0, 8.98], [0.26, 3.6, 0.10], MAT.woodDark);
  box("PoopCabin_Bunk", [-26.7, -2.0, z + 0.42], [2.2, 0.95, 0.48], MAT.woodDark);
  box("PoopCabin_BunkMattress", [-26.7, -2.0, z + 0.72], [2.1, 0.86, 0.12], MAT.straw);
  box("PoopCabin_BunkPillow", [-27.55, -2.0, z + 0.80], [0.42, 0.62, 0.12], MAT.canvas);
  box("PoopCabin_Table", [-25.0, 1.9, z + 0.81], [1.2, 0.8, 0.08], MAT.woodLight);
  for (const lx of [-25.5, -24.5]) for (const ly of [1.6, 2.2])
    box("PoopCabin_TableLeg", [lx, ly, z + 0.39], [0.09, 0.09, 0.78], MAT.woodDark);
  box("PoopCabin_Chart", [-25.0, 1.9, z + 0.86], [0.9, 0.55, 0.02], MAT.canvas, [0, 0, 10]);
  box("PoopCabin_Stool", [-24.5, 0.95, z + 0.24], [0.42, 0.42, 0.48], MAT.woodDark);
  box("PoopCabin_Chest", [-23.3, -2.3, z + 0.31], [1.1, 0.65, 0.62], MAT.woodDark);
  box("PoopCabin_ChestBand", [-23.3, -2.3, z + 0.33], [1.14, 0.10, 0.64], MAT.iron);
  for (const [hx, hy, hz, nm] of [[-18.6, -1.3, WEATHER_Z + 1.98, "Cabin"], [-25.2, 0.2, QUARTER_Z + 1.98, "PoopCabin"]]) {
    cyl(`HangingLantern_${nm}`, [hx, hy, hz], 0.11, 0.24, MAT.lamp, [0, 0, 0], 8);
    cone(`HangingLanternCap_${nm}`, [hx, hy, hz + 0.17], 0.16, 0.05, 0.14, MAT.iron);
    cyl(`HangingLanternChain_${nm}`, [hx, hy, hz + 0.30], 0.015, 0.16, MAT.iron, [0, 0, 0], 6);
  }
}

// ---------- forecastle "tween space: ship's galley + crew chests (floor 5.70, ceiling 8.06) ----------
{
  const z = WEATHER_Z;
  // galley hearth on an iron plate, chimney rises through the forecastle deck hole
  box("Galley_IronPlate", [18.5, 0.3, z + 0.04], [2.4, 2.1, 0.08], MAT.iron);
  box("Galley_BrickHearth", [18.5, 0.3, z + 0.60], [1.8, 1.6, 1.0], MAT.brick);
  box("Galley_FireGlow", [17.62, 0.3, z + 0.55], [0.10, 0.9, 0.30], MAT.lamp);
  box("Galley_HearthArchL", [17.64, -0.20, z + 0.62], [0.14, 0.14, 0.70], MAT.iron);
  box("Galley_HearthArchR", [17.64, 0.80, z + 0.62], [0.14, 0.14, 0.70], MAT.iron);
  box("Galley_Chimney", [18.5, 0.3, z + 2.32], [0.62, 0.62, 2.64], MAT.brick);
  box("Galley_ChimneyCap", [18.5, 0.3, z + 3.72], [0.86, 0.86, 0.16], MAT.iron);
  cyl("Galley_CranePost", [19.05, 0.3, z + 0.92], 0.045, 1.84, MAT.iron, [0, 0, 0], 8);
  cyl("Galley_CraneArm", [18.45, 0.3, z + 1.84], 0.045, 1.24, MAT.iron, [0, 90, 0], 8);
  cyl("Galley_CauldronChain", [18.05, 0.3, z + 1.58], 0.022, 0.56, MAT.iron, [0, 0, 0], 6);
  sph("Galley_Cauldron", [18.05, 0.3, z + 1.14], 0.38, MAT.iron, [1, 1, 0.78]);
  // Firewood stack on the starboard side of the galley (Blender +Y = world -Y), clear of the door lane (world y ~+131).
  for (let i = 0; i < 5; i++)
    cyl(`Galley_Log${i}`, [20.25 + (i % 2) * 0.34, 1.15 + Math.floor(i / 2) * 0.22, z + 0.10 + Math.floor(i / 3) * 0.18], 0.08, 0.85, MAT.woodDark, [0, 90, i * 9 - 8], 8);
  // galley cutting table (starboard amidships)
  box("Galley_CuttingTable", [16.6, 3.3, z + 0.85], [1.5, 0.85, 0.09], MAT.woodLight);
  for (const [lx, ly] of [[-0.65, -0.33], [-0.65, 0.33], [0.65, -0.33], [0.65, 0.33]])
    box("Galley_TableLeg", [16.6 + lx, 3.3 + ly, z + 0.42], [0.09, 0.09, 0.80], MAT.woodDark);
  // crew sea chests lining the port side
  for (const [cx, cy, tag] of [[17.8, -3.3, "A"], [19.6, -3.05, "B"], [21.0, -2.35, "C"]]) {
    box(`FoCastle_Chest_${tag}`, [cx, cy, z + 0.29], [1.1, 0.62, 0.58], MAT.woodDark);
    box(`FoCastle_ChestBand_${tag}`, [cx, cy, z + 0.31], [1.14, 0.08, 0.60], MAT.iron);
  }
  // barrels and hammocks
  cyl("FoCastle_Barrel_A", [22.3, 1.85, z + 0.46], 0.34, 0.92, MAT.woodDark, [0, 0, 0], 14);
  torus("FoCastle_BarrelBand_A1", [22.3, 1.85, z + 0.24], 0.35, 0.03, MAT.iron);
  torus("FoCastle_BarrelBand_A2", [22.3, 1.85, z + 0.68], 0.35, 0.03, MAT.iron);
  cyl("FoCastle_Barrel_B", [20.8, 2.3, z + 0.46], 0.34, 0.92, MAT.woodDark, [0, 0, 0], 14);
  torus("FoCastle_BarrelBand_B1", [20.8, 2.3, z + 0.24], 0.35, 0.03, MAT.iron);
  torus("FoCastle_BarrelBand_B2", [20.8, 2.3, z + 0.68], 0.35, 0.03, MAT.iron);
  for (const s of [-1, 1]) {
    sph(`FoCastle_Hammock_${s < 0 ? "P" : "S"}`, [23.2, s * 0.75, z + 1.15], 0.42, MAT.canvas, [1.9, 0.55, 0.62]);
    beam(`FoCastle_HammockStrap_${s < 0 ? "P" : "S"}`, [23.2, s * 0.75, z + 1.42], [23.2, s * 0.75, z + 2.36], 0.02, MAT.rope, 6);
  }
  cyl("HangingLantern_FoCastle", [20.8, 0.1, z + 1.98], 0.11, 0.24, MAT.lamp, [0, 0, 0], 8);
  cone("HangingLanternCap_FoCastle", [20.8, 0.1, z + 2.15], 0.16, 0.05, 0.14, MAT.iron);
  cyl("HangingLanternChain_FoCastle", [20.8, 0.1, z + 2.28], 0.015, 0.14, MAT.iron, [0, 0, 0], 6);
}

// ---------- gun deck (z=3.05): 16 cannons, aft officer cabins, bow hammocks ----------
function makeCannon(idx, side, x) {
  const s = side < 0 ? "Port" : "Starboard";
  const t = x / HALF;
  const portZ = GUN_Z + 1.0;
  const surfY = halfWAt(t, portZ);
  const dir = Math.sign(side);
  const by = dir * (surfY - 1.55);
  const gz = GUN_Z + 0.04;
  const tag = `Cannon_${s}${idx}`;
  cone(`${tag}_Barrel`, [x, by + dir * 0.1, gz + 0.95], 0.13, 0.17, 2.9, MAT.bronze, [dir > 0 ? 90 : -90, 0, 0], 16);
  cyl(`${tag}_MuzzleRing`, [x, dir * (surfY + 0.22), gz + 0.95], 0.17, 0.16, MAT.bronze, [90, 0, 0], 16);
  sph(`${tag}_Cascabel`, [x, by - dir * 1.5, gz + 0.95], 0.10, MAT.bronze);
  cyl(`${tag}_Trunnion`, [x, by, gz + 0.95], 0.09, 1.0, MAT.iron, [0, 90, 0], 12);
  for (const sx of [-1, 1]) box(`${tag}_Cheek${sx < 0 ? "L" : "R"}`, [x + sx * 0.34, by, gz + 0.62], [0.13, 1.9, 0.6], MAT.woodDark);
  box(`${tag}_TransomF`, [x, by + dir * 0.55, gz + 0.60], [0.55, 0.16, 0.42], MAT.woodDark);
  box(`${tag}_TransomR`, [x, by - dir * 0.80, gz + 0.60], [0.55, 0.16, 0.42], MAT.woodDark);
  let wi = 0;
  for (const wx of [-0.56, 0.56]) for (const wy of [by + dir * 0.55, by - dir * 0.8])
    cyl(`${tag}_Wheel${wi++}`, [x + wx, wy, gz + 0.32], 0.32, 0.10, MAT.woodDark, [0, 90, 0], 18);
  box(`${tag}_PortLid`, [x, dir * (surfY + 0.22), portZ + 0.62], [1.05, 0.09, 1.0], MAT.red, [-dir * 62, 0, 0]);
  const boltY = dir * (halfWAt(t, gz + 1.45) - 0.12);
  torus(`${tag}_EyeBolt`, [x, boltY, gz + 1.45], 0.09, 0.03, MAT.iron, [90, 0, 0]);
  beam(`${tag}_TackleL`, [x - 0.35, by - dir * 0.6, gz + 0.75], [x, boltY, gz + 1.45], 0.028, MAT.rope, 6);
  beam(`${tag}_TackleR`, [x + 0.35, by - dir * 0.6, gz + 0.75], [x, boltY, gz + 1.45], 0.028, MAT.rope, 6);
}
{
  const xs = [-17.0, -12.49, -7.97, -3.46, 1.06, 5.57, 10.09, 14.6];
  xs.forEach((x, i) => { makeCannon(i + 1, -1, x); makeCannon(i + 1, 1, x); });
  // aft officer cabins: partitions with a central walkway, bunks + chests
  for (const s of [-1, 1]) {
    const sname = s < 0 ? "P" : "S";
    box(`GunCabin_Partition_${sname}`, [-21.2, s * 2.55, GUN_Z + 1.0], [0.12, 3.2, 2.0], MAT.woodDark);
    box(`GunCabin_Bunk_${sname}`, [-25.3, s * 2.15, GUN_Z + 0.42], [2.2, 0.95, 0.48], MAT.woodDark);
    box(`GunCabin_BunkMattress_${sname}`, [-25.3, s * 2.15, GUN_Z + 0.72], [2.1, 0.86, 0.12], MAT.straw);
    box(`GunCabin_Chest_${sname}`, [-23.3, s * 2.6, GUN_Z + 0.30], [1.05, 0.62, 0.6], MAT.woodDark);
    box(`GunCabin_ChestBand_${sname}`, [-23.3, s * 2.6, GUN_Z + 0.32], [1.09, 0.08, 0.62], MAT.iron);
  }
  // hammocks slung in the bow section (x 17.5..23, below the weather deck beams)
  for (const [hx, hy, tag] of [[18.9, -1.05, "0"], [18.9, 1.05, "1"], [21.3, -0.9, "2"], [21.3, 0.9, "3"]]) {
    sph(`Hammock_GunDeck_${tag}`, [hx, hy, GUN_Z + 1.48], 0.42, MAT.canvas, [1.9, 0.52, 0.60]);
    beam(`Hammock_GunDeck_StrapA_${tag}`, [hx - 0.55, hy, GUN_Z + 1.72], [hx - 0.55, hy, 5.27], 0.02, MAT.rope, 6);
    beam(`Hammock_GunDeck_StrapB_${tag}`, [hx + 0.55, hy, GUN_Z + 1.72], [hx + 0.55, hy, 5.27], 0.02, MAT.rope, 6);
  }
  cyl("HangingLantern_GunDeck", [-3.35, 0, GUN_Z + 1.95], 0.11, 0.24, MAT.lamp, [0, 0, 0], 8);
  cone("HangingLanternCap_GunDeck", [-3.35, 0, GUN_Z + 2.12], 0.16, 0.05, 0.14, MAT.iron);
  cyl("HangingLanternChain_GunDeck", [-3.35, 0, GUN_Z + 2.25], 0.015, 0.14, MAT.iron, [0, 0, 0], 6);
}

// ---------- hold (z=0.35): ribs, cargo, slave pen, ballast ----------
function makeBarrel(tag, x, y, z, mat = MAT.woodDark) {
  cyl(`${tag}_Body`, [x, y, z + 0.46], 0.34, 0.92, mat, [0, 0, 0], 14);
  torus(`${tag}_Band1`, [x, y, z + 0.22], 0.35, 0.03, MAT.iron);
  torus(`${tag}_Band2`, [x, y, z + 0.70], 0.35, 0.03, MAT.iron);
}
{
  // hull ribs inside the hold up to the gun deck beams
  const ribXs = [-25.5, -22.7, -19.9, -17.1, -14.3, -11.5, -8.7, -5.9, -3.1, -0.3, 4.6, 7.4, 10.2, 13.0, 15.8, 18.6, 21.4];
  ribXs.forEach((rx, i) => {
    const t = rx / HALF;
    const pts = ringPoints(t).map((p) => [p[0], p[1] * 0.95, p[2] + 0.05]);
    for (let k = 0; k < pts.length - 1; k++) {
      if (pts[k][2] > GUN_Z + 0.15) continue;
      beam(`HoldRib_${i}_${k}`, pts[k], pts[k + 1], 0.10, MAT.woodDark, 8);
    }
  });
  // mast steps
  box("MastStep_Main", [MAIN_X, 0, HOLD_Z + 0.20], [1.25, 1.25, 0.40], MAT.woodDark);
  box("MastStep_Fore", [FORE_X, 0, HOLD_Z + 0.20], [1.25, 1.25, 0.40], MAT.woodDark);
  // dunnage + barrels, crates, bales in the forward hold
  for (const lx of [6.5, 9.2, 11.9]) {
    cyl(`Lager_${lx}`, [lx, -1.7, HOLD_Z + 0.11], 0.11, 3.0, MAT.woodDark, [90, 0, 0], 10);
    cyl(`Lager_${lx}b`, [lx, 1.7, HOLD_Z + 0.11], 0.11, 3.0, MAT.woodDark, [90, 0, 0], 10);
  }
  let bi = 0;
  for (const bx of [6.5, 7.4, 9.2, 11.9]) for (const by of [-1.7, 1.7]) makeBarrel(`HoldBarrel_${bi++}`, bx, by, HOLD_Z + 0.22);
  for (let i = 0; i < 6; i++) {
    const cx = 13.0 + (i % 3) * 1.45, cy = i < 3 ? -2.0 : 2.0, cz = HOLD_Z + 0.50;
    box(`HoldCrate_${i}`, [cx, cy, cz], [1.15, 1.15, 0.95], MAT.woodLight);
    box(`HoldCrate_${i}_Batten`, [cx, cy, cz + 0.50], [1.2, 0.16, 0.06], MAT.woodDark);
  }
  const bales = [[18.6, -1.55], [18.6, 1.55], [20.0, -1.2], [20.0, 1.2]];
  bales.forEach(([bx, by], i) => {
    box(`HoldBale_${i}`, [bx, by, HOLD_Z + 0.30], [1.3, 0.9, 0.6], MAT.canvas);
    box(`HoldBale_${i}_Strap`, [bx, by, HOLD_Z + 0.32], [0.12, 0.94, 0.64], MAT.rope);
  });
  // ballast stones below the hold deck along the keel
  for (let i = 0; i < 26; i++) {
    const bx = -15 + i * 1.15, by = (i % 2 === 0 ? -0.55 : 0.55);
    sph(`Ballast_${i}`, [bx, by, HOLD_Z - 0.25], 0.27, MAT.stone, [1.2, 1, 0.6]);
  }
  // slave pen: timber post partition across the aft hold at x=-8.8 with a barred gate ajar
  const px = -8.8;
  const penHalf = halfWX(px, HOLD_Z + 0.95) * 0.94;
  let postI = 0;
  for (let i = 0; i < 33; i++) {
    const y = -penHalf + (2 * penHalf) * (i / 32);
    if (Math.abs(y) < 0.70) continue;
    box(`SlavePen_Post_${postI++}`, [px, y, HOLD_Z + 1.0], [0.13, 0.12, 2.0], MAT.woodDark);
  }
  // Rails stop at the gate gap (|y| < 0.70): split into two segments so the opened gate is a real passage.
  const railGap = 0.70, railSeg = penHalf - railGap, railYc = railGap + railSeg / 2;
  for (const [rs, rn] of [[1, ""], [-1, "_B"]]) {
    box(`SlavePen_RailTop${rn}`, [px, rs * railYc, HOLD_Z + 1.94], [0.18, railSeg, 0.16], MAT.woodDark);
    box(`SlavePen_RailMid${rn}`, [px, rs * railYc, HOLD_Z + 1.02], [0.15, railSeg, 0.14], MAT.woodDark);
    box(`SlavePen_RailBot${rn}`, [px, rs * railYc, HOLD_Z + 0.16], [0.18, railSeg, 0.16], MAT.woodDark);
  }
  // gate leaf swung wide open (82 deg) to lie along the pen side, clear of the walk-through gap
  box("SlavePen_Door", [px + 0.62, 0.56, HOLD_Z + 0.98], [0.07, 1.28, 1.88], MAT.woodDark, [0, 0, 82]);
  box("SlavePen_Bolt", [px + 0.45, 0.56, HOLD_Z + 1.1], [0.08, 0.8, 0.10], MAT.iron, [0, 0, 82]);
  for (const s of [-1, 1]) {
    const tag = s < 0 ? "P" : "S";
    box(`SlavePen_ShelfLow_${tag}`, [-12.5, s * 3.68, HOLD_Z + 0.45], [4.6, 0.90, 0.08], MAT.woodLight);
    box(`SlavePen_ShelfHigh_${tag}`, [-12.5, s * 3.68, HOLD_Z + 1.35], [4.6, 0.90, 0.08], MAT.woodLight);
    box(`SlavePen_ShelfPostA_${tag}`, [-14.6, s * 3.68, HOLD_Z + 0.90], [0.10, 0.90, 1.80], MAT.woodDark);
    box(`SlavePen_ShelfPostB_${tag}`, [-10.4, s * 3.68, HOLD_Z + 0.90], [0.10, 0.90, 1.80], MAT.woodDark);
    box(`SlavePen_Straw_${tag}`, [-12.5, s * 3.66, HOLD_Z + 0.60], [4.4, 0.82, 0.22], MAT.straw);
  }
  // shackle rings lie flat on the deck by the pen shelves, clear of the walk-through gap
  for (let i = 0; i < 4; i++) {
    const sideSign = i % 2 === 0 ? -1 : 1;
    torus(`SlavePen_Ring_${i}`, [-13.8 + i * 1.1, sideSign * 3.05, HOLD_Z + 0.04], 0.12, 0.025, MAT.iron);
  }
  cyl("SlavePen_Bucket1", [-10.2, -2.4, HOLD_Z + 0.25], 0.24, 0.40, MAT.woodDark, [0, 0, 0], 12);
  cyl("SlavePen_Bucket2", [-13.8, 2.2, HOLD_Z + 0.25], 0.24, 0.40, MAT.woodDark, [0, 0, 0], 12);
  // stores inside the pen
  box("HoldCrate_Pen0", [-19.6, -1.25, HOLD_Z + 0.50], [1.1, 1.1, 0.95], MAT.woodLight);
  box("HoldCrate_Pen1", [-19.6, 1.25, HOLD_Z + 0.50], [1.1, 1.1, 0.95], MAT.woodLight);
  makeBarrel("HoldBarrel_Pen0", -21.3, 0.55, HOLD_Z + 0.02);
  makeBarrel("HoldBarrel_Pen1", -21.3, -0.55, HOLD_Z + 0.02);
  cyl("HangingLantern_Hold", [-3.1, 0, HOLD_Z + 1.95], 0.11, 0.24, MAT.lamp, [0, 0, 0], 8);
  cone("HangingLanternCap_Hold", [-3.1, 0, HOLD_Z + 2.12], 0.16, 0.05, 0.14, MAT.iron);
  cyl("HangingLanternChain_Hold", [-3.1, 0, HOLD_Z + 2.25], 0.015, 0.14, MAT.iron, [0, 0, 0], 6);
}

// ---------- masts (broken), yards, torn sails, bowsprit, shrouds/stays ----------
{
  const fore = { x: FORE_X, base: HOLD_Z, h: 15.2, name: "Fore" };
  const main = { x: MAIN_X, base: HOLD_Z, h: 16.2, name: "Main" };
  const miz = { x: MIZZEN_X, base: QUARTER_Z, h: 6.2, name: "Mizzen" };
  for (const m of [fore, main, miz]) {
    cone(`Mast_${m.name}_Broken`, [m.x, 0, m.base + m.h / 2], 0.36, 0.14, m.h, MAT.woodDark, [0, 0, 0], 14);
    const topZ = m.base + m.h;
    const spikes = [[0.3, 0, 26, 0], [-0.25, 0.15, -20, 18], [0.1, -0.3, 10, -26], [-0.15, -0.2, -14, -12]];
    spikes.forEach((s, i) => cone(`MastSplinter_${m.name}_${i}`, [m.x + s[0], s[1], topZ + 0.5], 0.06, 0.012, 1.4, MAT.woodDark, [s[2], s[3], 0], 8));
    m.top = [m.x, 0, topZ];
    // Fore shrouds start higher on the broken foremast: its feet land on the raised forecastle,
    // so a 62% attach would hang the ropes ~1.5 m above that deck and fence off the bow.
    m.attach = [m.x, 0, m.base + m.h * (m.name === "Fore" ? 0.86 : 0.62)];
  }
  beam("Yard_Fore_L", [fore.x - 0.4, -4.4, fore.base + fore.h * 0.70], [fore.x, 0, fore.base + fore.h * 0.78], 0.09, MAT.woodDark, 10);
  beam("Yard_Fore_R", [fore.x, 0, fore.base + fore.h * 0.78], [fore.x + 0.7, 3.1, fore.base + fore.h * 0.85], 0.09, MAT.woodDark, 10);
  beam("Yard_Main_L", [main.x - 0.3, -5.4, main.base + main.h * 0.70], [main.x, 0, main.base + main.h * 0.78], 0.10, MAT.woodDark, 10);
  beam("Yard_Main_R", [main.x, 0, main.base + main.h * 0.78], [main.x + 0.8, 4.0, main.base + main.h * 0.85], 0.10, MAT.woodDark, 10);
  beam("Yard_Mizzen", [miz.x - 0.5, -3.0, miz.base + miz.h * 0.55], [miz.x + 0.6, 2.4, miz.base + miz.h * 0.95], 0.07, MAT.woodDark, 10);
  function tornSail(name, cx, cy, czTop, w, h, yawDeg) {
    const seg = 6, jag = [0, 0.45, -0.3, 0.7, 0.1, -0.5, 0];
    const positions = [], faces = [], uvs = [];
    const yaw = yawDeg * RAD;
    for (let c = 0; c <= seg; c++) {
      const ly = (c / seg - 0.5) * w;
      const x = cx + Math.sin(yaw) * ly;
      const y = cy + Math.cos(yaw) * ly;
      positions.push([x, y, czTop]); uvs.push([(c / seg) * 2, 1]);
      positions.push([x + 0.3 * Math.sin(Math.PI * (c / seg)), y, czTop - h + jag[c]]); uvs.push([(c / seg) * 2, 0]);
    }
    for (let c = 0; c < seg; c++) { const a = c * 2; faces.push([a, a + 2, a + 3, a + 1]); }
    const o = bulkMesh(name, positions, faces, MAT.canvas, false, uvs);
    try {
      const mod = o.modifiers.new("Solidify", "SOLIDIFY");
      mod.thickness = 0.03;
      bpy.ops.object.modifier_apply({}, { active_object: o, selected_objects: [o] });
    } catch (e) {}
    return o;
  }
  // Fore sail hangs high enough to clear the forecastle deck (bottom >= ~4.8 m world = 2.3 m above deck).
  tornSail("Sail_Fore_Torn", fore.x + 0.3, 0, fore.base + fore.h * 0.86, 6.0, 2.4, 15);
  tornSail("Sail_Main_Torn", main.x + 0.3, 0, main.base + main.h * 0.78, 8.4, 4.4, 19);
  tornSail("Sail_Mizzen_Torn", miz.x + 0.25, 0, miz.base + miz.h * 0.92, 4.4, 2.5, 24);
  // bowsprit
  const bsAng = 20 * RAD;
  const bsStart = [24.6, 0, FCSLE_Z + 0.75];
  const bsLen = 15.5;
  const bsTip = [bsStart[0] + Math.cos(bsAng) * bsLen, 0, bsStart[2] + Math.sin(bsAng) * bsLen];
  beam("Bowsprit", bsStart, bsTip, 0.15, MAT.woodDark, 12);
  box("Bowsprit_Step", [24.6, 0, FCSLE_Z + 0.18], [1.2, 0.7, 0.36], MAT.woodDark);
  // stays
  beam("Stay_Bowsprit_Fore", bsTip, fore.top, 0.03, MAT.rope, 6);
  beam("Stay_Fore_Main", fore.top, main.top, 0.03, MAT.rope, 6);
  beam("Stay_Main_Mizzen", main.top, miz.top, 0.03, MAT.rope, 6);
  beam("Stay_Main_Stern", main.top, [-28.0, 0.6, railZ(-0.966) + 0.15], 0.03, MAT.rope, 6);
  // shrouds + ratlines
  for (const m of [fore, main]) {
    // Fore shrouds land forward of the forecastle bulkhead & stair exits (x 16.3 / 18.2); main stays as before.
    const shroudOffsets = m.name === "Fore" ? [2.2, 0.3] : [1.9, -1.9];
    for (const side of [-1, 1]) {
      const rails = [];
      for (const off of shroudOffsets) {
        const ax = m.x + off;
        const ta = clamp(ax / HALF, -1, 1);
        rails.push([ax, side * (halfW(ta) * 1.04 + 0.03), railZ(ta) + 0.06]);
      }
      rails.forEach((rp, ri) => beam(`Shroud_${m.name}_${side > 0 ? "S" : "P"}_${ri}`, m.attach, rp, 0.03, MAT.rope, 6));
      for (let k = 1; k < 10; k++) {
        const f = k / 10;
        const pa = rails[0].map((v, j) => v + (m.attach[j] - v) * f);
        const pb = rails[1].map((v, j) => v + (m.attach[j] - v) * f);
        beam(`Ratline_${m.name}_${side > 0 ? "S" : "P"}_${k}`, pa, pb, 0.018, MAT.rope, 6);
      }
    }
  }
}

// ---------- battle damage layer (Damage_* names) ----------
{
  const t = 0.17;
  const zc = GUN_Z + 1.20;
  const p = [rakeX(t, fracAt(t, zc)), halfWAt(t, zc) + 0.05, zc];
  const slope = (halfWAt(t, zc + 0.45) - halfWAt(t, zc - 0.45)) / 0.9;
  const tilt = -Math.atan(slope) / RAD;
  box("Damage_HullHole", p, [2.0, 0.16, 1.1], MAT.black, [tilt, 0, 0]);
  const spl = [[0.7, 0.5, 10, 35], [-0.8, 0.45, -15, -30], [0.2, 0.75, 55, 10], [-0.4, -0.5, 80, -20], [0.9, -0.35, -45, 25], [-1.0, -0.1, 5, -40]];
  spl.forEach((s, i) => box(`Damage_Splinter_${i}`, [p[0] + s[0], p[1] + 0.22, p[2] + s[1]], [1.25, 0.09, 0.16], MAT.woodDark, [tilt, s[3], s[2]]));
  const scorch = (name, ts, zs, rad) => {
    const zs2 = zs;
    sph(name, [rakeX(ts, fracAt(ts, zs2)), halfWAt(ts, zs2) + 0.04, zs2], rad, MAT.black, [1.5, 0.18, 0.9]);
  };
  scorch("Damage_Scorch1", 0.33, GUN_Z + 1.55, 0.85);
  scorch("Damage_Scorch2", -0.22, GUN_Z + 1.45, 0.70);
  box("Damage_BrokenRailPlank", [rakeX(0.3, 1), halfW(0.3) * 1.04 + 0.04, railZ(0.3) + 0.14], [1.9, 0.10, 0.24], MAT.woodDark, [0, 0, 14]);
  const tLid = 10.09 / HALF;
  box("Damage_CrackedPortLid", [10.09, halfWAt(tLid, GUN_Z + 1.0) + 0.30, GUN_Z + 1.55], [1.05, 0.09, 1.0], MAT.red, [-40, 0, 16]);
}

// ---------- point lights (exported as KHR lights; scene build also adds them if needed) ----------
for (const [lname, loc] of [
  ["LanternLight_Cabin", [-18.6, -1.3, WEATHER_Z + 1.85]],
  ["LanternLight_GunDeck", [0.5, 0, GUN_Z + 1.7]],
  ["LanternLight_Hold", [-3.1, 0, HOLD_Z + 1.7]],
  ["LanternLight_PoopCabin", [-25.2, 0.2, QUARTER_Z + 1.85]],
  ["LanternLight_FoCastle", [20.8, 0.1, WEATHER_Z + 1.85]],
]) {
  bpy.ops.object.light_add({ type: 'POINT', location: loc });
  const lo = C.active_object;
  lo.name = lname;
  lo.data.energy = 60;
  lo.data.color = [1, 0.72, 0.42];
  lo.data.shadow_soft_size = 0.4;
}

// ---------- save, export, previews ----------
await ba.session.save({ path: `${OUT_DIR}/Galleon_V2.blend` });
const glb = await ba.export.glb({ path: `${OUT_DIR}/galleon_v2.glb` });
const sheet = await ba.render.contact_sheet({
  path: `${OUT_DIR}/preview_sheet.png`, preset: "workbench",
  views: [
    { label: "Side", location: [0, -70, 8], target: [0, 0, 4] },
    { label: "Top", location: [0, 0, 76], target: [0, 0, 0] },
    { label: "ThreeQuarter", location: [48, -48, 26], target: [0, 0, 4] },
    { label: "Stern", location: [-56, -26, 16], target: [-10, 0, 6] },
    { label: "GunDeckIn", location: [13, 0, GUN_Z + 1.65], target: [-14, 0, GUN_Z + 0.9] },
    { label: "HoldIn", location: [12.5, 1.2, HOLD_Z + 1.6], target: [-12, 0, HOLD_Z + 0.7] },
    { label: "CabinIn", location: [-13.9, 0, WEATHER_Z + 1.65], target: [-24, 2.2, WEATHER_Z + 1.2] },
  ],
  tile_width: 640, tile_height: 360,
});
const sheet2 = await ba.render.contact_sheet({
  path: `${OUT_DIR}/preview_sheet2.png`, preset: "workbench",
  views: [
    { label: "MainStairs", location: [11.2, -3.2, WEATHER_Z + 1.9], target: [5.8, 0, WEATHER_Z - 0.5] },
    { label: "DownStairs", location: [8.9, 0, WEATHER_Z + 1.7], target: [5.0, 0, GUN_Z + 0.4] },
    { label: "OnLanding", location: [4.4, 0, GUN_Z + 1.6], target: [6.2, 0, 5.2] },
    { label: "WeatherAft", location: [2.0, -3.0, WEATHER_Z + 1.8], target: [-13.3, 0.5, QUARTER_Z - 0.4] },
    { label: "QuarterToPoop", location: [-14.5, -4.6, QUARTER_Z + 1.7], target: [-22.5, 0, 9.8] },
    { label: "PoopDeck", location: [-23.2, 0, POOP_Z + 1.7], target: [-28.6, 0, POOP_Z + 0.5] },
    { label: "ForeStairs", location: [10.6, -3.6, 7.1], target: [15.4, -1.2, 7.7] },
    { label: "GalleyIn", location: [15.2, -1.6, 5.70 + 1.55], target: [18.8, 0.3, 6.25] },
    { label: "PoopCabinIn", location: [-22.5, 0, QUARTER_Z + 1.55], target: [-27.2, 0.6, QUARTER_Z + 0.9] },
  ],
  tile_width: 640, tile_height: 360,
});
return {
  objects: Array.from(D.objects).length,
  glb: { triangles: glb.triangles, vertices: glb.vertices, bounds_yup: glb.bounds_yup },
  sheet: sheet.path || `${OUT_DIR}/preview_sheet.png`,
  sheet2: sheet2.path || `${OUT_DIR}/preview_sheet2.png`,
};
