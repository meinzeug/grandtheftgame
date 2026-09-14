#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_root"
action="${1:-test}"
case "$action" in
  setup|play|editor|test|smoke|package)
    exec python3 Tools/godot/run.py "$action"
    ;;
  configure) cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug ;;
  build)
    exec python3 Tools/godot/run.py build
    ;;
  core-test)
    cmake -S . -B build-core -DBW_BUILD_CLIENT=OFF -DCMAKE_BUILD_TYPE=Debug
    cmake --build build-core --parallel 6
    ctest --test-dir build-core --output-on-failure
    ;;
  dev-client)
    python3 Tools/world/generate.py --check
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel 6
    exec ./build/brackwater_dev
    ;;
  assets)
    blender --background --factory-startup --python-exit-code 1 --python Tools/blender/generate_assets.py
    blender --background --factory-startup --python-exit-code 1 --python Tools/blender/verify_assets.py
    ;;
  doctor) python3 Tools/doctor.py ;;
  *) echo "Usage: Tools/dev.sh {setup|build|test|play|editor|smoke|package|assets|doctor|core-test|dev-client}" >&2; exit 2 ;;
esac
