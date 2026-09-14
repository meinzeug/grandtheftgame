"""Render the authored Kestrel mesh with Blender Cycles CPU for art inspection."""
from pathlib import Path
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
bpy.ops.wm.open_mainfile(filepath=str(ROOT / "Assets/Generated/SM_Kestrel.blend"))
for obj in bpy.data.objects:
    if obj.name.startswith("UCX_"):
        obj.hide_render = True
bpy.ops.mesh.primitive_plane_add(size=200)
floor = bpy.context.object
floor.name = "PreviewGround"
mat = bpy.data.materials.new("PreviewGround")
mat.diffuse_color = (0.06, 0.09, 0.10, 1)
floor.data.materials.append(mat)
bpy.ops.object.camera_add(location=(7, -8, 5))
camera = bpy.context.object
camera.rotation_euler = (Vector((0, 0, 0.9)) - camera.location).to_track_quat("-Z", "Y").to_euler()
camera.data.type = "ORTHO"
camera.data.ortho_scale = 7.5
bpy.context.scene.camera = camera
for position, energy, size in [((2, -5, 8), 1700, 6), ((-5, 1, 5), 1400, 5), ((3, 5, 4), 1000, 4)]:
    bpy.ops.object.light_add(type="AREA", location=position)
    light = bpy.context.object
    light.data.energy = energy
    light.data.shape = "DISK"
    light.data.size = size
    light.rotation_euler = (Vector((0, 0, 0.5)) - light.location).to_track_quat("-Z", "Y").to_euler()
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.samples = 24
scene.cycles.use_denoising = False
scene.render.resolution_x = 960
scene.render.resolution_y = 640
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.world.color = (0.2, 0.2, 0.2)
(ROOT / "artifacts").mkdir(exist_ok=True)
scene.render.filepath = str(ROOT / "artifacts/kestrel.png")
bpy.ops.render.render(write_still=True)
