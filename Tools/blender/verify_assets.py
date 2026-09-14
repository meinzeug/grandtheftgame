"""FBX round-trip verification in a clean Blender process; does not save changes."""
import hashlib
import json
from pathlib import Path
import bpy

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "Assets/Generated"
catalog = json.loads((OUT / "catalog.json").read_text())
for asset in catalog["assets"]:
    source = OUT / asset["fbx"]
    assert hashlib.sha256(source.read_bytes()).hexdigest() == asset["sha256"], f"Checksum: {asset['id']}"
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    bpy.ops.import_scene.fbx(filepath=str(source))
    render = bpy.data.objects.get(asset["id"])
    collision = bpy.data.objects.get(asset["collision"])
    assert render is not None and render.type == "MESH", f"Missing render mesh: {asset['id']}"
    assert collision is not None and collision.type == "MESH", f"Missing collision: {asset['id']}"
    assert len(collision.data.polygons) == 6, f"Expected convex box: {asset['id']}"
    assert render.data.uv_layers, f"Missing UVs after FBX import: {asset['id']}"
    for actual, expected in zip(render.dimensions, asset["bounds_m"]):
        assert abs(actual - expected) < 0.02, f"Wrong FBX units: {asset['id']}: {render.dimensions} vs {asset['bounds_m']}"
    assert render.location.length < 0.001, f"Lost ground origin: {asset['id']}"
    print(f"VERIFIED: {asset['id']}, dimensions={tuple(round(v, 3) for v in render.dimensions)}")
print(f"BRACKWATER_ROUNDTRIP_OK: {len(catalog['assets'])} assets")
