import tempfile
import unittest
from pathlib import Path
from summarize_native_build import summarize, read_log

class NativeReportTests(unittest.TestCase):
    def test_first_actionable_error_not_upgrade_or_wrapper(self):
        report = summarize("Revision: abc\nEngine version: 5.9.0\nMG_STAGE: ubt\n"
                           "[Upgrade] warning: old settings\n"
                           "C:\\Game\\File.cpp(42): error C2039: missing member\n"
                           "fatal error C1083: cascade\nExit code: 6\n")
        self.assertEqual(report["revision"], "abc")
        self.assertEqual(report["first_actionable_diagnostic"]["line"], 5)
        self.assertIn("C2039", report["first_actionable_diagnostic"]["message"])
        self.assertFalse(report["editor_build_succeeded"])
    def test_fallback_to_ubt_and_no_wrapper_as_cause(self):
        report = summarize("MG_STAGE: ubt\nerror MSB3073: exited with code 6\nExit code: 6\n",
                           "Module.cpp(7): error C2065: undeclared identifier")
        self.assertEqual(report["first_actionable_diagnostic"]["log"], "ubt")
        self.assertIsNone(summarize("MG_STAGE: ubt\nExit code: 6\n")["first_actionable_diagnostic"])
    def test_stage_scope_and_preflight(self):
        report = summarize("MG_STAGE: preflight\nMG_EXCEPTION: Missing: Build.bat\nExit code: 1\n")
        self.assertEqual(report["last_stage"], "preflight")
        self.assertIn("Missing:", report["first_actionable_diagnostic"]["message"])
        self.assertEqual(summarize("MG_STAGE: rust\nerror[E0463]: missing crate\nExit code: 1\n")["last_stage"], "rust")
    def test_success_never_certifies_playtest(self):
        report = summarize("MG_STAGE: ubt\nExit code: 0\n")
        self.assertTrue(report["editor_build_succeeded"])
        self.assertFalse(report["native_playtest_verified"])
        self.assertFalse(report["packaged_build_verified"])
        for text in ("Exit code: 0", "MG_STAGE: rust\nExit code: 0", "MG_STAGE: ubt"):
            self.assertFalse(summarize(text)["editor_build_succeeded"])
    def test_unicode_logs(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "log.txt"
            for encoding in ("utf-8-sig", "utf-16"):
                p.write_text("MG_STAGE: ubt\ncafé", encoding=encoding)
                self.assertIn("café", read_log(p))

if __name__ == "__main__":
    unittest.main()
