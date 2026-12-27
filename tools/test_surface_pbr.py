"""Data and integration checks without claiming Unreal compilation."""
import math
import struct
import tempfile
import unittest
import zlib
from pathlib import Path

from generate_surface_pbr import (SIZE, STRENGTH, SURFACES, generate, normal_name,
                                  orm_name, normal_pixels, png_rgb, height_field)

ROOT = Path(__file__).resolve().parents[1]


def read_png(path):
    data = path.read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    offset, image = 8, b""
    while offset < len(data):
        length, name = struct.unpack_from(">I4s", data, offset)
        payload = data[offset+8:offset+8+length]
        crc, = struct.unpack_from(">I", data, offset+8+length)
        assert crc == zlib.crc32(name+payload) & 0xffffffff
        if name == b"IHDR":
            width, height, bits, colour, *_ = struct.unpack(">IIBBBBB", payload)
            assert width == height and bits == 8 and colour == 2
        if name == b"IDAT":
            image += payload
        offset += length+12
    raw = zlib.decompress(image)
    stride = width*3+1
    assert len(raw) == height*stride
    assert all(raw[i] == 0 for i in range(0, len(raw), stride))
    return width, b"".join(raw[i+1:i+stride] for i in range(0, len(raw), stride))


class SurfacePBR(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.maps = generate(cls.temp.name)

    @classmethod
    def tearDownClass(cls):
        cls.temp.cleanup()

    def test_map_inventory_and_budget(self):
        self.assertEqual(len(self.maps), 9)
        self.assertEqual(SIZE, 512)
        self.assertEqual(len({row[0] for row in SURFACES.values()}), 3)
        self.assertEqual(set(self.maps), {normal_name(f) for f in STRENGTH} |
                         {orm_name(m) for m in SURFACES})
        for record in self.maps.values():
            size, pixels = read_png(Path(record["path"]))
            self.assertEqual((size, len(pixels)), (SIZE, SIZE*SIZE*3))

    def test_packed_physical_channels(self):
        for material, (_, _, (lo, hi), metal, _) in SURFACES.items():
            _, pixels = read_png(Path(self.maps[orm_name(material)]["path"]))
            self.assertEqual(set(pixels[::3]), {255})
            self.assertEqual(set(pixels[2::3]), {metal*255})
            rough = pixels[1::3]
            self.assertGreaterEqual(min(rough), round(lo*255))
            self.assertLessEqual(max(rough), round(hi*255))
            self.assertGreater(len(set(rough)), 10)
        self.assertEqual(SURFACES["M_Steel"][3], 1)
        self.assertEqual(SURFACES["M_PaintedSteel"][3], 0)
        self.assertEqual(SURFACES["M_Rust"][3], 0)

    def test_normal_maps_are_subtle_and_normalised(self):
        for family in STRENGTH:
            _, pixels = read_png(Path(self.maps[normal_name(family)]["path"]))
            self.assertGreater(len(set(pixels[::3])), 12)
            self.assertGreater(min(pixels[2::3]), 218)
            for index in range(0, len(pixels), 3*47):
                n = [2*c/255-1 for c in pixels[index:index+3]]
                self.assertAlmostEqual(math.sqrt(sum(c*c for c in n)), 1, delta=.012)

    def test_periodic_gradient_crosses_boundary(self):
        size = 64
        # Shift the input horizontally by one pixel, including the wrap seam.
        height = height_field("concrete", size)
        shifted = [height[y*size+(x-1)%size] for y in range(size) for x in range(size)]
        original = normal_pixels(height, size, 1.0)
        actual = normal_pixels(shifted, size, 1.0)
        expected = b"".join(original[(y*size+(x-1)%size)*3:(y*size+(x-1)%size)*3+3]
                            for y in range(size) for x in range(size))
        self.assertEqual(actual, expected)

    def test_deterministic_recipe_and_png(self):
        first = normal_pixels(height_field("steel", 128), 128, STRENGTH["steel"])
        second = normal_pixels(height_field("steel", 128), 128, STRENGTH["steel"])
        self.assertEqual(png_rgb(128, first), png_rgb(128, second))

    def test_engine_import_and_graph_contract(self):
        s = (ROOT/"tools/prepare_surface_materials.py").read_text()
        for term in ("TC_NORMALMAP", "TC_MASKS", '"srgb": kind == "colour"',
                     "SAMPLERTYPE_COLOR", "SAMPLERTYPE_NORMAL", "SAMPLERTYPE_MASKS",
                     "TMGS_FROM_TEXTURE_GROUP", "MATUSAGE_INSTANCED_STATIC_MESHES",
                     'output(orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)',
                     'output(orm, "G", unreal.MaterialProperty.MP_ROUGHNESS)',
                     'output(orm, "B", unreal.MaterialProperty.MP_METALLIC)',
                     'output(normal, "RGB", unreal.MaterialProperty.MP_NORMAL)',
                     '"shader_verified": False', '"replace_existing": False',
                     'MaterialExpressionPerInstanceCustomData', 'MaterialExpressionVertexInterpolator'):
            self.assertIn(term, s)
        self.assertIn('prepare(repo, project)', (ROOT/"tools/prepare_unreal_content.py").read_text())

    def test_foundry_selects_distinct_finishes_before_registration(self):
        s = (ROOT/"unreal/MGRemaster/Source/MGRemaster/Private/MGFoundry.cpp").read_text()
        for finish, mat in (("Stone", "M_Concrete"), ("Iron", "M_PaintedSteel"),
                            ("Rust", "M_Rust"), ("Zinc", "M_Steel")):
            self.assertIn('I==Foundry::'+finish+'\n                ? TEXT("/Game/ProductionArt/Materials/'+mat, s)
        self.assertLess(s.index("SetNumCustomDataFloats(1)"), s.index("Group->AddInstances"))
        self.assertLess(s.index("Group->SetCustomDataValue(Index,0,Metres,false)"),
                        s.index("Group->RegisterComponent()"))
        self.assertIn("Group->SetCollisionEnabled(ECollisionEnabled::NoCollision)", s)


if __name__ == "__main__":
    unittest.main()
