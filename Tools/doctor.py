#!/usr/bin/env python3
"""Read-only toolchain report. Never reads user config files or credentials."""
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def command(args):
    try:
        result = subprocess.run(args, text=True, capture_output=True, timeout=15)
        return {"exit_code": result.returncode, "output": (result.stdout + result.stderr).strip()[:12000]}
    except (FileNotFoundError, subprocess.TimeoutExpired) as error:
        return {"error": type(error).__name__}


def main():
    ue_root = os.environ.get("UE_ROOT")
    version = Path(ue_root).expanduser() / "Engine/Build/Build.version" if ue_root else None
    report = {"os": platform.platform(), "cpu_threads": os.cpu_count(),
              "memory": command(["free", "-h"]), "cpu": command(["lscpu"]),
              "free_disk_gib": round(shutil.disk_usage(ROOT).free / 2**30, 2),
              "unreal": json.loads(version.read_text()) if version and version.is_file() else "Not configured / not installed",
              "tools": {tool: command([tool, "--version"]) for tool in ("git", "g++", "clang++", "cmake", "ninja", "blender", "python3")},
              "graphics": command(["glxinfo", "-B"]), "vulkan": command(["vulkaninfo", "--summary"])}
    out = ROOT / "artifacts/environment.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    godot = Path.home() / ".local/share/brackwater/toolchains/godot-4.7.2"
    report["godot"] = command([str(godot), "--headless", "--version"])
    out.write_text(json.dumps(report, indent=2) + "\n")
    print(f"Godot: {report['godot'].get('output', 'not installed')}")
    print(f"Legacy Unreal (not required): {report['unreal']}")
    print(f"Free disk: {report['free_disk_gib']} GiB; CPUs: {report['cpu_threads']}")
    for tool, result in report["tools"].items():
        print(f"{tool}: {result.get('output', result.get('error', '')).splitlines()[0]}")
    print(f"Detailed read-only report: {out}")


if __name__ == "__main__":
    main()
