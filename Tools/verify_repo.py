#!/usr/bin/env python3
"""Validate repository metadata and authored automation without importing Unreal."""
import ast
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
project = json.loads((ROOT / "Brackwater.uproject").read_text())
assert project["EngineAssociation"] == "5.7"
for module in project["Modules"]:
    assert (ROOT / "Source" / module["Name"] / (module["Name"] + ".Build.cs")).is_file()
for script in [*(ROOT / "Tools").rglob("*.py"), *(ROOT / "Tests").glob("*.py")]:
    ast.parse(script.read_text(), filename=str(script))
for document in ("BUILD", "VISION", "ARCHITECTURE", "STATUS", "ASSETS", "TESTING", "ENVIRONMENT"):
    assert (ROOT / "Docs" / f"{document}.md").is_file(), f"Missing documentation: {document}"
tracked = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT).decode().split("\0")
for filename in filter(None, tracked):
    assert not filename.startswith(("Binaries/", "Intermediate/", "Saved/", "build/", "Assets/Generated/")), filename
    assert Path(filename).name not in ("sudo.txt", ".env", "credentials.json"), filename
    assert (ROOT / filename).stat().st_size < 5_000_000, f"Unexpected large tracked file: {filename}"
print("Repository metadata and Python syntax validated; Unreal execution remains a separate gate.")
