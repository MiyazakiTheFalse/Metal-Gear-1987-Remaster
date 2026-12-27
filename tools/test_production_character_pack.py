import json
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

from audit_production_characters import audit, PACKAGES

ROOT = Path(__file__).resolve().parents[1]
PRIVATE = ROOT / "unreal/MGRemaster/Source/MGRemaster/Private"

class Pack:
    def __init__(self, role, issue="", approved=False):
        self.props = dict(role=role, approved_for_runtime=approved, reviewed_by="Reviewer")
        self.issue = issue
    def get_editor_property(self, name):
        return self.props[name]
    def get_validation_issue(self):
        return self.issue

class ProductionCharacters(unittest.TestCase):
    def test_portable_states(self):
        compiler = shutil.which("g++") or shutil.which("clang++")
        if not compiler:
            self.skipTest("C++17 compiler unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "rules.exe"
            subprocess.run([compiler, "-std=c++17", "-I", str(PRIVATE),
                            str(ROOT / "tools/test_production_character_rules.cpp"), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)

    def test_manifest_matches_runtime(self):
        rules = (PRIVATE / "MGProductionCharacterRules.h").read_text()
        roles = json.loads((ROOT / "data/production_character_intake.json").read_text())["roles"]
        for role in roles[:2]:
            for suffix, field in [("Meshes", "mesh_variants"), ("Clips", "clips")]:
                text = re.search(role["id"].title() + suffix + r"\[\]=\{(.*?)\};", rules, re.S)[1]
                self.assertEqual(re.findall(r'"([^"]+)"', text), role[field])
            self.assertEqual(role["package"], PACKAGES[role["id"]])
            self.assertEqual(role["status"], "awaiting_source")

    def test_audit_distinguishes_missing_rejected_and_reviewed(self):
        def run(assets):
            editor = SimpleNamespace(
                EditorAssetLibrary=SimpleNamespace(does_asset_exist=lambda p: p in assets,
                                                     load_asset=lambda p: assets[p]),
                MGProductionRole=SimpleNamespace(PLAYER="player", GUARD="guard"),
                MGProductionCharacterPack=Pack, log=lambda _: None, log_warning=lambda _: None)
            with tempfile.TemporaryDirectory() as tmp:
                rows = audit(tmp, editor)
                report = json.loads((Path(tmp)/"Saved/ProductionCharacterAudit.json").read_text())
                self.assertFalse(report["rendering_verified"])
                self.assertTrue(all(not r["visual_verified"] for r in rows))
                return [r["status"] for r in rows]
        self.assertEqual(run({}), ["awaiting_assets", "awaiting_assets"])
        self.assertEqual(run({PACKAGES["player"]: Pack("player","Missing Default"),
                              PACKAGES["guard"]: Pack("guard", approved=True)}),
                         ["rejected", "reviewed_runtime_candidate"])
        self.assertEqual(run({PACKAGES["player"]: Pack("guard"),
                              PACKAGES["guard"]: Pack("guard")}),
                         ["rejected", "candidate_structurally_ready"])

    def test_runtime_keeps_fallback_and_collision(self):
        player = (PRIVATE / "MGPlayerCharacter.cpp").read_text()
        guard = (PRIVATE / "MGGuardActor.cpp").read_text()
        pack = (PRIVATE / "MGProductionCharacterPack.cpp").read_text()
        self.assertLess(player.index("LoadFor(EMGProductionRole::Player)"), player.index("SK_Snake_1995_Infiltration"))
        self.assertIn("SyncRecoveredRigFootAnchor();", player)
        self.assertIn("ProductionBody->SetCollisionEnabled(ECollisionEnabled::NoCollision)", guard)
        self.assertIn("ProxyBody->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block)", guard)
        self.assertIn("if(!IsMercenary())ProductionPack", guard)
        self.assertIn("MGNoProductionCharacters", pack)
        self.assertIn("MGPreviewProductionCharacters", pack)
        self.assertIn("GetValidationIssue()", pack)
        self.assertIn("HasRootMotion()", pack)
        self.assertIn("GetLODNum()<3", pack)

if __name__ == "__main__":
    unittest.main()
