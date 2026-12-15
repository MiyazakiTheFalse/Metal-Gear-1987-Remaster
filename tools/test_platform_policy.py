"""Source-level regression checks; not Unreal compilation or platform certification."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "unreal" / "MGRemaster"


class PlatformPolicyTests(unittest.TestCase):
    def test_mobile_game_builds_rejected(self):
        target = (PROJECT / "Source" / "MGRemaster.Target.cs").read_text(encoding="utf-8")
        self.assertIn("Target.Platform == UnrealTargetPlatform.Android", target)
        self.assertIn("Target.Platform == UnrealTargetPlatform.IOS", target)
        self.assertIn("throw new BuildException", target)

    def test_no_default_touch_emulation(self):
        inputs = (PROJECT / "Config" / "DefaultInput.ini").read_text(encoding="utf-8")
        for setting in ("DefaultTouchInterface=None", "bAlwaysShowTouchInterface=False", "bUseMouseForTouch=False"):
            self.assertIn(setting, inputs.splitlines())
        self.assertIn("Key=Gamepad_LeftY", inputs)
        self.assertIn("Key=MouseX", inputs)

    def test_policy_is_linked_from_supreme_doctrine(self):
        doctrine = (ROOT / "docs" / "DOCTRINE_000_HOW_WE_BUILD.md").read_text(encoding="utf-8")
        self.assertIn("PLATFORM_POLICY.md", doctrine)
        self.assertTrue((ROOT / "docs" / "PLATFORM_POLICY.md").is_file())
        project = json.loads((PROJECT / "MGRemaster.uproject").read_text(encoding="utf-8"))
        self.assertIn("Android and iOS excluded", project["Description"])


if __name__ == "__main__":
    unittest.main()
