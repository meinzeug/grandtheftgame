#!/usr/bin/env python3
"""Validate authored project metadata, automation and repository hygiene."""
import ast
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
project = json.loads((ROOT / "Brackwater.uproject").read_text())
# Legacy Unreal sources are retained, but are not a build dependency.
assert project["EngineAssociation"] == "5.7"
for module in project["Modules"]:
    assert (ROOT / "Source" / module["Name"] / (module["Name"] + ".Build.cs")).is_file()
godot = (ROOT / "Game/project.godot").read_text()
assert 'run/main_scene="res://Scenes/main.tscn"' in godot
assert (ROOT / "Game/Scenes/main.tscn").is_file()
assert (ROOT / "Game/brackwater.gdextension").is_file()
assert json.loads((ROOT / "Tools/godot/toolchain.json").read_text())["version"] == "4.7.2"
for script in [*(ROOT / "Tools").rglob("*.py"), *(ROOT / "Tests").glob("*.py")]:
    ast.parse(script.read_text(), filename=str(script))
for document in ("BUILD", "VISION", "ARCHITECTURE", "STATUS", "ASSETS", "TESTING", "ENVIRONMENT"):
    assert (ROOT / "Docs" / f"{document}.md").is_file(), f"Missing documentation: {document}"
tracked = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT).decode().split("\0")
for filename in filter(None, tracked):
    assert not filename.startswith(("Binaries/", "Intermediate/", "Saved/", "build/", "Assets/Generated/", "Game/.godot/", "Game/bin/", "Game/Generated/", "artifacts/")), filename
    assert Path(filename).name not in ("sudo.txt", ".env", "credentials.json"), filename
    assert (ROOT / filename).stat().st_size < 5_000_000, f"Unexpected large tracked file: {filename}"
print("Godot project metadata, retained legacy sources and Python syntax validated.")
