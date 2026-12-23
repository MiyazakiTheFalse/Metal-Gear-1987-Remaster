"""Source-only production-art closure and runtime-preference tests."""
import json
import shutil
import tempfile
import unittest
from pathlib import Path
from content_catalog import ROOT, load, plan
from production_art import validate_sources

SRC=ROOT/"unreal/MGRemaster/Source/MGRemaster/Private"


class ProductionArt(unittest.TestCase):
    def test_original_inputs_and_full_closure(self):
        selected=plan(load(),profile="package")
        self.assertTrue(selected["complete"])
        files=validate_sources(ROOT,selected)
        self.assertEqual(len(files),6)
        typed={r["package"]:r["type"] for r in selected["required"]}
        self.assertTrue(all(typed[r["package"]]=="Texture2D" for r,_ in files))
        self.assertEqual(typed["/Game/Foundry/M_ConcreteDetailV1"],"MaterialInterface")
        self.assertEqual(typed["/Game/Foundry/M_SteelDetailV1"],"MaterialInterface")
        self.assertEqual(len(selected["required"]),115)
        surface=plan(load(),["surface"])
        self.assertEqual({r["package"] for r in surface["required"] if r["module"]=="physical_surface_art"},
                         {"/Game/Foundry/concrete_albedo_v1","/Game/Foundry/steel_albedo_v1",
                          "/Game/Foundry/portraits_v1","/Game/Foundry/ripstop_v1"})
        module_ids=[m["id"] for m in selected["modules"]]
        self.assertLess(module_ids.index("physical_surface_art"),module_ids.index("surface"))
        self.assertLess(module_ids.index("title_production_art"),module_ids.index("test_map"))
        self.assertEqual({r["package"] for r in plan(load(),["title_production_art"])["required"]},
                         {"/Game/Title/coast_far_v1","/Game/Title/coast_near_v1"})

    def test_wrong_asset_bytes_fail_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            (root/"data").mkdir()
            (root/"assets/production_art").mkdir(parents=True)
            shutil.copy(ROOT/"data/production_art_sources.json",root/"data/production_art_sources.json")
            for row in json.loads((root/"data/production_art_sources.json").read_text())["assets"]:
                source=ROOT/"assets/production_art"/row["file"]
                shutil.copy(source,root/"assets/production_art"/row["file"])
            altered=root/"assets/production_art/coast_far_v1.png"
            altered.write_bytes(altered.read_bytes()+b"changed")
            with self.assertRaisesRegex(ValueError,"hash changed"):
                validate_sources(root)

    def test_title_atomic_pair_preferred_with_older_fallbacks(self):
        text=(SRC/"MGPrototypeHUD.cpp").read_text()
        block=text.split("if(!bTitleTexturesChecked)",1)[1].split("const bool Reduced",1)[0]
        self.assertLess(block.index("coast_far_v1.coast_far_v1"),block.index("if(!TitleDepthFar||!TitleDepthNear)"))
        self.assertLess(block.index("coast_near_v1.coast_near_v1"),block.index("if(!TitleDepthFar||!TitleDepthNear)"))
        self.assertIn("outer_heaven_depth_far.outer_heaven_depth_far",block)
        self.assertIn("outer_heaven_depth_near.outer_heaven_depth_near",block)
        self.assertIn("DrawTexture(TitleHero",text)

    def test_concrete_uses_existing_stone_finish_only(self):
        code=(SRC/"MGFoundry.cpp").read_text()
        self.assertIn("I==Foundry::Stone&&Concrete",code)
        self.assertEqual(code.count("Finish==Foundry::Stone?LoadObject<UMaterialInterface>"),2)
        self.assertIn("bConcrete?Concrete:bSteel?Steel:Coastal?Coastal:Cube->GetMaterial(0)",code)
        self.assertIn("Group->SetCollisionEnabled(ECollisionEnabled::NoCollision)",code)
        self.assertIn("Group->SetCanEverAffectNavigation(false)",code)
        shader=(ROOT/"tools/build_field_material.py").read_text()
        self.assertIn("PixelNormalWS",shader)
        self.assertIn('build_coastal(detail="concrete")',shader)
        self.assertNotIn("MP_WORLD_POSITION_OFFSET",shader)
        self.assertNotIn("MP_OPACITY",shader)

    def test_steel_only_in_stationary_profiled_iron(self):
        code=(SRC/"MGFoundry.cpp").read_text()
        self.assertIn("bool bStaticSteelDetail=false;",code)
        self.assertIn("bStaticSteelDetail&&Coastal&&!Parts[Foundry::Iron].IsEmpty()",code)
        self.assertIn("I==Foundry::Iron&&Steel",code)
        self.assertEqual(code.count("Batch.bStaticSteelDetail="),2)
        self.assertIn('Batch.bStaticSteelDetail=true;\n        BellArt::Interior(Batch);',code)
        self.assertIn('Batch.bStaticSteelDetail=Tag!=TEXT("SortFloor");',code)
        self.assertIn('if(!Base&&Tag==TEXT("Annex3Structure")&&Finish==Foundry::Iron)',code)
        self.assertEqual(code.count("M_SteelDetailV1.M_SteelDetailV1"),2)
        self.assertIn("bConcrete?Concrete:bSteel?Steel:Coastal?Coastal:Cube->GetMaterial(0)",code)
        shader=(ROOT/"tools/build_field_material.py").read_text()
        self.assertIn('build_coastal(detail="steel")',shader)
        self.assertIn('"/steel_albedo_v1"',shader)
        self.assertIn('lo.set_editor_property("r",.90)',shader)
        self.assertIn('hi.set_editor_property("r",1.12)',shader)
        self.assertIn('binary("Min",binary("Max",modulation,lo',shader)
        self.assertNotIn("MP_NORMAL",shader)
        self.assertNotIn("MP_WORLD_POSITION_OFFSET",shader)
        self.assertNotIn("MP_OPACITY",shader)

    def test_every_registered_area_is_in_replacement_review(self):
        areas=json.loads((ROOT/"data/area_contracts.json").read_text())["areas"]
        audit=json.loads((ROOT/"data/production_art_coverage.json").read_text())
        covered=audit["areas"]
        self.assertEqual(len(covered),len({r["area_id"] for r in covered}))
        self.assertEqual({a["id"] for a in areas},{a["area_id"] for a in covered})
        self.assertTrue(all(a["status"]=="audit_required" and a["asset_review"] and a["acceptance"] for a in covered))
        self.assertFalse(any(a["status"]=="done" for a in audit["shared"]))


if __name__=="__main__":
    unittest.main()
