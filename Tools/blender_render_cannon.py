"""Render SM_Cannon_18pdr.blend previews: 3/4 perspective + side ortho (Workbench).

Run: blender.exe --background SM_Cannon_18pdr.blend --python blender_render_cannon.py
Output: AssetsGenerated/Ship/Modules/preview_cannon_3q.png, preview_cannon_side.png
"""
import math
import os

import bpy
from mathutils import Vector

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   "AssetsGenerated", "Ship", "Modules")
scene = bpy.context.scene
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.display.shading.color_type = "MATERIAL"
scene.render.resolution_x = 1100
scene.render.resolution_y = 800

cam_data = bpy.data.cameras.new("PreviewCam")
cam = bpy.data.objects.new("PreviewCam", cam_data)
scene.collection.objects.link(cam)
scene.camera = cam


def look_at(obj, point):
    obj.rotation_euler = (Vector(point) - obj.location).to_track_quat("-Z", "Y").to_euler()


def render(name):
    path = os.path.join(OUT, name)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print(f"RENDERED {path} ({os.path.getsize(path)} bytes)")


cam_data.type = "PERSP"; cam_data.lens = 40
cam.location = (4.6, -5.2, 2.8); look_at(cam, (0, 0.1, 0.8))
render("preview_cannon_3q.png")

cam_data.type = "ORTHO"; cam_data.ortho_scale = 4.6
cam.location = (9, 0.1, 0.9); look_at(cam, (0, 0.1, 0.9))
render("preview_cannon_side.png")
print("CANNON_RENDER_OK")
