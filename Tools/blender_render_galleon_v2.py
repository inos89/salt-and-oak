"""Render preview views of Galleon_Blockout_v2.blend (side / top / 3-4), Workbench engine.

Run: blender.exe --background Galleon_Blockout_v2.blend --python blender_render_galleon_v2.py
Output: AssetsGenerated/Ship/preview_side.png, preview_top.png, preview_3q.png
"""
import math
import os

import bpy
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(os.path.dirname(HERE), "AssetsGenerated", "Ship")
os.makedirs(OUT, exist_ok=True)

# Маркеры пушечных портов - заготовка для булевых вырезов, в превью не рендерим.
for _o in bpy.data.objects:
    if _o.name.startswith("CannonPort_"):
        _o.hide_render = True

scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "MATERIAL"
scene.render.resolution_x = 1280
scene.render.resolution_y = 720
scene.render.resolution_percentage = 100
if scene.world and scene.world.node_tree:
    bg = scene.world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.92, 0.92, 0.9, 1.0)

cam_data = bpy.data.cameras.new("PreviewCam")
cam = bpy.data.objects.new("PreviewCam", cam_data)
scene.collection.objects.link(cam)
scene.camera = cam

def look_at(obj, point):
    direction = Vector(point) - obj.location
    obj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()

def render(name):
    path = os.path.join(OUT, name)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print(f"RENDERED {path} ({os.path.getsize(path)} bytes)")

# Side orthographic (как верхний вид на референсе: нос вправо).
cam_data.type = "ORTHO"; cam_data.ortho_scale = 62
cam.location = (1, -70, 9); cam.rotation_euler = (math.radians(90), 0, 0)
render("preview_side.png")

# Top orthographic.
cam.location = (1, 0, 80); cam.rotation_euler = (0, 0, 0)
render("preview_top.png")

# Close-up of the midship gun ports (port side).
cam_data.type = "ORTHO"; cam_data.ortho_scale = 7
cam.location = (0, -16, 0.7); cam.rotation_euler = (math.radians(90), 0, 0)
render("preview_ports.png")

# Perspective 3/4 from starboard-bow.
cam_data.type = "PERSP"; cam_data.lens = 35
cam.location = (42, -44, 24); look_at(cam, (0, 0, 4))
render("preview_3q.png")

print("GALLEON_V2_RENDER_OK")
