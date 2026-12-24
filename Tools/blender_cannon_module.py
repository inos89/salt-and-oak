"""SM_Cannon_18pdr - modular 18-pounder naval cannon for the galleon.

Separate named parts for animation in Unreal/Godot:
  CannonRoot (empty, origin at deck contact center)
    BarrelPivot (empty at trunnion axis) -> barrel segments, cascabel, trunnions  [rotate X = elevation]
    Wheel_FL/FR/RL/RR (empties at axle centers) -> truck wheel disc+tire+hub       [rotate X = rolling]
    Carriage_* (cheeks, transoms, axles, wedge, eye rings)                          [static]

Axes (Blender): +Y muzzle forward, +X starboard/trunnion axis, +Z up. Units metres.
Barrel ~2.9 m, bore 14 cm class. Export: FBX (UE, Convert Scene Unit; check +Y->forward
rotation on import) and GLB (Godot). Saves .blend next to the exports.

Run: blender.exe --background --python blender_cannon_module.py
"""
import math
import os

import bpy
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(HERE), "AssetsGenerated", "Ship", "Modules")
os.makedirs(OUT, exist_ok=True)

# --- clean default scene -------------------------------------------------
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete()

COL = bpy.data.collections.new("SM_Cannon_18pdr")
bpy.context.scene.collection.children.link(COL)


def get_mat(name, rgb, roughness=0.8, metallic=0.0):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*rgb, 1.0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    m.diffuse_color = (*rgb, 1.0)
    return m


IRON = get_mat("Iron_Barrel", (0.10, 0.10, 0.11), roughness=0.5, metallic=0.85)
IRON_DARK = get_mat("Iron_Tire", (0.06, 0.06, 0.07), roughness=0.55, metallic=0.8)
BORE = get_mat("Bore_Black", (0.01, 0.01, 0.01), roughness=1.0)
WOOD = get_mat("Wood_Carriage", (0.45, 0.26, 0.13))
WOOD_DARK = get_mat("Wood_Dark", (0.28, 0.19, 0.12))
WOOD_WEDGE = get_mat("Wood_Wedge", (0.58, 0.42, 0.26))


def finish(obj, name, mat, rot_deg=(0, 0, 0)):
    obj.name = name
    obj.rotation_euler = tuple(math.radians(a) for a in rot_deg)
    if mat and hasattr(obj.data, "materials"):
        obj.data.materials.append(mat)
    for c in list(obj.users_collection):
        c.objects.unlink(obj)
    COL.objects.link(obj)
    return obj


def box(name, loc, dims, mat, rot_deg=(0, 0, 0)):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc)
    o = bpy.context.active_object
    o.scale = dims
    return finish(o, name, mat, rot_deg)


def cyl(name, loc, radius, depth, mat, rot_deg=(0, 0, 0), vertices=18):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=loc)
    return finish(bpy.context.active_object, name, mat, rot_deg)


def cone_y(name, loc, r_muzzle, r_breech, depth, mat):
    """Frustum along +Y (muzzle). rotX90 maps local +Z(top,r2) to -Y (breech)."""
    return cyl(name, loc, 1.0, depth, mat, rot_deg=(90, 0, 0)) if False else _cone(name, loc, r_muzzle, r_breech, depth, mat)


def _cone(name, loc, r1, r2, depth, mat):
    bpy.ops.mesh.primitive_cone_add(vertices=20, radius1=r1, radius2=r2, depth=depth, location=loc)
    return finish(bpy.context.active_object, name, mat, (90, 0, 0))


def sphere(name, loc, radius, mat):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16, ring_count=10, radius=radius, location=loc)
    return finish(bpy.context.active_object, name, mat)


def torus(name, loc, major, minor, mat, rot_deg=(0, 0, 0)):
    bpy.ops.mesh.primitive_torus_add(major_radius=major, minor_radius=minor,
                                     major_segments=20, minor_segments=8, location=loc)
    return finish(bpy.context.active_object, name, mat, rot_deg)


def empty(name, loc):
    o = bpy.data.objects.new(name, None)
    o.location = loc
    COL.objects.link(o)
    return o


def parent_keep(child, parent):
    bpy.context.view_layer.update()
    child.parent = parent
    child.matrix_parent_inverse = parent.matrix_world.inverted()


TRUNNION_Z = 1.02
FRONT_Y, REAR_Y = 0.55, -0.85
WHEEL_R = 0.32

root = empty("CannonRoot", (0, 0, 0))
barrel_pivot = empty("BarrelPivot", (0, 0, TRUNNION_Z))

# --- barrel (children of BarrelPivot, world coords built around trunnion at y=0,z=1.02) ---
barrel_parts = [
    sphere("SM_Cannon_Barrel_Cascabel", (0, -1.40, TRUNNION_Z), 0.10, IRON),
    cyl("SM_Cannon_Barrel_Neck", (0, -1.28, TRUNNION_Z), 0.055, 0.20, IRON, rot_deg=(90, 0, 0)),
    cyl("SM_Cannon_Barrel_Breech", (0, -0.98, TRUNNION_Z), 0.175, 0.55, IRON, rot_deg=(90, 0, 0)),
    cyl("SM_Cannon_Barrel_BaseRing", (0, -0.64, TRUNNION_Z), 0.205, 0.14, IRON, rot_deg=(90, 0, 0)),
    cone_y("SM_Cannon_Barrel_Chase", (0, 0.0, TRUNNION_Z), 0.135, 0.165, 1.30, IRON),
    cyl("SM_Cannon_Barrel_Astragal", (0, 0.72, TRUNNION_Z), 0.170, 0.10, IRON, rot_deg=(90, 0, 0)),
    cone_y("SM_Cannon_Barrel_MuzzleSwell", (0, 1.15, TRUNNION_Z), 0.155, 0.130, 0.80, IRON),
    cyl("SM_Cannon_Barrel_MuzzleRing", (0, 1.58, TRUNNION_Z), 0.170, 0.12, IRON, rot_deg=(90, 0, 0)),
    cyl("SM_Cannon_Barrel_Bore", (0, 1.65, TRUNNION_Z), 0.078, 0.04, BORE, rot_deg=(90, 0, 0)),
    cyl("SM_Cannon_Barrel_Trunnion_L", (-0.42, 0, TRUNNION_Z), 0.09, 0.18, IRON, rot_deg=(0, 90, 0)),
    cyl("SM_Cannon_Barrel_Trunnion_R", (0.42, 0, TRUNNION_Z), 0.09, 0.18, IRON, rot_deg=(0, 90, 0)),
]

# --- carriage (static) -----------------------------------------------------
carriage_parts = []
for side, sx in (("L", -1), ("R", 1)):
    carriage_parts.append(box(f"SM_Cannon_Carriage_Cheek_{side}", (sx * 0.34, -0.15, 0.66), (0.13, 1.95, 0.62), WOOD))
    carriage_parts.append(box(f"SM_Cannon_Carriage_CheekTop_{side}", (sx * 0.34, -0.32, 1.07), (0.13, 1.35, 0.20), WOOD))
    carriage_parts.append(torus(f"SM_Cannon_Carriage_EyeRing_{side}", (sx * 0.44, -0.55, 0.80), 0.07, 0.02, IRON_DARK, rot_deg=(0, 90, 0)))
carriage_parts += [
    box("SM_Cannon_Carriage_Transom_Front", (0, 0.45, 0.66), (0.55, 0.16, 0.42), WOOD),
    box("SM_Cannon_Carriage_Transom_Rear", (0, REAR_Y, 0.66), (0.55, 0.16, 0.42), WOOD),
    box("SM_Cannon_Carriage_AxleBed_Front", (0, FRONT_Y, 0.34), (0.55, 0.24, 0.20), WOOD_DARK),
    box("SM_Cannon_Carriage_AxleBed_Rear", (0, REAR_Y, 0.34), (0.55, 0.24, 0.20), WOOD_DARK),
    cyl("SM_Cannon_Carriage_Axle_Front", (0, FRONT_Y, WHEEL_R), 0.065, 1.30, WOOD_DARK, rot_deg=(0, 90, 0)),
    cyl("SM_Cannon_Carriage_Axle_Rear", (0, REAR_Y, WHEEL_R), 0.065, 1.30, WOOD_DARK, rot_deg=(0, 90, 0)),
    box("SM_Cannon_Carriage_ElevatingWedge", (0, -0.78, 0.88), (0.30, 0.55, 0.14), WOOD_WEDGE, rot_deg=(-12, 0, 0)),
]

# --- truck wheels on pivots (solid wooden discs, as on naval carriages) ----
wheel_pivots = {}
for tag, wx, wy in (("FL", -0.56, FRONT_Y), ("FR", 0.56, FRONT_Y), ("RL", -0.56, REAR_Y), ("RR", 0.56, REAR_Y)):
    piv = empty(f"Wheel_{tag}", (wx, wy, WHEEL_R))
    wheel_pivots[tag] = piv
    parts = [
        cyl(f"SM_Cannon_Wheel_{tag}_Disc", (wx, wy, WHEEL_R), WHEEL_R, 0.09, WOOD, rot_deg=(0, 90, 0), vertices=24),
        torus(f"SM_Cannon_Wheel_{tag}_Tire", (wx, wy, WHEEL_R), 0.30, 0.035, IRON_DARK, rot_deg=(0, 90, 0)),
        cyl(f"SM_Cannon_Wheel_{tag}_Hub", (wx, wy, WHEEL_R), 0.10, 0.17, IRON_DARK, rot_deg=(0, 90, 0)),
    ]
    for part in parts:
        parent_keep(part, piv)

# --- hierarchy ---------------------------------------------------------------
for part in barrel_parts:
    parent_keep(part, barrel_pivot)
for piv in [barrel_pivot] + list(wheel_pivots.values()):
    parent_keep(piv, root)
for part in carriage_parts:
    parent_keep(part, root)

bpy.context.view_layer.update()

# --- export ------------------------------------------------------------------
bpy.ops.object.select_all(action="DESELECT")
for o in COL.objects:
    o.select_set(True)
bpy.context.view_layer.objects.active = root

fbx_path = os.path.join(OUT, "SM_Cannon_18pdr.fbx")
bpy.ops.export_scene.fbx(filepath=fbx_path, use_selection=True, apply_unit_scale=True,
                         apply_scale_options="FBX_SCALE_ALL", mesh_smooth_type="OFF",
                         axis_forward="-Z", axis_up="Y", object_types={"MESH", "EMPTY"})
print(f"FBX saved: {fbx_path} ({os.path.getsize(fbx_path)} bytes)")

glb_path = os.path.join(OUT, "SM_Cannon_18pdr.glb")
bpy.ops.export_scene.gltf(filepath=glb_path, export_format="GLB", use_selection=True, export_apply=False)
print(f"GLB saved: {glb_path} ({os.path.getsize(glb_path)} bytes)")

blend_path = os.path.join(OUT, "SM_Cannon_18pdr.blend")
bpy.ops.wm.save_as_mainfile(filepath=blend_path)
print(f"BLEND saved: {blend_path} ({os.path.getsize(blend_path)} bytes)")
print(f"Objects: {[o.name for o in COL.objects]}")
print("CANNON_MODULE_OK")
