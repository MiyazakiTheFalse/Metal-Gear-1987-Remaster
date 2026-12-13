"""Exercise the same C++ geometry used by the Unreal components."""
import math
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


@unittest.skipUnless(shutil.which("g++"), "C++ compiler unavailable")
class FoundryGeometry(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(directory.cleanup)
        exe = Path(directory.name) / "foundry"
        subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                        Path(__file__).with_name("foundry_preview.cpp"), "-o", exe], check=True)
        cls.closed = subprocess.check_output([exe], text=True).splitlines()
        cls.opened = subprocess.check_output([exe, "open"], text=True).splitlines()

    def test_suit_lofts(self):
        layers = [line.split()[2:] for line in self.closed if line.startswith("M ")]
        self.assertGreater(len(layers), 100)
        for layer in layers:
            self.assertEqual(len(layer) % (24 * 3), 0)
            self.assertGreaterEqual(len(layer), 144)
            self.assertTrue(all(math.isfinite(float(v)) for v in layer))
            heights = list(map(float, layer[2::72]))
            self.assertTrue(all(a < b for a, b in zip(heights, heights[1:])))

    def test_panel_lifecycle(self):
        self.assertLess(len(self.opened), len(self.closed))
        for line in set(self.closed) - set(self.opened):
            kind, _, x, *_ = line.split()
            self.assertEqual(kind, "B")
            self.assertLess(abs(float(x) + 300), 30)

    def test_positive_geometry(self):
        for line in self.closed:
            if line.startswith("B "):
                self.assertTrue(all(float(v) > 0 for v in line.split()[5:8]))
        self.assertEqual(sum(line.startswith("L ") and line.endswith(" 1")
                             for line in self.closed), 3)
