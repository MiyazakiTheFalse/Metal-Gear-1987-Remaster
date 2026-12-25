"""Validate the actual tracked character source payloads, not just fixtures."""
import base64
from pathlib import Path
import unittest

from repair_legacy_glb_encoding import (
    SOURCE, reverse_tokens, validate_character_payload,
)
from glb_integrity import inspect_glb


class CharacterGLBPayloadTests(unittest.TestCase):
    def test_two_token_reversal_without_new_bytes(self):
        original = b"\xff" * 9
        corrupt = base64.b64decode(b"NaN" * 4 + b"undefined" * 4)
        result, counts = reverse_tokens(corrupt)
        self.assertEqual(result, original)
        self.assertEqual(counts, {"undefined_tokens": 4, "nan_tokens": 4})

    def test_unknown_encoding_not_repaired(self):
        with self.assertRaises(ValueError):
            reverse_tokens(b"arbitrary damaged input")

    def test_all_tracked_character_sources_have_valid_payloads(self):
        sources = sorted(SOURCE.glob("*.glb"))
        self.assertTrue(sources)
        for path in sources:
            with self.subTest(source=path.name):
                raw = path.read_bytes()
                doc, normalised, _ = inspect_glb(raw)
                findings = validate_character_payload(doc, normalised)
                self.assertGreater(findings["joints"], 0)
                self.assertGreater(findings["clips"], 0)


if __name__ == "__main__":
    unittest.main()
