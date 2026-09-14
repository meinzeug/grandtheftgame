"""Run with Blender --background --factory-startup --python-exit-code 1 --python.

Own procedural blockout art. Does not load or modify an artist's existing .blend.
Exports metre-based meshes with explicit convex collision and a provenance manifest.
"""
import hashlib
import json
import math
from pathlib import Path
import random
import struct
import wave

import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Assets/Generated"
OUT.mkdir(parents=True, exist_ok=True)


def material(name, color, metallic=0, roughness=0.6):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    return m


PAINT = material("Sable_Ochre", (0.55, 0.29, 0.09), 0.5, 0.3)
TEAL = material("Port_Teal", (0.08, 0.32, 0.27), 0.3)
CONCRETE = material("Salt_Concrete", (0.38, 0.40, 0.36))
RUBBER = material("Rubber", (0.018, 0.023, 0.025))
GLASS = material("Smoked_Glass", (0.07, 0.15, 0.19), 0.65, 0.12)
METAL = material("Brushed_Metal", (0.40, 0.44, 0.45), 0.8, 0.3)
LAMP = material("Lamp_Amber", (0.95, 0.65, 0.24))


def cube(name, location, size, mat, bevel=0.04):
    bpy.ops.mesh.primitive_cube_add(size=1, location=location)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if mat:
        obj.data.materials.append(mat)
    if bevel:
        mod = obj.modifiers.new("Edge highlights", "BEVEL")
        mod.width = bevel
        mod.segments = 2
        bpy.ops.object.modifier_apply(modifier=mod.name)
    return obj


def export_asset(name, builder, collision_center, collision_size):
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    builder()
    bpy.ops.object.select_all(action="SELECT")
    bpy.context.view_layer.objects.active = bpy.context.selected_objects[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = name
    bpy.context.scene.cursor.location = (0, 0, 0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    if not obj.data.uv_layers:
        raise RuntimeError(f"{name}: missing UVs")
    obj.data.calc_loop_triangles()
    triangles = len(obj.data.loop_triangles)
    if triangles > 12000 or triangles == 0:
        raise RuntimeError(f"{name}: triangle budget violation {triangles}")
    if any(not math.isfinite(component) for vertex in obj.data.vertices for component in vertex.co):
        raise RuntimeError(f"{name}: invalid vertex")
    bounds = [round(float(v), 4) for v in obj.dimensions]
    # Every render part remains UV mapped. Atlas/unwrapping is a later production pass.
    collision = cube(f"UCX_{name}_00", collision_center, collision_size, None, 0)
    collision.hide_render = True
    collision.select_set(True)
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    fbx = OUT / f"{name}.fbx"
    bpy.ops.export_scene.fbx(filepath=str(fbx), use_selection=True, object_types={"MESH"},
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             axis_forward="-Y", axis_up="Z", bake_anim=False, add_leaf_bones=False)
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / f"{name}.blend"))
    return {"id": name, "fbx": fbx.name, "triangles": triangles,
            "bounds_m": bounds, "collision": collision.name, "units": "metres",
            "origin": "ground", "source": "Tools/blender/generate_assets.py",
            "license": "project-original", "sha256": hashlib.sha256(fbx.read_bytes()).hexdigest()}


def kestrel():
    cube("Body", (0, 0, 0.68), (4.7, 1.9, 0.85), PAINT, 0.16)
    cube("Cabin", (-0.3, 0, 1.34), (2.8, 1.70, 0.75), PAINT, 0.14)
    cube("Windshield", (1.115, 0, 1.38), (0.04, 1.44, 0.48), GLASS, 0.01)
    for side in (-1, 1):
        cube("SideWindow", (-0.3, side * 0.85, 1.39), (2.15, 0.04, 0.45), GLASS, 0.02)
        cube("Pillar", (-0.3, side * 0.89, 1.39), (0.12, 0.08, 0.55), PAINT, 0.01)
        cube("Mirror", (0.8, side * 1.02, 1.2), (0.25, 0.25, 0.18), PAINT)
        cube("Headlamp", (2.34, side * 0.6, 0.82), (0.06, 0.4, 0.22), LAMP, 0.02)
        for axle in (-1.45, 1.45):
            bpy.ops.mesh.primitive_cylinder_add(vertices=16, radius=0.4, depth=0.24,
                                                location=(axle, side * 0.94, 0.4), rotation=(math.pi/2, 0, 0))
            bpy.context.object.data.materials.append(RUBBER)
            bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.23, depth=0.25,
                                                location=(axle, side * 0.95, 0.4), rotation=(math.pi/2, 0, 0))
            bpy.context.object.data.materials.append(METAL)
    cube("Bumper", (2.36, 0, 0.5), (0.12, 1.64, 0.18), METAL)


def kiosk():
    cube("Shell", (0, 0, 1.3), (3, 4, 2.6), TEAL)
    cube("Roof", (0, 0, 2.78), (4.2, 5.2, 0.25), PAINT)
    cube("Counter", (1.51, 0, 1.4), (0.07, 2.9, 1.1), GLASS)
    cube("Shelf", (1.7, 0, 0.9), (0.7, 3.2, 0.15), METAL)


def facade():
    cube("Wall", (0, 0, 1.7), (3.4, 0.3, 3.4), CONCRETE)
    cube("Window", (0, -0.17, 1.9), (1.6, 0.06, 1.8), GLASS)
    cube("Sill", (0, -0.3, 0.94), (1.9, 0.5, 0.12), CONCRETE)
    cube("Mullion", (0, -0.23, 1.9), (0.08, 0.08, 1.8), METAL, 0.01)


def bollard():
    cube("Base", (0, 0, 0.13), (0.8, 0.8, 0.26), CONCRETE)
    cube("Post", (0, 0, 0.8), (0.35, 0.35, 1.4), METAL)
    cube("Stripe", (0, 0, 1.1), (0.37, 0.37, 0.15), LAMP, 0.01)


def crate():
    cube("Case", (0, 0, 0.6), (1.2, 0.9, 1.2), TEAL)
    for z in (0.15, 1.05):
        cube("Band", (0, 0, z), (1.24, 0.94, 0.10), METAL, 0.01)


def audio():
    # Seamless 8-second original ambience, no samples or third-party recordings.
    rate, seconds = 22050, 8
    rng = random.Random(7319)
    noise = [rng.uniform(-1, 1) for _ in range(rate * seconds)]
    samples = []
    for i, n in enumerate(noise):
        t = i / rate
        v = 0.016 * n + 0.035 * math.sin(2 * math.pi * 73.5 * t) + 0.018 * math.sin(2 * math.pi * 98 * t)
        v *= 0.8 + 0.2 * math.sin(2 * math.pi * t / seconds)
        samples.append(struct.pack("<h", int(v * 32767)))
    path = OUT / "A_Harbor.wav"
    with wave.open(str(path), "wb") as wav:
        wav.setparams((1, 2, rate, 0, "NONE", "not compressed"))
        wav.writeframes(b"".join(samples))


bpy.context.scene.unit_settings.system = "METRIC"
bpy.context.scene.unit_settings.scale_length = 1
assets = [
    export_asset("SM_Kestrel", kestrel, (0, 0, 0.88), (4.7, 1.9, 1.76)),
    export_asset("SM_Kiosk", kiosk, (0, 0, 1.5), (3, 4, 3)),
    export_asset("SM_Facade", facade, (0, 0, 1.7), (3.4, 0.6, 3.4)),
    export_asset("SM_Bollard", bollard, (0, 0, 0.8), (0.8, 0.8, 1.6)),
    export_asset("SM_Crate", crate, (0, 0, 0.6), (1.24, 0.94, 1.2)),
]
audio()
(OUT / "catalog.json").write_text(json.dumps({"schema_version": 1, "blender": bpy.app.version_string, "assets": assets}, indent=2) + "\n")
print(f"BRACKWATER_ASSETS_OK: {len(assets)} original meshes, FBX + collision + audio")
