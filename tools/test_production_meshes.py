"""Original authored mesh closure, integrity, render-only runtime preference."""
import hashlib
import json
from pathlib import Path
import shutil
import tempfile
import unittest

from author_console_meshes import build
from content_catalog import ROOT,load,plan
from production_meshes import validate_sources,inspect_obj

SRC=ROOT/"unreal/MGRemaster/Source/MGRemaster/Private"

class ProductionMeshes(unittest.TestCase):
    def test_source_art_and_module_closure(self):
        selection=plan(load(),["production_mesh"])
        self.assertFalse(selection["complete"])
        ids=[m["id"] for m in selection["modules"]]
        self.assertEqual(ids,["physical_surface_art","surface","production_mesh"])
        rows=validate_sources(ROOT,selection)
        self.assertEqual(len(rows),2)
        for row,path in rows:
            self.assertEqual(build()[row["id"]],path.read_text())
            self.assertEqual(row["geometry"]["triangles"],700)
        self.assertEqual({row["id"]:row["geometry"]["max"] for row,_ in rows},
                         {"console_head_v1":[26.5,26.5,32.5],"console_pedestal_v1":[25,25,62]})
        full=plan(load(),profile="package")
        self.assertTrue(full["complete"])
        self.assertEqual(len(full["required"]),99)
        self.assertIn("/Game/Foundry/M_ConsoleHousingV1",{r["package"] for r in full["required"]})

    def test_bad_geometry_and_tamper_fail(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td)
            (root/"data").mkdir()
            shutil.copy(ROOT/"data/production_mesh_sources.json",root/"data")
            (root/"assets").mkdir()
            shutil.copytree(ROOT/"assets/production_meshes",root/"assets/production_meshes")
            mesh=root/"assets/production_meshes/console_head_v1.obj"
            mesh.write_text(mesh.read_text()+"# altered\n")
            with self.assertRaisesRegex(ValueError,"hash differs"):validate_sources(root)
            mesh.write_text("\n".join(mesh.read_text().splitlines()[:-3])+"\n")
            with self.assertRaisesRegex(ValueError,"Open or inconsistent"):inspect_obj(mesh)

    def test_actual_runtime_pair_and_fallback(self):
        code=(SRC/"MGFoundry.cpp").read_text()
        block=code.split("void DressConsole(",1)[1].split("void DressBlock(",1)[0]
        for name in ("console_pedestal_v1","console_head_v1","M_ConsoleHousingV1"):
            self.assertIn("/Game/Foundry/"+name+"."+name,block)
        self.assertIn("Finish&&ValidConsoleHousing(Pedestal,FVector(25,25,62))&&ValidConsoleHousing(Head,FVector(26.5,26.5,32.5))",block)
        self.assertIn("Foundry::ConsoleIndicators(Batch,Bars,Used)",block)
        self.assertIn("Foundry::Console<FBatch&>(Batch,Bars,Used)",block)
        self.assertIn("Foundry::Black,0,.66f,.24f",block)
        self.assertIn("Foundry::Iron,19,.55f,.42f",block)
        helper=code.split("static void AddConsoleHousing",1)[1].split("void DressConsole",1)[0]
        self.assertIn("Batch.Attach(Part)",helper)
        self.assertIn("SetCollisionEnabled(ECollisionEnabled::NoCollision)",helper)
        self.assertIn("SetCanEverAffectNavigation(false)",helper)
        self.assertNotIn("Parent->SetStaticMesh",helper)
        shader=(ROOT/"tools/build_field_material.py").read_text().split("def build_console_housing",1)[1]
        self.assertIn('"/steel_albedo_v1"',shader)
        self.assertNotIn("WorldPosition",shader)
        self.assertNotIn("MP_EMISSIVE_COLOR",shader)

if __name__=="__main__":unittest.main()
