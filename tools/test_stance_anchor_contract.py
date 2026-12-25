"""Source-level regression checks; actual stance transitions require UE PIE."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1] / "unreal/MGRemaster/Source/MGRemaster"
SOURCE = (ROOT / "Private/MGPlayerCharacter.cpp").read_text(encoding="utf-8")
HEADER = (ROOT / "Public/MGPlayerCharacter.h").read_text(encoding="utf-8")


def body(name):
    start = re.search(r"AMGPlayerCharacter::" + name + r"\([^)]*\)\s*\{", SOURCE)
    if not start:
        raise AssertionError(f"Missing method: {name}")
    index = start.end()
    depth = 1
    while depth and index < len(SOURCE):
        depth += (SOURCE[index] == "{") - (SOURCE[index] == "}")
        index += 1
    if depth:
        raise AssertionError(f"Unclosed method: {name}")
    return SOURCE[start.end():index - 1]


class StanceAnchorContract(unittest.TestCase):
    def test_standing_offset_is_a_class_default(self):
        constructor = body("AMGPlayerCharacter")
        self.assertRegex(constructor, r"InitCapsuleSize\([^;]+;[\s\S]+?GetMesh\(\)->SetRelativeLocation\(FVector\(0\.f, 0\.f, -GetCapsuleComponent\(\)->GetUnscaledCapsuleHalfHeight\(\)\)\)")
        self.assertNotIn("SetRelativeLocation(FVector(0,0,-89))", body("BeginPlay"))

    def test_only_runtime_rig_uses_dynamic_anchor(self):
        start = body("BeginPlay")
        self.assertIn("bUsesFootAnchoredRig = true;", start)
        self.assertIn("SyncRecoveredRigFootAnchor();", start)
        self.assertIn("bool bUsesFootAnchoredRig = false;", HEADER)
        sync = body("SyncRecoveredRigFootAnchor")
        self.assertIn("if (!bUsesFootAnchoredRig", sync)
        self.assertIn("Offset.Z = -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();", sync)
        self.assertIn("CacheInitialMeshOffset(Offset, GetMesh()->GetRelativeRotation());", sync)
        self.assertNotIn("Offset.X =", sync)
        self.assertNotIn("Offset.Y =", sync)

    def test_actual_crouch_callbacks_refresh_anchor_after_engine(self):
        for method in ("OnStartCrouch", "OnEndCrouch"):
            with self.subTest(method=method):
                code = body(method)
                self.assertLess(code.index("Super::" + method), code.index("SyncRecoveredRigFootAnchor();"))
                self.assertIn(f"{method}(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override", HEADER)

    def test_manual_prone_transition_also_refreshes_anchor(self):
        enter = body("EnterProneAfterCrouch")
        exit_ = body("ExitProneSafely")
        self.assertLess(enter.index("bIsProne = true;"), enter.index("SyncRecoveredRigFootAnchor();"))
        self.assertIn("bIsProne = false;\n    SyncRecoveredRigFootAnchor();", exit_)
        self.assertNotIn("SyncRecoveredRigFootAnchor();", body("CrouchToggle"))


if __name__ == "__main__":
    unittest.main()
