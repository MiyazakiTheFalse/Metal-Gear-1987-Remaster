"""Portable policy and source-integration gates (not native rendering tests)."""
import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PRIVATE = ROOT / "unreal/MGRemaster/Source/MGRemaster/Private"
CONFIG = ROOT / "unreal/MGRemaster/Config"


class ScenePresentation(unittest.TestCase):
    def test_quality_and_action_policy(self):
        compiler = os.environ.get("CXX") or shutil.which("g++") or shutil.which("clang++")
        if not compiler:
            self.skipTest("C++17 compiler unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / ("presentation.exe" if os.name == "nt" else "presentation")
            subprocess.run([compiler,"-std=c++17","-I",str(PRIVATE),
                            str(ROOT/"tools/test_scene_presentation.cpp"),"-o",str(exe)],check=True)
            result = subprocess.run([str(exe)],check=True, text=True,capture_output=True)
            self.assertIn("10368 presentation policy combinations passed",result.stdout)

    def test_reflections_and_fog_tiers(self):
        engine=(CONFIG/"DefaultEngine.ini").read_text()
        self.assertIn("r.ReflectionMethod=2",engine)
        self.assertIn("r.SupportGlobalClipPlane=False",engine)
        self.assertIn("r.DynamicGlobalIlluminationMethod=0",engine)
        tiers=(CONFIG/"DefaultScalability.ini").read_text()
        for i in range(4):
            self.assertIn(f"[ReflectionQuality@{i}]\nr.SSR.Quality={i}",tiers)
            self.assertIn(f"[ShadowQuality@{i}]\nr.VolumetricFog={int(i>=2)}",tiers)

    def test_one_controller_per_mode_and_fail_clear(self):
        scene=(PRIVATE/"MGScenePresentation.cpp").read_text()
        for name in ("MGRemasterGameMode.cpp","FreightMode.cpp"):
            self.assertEqual((PRIVATE/name).read_text().count("AMGScenePresentation::Install(GetWorld())"),1)
        for term in ("TActorIterator<AMGScenePresentation>", "MGNoScenePresentation",
                     "FApp::CanEverRender()", "Grade->bUnbound=true",
                     "Fog->SetFogDensity(0.f)", "Fog->SetVisibility(false)",
                     "CurrentDensity,Style.FogDensity", "):0.f;",
                     "Light->SetCastVolumetricShadow(false)",
                     "WantsClearPresentation()", "LineTraceTestByChannel",
                     "S.MotionBlurAmount=0.f","S.SceneFringeIntensity=0.f"):
            self.assertIn(term,scene)
        self.assertNotIn("SetActorLocation",scene)
        self.assertNotIn("SetCollision",scene)

    def test_only_approved_fixed_lights_scatter(self):
        opted=set()
        count=0
        for p in PRIVATE.glob("*.cpp"):
            src=p.read_text()
            for m in re.finditer(r"(\w+)\s*=\s*NewObject<UPointLightComponent>\([^;\n]+\);",src):
                count+=1
                name=m.group(1)
                segment=src[m.end():m.end()+1200]
                if p.name in {"MGOpeningExterior.cpp","MGRoof.cpp"}:
                    self.assertIn(f"RegisterPractical({name})",segment)
                    opted.add(p.name)
                else:
                    self.assertTrue(segment.startswith(f"{name}->SetVolumetricScatteringIntensity(0.f);"),p.name)
        self.assertEqual(opted,{"MGOpeningExterior.cpp","MGRoof.cpp"})
        self.assertGreaterEqual(count,24)

    def test_emission_is_limited_to_practical_surface(self):
        foundry=(PRIVATE/"MGFoundry.cpp").read_text()
        graph=(ROOT/"tools/prepare_surface_materials.py").read_text()
        self.assertIn('I==Foundry::Lamp\n                ? TEXT("/Game/ProductionArt/Materials/M_PracticalLamp',foundry)
        self.assertNotIn("Tint*(I==Foundry::Lamp ? 7.f : 1.f)",foundry)
        self.assertIn('if name == "M_PracticalLamp":',graph)
        self.assertEqual(graph.count("MP_EMISSIVE_COLOR"),1)
        self.assertIn('parameter_name="EmissionStrength", default_value=3.5',graph)
        self.assertIn('DirectoriesToAlwaysCook=(Path="/Game/ProductionArt/Materials")',
                      (CONFIG/"DefaultGame.ini").read_text())
