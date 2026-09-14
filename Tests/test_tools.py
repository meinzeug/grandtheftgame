import os
import hashlib
import importlib.util
from pathlib import Path
import subprocess
import sys
import unittest
import tempfile
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("godot_tools", ROOT / "Tools/godot/run.py")
godot_tools = importlib.util.module_from_spec(spec)
spec.loader.exec_module(godot_tools)


class GodotToolchainTests(unittest.TestCase):
    def test_verified_download_is_reused_without_network(self):
        with tempfile.TemporaryDirectory() as folder:
            cached = Path(folder) / "engine.zip"
            cached.write_bytes(b"verified fixture")
            checksum = hashlib.sha256(cached.read_bytes()).hexdigest()
            with mock.patch.object(godot_tools.urllib.request, "urlopen") as network:
                godot_tools.download("https://invalid.example/engine.zip", cached, checksum)
                network.assert_not_called()

    def test_corrupt_download_does_not_replace_existing_file(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "source.zip"
            source.write_bytes(b"truncated archive")
            cached = Path(folder) / "engine.zip"
            cached.write_bytes(b"old local archive")
            with self.assertRaisesRegex(SystemExit, "checksum mismatch"):
                godot_tools.download(source.as_uri(), cached, "0" * 64)
            self.assertEqual(cached.read_bytes(), b"old local archive")
            self.assertFalse(cached.with_suffix(".download").exists())

    def test_success_marker_does_not_hide_shutdown_failure(self):
        # Regresses the debug-bindings/release-template crash after mission success.
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(godot_tools, "ROOT", Path(folder)):
            with self.assertRaisesRegex(SystemExit, "Failed"):
                godot_tools.checked([sys.executable, "-c", "print('MISSION_PASS'); raise SystemExit(9)"],
                                    "shutdown", "MISSION_PASS")
            self.assertIn("MISSION_PASS", (Path(folder) / "artifacts/shutdown.log").read_text())

    def test_script_error_is_failure_even_with_zero_exit_status(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.object(godot_tools, "ROOT", Path(folder)):
            with self.assertRaisesRegex(SystemExit, "Failed"):
                godot_tools.checked([sys.executable, "-c", "print('SCRIPT ERROR: missing asset')"], "script")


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
