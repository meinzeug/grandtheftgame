"""Unreal Editor Python entry point, 5.7 target. Run via Tools/unreal/run.py bootstrap.

Only owns /Game/Generated. Refuses an existing map instead of replacing artist edits.
"""
import hashlib
import json
import os
from pathlib import Path

import unreal

ROOT = Path(os.environ.get("BW_PROJECT_ROOT", str(Path(unreal.Paths.project_dir()).resolve())))
WORLD = json.loads((ROOT / "Data/world.generated.json").read_text())
CATALOG = json.loads((ROOT / "Assets/Generated/catalog.json").read_text())
MAP = "/Game/Generated/Maps/MorrowQuay"
REPORT = ROOT / "artifacts/unreal-bootstrap.json"
REPORT.parent.mkdir(parents=True, exist_ok=True)
ASSETS = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
LEVEL = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if ASSETS.does_asset_exist(MAP):
    raise RuntimeError("Generated map already exists. Preserve it; move it in the Content Browser before regenerating.")


def make_material(name, rgb, emissive=False):
    path = "/Game/Generated/Materials"
    existing = unreal.load_asset(f"{path}/{name}")
    if existing:
        return existing
    material = TOOLS.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
    if not material:
        raise RuntimeError(f"Cannot create material {name}")
    color = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant3Vector)
    color.set_editor_property("constant", unreal.LinearColor(*rgb))
    unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if emissive:
        unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    roughness = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant)
    roughness.set_editor_property("r", 0.65)
    unreal.MaterialEditingLibrary.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    unreal.MaterialEditingLibrary.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


materials = {name: make_material("M_" + name, rgb, name == "Signal") for name, rgb in {
    "Teal": (0.08, 0.38, 0.32), "Ochre": (0.7, 0.40, 0.14), "Police": (0.04, 0.1, 0.23),
    "Signal": (0.2, 1.0, 0.65), "Road": (0.06, 0.08, 0.09), "Concrete": (0.35, 0.39, 0.36),
    "Glass": (0.06, 0.16, 0.19), "Water": (0.03, 0.15, 0.19)}.items()}
for i, rgb in enumerate(WORLD["district"]["palette"]):
    materials[f"Wall{i}"] = make_material(f"M_Wall{i}", rgb)

tasks = []
for entry in CATALOG["assets"]:
    source = ROOT / "Assets/Generated" / entry["fbx"]
    if hashlib.sha256(source.read_bytes()).hexdigest() != entry["sha256"]:
        raise RuntimeError(f"Asset checksum mismatch: {source.name}")
    task = unreal.AssetImportTask()
    task.filename = str(source)
    task.destination_path = "/Game/Generated/Meshes"
    task.destination_name = entry["id"]
    task.automated = True
    task.save = True
    task.replace_existing = False
    task.factory = unreal.FbxFactory()
    options = unreal.FbxImportUI()
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", True)
    options.set_editor_property("import_textures", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("automated_import_should_detect_type", False)
    options.static_mesh_import_data.set_editor_property("combine_meshes", True)
    options.static_mesh_import_data.set_editor_property("auto_generate_collision", False)
    task.options = options
    tasks.append(task)
audio_task = unreal.AssetImportTask()
audio_task.filename = str(ROOT / "Assets/Generated/A_Harbor.wav")
audio_task.destination_path = "/Game/Generated/Audio"
audio_task.destination_name = "A_Harbor"
audio_task.automated = True
audio_task.save = True
tasks.append(audio_task)
TOOLS.import_asset_tasks(tasks)
for task in tasks:
    if not task.imported_object_paths:
        raise RuntimeError(f"Import produced no asset: {task.filename}")
sound = unreal.load_asset("/Game/Generated/Audio/A_Harbor")
sound.set_editor_property("looping", True)
ASSETS.save_loaded_asset(sound)

if not LEVEL.new_level(MAP, is_partitioned_world=True):
    raise RuntimeError("Could not create partitioned map")
cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube")
count = 0


def prop(name, xyz, size, material, mesh=None):
    global count
    x, y, z = xyz
    actor = ACTORS.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x * 100, -y * 100, z * 100))
    actor.set_actor_label(name)
    component = actor.static_mesh_component
    component.set_static_mesh(mesh or cube_mesh)
    component.set_mobility(unreal.ComponentMobility.STATIC)
    if material:
        component.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(*size))
    actor.set_editor_property("is_spatially_loaded", True)
    count += 1
    return actor


# Small tiles give World Partition independently streamable source actors.
for x in range(-3, 3):
    for y in range(-3, 3):
        prop(f"Ground_{x}_{y}", (x * 80 + 40, y * 80 + 40, -0.5), (80, 80, 1), materials["Concrete"])
for axis in range(-2, 3):
    for segment in range(-3, 3):
        prop("StreetX", (axis * 80, segment * 80 + 40, 0.015), (21, 80, 0.02), materials["Road"])
        prop("StreetY", (segment * 80 + 40, axis * 80, 0.025), (80, 21, 0.02), materials["Road"])
for b in WORLD["buildings"]:
    wall = materials[f"Wall{WORLD['district']['palette'].index(b['color'])}"]
    prop(f"Building_{b['id']:03d}", (b["x"], b["y"], b["height"] / 2), (b["sx"], b["sy"], b["height"]), wall)
    prop("Roof", (b["x"], b["y"], b["height"] + 0.15), (b["sx"] + 0.6, b["sy"] + 0.6, 0.3), materials["Concrete"])
    for floor in range(1, int(b["height"] / 3.4)):
        for column in range(-2, 3):
            for side in (-1, 1):
                prop("Window", (b["x"] + column * 3, b["y"] + side * (b["sy"] / 2 + 0.06), floor * 3.4), (1.5, 0.1, 1.8), materials["Glass"])
prop("Harbor", (0, -350, -1.2), (1000, 250, 1), materials["Water"])
prop("Nila_Kiosk", (-23, -175, 0), (1, 1, 1), None, unreal.load_asset("/Game/Generated/Meshes/SM_Kiosk"))
prop("Depot_Terminal", (179, 12, 1), (1, 1.6, 2), materials["Teal"])
prop("Ivo_Printshop", (-184, 175, 2.1), (5, 8, 4.2), materials["Ochre"])
for x in range(-210, 220, 12):
    prop("Quay_Bollard", (x, -221, 0), (1, 1, 1), None, unreal.load_asset("/Game/Generated/Meshes/SM_Bollard"))
for x in (120, 135, 150):
    prop("Depot_Crate", (x, -200, 0), (1, 1, 1), None, unreal.load_asset("/Game/Generated/Meshes/SM_Crate"))
for cls in (unreal.SkyAtmosphere, unreal.SkyLight, unreal.ExponentialHeightFog):
    actor = ACTORS.spawn_actor_from_class(cls, unreal.Vector(0, 0, 0))
    actor.set_editor_property("is_spatially_loaded", False)
    if cls == unreal.SkyLight:
        actor.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        actor.light_component.set_editor_property("real_time_capture", True)
sun = ACTORS.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1000))
sun.set_editor_property("is_spatially_loaded", False)
sun.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
sun.light_component.set_editor_property("atmosphere_sun_light", True)
sun.set_actor_rotation(unreal.Rotator(-18, -35, 0), False)
start = WORLD["district"]["start"]
ACTORS.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(start[0] * 100, -start[1] * 100, 100))
if not LEVEL.save_all_dirty_levels():
    raise RuntimeError("Map save failed")
ASSETS.save_directory("/Game/Generated", only_if_is_dirty=True, recursive=True)
REPORT.write_text(json.dumps({"success": True, "map": MAP, "static_actors": count, "asset_imports": len(tasks)}, indent=2))
unreal.log(f"BRACKWATER_BOOTSTRAP_OK: {count} static actors in {MAP}")
