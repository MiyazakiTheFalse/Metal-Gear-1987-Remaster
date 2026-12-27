"""Portable rules and source integration regressions; no claim of engine performance."""
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "unreal/MGRemaster/Source/MGRemaster/Private"
CAMPAIGN = (SOURCE / "MGGrayFoxMission.cpp").read_text(encoding="utf-8")
FREIGHT = (SOURCE / "FreightMode.cpp").read_text(encoding="utf-8")
FOUNDRY = (SOURCE / "MGFoundry.cpp").read_text(encoding="utf-8")
BATCH = (SOURCE / "MGProceduralInstances.cpp").read_text(encoding="utf-8")


class ProceduralInstancing(unittest.TestCase):
    def test_cell_rules_and_thresholds(self):
        compiler = shutil.which("g++") or shutil.which("clang++") or shutil.which("c++")
        if not compiler:
            self.skipTest("C++17 compiler unavailable")
        with tempfile.TemporaryDirectory() as temporary:
            executable = Path(temporary) / "batch-rules.exe"
            subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-I", str(SOURCE), str(ROOT / "tools/test_instance_batch_rules.cpp"),
                            "-o", str(executable)], check=True)
            subprocess.run([str(executable)], check=True)

    def test_group_compatibility_and_render_only(self):
        self.assertIn("Cell == Other && Mesh == Shape && Material == Surface && bCastShadow == Shadows", BATCH)
        self.assertIn("Source->GetNumMaterials()!=1", BATCH)
        self.assertIn("Source->GetAttachChildren().IsEmpty()", BATCH)
        self.assertIn("Group->SetCollisionEnabled(ECollisionEnabled::NoCollision)", BATCH)
        self.assertIn("Group->SetCanEverAffectNavigation(false)", BATCH)
        self.assertIn("Group->SetGenerateOverlapEvents(false)", BATCH)
        self.assertNotIn("Source->SetCollision", BATCH)
        self.assertNotIn("Source->Destroy", BATCH)
        self.assertIn("Source->SetVisibility(false,false)", BATCH)

    def test_hide_only_after_instance_count_and_world_transform_check(self):
        hide = BATCH.index("Source->SetVisibility(false,false)")
        for guard in ("Group->IsRegistered()", "Group->GetInstanceCount()!=Count",
                      "Group->GetInstanceTransform(I,Installed,true)",
                      "Installed.Equals(Batch.Sources[I]->GetComponentTransform()"):
            self.assertLess(BATCH.index(guard), hide)
        self.assertIn("Group->AddInstances(LocalTransforms,false,false,false)", BATCH)
        self.assertIn("Group->DestroyComponent()", BATCH)

    def test_immutable_call_sites_only(self):
        allowed = {"Annex3Floor", "Annex3Structure", "VentFloor", "VentStructure",
                   "VentLintel", "VentDuct", "VentExtractor", "VentThreshold"}
        calls = []
        for file in SOURCE.glob("*.cpp"):
            for line in file.read_text(encoding="utf-8").splitlines():
                if "SpawnFixedBlock(TEXT(" not in line:
                    continue
                match = re.search(r'SpawnFixedBlock\(TEXT\("([^"]+)"\)', line)
                self.assertIsNotNone(match, line)
                self.assertIn(match.group(1), allowed, line)
                prefix = line[:match.start()].strip()
                self.assertTrue(not prefix or prefix.startswith(("for(", "for (", "auto Floor=", "auto Wall=")), line)
                self.assertNotIn("return SpawnFixedBlock", line)
                calls.append(file.name)
        self.assertGreaterEqual(len(calls), 50)
        self.assertGreaterEqual(len(set(calls)), 10)
        self.assertIn("WeakWall = SpawnBlock", CAMPAIGN)
        self.assertIn('SpawnBlock(TEXT("Shutter")', CAMPAIGN)
        self.assertIn('SpawnBlock(TEXT("UniformKit")', CAMPAIGN)
        self.assertNotRegex(FREIGHT, r"(?:Basket\.Add|Receipt\s*=|Door\s*=|Platform\s*=|DockGate\s*=|Barriers\.Add)[^\n]*FixedBox\(")
        self.assertIn("Door=Box(", FREIGHT)
        self.assertIn("Platform=Box(", FREIGHT)

    def test_generation_flushed_once_per_startup_path(self):
        self.assertIn("CreateOpening();\n        MGProceduralInstances::BuildFixedVisuals(this,PendingFixedVisuals);", CAMPAIGN)
        self.assertIn("CreateGreybox();\n    MGProceduralInstances::BuildFixedVisuals(this,PendingFixedVisuals);", CAMPAIGN)
        self.assertEqual(FREIGHT.count("BuildFixedVisuals(this,PendingFixedVisuals)"), 1)
        self.assertIn('FParse::Param(FCommandLine::Get(), TEXT("MGNoFixedInstancing"))', BATCH)

    def test_movable_foundry_remains_actor_local_and_world_layer_reuses(self):
        self.assertIn("CreateVisualGroup(Parent->GetOwner(),Parts[I].Num(),bFixedWorld)", FOUNDRY)
        self.assertIn('Batch.Build(-Origin,Tag!=TEXT("LinkFloor"))', FOUNDRY)
        self.assertIn("Group->AddInstances(Parts[I],false,false,false)", FOUNDRY)
        self.assertIn('Tag==TEXT("OpeningFloor") && OpeningArtAnchor.IsValid()', CAMPAIGN)
        self.assertIn("OpeningArtAnchor=Mesh", CAMPAIGN)
        self.assertIn("if (!Group->IsRegistered() || Group->GetInstanceCount()!=Parts[I].Num()) return Rollback();", FOUNDRY)


if __name__ == "__main__":
    unittest.main()
