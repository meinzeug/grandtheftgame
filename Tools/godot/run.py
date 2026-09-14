#!/usr/bin/env python3
"""Install pinned official tools, build, import, test, play and package BRACKWATER."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[2]
LOCK = json.loads((Path(__file__).with_name("toolchain.json")).read_text())
CACHE = Path.home() / ".local/share/brackwater/toolchains"
ENGINE = CACHE / ("godot-" + LOCK["version"])
BINDINGS = CACHE / "godot-cpp-4.5"


def digest(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def download(url, destination, checksum):
    if destination.is_file() and digest(destination) == checksum:
        return
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_suffix(".download")
    print("Downloading official tool:", url, flush=True)
    with urllib.request.urlopen(url, timeout=60) as response, temporary.open("wb") as output:
        shutil.copyfileobj(response, output, length=1024 * 1024)
    if digest(temporary) != checksum:
        temporary.unlink()
        raise SystemExit("Download checksum mismatch; refusing installation.")
    temporary.replace(destination)


def install(templates=False):
    CACHE.mkdir(parents=True, exist_ok=True)
    if not ENGINE.is_file():
        archive = CACHE / ("godot-" + LOCK["version"] + ".zip")
        download(LOCK["engine_url"], archive, LOCK["engine_sha256"])
        with zipfile.ZipFile(archive) as pack:
            ENGINE.write_bytes(pack.read(f"Godot_v{LOCK['version']}-stable_linux.x86_64"))
        ENGINE.chmod(0o755)
    actual = subprocess.check_output([str(ENGINE), "--headless", "--version"], text=True).strip()
    if not actual.startswith(LOCK["version"] + ".stable"):
        raise SystemExit(f"Unexpected engine version: {actual}")
    if not BINDINGS.exists():
        subprocess.run(["git", "clone", "--depth", "1", "--branch", LOCK["bindings_tag"], LOCK["bindings_url"], str(BINDINGS)], check=True)
    commit = subprocess.check_output(["git", "-C", str(BINDINGS), "rev-parse", "HEAD"], text=True).strip()
    if commit != LOCK["bindings_commit"]:
        raise SystemExit("Bindings checkout differs from the lock file. Preserve/review it before rebuilding.")
    if templates:
        target = CACHE / "templates-4.7.2"
        if not (target / "linux_release.x86_64").is_file():
            archive = CACHE / "templates-4.7.2.tpz"
            download(LOCK["templates_url"], archive, LOCK["templates_sha256"])
            target.mkdir(exist_ok=True)
            with zipfile.ZipFile(archive) as pack:
                for name in ("linux_debug.x86_64", "linux_release.x86_64"):
                    path = target / name
                    path.write_bytes(pack.read("templates/" + name))
                    path.chmod(0o755)
        return target
    return None


def checked(command, log_name, required=None, timeout=600):
    (ROOT / "artifacts").mkdir(exist_ok=True)
    print("Running:", log_name, flush=True)
    log = ROOT / "artifacts" / (log_name + ".log")
    try:
        result = subprocess.run([str(arg) for arg in command], cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout)
    except subprocess.TimeoutExpired as error:
        output = error.stdout or b""
        log.write_text(output.decode(errors="replace") if isinstance(output, bytes) else output)
        raise SystemExit(f"Timed out after {timeout}s: {log_name}. Inspect {log}") from error
    log.write_text(result.stdout)
    if result.returncode or "SCRIPT ERROR:" in result.stdout or "ERROR:" in result.stdout or (required and required not in result.stdout):
        print(result.stdout[-10000:])
        raise SystemExit(f"Failed {log_name}. Inspect {log}")
    print(f"PASS {log_name}: {log}", flush=True)


def prepare():
    checked([sys.executable, ROOT / "Tools/world/generate.py", "--check"], "godot-world")
    catalog = ROOT / "Assets/Generated/catalog.json"
    if not catalog.is_file():
        subprocess.run([str(ROOT / "Tools/dev.sh"), "assets"], check=True)
    data = json.loads(catalog.read_text())
    destination = ROOT / "Game/Generated"
    destination.mkdir(parents=True, exist_ok=True)
    for asset in data["assets"]:
        path = catalog.parent / asset["fbx"]
        if digest(path) != asset["sha256"]:
            raise SystemExit(f"Modified generated asset: {path}")
        shutil.copy2(path, destination / path.name)
    shutil.copy2(catalog.parent / "A_Harbor.wav", destination / "A_Harbor.wav")
    shutil.copy2(ROOT / "Data/world.generated.json", destination / "world.json")


def native_build(target="template_debug"):
    install()
    folder = ROOT / ("build-godot" if target == "template_debug" else "build-godot-release")
    checked(["cmake", "-S", ROOT, "-B", folder, "-G", "Ninja", "-DBW_BUILD_CLIENT=OFF", "-DBW_BUILD_GODOT=ON", f"-DGODOT_CPP_DIR={BINDINGS}", f"-DGODOTCPP_TARGET={target}", "-DCMAKE_BUILD_TYPE=Release"], "godot-configure-" + target)
    checked(["cmake", "--build", folder, "--parallel", "6"], "godot-build-" + target)


def build():
    native_build()
    prepare()
    checked([ENGINE, "--headless", "--editor", "--path", ROOT / "Game", "--import"], "godot-import")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=["setup", "build", "play", "editor", "test", "smoke", "package"])
    args = parser.parse_args()
    if args.action == "setup":
        install()
        print("Installed:", ENGINE)
        return
    build()
    if args.action in ("play", "editor"):
        command = [str(ENGINE), "--path", str(ROOT / "Game")]
        if args.action == "editor":
            command.append("--editor")
        raise SystemExit(subprocess.call(command))
    if args.action == "test":
        checked(["ctest", "--test-dir", ROOT / "build-godot", "--output-on-failure"], "godot-core-tests")
        checked([ENGINE, "--headless", "--path", ROOT / "Game", "--", "--mission-test"], "godot-mission", "BRACKWATER_MISSION_PASS")
    if args.action == "smoke":
        checked([ENGINE, "--path", ROOT / "Game", "--audio-driver", "Dummy", "--", "--smoke", "--frames", "90", "--screenshot", ROOT / "artifacts/godot-morrow-quay.png"], "godot-smoke", "BRACKWATER_SMOKE_PASS")
    if args.action == "package":
        native_build("template_release")
        templates = install(templates=True)
        destination = ROOT / "artifacts/Brackwater-Linux"
        destination.mkdir(parents=True, exist_ok=True)
        # Custom template files avoid installing all platforms from the 1.2 GB archive.
        preset = (ROOT / "Game/export_presets.cfg").read_text()
        for mode in ("debug", "release"):
            preset = preset.replace(f'custom_template/{mode}=""', f'custom_template/{mode}="{templates / ("linux_" + mode + ".x86_64")}"')
        local_preset = ROOT / "Game/export_presets.cfg"
        original = local_preset.read_text()
        try:
            local_preset.write_text(preset)
            checked([ENGINE, "--headless", "--path", ROOT / "Game", "--export-release", "Linux", destination / "Brackwater.x86_64"], "godot-package")
        finally:
            local_preset.write_text(original)
        checked([ENGINE, "--headless", "--path", ROOT / "Game", "--", "--licenses", destination], "godot-licenses", "BRACKWATER_LICENSES_OK")
        shutil.copy2(BINDINGS / "LICENSE.md", destination / "GODOT-CPP-LICENSE.txt")
        shutil.copy2(ROOT / "THIRD_PARTY.md", destination / "THIRD_PARTY.md")
        (destination / "README.txt").write_text(
            "BRACKWATER — Morrow Quay / Linux x86_64\n\n"
            "Start ./Brackwater.x86_64, then press Enter. Keep all package files together.\n"
            "Requires a desktop session and an OpenGL 3.3 capable driver.\n"
            "WASD: move/drive; mouse: camera; E: interact/enter/exit; Shift: sprint; Space: brake.\n"
            "LMB: fire; Q: melee; Esc: pause; R: restart; M: mute; F5/F9: checkpoint; F10: quit.\n"
            "Mission: meet Nila, collect the depot log, evade police, deliver to Ivo.\n"
            "Early playable blockout. Own original content. See bundled dependency licenses.\n")
        checked([destination / "Brackwater.x86_64", "--headless", "--", "--mission-test"], "godot-packaged-mission", "BRACKWATER_MISSION_PASS")
        print("Playable Linux package:", destination)


if __name__ == "__main__":
    main()
