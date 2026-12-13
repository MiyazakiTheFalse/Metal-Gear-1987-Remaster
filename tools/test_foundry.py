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
        cls.exe = exe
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

    def model(self, mode):
        output = subprocess.check_output([self.exe, mode], text=True)
        return [(row.split()[1], list(map(float, row.partition("|")[0].split()[2:])))
                for row in output.splitlines() if row.startswith(("M ", "I "))]

    def test_confiscation_removes_pack_and_keeps_uniform(self):
        full, light = self.model("equipped"), self.model("seized")
        def back(parts):
            return min(x for _, v in parts for x, z in zip(v[::3], v[2::3]) if 10 < z < 46)
        self.assertLess(back(full), -22)
        self.assertGreater(back(light), -14)
        self.assertNotIn("ffa22c", {c for c, _ in light})
        # Compare the underlying shirt and hair. The detachable pack
        # and retention straps share the shirt's olive finish.
        def retained(parts):
            return [v for c, v in parts if c == "292322" or
                    (c == "485849" and min(v[2::3]) < 0 and max(v[2::3]) > 44)]
        self.assertGreater(len(retained(full)), 1)
        self.assertEqual(retained(full), retained(light))

    def test_role_materials(self):
        def colours(mode):
            return {colour for colour, _ in self.model(mode)}
        self.assertIn("356da0", colours("prisoner"))
        self.assertNotIn("485849", colours("prisoner"))
        self.assertIn("72e2da", colours("patrol"))
        for state in ("prisoner", "seized", "equipped"):
            self.assertNotIn("72e2da", colours(state))

    def test_recovery_is_head_first_with_fixed_feet(self):
        before, look, after = map(self.model, ("prisoner", "look", "alert"))
        def layers(model, colour):
            return [v for c, v in model if c == colour]
        self.assertEqual(layers(before, "356da0"), layers(look, "356da0"))
        self.assertNotEqual(layers(before, "292322"), layers(look, "292322"))
        self.assertNotEqual(layers(look, "356da0"), layers(after, "356da0"))
        def feet(model):
            return [v for _, v in model if max(v[2::3]) < -67]
        self.assertTrue(feet(before))
        self.assertEqual(feet(before), feet(after))
        self.assertLess(max(max(v[2::3]) for _, v in before),
                        max(max(v[2::3]) for _, v in after))

    def test_fitted_surfaces_and_materials(self):
        for mode in ("seized", "equipped", "prisoner", "patrol"):
            output = subprocess.check_output([self.exe, mode], text=True)
            lines = iter(output.splitlines())
            indexed = 0
            for line in lines:
                if not line.startswith(("I ", "M ")):
                    continue
                xyz, _, triangles = line[9:].partition("|")
                positions = list(map(float, xyz.split()))
                self.assertTrue(all(map(math.isfinite, positions)))
                count = len(positions) // 3
                paint = next(lines).split()
                self.assertEqual(paint[0], "C")
                self.assertEqual(len(paint) - 1, count * 4)
                self.assertTrue(all(0 <= v <= 1 for v in map(float, paint[1:])))
                if line.startswith("I "):
                    indexed += 1
                    indices = list(map(int, triangles.split()))
                    self.assertEqual(len(indices) % 3, 0)
                    self.assertEqual(set(indices), set(range(count)))
                    for i in range(0, len(indices), 3):
                        a, b, c = [positions[3*j:3*j+3] for j in indices[i:i+3]]
                        x, y, z = (p-q for p, q in zip(b, a))
                        u, v, w = (p-q for p, q in zip(c, a))
                        self.assertGreater((y*w-z*v)**2+(z*u-x*w)**2+(x*v-y*u)**2, 1.e-20)
            self.assertEqual(indexed, 2 if mode == "patrol" else 6)

    def test_review_rig(self):
        import json
        import struct
        asset = Path(__file__).resolve().parents[1] / "assets" / "FieldStudy.glb"
        raw = asset.read_bytes()
        magic, version, size, length, chunk = struct.unpack_from("<4sIII4s", raw)
        self.assertEqual((magic, version, size, chunk), (b"glTF", 2, len(raw), b"JSON"))
        doc = json.loads(raw[20:20+length])
        self.assertEqual(len(doc["skins"][0]["joints"]), 18)
        self.assertEqual({a["name"] for a in doc["animations"]}, {"Walk in place", "Breathe"})
        self.assertTrue(all("WEIGHTS_0" in p["attributes"] for p in doc["meshes"][0]["primitives"]))
