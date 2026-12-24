"""Headless runner: build the galleon blockout, save .blend, export FBX + GLB for Unreal.

Run: blender.exe --background --python blender_export_galleon.py
Output (next to this file's parent project): AssetsGenerated/Ship/
  - Galleon_Blockout.blend          (full scene incl. cannon-port wire markers + human ref)
  - galleon_hull_decks.fbx          (Deck_*, Hull_*, *Mast* only - no markers)
  - galleon_hull_decks.glb          (same selection, for Godot/web fallback)
Unreal import: drag the FBX into Content Browser, enable "Convert Scene Unit";
Blender units are metres, Unreal units are centimetres.
"""
import os
import runpy

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
OUT = os.path.join(PROJECT, "AssetsGenerated", "Ship")
os.makedirs(OUT, exist_ok=True)

# 1) Build using the user's blockout script (it calls main() at import).
runpy.run_path(os.path.join(HERE, "blender_galleon_blockout.py"), run_name="__main__")

# 2) Report the built scene so failures are visible in the log.
col = bpy.data.collections.get("Galleon_Blockout")
names = [o.name for o in col.objects] if col else []
print(f"Galleon_Blockout objects ({len(names)}): {names}")

# 3) Ship geometry = everything except the wire cannon-port markers.
ship = [o for o in col.objects if not o.name.startswith("CannonPort_")]
bpy.ops.object.select_all(action="DESELECT")
for o in ship:
    o.select_set(True)
bpy.context.view_layer.objects.active = ship[0] if ship else None

# Bake object transforms (masts carry location/rotation) so UE gets world-space meshes.
if ship:
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

fbx_path = os.path.join(OUT, "galleon_hull_decks.fbx")
bpy.ops.export_scene.fbx(
    filepath=fbx_path,
    use_selection=True,
    apply_unit_scale=True,
    apply_scale_options="FBX_SCALE_ALL",
    use_mesh_modifiers=True,
    mesh_smooth_type="OFF",
    axis_forward="-Z",
    axis_up="Y",
    object_types={"MESH"},
)
print(f"FBX saved: {fbx_path} ({os.path.getsize(fbx_path)} bytes)")

glb_path = os.path.join(OUT, "galleon_hull_decks.glb")
bpy.ops.export_scene.gltf(filepath=glb_path, export_format="GLB", use_selection=True, export_apply=True)
print(f"GLB saved: {glb_path} ({os.path.getsize(glb_path)} bytes)")

blend_path = os.path.join(OUT, "Galleon_Blockout.blend")
bpy.ops.wm.save_as_mainfile(filepath=blend_path)
print(f"BLEND saved: {blend_path} ({os.path.getsize(blend_path)} bytes)")
print("GALLEON_BUILD_OK")
