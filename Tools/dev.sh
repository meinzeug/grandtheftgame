#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_root"
action="${1:-test}"
case "$action" in
  configure) cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug ;;
  build|test|play|smoke)
    python3 Tools/world/generate.py --check
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
    cmake --build build --parallel 6
    case "$action" in
      test) ctest --test-dir build --output-on-failure ;;
      play) exec ./build/brackwater_dev ;;
      smoke) mkdir -p artifacts; SDL_AUDIODRIVER=dummy ./build/brackwater_dev --smoke --frames 180 --screenshot artifacts/morrow-quay.ppm ;;
    esac
    ;;
  assets)
    blender --background --factory-startup --python-exit-code 1 --python Tools/blender/generate_assets.py
    blender --background --factory-startup --python-exit-code 1 --python Tools/blender/verify_assets.py
    ;;
  doctor) python3 Tools/doctor.py ;;
  *) echo "Usage: Tools/dev.sh {configure|build|test|play|smoke|assets|doctor}" >&2; exit 2 ;;
esac
