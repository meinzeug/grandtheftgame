import os
from pathlib import Path
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]


class UnrealPrerequisiteTests(unittest.TestCase):
    def test_missing_engine_is_explicit_failure(self):
        env = dict(os.environ)
        env.pop("UE_ROOT", None)
        result = subprocess.run([sys.executable, str(ROOT / "Tools/unreal/run.py"), "build"],
                                env=env, capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("set UE_ROOT", result.stderr)

    def test_invalid_engine_path_does_not_run_build(self):
        env = dict(os.environ, UE_ROOT=str(ROOT / "Data"))
        result = subprocess.run([sys.executable, str(ROOT / "Tools/unreal/run.py"), "build"],
                                env=env, capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Invalid UE_ROOT", result.stderr)
