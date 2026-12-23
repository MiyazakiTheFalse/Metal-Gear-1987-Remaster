"""Original authored mesh closure, integrity, render-only runtime preference."""
from pathlib import Path
import shutil
import tempfile
import unittest

from author_camera_meshes import build as cameras
from author_works_meshes import build as works
from author_console_meshes import build
from author_industrial_meshes import build as industrial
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
        expected={**build(),**industrial(),**cameras(),**works()}
        self.assertEqual({r["id"] for r,_ in rows},set(expected))
        self.assertEqual(len(rows),13)
        sizes={"console_head_v1":([26.5,26.5,32.5],700),
               "console_pedestal_v1":([25,25,62],700),
               "shutter_fold_v1":([26.5,200,12],476),
               "cover_baffle_v1":([110,110,100],828),
               "freight_case_v1":([150,110,90],748),
               "lamp_tray_v1":([80,4,14],308),
               "camera_mount_v1":([16,9.5,14.875],896),
               "camera_hood_v1":([19,11.5,11],968),
               "camera_optic_v1":([3.25,7.2,7.2],956),
               "works_shutter_v1":([24,140,190],980),
               "crew_cabinet_v1":([55,90,98],988),
               "stores_bin_v1":([90,35,60],860),
               "shift_locker_v1":([34.5,15,98],748)}
        for row,path in rows:
            self.assertEqual(expected[row["id"]],path.read_text())
            self.assertEqual((row["geometry"]["max"],row["geometry"]["triangles"]),sizes[row["id"]])
        full=plan(load(),profile="package")
        self.assertTrue(full["complete"])
        self.assertEqual(len(full["required"]),115)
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

    def test_uv_and_unused_extents_are_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            path=Path(td)/"test.obj"
            data=industrial()["shutter_fold_v1"]
            bad=data.splitlines()
            i=next(i for i,line in enumerate(bad) if line.startswith("vt "))
            bad[i+1]=bad[i]
            path.write_text("\n".join(bad))
            with self.assertRaisesRegex(ValueError,"Collapsed UV"):inspect_obj(path)
            path.write_text(data+"v 500 500 500\n")
            with self.assertRaisesRegex(ValueError,"Unused vertex"):inspect_obj(path)

    def test_industrial_runtime_bindings(self):
        code=(SRC/"MGFoundry.cpp").read_text()
        helper=code.split("void BuildBodies(",1)[1].split("bool Build(FVector",1)[0]
        names=["shutter_fold_v1","cover_baffle_v1","freight_case_v1","lamp_tray_v1",
               "works_shutter_v1","crew_cabinet_v1","stores_bin_v1","shift_locker_v1"]
        self.assertEqual(set(names),set(industrial())|set(works()))
        self.assertEqual([line.strip().split("/")[-1].split(".")[0] for line in helper.splitlines()
                          if 'TEXT("/Game/Foundry/' in line and "M_Console" not in line],names)
        for name in names:
            self.assertIn('"/Game/Foundry/'+name+'.'+name+'"',helper)
        for token in ("M_ConsoleHousingV1.M_ConsoleHousingV1","Skin?LoadObject<UStaticMesh>",
                      "ValidHousing(Asset,FVector(Spec.W,Spec.D,Spec.H)*.5)",
                      "Body.Fallback(*this)","Body.Fit()","Attach(Group)",
                      "SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "SetCanEverAffectNavigation(false)","AddInstances(Instances,false,false,false)"):
            self.assertIn(token,helper)
        self.assertLess(code.index("BuildBodies(Offset)"),code.index("bStaticSteelDetail&&Coastal"))
        self.assertNotIn("Parent->SetStaticMesh",helper)
        self.assertIn("Asset->GetStaticMaterials().Num()!=1",code)
        self.assertIn("Bounds.Origin.Equals(FVector::ZeroVector,.25)",code)
        self.assertIn("Bounds.BoxExtent.Equals(Extent,.25)",code)

    def test_works_owners_and_receipt_refresh(self):
        visuals=(SRC/"MGFoundry.cpp").read_text().split("void DressBlock(",1)[1]
        for tag,part in [("Shutter","Shutter"),("UniformLocker","Cabinet"),
                         ("UniformKit","Bundle"),("SpareTag","SpareTag")]:
            handler=visuals.split('Tag==TEXT("'+tag+'")',1)[1].split("else if",1)[0]
            self.assertIn("WorksArt::"+part+"(Batch",handler)
            self.assertIn("Batch.Build()",handler)
            self.assertNotIn("SetCollision",handler)
        self.assertIn("WorksArt::Shutter(Batch,Extents.X,Extents.Y,Extents.Z)",visuals)
        mission=(SRC/"MGGrayFoxMission.cpp").read_text()
        self.assertIn('MGFoundry::DressBlock(Block->GetStaticMeshComponent(),TEXT("SpareTag"))',mission)
        sync=mission.split("static void SyncSpareTag(",1)[1].split("void AMGGrayFoxMission::RefreshService()",1)[0]
        self.assertIn('SetHiddenInGame(!RescueRounds::CanTakeTag(Mission,Service),true)',sync)
        self.assertNotIn('SetVisibility',sync)
        service=mission.split("void AMGGrayFoxMission::RefreshService()",1)[1].split("}",1)[0]
        self.assertIn("SyncSpareTag(TagLocker,Flags,ServiceFlags)",service)
        action=mission.split("bool AMGGrayFoxMission::ApplyAction(",1)[1].split("switch (Action)",1)[0]
        self.assertLess(action.index("Keycards::Commit("),action.index("SyncSpareTag("))
        self.assertIn("RestoreVisualState();\n    RefreshService();",mission)

    def test_doors_and_pickups_keep_per_component_visibility(self):
        for file,state in [("MGSecurityDoor.cpp","bOpen"),("MGEquipmentPickup.cpp","bCollected")]:
            source=(SRC/file).read_text()
            self.assertIn('SetCollisionProfileName('+state+'?TEXT("NoCollision"):TEXT("BlockAll"))',source)
            self.assertIn('Mesh->SetHiddenInGame('+state+',true)',source)
            self.assertNotIn('Mesh->SetVisibility(',source)
        self.assertIn("if(Result==AwardResult::Committed)ApplyCollectedState(true)",
                      (SRC/"MGEquipmentPickup.cpp").read_text())
        self.assertIn("if(bChanged)OnAccessStateChanged(bOpen)",(SRC/"MGSecurityDoor.cpp").read_text())

    def test_encounter_identity_and_query_ownership(self):
        visuals=(SRC/"MGFoundry.cpp").read_text()
        vehicles={p.name for p in SRC.glob("*.cpp") if 'TEXT("B2Machine")' in p.read_text()}
        self.assertEqual(vehicles,{"MGB2Drainage.cpp","MGFoundry.cpp"})
        for file,roles in [("MGCowardDuck.cpp",["ProtectedContact","DetentionOpponent"]),
                           ("MGEscapeRehearsal.cpp",["PassageOpponent"]),
                           ("MGBloodyBrad.cpp",["SecurityUnit"]),("MGDesertTwo.cpp",["SurveyFrame"])]:
            code=(SRC/file).read_text()
            for role in roles:
                self.assertIn('TEXT("'+role+'")',code)
                self.assertIn('Tag==TEXT("'+role+'")',visuals)
            if "Opponent" in roles[0] or "DetentionOpponent" in roles:
                self.assertIn("ECollisionEnabled::QueryOnly",code)
                self.assertIn("SetCollisionResponseToChannel(ECC_Visibility,ECR_Block)",code)
                self.assertIn("MGFoundry::Pose(",code)
                self.assertIn("SetActorRotation(FRotator(0,180,0))",code)
        self.assertIn("MGFoundry::SetUnitPanel(A->GetStaticMeshComponent(),Exposed)",(SRC/"MGBloodyBrad.cpp").read_text())
        self.assertIn("Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision)",visuals)
        self.assertIn("Plate->SetCanEverAffectNavigation(false)",visuals)

    def test_actual_runtime_pair_and_fallback(self):
        code=(SRC/"MGFoundry.cpp").read_text()
        block=code.split("void DressConsole(",1)[1].split("void DressBlock(",1)[0]
        for name in ("console_pedestal_v1","console_head_v1","M_ConsoleHousingV1"):
            self.assertIn("/Game/Foundry/"+name+"."+name,block)
        self.assertIn("Finish&&ValidHousing(Pedestal,FVector(25,25,62))&&ValidHousing(Head,FVector(26.5,26.5,32.5))",block)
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
