"""Source-only regressions for modular content preparation."""
import copy
import unittest
from content_catalog import load, plan, audio_names
from generate_surveillance_audio import CUES


class ContentCatalogTests(unittest.TestCase):
    def setUp(self):
        self.manifest = load()

    def test_existing_native_paths_and_cues_preserved(self):
        old_mesh = {"floor_090", "wall_300", "door_170", "crate_120", "cover_180", "console_100"}
        old_audio = {
            "camera_warn", "camera_alarm", "camera_jam", "boss_aim", "boss_strike",
            "boss_recover", "boss_wide_aim", "boss_wide_strike", "boss_search",
            "boss_reposition", "boss_hit", "boss_defeat", "denied", "select", "menu",
            "breach", "rescue", "stun", "impact", "whoosh", "hurt", "knock_metal",
            "knock_wood", "knock_concrete"
        }
        selected = plan(self.manifest)
        paths = {r["package"] for r in selected["required"]}
        baseline = {"/Game/Maps/OuterHeavenTest", "/Game/Foundry/M_FieldSurface"}
        baseline |= {"/Game/Greybox/" + x for x in old_mesh}
        baseline |= {"/Game/Feedback/" + x for x in old_audio}
        self.assertEqual(len(baseline), 32)
        self.assertLessEqual(baseline, paths)
        self.assertEqual(set(audio_names(selected)), set(CUES))
        self.assertTrue(selected["complete"])

    def test_partial_and_full_launch(self):
        selection = plan(self.manifest, ["shoot_gunner_audio", "player_audio"])
        self.assertFalse(selection["complete"])
        self.assertEqual({m["id"] for m in selection["modules"]}, {"shoot_gunner_audio", "player_audio"})
        self.assertTrue(all(r["type"] == "SoundWave" for r in selection["required"]))
        self.assertTrue(plan(self.manifest, ["test_map"])["complete"])
        self.assertTrue(plan(self.manifest, profile="package")["complete"])
        self.assertEqual(plan(self.manifest, ["geometry", "geometry"]), plan(self.manifest, ["geometry"]))

    def test_title_assets_in_full_cook_closure(self):
        partial=plan(self.manifest,["title_art"])
        self.assertFalse(partial["complete"])
        self.assertEqual({r["type"] for r in partial["required"]},{"Texture2D"})
        self.assertEqual(len(partial["required"]),2)
        full=plan(self.manifest,profile="package")
        self.assertTrue({r["package"] for r in partial["required"]} <= {r["package"] for r in full["required"]})
    def test_equipment_catalog(self):
        selection = plan(self.manifest, ["equipment_catalog"])
        self.assertFalse(selection["complete"])
        self.assertEqual([r["package"] for r in selection["required"]],
                         ["/Game/Equipment/DT_EquipmentCatalog"])
        self.assertEqual(selection["required"][0]["type"], "DataTable")
        import csv
        from pathlib import Path
        with (Path(__file__).resolve().parents[1] / "assets/equipment/equipment_catalog.csv").open() as source:
            rows = list(csv.DictReader(source))
        ids = [r["Name"] for r in rows]
        self.assertEqual(len(ids), len(set(ids)))
        self.assertTrue({"HANDGUN", "CARD8", "BLAST_SUIT", "PARACHUTE"} <= set(ids))

    def test_order(self):
        selection = plan(self.manifest)
        positions = {m["id"]: i for i, m in enumerate(selection["modules"])}
        for m in selection["modules"]:
            self.assertTrue(all(positions[d] < positions[m["id"]] for d in m["depends"]))

    def test_unknown_cycle_duplicate_and_incomplete(self):
        for failure in ("unknown", "cycle", "duplicate", "wrong_type", "incomplete"):
            with self.subTest(failure=failure):
                m = copy.deepcopy(self.manifest)
                if failure == "unknown":
                    m["modules"][0]["depends"] = ["not_a_module"]
                elif failure == "cycle":
                    m["modules"][0]["depends"] = ["test_map"]
                elif failure == "duplicate":
                    m["required"].append(dict(m["required"][0], package=m["required"][0]["package"].lower().replace("/game/", "/Game/")))
                elif failure == "wrong_type":
                    m["required"][0]["module"] = "geometry"
                else:
                    m["profiles"]["package"] = ["geometry"]
                with self.assertRaises(ValueError):
                    plan(m)
        with self.assertRaises(ValueError):
            plan(self.manifest, ["missing"])


if __name__ == "__main__":
    unittest.main()
