import copy
import importlib.util
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("worldgen", ROOT / "Tools/world/generate.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class WorldTests(unittest.TestCase):
    def setUp(self):
        self.data = json.loads((ROOT / "Data/district.json").read_text())

    def test_reproducible(self):
        self.assertEqual(module.generate(self.data), module.generate(copy.deepcopy(self.data)))

    def test_marker_in_building_rejected(self):
        self.data["pickup"] = [-135, -134]
        with self.assertRaises(ValueError):
            module.generate(self.data)

    def test_nonfinite_marker_rejected(self):
        self.data["start"] = [float("nan"), 0]
        with self.assertRaises(ValueError):
            module.generate(self.data)

    def test_density_guard(self):
        self.data["population"] = 1000000
        with self.assertRaises(ValueError):
            module.generate(self.data)

    def test_streets_clear(self):
        for b in module.generate(self.data)["buildings"]:
            for axis, extent in (("x", "sx"), ("y", "sy")):
                self.assertGreaterEqual(b[axis] % 80 - b[extent] / 2, 11)
                self.assertLessEqual(b[axis] % 80 + b[extent] / 2, 69)
