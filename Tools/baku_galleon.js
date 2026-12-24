// Galleon rebuilt from references (KCD-style grounded realism), built in Baku (Blender 5.3 daemon).
// Axes: X stern(-) -> bow(+), Y port(-) -> starboard(+), Z up. Units metres.
// Length 40 m, beam 10.5 m, deck pitch 2.55 m (clear under beams ~2.2 m), corridors >= 1.5 m.
// Run: ba --session galleon script Tools/baku_galleon.js --root AssetsGenerated/Ship/Baku
// Outputs: Galleon_Baku.blend, galleon_baku.glb, preview_sheet.png (absolute paths below).

const OUT_DIR = "C:/Dev/FPS_Unreal/AssetsGenerated/Ship/Baku";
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

// ---------- hull form ----------
const L = 40, BEAM = 10.5;
const HOLD_Z = 0.6, GUN_Z = 3.15, WEATHER_Z = 5.7, QUARTER_Z = 8.25, POOP_Z = 10.8;
function clamp(v, a, b) { return Math.max(a, Math.min(b, v)); }
function halfW(t) {
  if (t >= 0) return Math.max(0.3, (BEAM / 2) * Math.cos(Math.pow(t, 1.35) * Math.PI / 2) * (1 - 0.32 * Math.pow(t, 2.2)));
  const a = Math.abs(t);
  return Math.max(1.55, (BEAM / 2) * Math.cos(Math.pow(a, 1.2) * Math.PI / 2 * 0.60) * (1 - 0.16 * Math.pow(a, 1.8)));
}
function sheer(t, base) {
  let s = base + 0.85 * t * t;
  if (t > 0.65) s += 1.0 * ((t - 0.65) / 0.35);
  if (t < -0.65) s += 1.4 * ((-t - 0.65) / 0.35);
  return s;
}
function keelZ(t) { return -2.3 + 2.6 * Math.pow(Math.abs(t), 3); }
function railZ(t) { return sheer(t, WEATHER_Z) + 1.05; }
function widthFrac(f) { return 0.30 + 0.82 * Math.pow(f, 0.75); }
function fracAt(t, z) {
  const zb = keelZ(t), zt = railZ(t);
  return clamp((z - zb) / Math.max(0.001, zt - zb), 0, 1);
}
function halfWAt(t, z) { return halfW(t) * widthFrac(fracAt(t, z)); }
function rakeX(t, f) {
  const bow = 1.4 * Math.max(0, (t - 0.72) / 0.28);
  const stern = -1.0 * Math.max(0, (-t - 0.78) / 0.22);
  return t * (L / 2) + (bow + stern) * f * f;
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
function deckOutline(t0, t1, baseZ, widthScale = 0.99, steps = 16) {
  const top = [];
  for (let i = 0; i <= steps; i++) {
    const t = t0 + (t1 - t0) * (i / steps);
    const z = sheer(t, baseZ);
    top.push([rakeX(t, fracAt(t, z)), halfWAt(t, z) * widthScale, z]);
  }
  const outline = [...top];
  for (let i = steps; i >= 0; i--) {
    const t = t0 + (t1 - t0) * (i / steps);
    const z = sheer(t, baseZ);
    outline.push([rakeX(t, fracAt(t, z)), -halfWAt(t, z) * widthScale, z]);
  }
  return outline;
}
function prismMesh(name, outlineTop, thickness, mat) {
  // outlineTop: starboard chain stern->bow, then port chain bow->stern. Strip quads per station pair.
  const n = outlineTop.length;
  const half = n / 2;
  const positions = [];
  const uvs = [];
  outlineTop.forEach((p) => { positions.push(p); uvs.push([p[0] / 3, p[1] / 3]); });
  outlineTop.forEach((p) => { positions.push([p[0], p[1], p[2] - thickness]); uvs.push([p[0] / 3, p[1] / 3]); });
  const faces = [];
  const S = (i) => i;
  const P = (i) => n - 1 - i;
  for (let i = 0; i < half - 1; i++) {
    faces.push([S(i), P(i), P(i + 1), S(i + 1)]);
    faces.push([S(i) + n, S(i + 1) + n, P(i + 1) + n, P(i) + n]);
    faces.push([S(i), S(i + 1), S(i + 1) + n, S(i) + n]);
    faces.push([P(i), P(i) + n, P(i + 1) + n, P(i + 1)]);
  }
  faces.push([S(0), S(0) + n, P(0) + n, P(0)]);
  const l = half - 1;
  faces.push([S(l), P(l), P(l) + n, S(l) + n]);
  return bulkMesh(name, positions, faces, mat, false, uvs);
}

// Hull loft
{
  const NS = 28;
  const positions = [], faces = [], uvs = [];
  const ringsIdx = [];
  for (let i = 0; i <= NS; i++) {
    const t = -1 + 2 * (i / NS);
    const ring = ringPoints(t);
    const base = positions.length;
    ring.forEach((p, j) => { positions.push(p); uvs.push([(i / NS) * 10, (j / (ring.length - 1)) * 3]); });
    ringsIdx.push(base);
    if (i > 0) {
      const prev = ringsIdx[i - 1];
      for (let k = 0; k < ring.length - 1; k++) faces.push([prev + k, base + k, base + k + 1, prev + k + 1]);
    }
  }
  // end caps as fans around ring centroid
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

// Decks + beams
prismMesh("Deck_Hold", deckOutline(-0.97, 0.97, HOLD_Z), 0.12, MAT.woodDark);
prismMesh("Deck_Gun", deckOutline(-0.98, 0.98, GUN_Z), 0.12, MAT.deck);
prismMesh("Deck_Weather", deckOutline(-0.99, 0.99, WEATHER_Z), 0.14, MAT.deck);
prismMesh("Deck_Quarter", deckOutline(-1.0, -0.55, QUARTER_Z, 0.96), 0.12, MAT.deck);
prismMesh("Deck_Poop", deckOutline(-1.0, -0.78, POOP_Z, 0.92), 0.12, MAT.deck);
prismMesh("Deck_Forecastle", deckOutline(0.62, 1.0, QUARTER_Z, 0.96), 0.12, MAT.deck);
for (const [tag, dz] of [["Gun", GUN_Z], ["Weather", WEATHER_Z]]) {
  let bi = 0;
  for (let x = -17.5; x <= 17.5; x += 2.5) {
    const t = clamp(x / (L / 2), -1, 1);
    const w = halfWAt(t, dz) * 1.9;
    box(`Beam_${tag}_${bi++}`, [x, 0, sheer(t, dz) - 0.21], [0.28, w, 0.3], MAT.woodDark);
  }
}
// Cap rails + wales (tubes along hull)
// decks above cover the deck, unused var guard
void 0;

// Bulwark cap rails and wale strakes
for (const side of [-1, 1]) {
  const sname = side < 0 ? "Port" : "Starboard";
  let prevRail = null, prevWale1 = null, prevWale2 = null;
  for (let i = 0; i <= 24; i++) {
    const t = -1 + 2 * (i / 24);
    const zr = railZ(t);
    const pr = [rakeX(t, 1), side * halfW(t) * 1.12, zr];
    const zw1 = sheer(t, GUN_Z) + 1.35;
    const pw1 = [rakeX(t, fracAt(t, zw1)), side * (halfWAt(t, zw1) + 0.06), zw1];
    const zw2 = sheer(t, WEATHER_Z) + 0.45;
    const pw2 = [rakeX(t, fracAt(t, zw2)), side * (halfWAt(t, zw2) + 0.06), zw2];
    if (prevRail) beam(`CapRail_${sname}_${i}`, prevRail, pr, 0.07, MAT.woodDark, 8);
    if (prevWale1) beam(`WaleMain_${sname}_${i}`, prevWale1, pw1, 0.10, MAT.woodDark, 8);
    if (prevWale2) beam(`WaleUpper_${sname}_${i}`, prevWale2, pw2, 0.09, MAT.woodDark, 8);
    prevRail = pr; prevWale1 = pw1; prevWale2 = pw2;
  }
}

// ---------- sterncastle: captain cabin, gallery, lanterns ----------
{
  // Quarterdeck front bulkhead (weather deck cabin front wall) with door gap
  const bx = -11, bz0 = WEATHER_Z, bz1 = QUARTER_Z;
  const hwB = halfWAt(-0.55, WEATHER_Z + 0.4);
  box("CabinFront_L", [bx, -hwB * 0.55, (bz0 + bz1) / 2], [0.18, hwB * 0.9, bz1 - bz0], MAT.woodDark);
  box("CabinFront_R", [bx, hwB * 0.55, (bz0 + bz1) / 2], [0.18, hwB * 0.9, bz1 - bz0], MAT.woodDark);
  box("CabinFront_Lintel", [bx, 0, bz1 - 0.35], [0.18, 1.15, 0.7], MAT.woodDark);
  box("Cabin_Threshold", [bx, 0, bz0 + 0.05], [0.34, 1.15, 0.1], MAT.woodDark);
  // door: geometry offset so object origin sits on hinge edge (y=+0.45), ajar into cabin
  box("Cabin_Door", [bx - 0.235, 0.067, bz0 + 1.0], [0.06, 0.9, 1.95], MAT.hull, [0, 0, -31.5]);
  // hidden optical hack avoided: hinge straps on bulkhead at hinge side
  box("DoorHinge_Top", [bx + 0.06, 0.42, bz0 + 1.75], [0.05, 0.5, 0.1], MAT.iron);
  box("DoorHinge_Bot", [bx + 0.06, 0.42, bz0 + 0.35], [0.05, 0.5, 0.1], MAT.iron);
  // cabin interior (aft, under quarterdeck)
  box("Cabin_Table", [-16.5, 0, WEATHER_Z + 0.78], [2.4, 1.3, 0.08], MAT.woodLight);
  for (const [lx, ly] of [[-17.5, -0.5], [-17.5, 0.5], [-15.5, -0.5], [-15.5, 0.5]])
    box("Cabin_TableLeg", [lx, ly, WEATHER_Z + 0.39], [0.09, 0.09, 0.78], MAT.woodDark);
  box("Cabin_Chart", [-16.5, 0, WEATHER_Z + 0.84], [1.6, 0.95, 0.02], MAT.canvas);
  box("Cabin_Bunk", [-18.6, -3.2, WEATHER_Z + 0.45], [2.6, 1.1, 0.5], MAT.woodDark);
  box("Cabin_Chest", [-18.2, 3.1, WEATHER_Z + 0.4], [1.3, 0.8, 0.65], MAT.woodDark);
  box("Cabin_ChestBand1", [-18.2, 3.1, WEATHER_Z + 0.42], [1.34, 0.12, 0.67], MAT.iron);
  box("Cabin_ChestBand2", [-17.8, 3.1, WEATHER_Z + 0.42], [0.12, 0.84, 0.67], MAT.iron);
  // stern gallery windows (on transom, facing aft) + arches + lanterns
  for (let i = 0; i < 5; i++) {
    const wy = -1.7 + i * 0.85;
    box(`SternWindow_${i}`, [-20.72, wy, 7.15], [0.12, 0.55, 0.95], MAT.glass);
    cyl(`SternWindowArch_${i}`, [-20.72, wy, 7.62], 0.27, 0.12, MAT.glass, [0, 90, 0], 12);
    box(`SternWindowMullionV_${i}`, [-20.79, wy, 7.15], [0.06, 0.07, 0.95], MAT.iron, [0, 0, 0]);
    box(`SternWindowMullionH_${i}`, [-20.79, wy, 7.15], [0.06, 0.55, 0.07], MAT.iron, [0, 0, 0]);
  }
  for (const wy of [-2.3, 2.3]) {
    cyl("SternLantern", [-20.9, wy, 8.35], 0.17, 0.4, MAT.lamp, [0, 0, 0], 8);
    cone("SternLanternCap", [-20.9, wy, 8.68], 0.24, 0.10, 0.28, MAT.iron);
  }
  // poop front bulkhead
  const px = -15.6;
  box("PoopFront", [px, 0, (QUARTER_Z + POOP_Z) / 2], [0.2, halfWAt(-0.78, QUARTER_Z) * 1.7, POOP_Z - QUARTER_Z], MAT.woodDark);
  // Fill under poop aft: transom upper plate + side walls of the poop tier
  box("PoopTransomFill", [-20.75, 0, (QUARTER_Z + POOP_Z) / 2], [0.3, 4.4, POOP_Z - QUARTER_Z], MAT.hull, [0, -12, 0]);
  for (const side of [-1, 1]) {
    box(`PoopSideFill_${side < 0 ? "Port" : "Starboard"}`, [-17.2, side * 2.8, (QUARTER_Z + POOP_Z) / 2], [5.6, 0.18, POOP_Z - QUARTER_Z], MAT.hull);
  }
}

// ---------- forecastle + beakhead ----------
{
  const fx = 12.4;
  box("ForecastleFront", [fx, 0, (WEATHER_Z + QUARTER_Z) / 2], [0.2, halfWAt(0.62, WEATHER_Z) * 1.75, QUARTER_Z - WEATHER_Z], MAT.woodDark);
  box("Beakhead_Platform", [20.6, 0, sheer(0.97, WEATHER_Z) + 1.15], [3.0, 1.5, 0.16], MAT.woodDark, [0, -10, 0]);
  torus("Figurehead_Scroll", [21.9, 0, sheer(0.97, WEATHER_Z) + 1.8], 0.45, 0.09, MAT.woodDark, [0, 90, 0]);
}

// ---------- gun deck: 18 cannons, galley, cabins, hammocks ----------
function makeCannon(idx, side, x) {
  const s = side < 0 ? "Port" : "Starboard";
  const t = x / (L / 2);
  const portZ = sheer(t, GUN_Z) + 1.0;
  const surfY = halfWAt(t, portZ);
  const dir = Math.sign(side);
  const by = dir * (surfY - 1.55); // barrel/carriage centerline y
  const gz = sheer(t, GUN_Z) + 0.06;
  const tag = `Cannon_${s}${idx}`;
  // barrel along Y, breech inboard, muzzle through port
  cone(`${tag}_Barrel`, [x, by + dir * 0.1, gz + 0.95], 0.13, 0.17, 2.9, MAT.bronze, [dir > 0 ? 90 : -90, 0, 0], 16);
  cyl(`${tag}_MuzzleRing`, [x, dir * (surfY + 0.22), gz + 0.95], 0.17, 0.16, MAT.bronze, [90, 0, 0], 16);
  sph(`${tag}_Cascabel`, [x, by - dir * 1.5, gz + 0.95], 0.10, MAT.bronze);
  cyl(`${tag}_Trunnion`, [x, by, gz + 0.95], 0.09, 1.0, MAT.iron, [0, 90, 0], 12);
  // carriage cheeks + transoms
  for (const sx of [-1, 1]) {
    box(`${tag}_Cheek${sx < 0 ? "L" : "R"}`, [x + sx * 0.34, by, gz + 0.62], [0.13, 1.9, 0.6], MAT.woodDark);
  }
  box(`${tag}_TransomF`, [x, by + dir * 0.55, gz + 0.6], [0.55, 0.16, 0.42], MAT.woodDark);
  box(`${tag}_TransomR`, [x, by - dir * 0.8, gz + 0.6], [0.55, 0.16, 0.42], MAT.woodDark);
  // truck wheels (solid discs)
  let wi = 0;
  for (const wx of [-0.56, 0.56]) for (const wy of [by + dir * 0.55, by - dir * 0.8]) {
    cyl(`${tag}_Wheel${wi++}`, [x + wx, wy, gz + 0.32], 0.32, 0.10, MAT.woodDark, [0, 90, 0], 18);
  }
  // port lid hinged at top, opened upward against hull
  box(`${tag}_PortLid`, [x, dir * (surfY + 0.22), portZ + 0.62], [1.05, 0.09, 1.0], MAT.red, [-dir * 62, 0, 0]);
  // eye bolt + recoil tackles to bulwark
  torus(`${tag}_EyeBolt`, [x, dir * (surfY - 0.35), gz + 1.45], 0.09, 0.03, MAT.iron, [90, 0, 0]);
  beam(`${tag}_TackleL`, [x - 0.35, by - dir * 0.6, gz + 0.75], [x, dir * (surfY - 0.35), gz + 1.45], 0.028, MAT.rope, 6);
  beam(`${tag}_TackleR`, [x + 0.35, by - dir * 0.6, gz + 0.75], [x, dir * (surfY - 0.35), gz + 1.45], 0.028, MAT.rope, 6);
}
{
  const xs = [-13.5, -10.5, -7.5, -4.5, -1.5, 1.5, 4.5, 7.5, 10.5];
  xs.forEach((x, i) => { makeCannon(i + 1, -1, x); makeCannon(i + 1, 1, x); });
  // galley forward on gun deck: brick hearth on iron plate, crane + cauldron, chimney box up through decks
  const gx = 14.5, gz = sheer(0.72, GUN_Z) + 0.06;
  box("Galley_IronPlate", [gx, 0, gz + 0.04], [2.2, 2.0, 0.08], MAT.iron);
  box("Galley_BrickHearth", [gx, 0, gz + 0.55], [1.7, 1.5, 1.0], MAT.brick);
  box("Galley_Chimney", [gx + 0.5, 0, gz + 2.6], [0.55, 0.55, 4.4], MAT.brick);
  box("Galley_ChimneyCap", [gx + 0.5, 0, gz + 4.9], [0.8, 0.8, 0.18], MAT.iron);
  cyl("Galley_CraneArm", [gx + 0.1, 0, gz + 1.85], 0.045, 1.7, MAT.iron, [0, 90, 0], 10);
  cyl("Galley_CauldronChain", [gx - 0.55, 0, gz + 1.45], 0.025, 0.8, MAT.iron, [0, 0, 0], 6);
  sph("Galley_Cauldron", [gx - 0.55, 0, gz + 0.95], 0.42, MAT.iron, [1, 1, 0.75]);
  box("Galley_FireGlow", [gx - 0.55, 0, gz + 0.45], [0.8, 0.8, 0.3], MAT.lamp);
  for (let i = 0; i < 5; i++) cyl(`Galley_Log${i}`, [gx + 1.4, -0.7 + (i % 2) * 0.35, gz + 0.12 + Math.floor(i / 2) * 0.2], 0.09, 0.9, MAT.woodDark, [0, 90, 20], 8);
  box("Galley_CuttingTable", [gx - 2.2, 1.6, gz + 0.45], [1.6, 0.9, 0.09], MAT.woodLight);
  for (const [lx, ly] of [[-2.9, 1.25], [-2.9, 1.95], [-1.5, 1.25], [-1.5, 1.95]])
    box("Galley_TableLeg", [gx + lx, ly, gz + 0.22], [0.09, 0.09, 0.45], MAT.woodDark);
  // officers cabins aft (partitions with door gaps, bunks, chests)
  for (const side of [-1, 1]) {
    const sname = side < 0 ? "Port" : "Starboard";
    const yw = halfWAt(-0.62, GUN_Z);
    box(`OfficerCabin_Partition_${sname}`, [-12.5, side * yw * 0.45, GUN_Z + 0.95], [0.14, yw * 0.85, 1.9], MAT.woodDark);
    box(`OfficerCabin_CrossWall_${sname}`, [-15.5, side * yw * 0.62, GUN_Z + 0.95], [2.8, 0.14, 1.9], MAT.woodDark);
    box(`OfficerCabin_Bunk_${sname}`, [-17.2, side * yw * 0.68, GUN_Z + 0.35], [2.4, 1.0, 0.45], MAT.woodDark);
    box(`OfficerCabin_Chest_${sname}`, [-14.2, side * yw * 0.62, GUN_Z + 0.32], [1.1, 0.65, 0.55], MAT.woodDark);
  }
  // hammocks amidships (sagging canvas bundles between beams)
  for (let i = 0; i < 8; i++) {
    const hx = -6 + i * 1.7, hy = (i % 2 === 0 ? -1 : 1) * (1.6 + (i % 3) * 0.5);
    const hz = GUN_Z + 1.55;
    const pts = [];
    for (let k = 0; k <= 4; k++) {
      const f = k / 4;
      pts.push([hx - 1.4 + 2.8 * f, hy, hz - Math.sin(Math.PI * f) * 0.38]);
    }
    for (let k = 0; k < 4; k++) beam(`Hammock_${i}_${k}`, pts[k], pts[k + 1], 0.17, MAT.canvas, 10);
  }
}

// ---------- hold: ribs, cargo, slave pen, ballast ----------
function makeBarrel(tag, x, y, z, mat = MAT.woodDark) {
  cyl(`${tag}_Body`, [x, y, z + 0.46], 0.34, 0.92, mat, [0, 0, 0], 14);
  torus(`${tag}_Band1`, [x, y, z + 0.22], 0.35, 0.03, MAT.iron);
  torus(`${tag}_Band2`, [x, y, z + 0.70], 0.35, 0.03, MAT.iron);
}
{
  // hull ribs inside the hold
  for (let i = 0; i <= 12; i++) {
    const t = -0.85 + 1.7 * (i / 12);
    const x = t * (L / 2);
    const pts = ringPoints(t).map((p) => [p[0], p[1] * 0.94, p[2] + 0.18]);
    for (let k = 0; k < pts.length - 1; k++) {
      if (pts[k][2] > GUN_Z + 0.4) continue;
      beam(`HoldRib_${i}_${k}`, pts[k], pts[k + 1], 0.085, MAT.woodDark, 8);
    }
  }
  // dunnage lagers + barrels forward/center hold
  for (const lx of [2.5, 5.5, 8.5]) {
    cyl(`Lager_${lx}`, [lx, -1.5, HOLD_Z + 0.42], 0.11, 2.6, MAT.woodDark, [90, 0, 0], 10);
    cyl(`Lager_${lx}b`, [lx, 1.5, HOLD_Z + 0.42], 0.11, 2.6, MAT.woodDark, [90, 0, 0], 10);
  }
  let bi = 0;
  for (const bx of [2.5, 3.4, 5.5, 6.4, 8.5, 9.4]) for (const by of [-1.5, 1.5]) makeBarrel(`HoldBarrel_${bi++}`, bx, by, HOLD_Z + 0.12);
  // crates with battens + bales
  for (let i = 0; i < 6; i++) {
    const cx = -2 + (i % 3) * 1.5, cy = (i < 3 ? -2.2 : 2.2), cz = HOLD_Z + 0.55 + Math.floor(i / 3) * 0.0;
    box(`HoldCrate_${i}`, [cx, cy, cz], [1.15, 1.15, 0.95], MAT.woodLight);
    box(`HoldCrate_${i}_Batten`, [cx, cy, cz + 0.5], [1.2, 0.16, 0.06], MAT.woodDark);
  }
  for (let i = 0; i < 4; i++) box(`HoldBale_${i}`, [11 + (i % 2) * 1.6, (i < 2 ? -1.8 : 1.8), HOLD_Z + 0.4], [1.3, 0.9, 0.6], MAT.canvas);
  // ballast stones along keel
  for (let i = 0; i < 26; i++) {
    const bx = -13 + i * 1.05, by = (i % 2 === 0 ? -0.55 : 0.55);
    sph(`Ballast_${i}`, [bx, by, HOLD_Z - 0.28], 0.27, MAT.stone, [1.2, 1, 0.6]);
  }
  // slave pen aft: vertical timber partition with door gap + barred door ajar, two-tier shelves, rings, buckets, straw
  const px = -9;
  const penHalf = halfWAt(-0.45, HOLD_Z + 0.9) * 0.92;
  for (let i = 0; i < 25; i++) {
    const y = -penHalf + (2 * penHalf) * (i / 24);
    if (Math.abs(y) < 0.55) continue; // door opening
    box(`SlavePen_Post_${i}`, [px, y, HOLD_Z + 0.95], [0.14, 0.13, 1.9], MAT.woodDark);
  }
  box("SlavePen_RailTop", [px, 0, HOLD_Z + 1.85], [0.18, penHalf * 2, 0.16], MAT.woodDark);
  box("SlavePen_RailBot", [px, 0, HOLD_Z + 0.15], [0.18, penHalf * 2, 0.16], MAT.woodDark);
  box("SlavePen_Door", [px + 0.24, 0.111, HOLD_Z + 0.95], [0.07, 1.0, 1.85], MAT.woodDark, [0, 0, 28.6]);
  box("SlavePen_Bolt", [px + 0.12, 0.1, HOLD_Z + 1.1], [0.08, 0.7, 0.1], MAT.iron);
  for (const side of [-1, 1]) {
    box(`SlavePen_ShelfLow_${side}`, [-12.5, side * (penHalf - 0.55), HOLD_Z + 0.35], [5.5, 0.95, 0.08], MAT.woodLight);
    box(`SlavePen_ShelfHigh_${side}`, [-12.5, side * (penHalf - 0.55), HOLD_Z + 1.25], [5.5, 0.95, 0.08], MAT.woodLight);
    box(`SlavePen_Straw_${side}`, [-12.5, side * (penHalf - 0.55), HOLD_Z + 0.55], [5.2, 0.85, 0.22], MAT.straw);
  }
  for (let i = 0; i < 4; i++) torus(`SlavePen_Ring_${i}`, [-13.5 + i * 2.2, -1.6 + (i % 2) * 3.2, HOLD_Z + 0.16], 0.14, 0.03, MAT.iron);
  cyl("SlavePen_Bucket1", [-10.2, -2.4, HOLD_Z + 0.25], 0.24, 0.4, MAT.woodDark, [0, 0, 0], 12);
  cyl("SlavePen_Bucket2", [-13.8, 2.2, HOLD_Z + 0.25], 0.24, 0.4, MAT.woodDark, [0, 0, 0], 12);
}

// ---------- weather deck: lifeboat, hatches, capstan, wheel, masts, rigging ----------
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
  // lifeboat on blocks amidships (waist)
  for (const [bx, by] of [[-1.8, -0.7], [-1.8, 0.7], [1.8, -0.7], [1.8, 0.7]])
    box("BoatBlock", [bx, by, WEATHER_Z + 0.25], [0.35, 0.35, 0.5], MAT.woodDark);
  miniBoat("Lifeboat", 0, 0, WEATHER_Z + 0.55, 5.6);
  cyl("Lifeboat_Oar1", [-0.4, -0.25, WEATHER_Z + 1.05], 0.035, 3.4, MAT.woodLight, [0, 82, 12], 8);
  cyl("Lifeboat_Oar2", [0.5, 0.3, WEATHER_Z + 1.02], 0.035, 3.4, MAT.woodLight, [0, 98, -8], 8);
  // hatch gratings on weather deck
  for (const [hx, tag] of [[-4.5, "Aft"], [4.5, "Fore"]]) {
    const hz = sheer(hx / (L / 2), WEATHER_Z);
    box(`HatchGrate_${tag}_FrameN`, [hx, -0.85, hz + 0.1], [2.6, 0.18, 0.2], MAT.woodDark);
    box(`HatchGrate_${tag}_FrameS`, [hx, 0.85, hz + 0.1], [2.6, 0.18, 0.2], MAT.woodDark);
    for (let i = 0; i < 5; i++) box(`HatchGrate_${tag}_Slat${i}`, [hx - 1.0 + i * 0.5, 0, hz + 0.16], [0.16, 1.7, 0.07], MAT.woodLight);
    for (let i = 0; i < 3; i++) box(`HatchGrate_${tag}_Cross${i}`, [hx, -0.55 + i * 0.55, hz + 0.21], [2.5, 0.14, 0.05], MAT.woodLight);
  }
  // capstan on forecastle, bitts near mainmast, companionway aft
  cone("Capstan", [13.5, 0, sheer(0.67, QUARTER_Z) + 0.55], 0.42, 0.28, 1.1, MAT.woodDark);
  cyl("Capstan_Top", [13.5, 0, sheer(0.67, QUARTER_Z) + 1.15], 0.4, 0.14, MAT.woodDark);
  for (let i = 0; i < 4; i++) {
    const a = i * Math.PI / 4;
    cyl(`Capstan_Bar${i}`, [13.5, 0, sheer(0.67, QUARTER_Z) + 1.0], 0.035, 2.2, MAT.woodLight, [90, 0, i * 45], 8);
  }
  for (const bx of [-3.6, 2.6]) {
    const bz = sheer(bx / (L / 2), WEATHER_Z);
    for (const sgn of [-1, 1]) box("Bitt_Post", [bx, sgn * 0.85, bz + 0.5], [0.2, 0.2, 1.0], MAT.woodDark);
    box("Bitt_Bar", [bx, 0, bz + 0.92], [0.16, 1.9, 0.14], MAT.woodDark);
  }
  box("Companionway", [-8.6, 0, sheer(-0.43, WEATHER_Z) + 0.4], [1.7, 1.3, 0.8], MAT.woodDark);
  // ship wheel before quarterdeck front
  const wx = -10.2, wz = sheer(-0.51, WEATHER_Z);
  box("Wheel_Pedestal", [wx, 0, wz + 0.55], [0.5, 0.7, 1.1], MAT.woodDark);
  torus("ShipWheel", [wx, 0, wz + 1.45], 0.55, 0.07, MAT.woodDark, [0, 90, 0]);
  for (let i = 0; i < 3; i++) cyl(`WheelSpoke_${i}`, [wx, 0, wz + 1.45], 0.035, 1.7, MAT.woodDark, [i * 60, 0, 0], 8);
}

// masts (broken), yards, torn sails, rigging, bowsprit
{
  const zW = WEATHER_Z;
  const fore = { x: 12.0, base: sheer(0.6, QUARTER_Z), h: 8.0, name: "Fore" };
  const main = { x: -1.0, base: zW, h: 11.0, name: "Main" };
  const miz = { x: -13.5, base: QUARTER_Z, h: 4.2, name: "Mizzen" };
  for (const m of [fore, main, miz]) {
    cone(`Mast_${m.name}_Broken`, [m.x, 0, m.base + m.h / 2], 0.30, 0.13, m.h, MAT.woodDark);
    const topZ = m.base + m.h;
    const spikes = [[0.3, 0, 26, 0], [-0.25, 0.15, -20, 18], [0.1, -0.3, 10, -26], [-0.15, -0.2, -14, -12]];
    spikes.forEach((s, i) => cone(`MastSplinter_${m.name}_${i}`, [m.x + s[0], s[1], topZ + 0.5], 0.055, 0.012, 1.3, MAT.woodDark, [s[2], s[3], 0], 8));
    m.top = [m.x, 0, topZ];
    m.attach = [m.x, 0, m.base + m.h * 0.62];
  }
  // broken yards (angled fragments)
  beam("Yard_Fore_L", [fore.x - 0.4, -3.4, fore.base + fore.h * 0.82], [fore.x, 0, fore.base + fore.h * 0.9], 0.09, MAT.woodDark, 10);
  beam("Yard_Fore_R", [fore.x, 0, fore.base + fore.h * 0.9], [fore.x + 0.7, 2.4, fore.base + fore.h * 0.97], 0.09, MAT.woodDark, 10);
  beam("Yard_Main_L", [main.x - 0.3, -4.4, main.base + main.h * 0.8], [main.x, 0, main.base + main.h * 0.88], 0.10, MAT.woodDark, 10);
  beam("Yard_Main_R", [main.x, 0, main.base + main.h * 0.88], [main.x + 0.8, 3.2, main.base + main.h * 0.95], 0.10, MAT.woodDark, 10);
  // torn sails: jagged-bottom planes hanging from yards
  function tornSail(name, cx, cy, czTop, w, h, yawDeg) {
    const seg = 6, jag = [0, 0.45, -0.3, 0.7, 0.1, -0.5, 0];
    const positions = [], faces = [], uvs = [];
    const yaw = yawDeg * RAD;
    for (let c = 0; c <= seg; c++) {
      const ly = (c / seg - 0.5) * w;
      const x = cx + Math.sin(yaw) * ly;
      const y = cy + Math.cos(yaw) * ly;
      positions.push([x, y, czTop]);
      uvs.push([(c / seg) * 2, 1]);
      positions.push([x + 0.3 * Math.sin(Math.PI * (c / seg)), y, czTop - h + jag[c]]);
      uvs.push([(c / seg) * 2, 0]);
    }
    for (let c = 0; c < seg; c++) {
      const a = c * 2;
      faces.push([a, a + 2, a + 3, a + 1]);
    }
    const o = bulkMesh(name, positions, faces, MAT.canvas, false, uvs);
    try {
      const mod = o.modifiers.new("Solidify", "SOLIDIFY");
      mod.thickness = 0.03;
      bpy.ops.object.modifier_apply({}, { active_object: o, selected_objects: [o] });
    } catch (e) {}
    return o;
  }
  tornSail("Sail_Fore_Torn", fore.x + 0.3, 0, fore.base + fore.h * 0.88, 5.2, 2.8, 16);
  tornSail("Sail_Main_Torn", main.x + 0.2, 0, main.base + main.h * 0.86, 7.0, 3.6, 20);
  // bowsprit
  const bsAng = 22 * RAD;
  const bsStart = [19.2, 0, sheer(0.96, QUARTER_Z) + 0.4];
  const bsDir = [Math.cos(bsAng), 0, Math.sin(bsAng)];
  const bsTip = [bsStart[0] + bsDir[0] * 12, 0, bsStart[2] + bsDir[2] * 12];
  beam("Bowsprit", bsStart, bsTip, 0.14, MAT.woodDark, 12);
  // stays + shrouds + ratlines
  beam("Stay_Bowsprit_Fore", bsTip, fore.top, 0.03, MAT.rope, 6);
  beam("Stay_Fore_Main", fore.top, main.top, 0.03, MAT.rope, 6);
  beam("Stay_Main_Mizzen", main.top, miz.top, 0.03, MAT.rope, 6);
  beam("Stay_Main_Stern", main.top, [-19.5, 1.8, QUARTER_Z + 1.2], 0.03, MAT.rope, 6);
  for (const m of [fore, main]) {
    for (const side of [-1, 1]) {
      const rails = [];
      for (const off of [1.7, -1.7]) {
        const ax = m.x + off;
        rails.push([ax, side * halfWAt(clamp(ax / (L / 2), -1, 1), WEATHER_Z) * 1.08, sheer(ax / (L / 2), WEATHER_Z) + 1.7]);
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

// ---------- battle damage layer (separate Damage_* names) ----------
{
  const t = 0.10;
  const zc = sheer(t, GUN_Z) + 0.55;
  const p = [rakeX(t, fracAt(t, zc)), halfWAt(t, zc) + 0.04, zc];
  const slope = (halfWAt(t, zc + 0.45) - halfWAt(t, zc - 0.45)) / 0.9;
  const tilt = -Math.atan(slope) / RAD;
  box("Damage_HullHole", p, [2.0, 0.16, 1.1], MAT.black, [tilt, 0, 0]);
  const spl = [[0.7, 0.5, 10, 35], [-0.8, 0.45, -15, -30], [0.2, 0.75, 55, 10], [-0.4, -0.5, 80, -20], [0.9, -0.35, -45, 25], [-1.0, -0.1, 5, -40]];
  spl.forEach((s, i) => box(`Damage_Splinter_${i}`, [p[0] + s[0], p[1] + 0.22, p[2] + s[1]], [1.25, 0.09, 0.16], MAT.woodDark, [tilt, s[3], s[2]]));
  sph("Damage_Scorch1", [rakeX(0.3, fracAt(0.3, sheer(0.3, GUN_Z) + 1.2)), halfWAt(0.3, sheer(0.3, GUN_Z) + 1.2) + 0.03, sheer(0.3, GUN_Z) + 1.2], 0.8, MAT.black, [1.5, 0.18, 0.9]);
  sph("Damage_Scorch2", [rakeX(-0.2, fracAt(-0.2, sheer(-0.2, GUN_Z) + 1.1)), halfWAt(-0.2, sheer(-0.2, GUN_Z) + 1.1) + 0.03, sheer(-0.2, GUN_Z) + 1.1], 0.65, MAT.black, [1.3, 0.18, 0.8]);
  box("Damage_BrokenRailPlank", [3.4, halfWAt(0.17, railZ(0.17)) + 0.1, railZ(0.17) + 0.15], [1.8, 0.09, 0.22], MAT.woodDark, [0, 0, 14]);
  box("Damage_CrackedPortLid", [10.5, halfWAt(0.52, sheer(0.52, GUN_Z) + 1.0) + 0.3, sheer(0.52, GUN_Z) + 1.55], [1.05, 0.09, 1.0], MAT.red, [-40, 0, 16]);
}

for (const [lname, loc] of [["LanternLight_Cabin", [-16, 0, WEATHER_Z + 1.7]], ["LanternLight_GunDeck", [2, 0, GUN_Z + 1.7]], ["LanternLight_Hold", [-4, 0, HOLD_Z + 1.7]]]) {
  bpy.ops.object.light_add({ type: 'POINT', location: loc });
  const lo = C.active_object;
  lo.name = lname;
  lo.data.energy = 60;
  lo.data.color = [1, 0.72, 0.42];
  lo.data.shadow_soft_size = 0.4;
}

await ba.session.save({ path: `${OUT_DIR}/Galleon_Baku.blend` });
const glb = await ba.export.glb({ path: `${OUT_DIR}/galleon_baku.glb` });
const sheet = await ba.render.contact_sheet({
  path: `${OUT_DIR}/preview_sheet.png`, preset: "workbench",
  views: [
    { label: "Side", location: [0, -62, 7], target: [0, 0, 4] },
    { label: "Top", location: [0, 0, 68], target: [0, 0, 0] },
    { label: "ThreeQuarter", location: [42, -42, 22], target: [0, 0, 4] },
    { label: "Stern", location: [-48, -22, 14], target: [-8, 0, 5] },
    { label: "GunDeckIn", location: [9, 0, GUN_Z + 1.7], target: [-12, 0, GUN_Z + 0.9] },
    { label: "HoldIn", location: [11, 0, HOLD_Z + 1.6], target: [-12, 0, HOLD_Z + 0.7] },
    { label: "CabinIn", location: [-11.5, 0, WEATHER_Z + 1.7], target: [-19.5, 0, WEATHER_Z + 1.3] },
  ],
  tile_width: 640, tile_height: 360,
});
return {
  objects: Array.from(D.objects).length,
  glb: { triangles: glb.triangles, vertices: glb.vertices, bounds_yup: glb.bounds_yup },
  sheet: sheet.path || `${OUT_DIR}/preview_sheet.png`,
};
