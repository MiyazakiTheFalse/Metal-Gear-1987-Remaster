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
    def test_preflight_assertion_precedes_wrapper(self):
        report = summarize("MG_STAGE: preflight\nFAIL: test_pcm\n"
                           "AssertionError: expected 44100 Hz, got 22050\n"
                           "MG_EXCEPTION: Native content input preflight failed.\nExit code: 1\n")
        self.assertEqual(report["first_actionable_diagnostic"]["line"], 3)
        self.assertIn("44100", report["first_actionable_diagnostic"]["message"])

    def test_ubt_wrapper_yields_to_fresh_compiler_error(self):
        text = "MG_STAGE: ubt\nMG_EXCEPTION: Build.bat failed\nExit code: 1\n"
        report = summarize(text, "Module.cpp(12): error C1083: missing include")
        self.assertEqual(report["first_actionable_diagnostic"]["log"], "ubt")
        self.assertIn("C1083", report["first_actionable_diagnostic"]["message"])
        self.assertIn("MG_EXCEPTION", summarize(text, "Result: Failed")["first_actionable_diagnostic"]["message"])
        direct = summarize("MG_STAGE: ubt\nFile.cpp(2): error C2039: missing member\nExit code: 6\n",
                           "Other.cpp(5): error C1083: missing include")
        self.assertEqual(direct["first_actionable_diagnostic"]["log"], "editor_build")

    def test_success_never_certifies_playtest(self):
        report = summarize("MG_STAGE: ubt\nExit code: 0\n")
        self.assertTrue(report["editor_build_succeeded"])
        self.assertFalse(report["native_playtest_verified"])
        self.assertFalse(report["packaged_build_verified"])
        for text in ("Exit code: 0", "MG_STAGE: rust\nExit code: 0", "MG_STAGE: ubt"):
            self.assertFalse(summarize(text)["editor_build_succeeded"])
    def test_baseline_requires_exact_clean_revision_and_primary_engine(self):
        sha = "a" * 40
        def report(revision=sha, expected=sha, tree="clean", engine="5.9.0", code=0):
            return summarize(f"Revision: {revision}\nExpected revision: {expected}\n"
                             f"Working tree status: {tree}\nEngine version: {engine}\n"
                             f"MG_STAGE: ubt\nExit code: {code}\n")
        result = report()
        self.assertTrue(result["baseline_build_candidate"])
        self.assertFalse(result["native_playtest_verified"])
        for kwargs in ({"revision":"b"*40}, {"tree":"dirty"}, {"tree":"unknown"},
                       {"expected":""}, {"expected":"a"}, {"engine":"5.7.0"}, {"code":6}):
            self.assertFalse(report(**kwargs)["baseline_build_candidate"])
        self.assertTrue(report(tree="dirty")["editor_build_succeeded"])
    def test_unicode_logs(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp) / "log.txt"
            for encoding in ("utf-8-sig", "utf-16"):
                p.write_text("MG_STAGE: ubt\ncafé", encoding=encoding)
                self.assertIn("café", read_log(p))

if __name__ == "__main__":
    unittest.main()
