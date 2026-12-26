"""Engine-independent geometry and runtime wiring regression checks."""
import math
import json
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal/MGRemaster/Content/Python"))
from crouch_gait import CrouchGait, LEGS, compose, dot, length, qmul, rotate, sub, unit


def qz(angle):
    return (0, 0, math.sin(angle/2), math.cos(angle/2))


def fixture():
    # Generic metre-sized, Y-up biped fixture; no commercial character data.
    p = {"pelvis": ((0, .55, 0), qz(-.24))}
    for side, lateral in (("L", -.12), ("R", .12)):
        p[f"thigh_{side}"] = ((0, -.01, lateral), qz(1.2))
        p[f"shin_{side}"] = ((0, -.4, 0), qz(-1.9))
        p[f"foot_{side}"] = ((0, -.4, 0), qz(.94))
    standing = {"pelvis": ((0, .90, 0), qz(0))}
    return p, standing


class GaitGeometry(unittest.TestCase):
    def test_two_foot_contacts_and_limb_length(self):
        pose, stand = fixture()
        g = CrouchGait(pose, stand)
        for i in range(241):
            phase = i/240
            key = g.frame(phase)
            for j, (names, hip, knee, ankle) in enumerate(g.legs):
                actual = (pose["pelvis"][0], key["pelvis"])
                for name in names:
                    self.assertAlmostEqual(length(key[name]), 1.0, places=7)
                    actual = compose(actual, (pose[name][0], key[name]))
                target = g._target(ankle[0], phase+j*.5)
                self.assertLess(length(sub(actual[0], target)), 1e-6)
                self.assertAlmostEqual(abs(dot(actual[1], ankle[1])), 1., places=7)
                if (phase+j*.5)%1 < .5:
                    self.assertAlmostEqual(dot(sub(actual[0], ankle[0]), g.up), 0., places=7)
                else:
                    self.assertGreaterEqual(dot(sub(actual[0], ankle[0]), g.up), -1e-7)

    def test_loop_and_contact_cadence(self):
        pose, stand = fixture()
        g = CrouchGait(pose, stand)
        for name in g.frame(0):
            self.assertAlmostEqual(abs(dot(g.frame(0)[name], g.frame(1)[name])), 1.)
        for _, _, _, ankle in g.legs:
            a = g._target(ankle[0], .1)
            b = g._target(ankle[0], .2)
            self.assertAlmostEqual(dot(sub(b, a), g.forward), -.1*g.travel_per_cycle)

    def test_coordinate_basis_independent(self):
        pose, stand = fixture()
        turn = unit((.70710678118, 0, 0, .70710678118))
        # Rotate the pelvis-parent coordinate system from Y-up to Z-up;
        # child-local transforms are unchanged.
        converted = dict(pose)
        converted["pelvis"] = (rotate(turn, pose["pelvis"][0]), qmul(turn, pose["pelvis"][1]))
        converted_stand = {"pelvis": (rotate(turn, stand["pelvis"][0]), qmul(turn, stand["pelvis"][1]))}
        a, b = CrouchGait(pose, stand), CrouchGait(converted, converted_stand)
        self.assertAlmostEqual(a.travel_per_cycle, b.travel_per_cycle)
        for phase in (.0, .23, .51, .87, 1.):
            for name in LEGS[0] + LEGS[1]:
                self.assertAlmostEqual(abs(dot(a.frame(phase)[name], b.frame(phase)[name])), 1., places=6)


    def test_supplied_source_crouch_positions_are_reachable(self):
        path = ROOT / "unreal/MGRemaster/Content/SourceAssets/Characters/snake.glb"
        data = path.read_bytes()
        size = struct.unpack_from("<I", data, 12)[0]
        meta = json.loads(data[20:20+size].rstrip(b"\0 "))
        buffer = data[28+size:]
        def read_pose(clip):
            pose = {node["name"]: (tuple(node.get("translation", [0,0,0])),
                                   tuple(node.get("rotation", [0,0,0,1])))
                    for node in meta["nodes"]}
            animation = next(a for a in meta["animations"] if a["name"] == clip)
            for channel in animation["channels"]:
                target = channel["target"]
                name, prop = meta["nodes"][target["node"]]["name"], target["path"]
                accessor = meta["accessors"][animation["samplers"][channel["sampler"]]["output"]]
                view = meta["bufferViews"][accessor["bufferView"]]
                offset = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
                if prop == "translation":
                    pose[name] = (struct.unpack_from("<3f", buffer, offset), pose[name][1])
                elif prop == "rotation":
                    pose[name] = (pose[name][0], unit(struct.unpack_from("<4f", buffer, offset)))
            return pose
        for clip in ("Crouch", "CrouchAim"):
            with self.subTest(clip=clip):
                gait = CrouchGait(read_pose(clip), read_pose("Idle"))
                self.assertGreater(gait.travel_per_cycle, .5)
                for frame in range(241):
                    gait.frame(frame/240)

    def test_degenerate_pose_rejected(self):
        pose, stand = fixture()
        with self.assertRaises(ValueError):
            CrouchGait(pose, pose)


class GaitIntegrationContract(unittest.TestCase):
    def test_material_repair_only_for_verified_import_slots(self):
        importer = (ROOT / "unreal/MGRemaster/Content/Python/import_field_character_glbs.py").read_text()
        self.assertIn("mesh.has_vertex_colors()", importer)
        self.assertIn('not report.get("native_has_vertex_colours")', importer)
        self.assertIn('row["material"] not in (expected, generated)', importer)
        self.assertIn("unreal.MaterialExpressionVertexColor", importer)
        self.assertIn('report["repair_status"] = "preserved_non_import_material"', importer)

    def test_existing_sources_not_overwritten_and_fallback(self):
        script = (ROOT / "unreal/MGRemaster/Content/Python/prepare_crouch_gait.py").read_text()
        cpp = (ROOT / "unreal/MGRemaster/Source/MGRemaster/Private/MGPlayerCharacter.cpp").read_text()
        self.assertIn("LIB.duplicate_asset(source_path, target)", script)
        self.assertIn('LIB.get_metadata_tag(clip, TAG) != VERSION', script)
        self.assertIn('clip.set_editor_property("enable_root_motion", False)', script)
        for name in ("CrouchWalk", "CrouchAimWalk"):
            self.assertIn(name, script)
            self.assertIn(f"AS_Snake_{name}_GeneratedV1", cpp)
        self.assertIn("bCrouchGaitMoving ? 10.0 : 22.0", cpp)
        self.assertIn("Gait ? Gait : LoadObject<UAnimSequence>", cpp)
        self.assertIn("Speed / 100.0", cpp)


if __name__ == "__main__":
    unittest.main()
