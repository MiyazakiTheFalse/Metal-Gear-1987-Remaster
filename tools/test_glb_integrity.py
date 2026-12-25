"""Offline regression tests for byte-preserving GLB preparation."""
import base64
import importlib.util
import json
import struct
import tempfile
import unittest
from pathlib import Path

MODULE = Path(__file__).resolve().parents[1] / "unreal/MGRemaster/Content/Python/glb_integrity.py"
spec = importlib.util.spec_from_file_location("glb_integrity", MODULE)
glb = importlib.util.module_from_spec(spec)
spec.loader.exec_module(glb)


def fixture(payload=b"\xff\xff\xff\x01", padding=b" ", view_size=None):
    doc = {"asset": {"version": "2.0"}, "buffers": [{"byteLength": len(payload)}],
           "bufferViews": [{"buffer": 0, "byteLength": len(payload) if view_size is None else view_size}]}
    data = json.dumps(doc, separators=(",", ":")).encode() + b" "
    data += padding * (-len(data) % 4)
    binary = payload + b"\x00" * (-len(payload) % 4)
    chunks = struct.pack("<I4s", len(data), b"JSON") + data + struct.pack("<I4s", len(binary), b"BIN\x00") + binary
    return struct.pack("<4sII", b"glTF", 2, 12 + len(chunks)) + chunks


class GLBIntegrityTests(unittest.TestCase):
    def test_valid_bytes_unchanged(self):
        raw = fixture()
        _, normalised, details = glb.inspect_glb(raw)
        self.assertEqual(raw, normalised)
        self.assertEqual(details["status"], "valid")

    def test_json_padding_fix_preserves_binary_and_length(self):
        raw = fixture(padding=b"\x00")
        _, fixed, details = glb.inspect_glb(raw)
        self.assertGreater(details["json_nul_padding"], 0)
        self.assertEqual(len(raw), len(fixed))
        end = 20 + struct.unpack_from("<I", raw, 12)[0]
        self.assertEqual(raw[end:], fixed[end:])
        self.assertEqual(fixed, fixture())
        self.assertEqual(glb.inspect_glb(fixed)[1], fixed)

    def test_header_mismatch_never_trimmed(self):
        with self.assertRaises(glb.GLBIntegrityError):
            glb.inspect_glb(fixture() + b"EXTRA")

    def test_truncated_binary_rejected_even_with_matching_header(self):
        raw = bytearray(fixture()[:-4])
        struct.pack_into("<I", raw, 8, len(raw))
        with self.assertRaises(glb.GLBIntegrityError):
            glb.inspect_glb(bytes(raw))

    def test_buffer_view_must_fit_payload(self):
        with self.assertRaisesRegex(glb.GLBIntegrityError, "bufferView"):
            glb.inspect_glb(fixture(view_size=99))

    def test_nonzero_binary_padding_rejected(self):
        raw = fixture(payload=b"abc")
        with self.assertRaisesRegex(glb.GLBIntegrityError, "Nonzero BIN padding"):
            glb.inspect_glb(raw[:-1] + b"\x01")

    def test_invalid_json_is_not_repaired(self):
        raw = fixture()
        with self.assertRaisesRegex(glb.GLBIntegrityError, "Invalid JSON"):
            glb.inspect_glb(raw[:20] + b"\x00" + raw[21:])

    def test_encoding_signature_reported_not_imported(self):
        # A malformed base64 alphabet emitted literal "undefined" for '/'.
        # Ensure fixture length is divisible by three to preserve exact encoding.
        raw = next(fixture(payload=b"\xff" * n) for n in range(12, 40)
                   if len(fixture(payload=b"\xff" * n)) % 3 == 0)
        encoded = base64.b64encode(raw)
        self.assertIn(b"/", encoded)
        corrupt = base64.b64decode(encoded.replace(b"/", b"undefined"))
        with self.assertRaises(glb.GLBIntegrityError) as error:
            glb.inspect_glb(corrupt)
        self.assertEqual(error.exception.details["suspected_encoding"], "undefined_slash")
        self.assertEqual(error.exception.details["candidate_length_delta"], 0)

    def test_encoding_signature_with_extra_bytes_stays_invalid(self):
        raw = next(fixture(payload=b"\xff" * n) for n in range(12, 40)
                   if len(fixture(payload=b"\xff" * n)) % 3 == 0)
        # Even an identifiable encoding failure can conceal other corruption.
        corrupt = base64.b64decode(base64.b64encode(raw + b"ABC").replace(b"/", b"undefined"))
        with self.assertRaises(glb.GLBIntegrityError) as error:
            glb.inspect_glb(corrupt)
        self.assertEqual(error.exception.details["candidate_length_delta"], 3)

    def test_directory_audit_is_read_only_and_has_no_false_pass(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            sources = {"good.glb": fixture(), "bad.glb": fixture() + b"EXTRA"}
            for name, raw in sources.items():
                (root / name).write_bytes(raw)
            results = glb.audit_directory(root)
            self.assertEqual(results["good.glb"]["status"], "valid")
            self.assertEqual(results["bad.glb"]["status"], "invalid")
            self.assertEqual({p.name: p.read_bytes() for p in root.iterdir()}, sources)

    def test_empty_directory_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(ValueError):
                glb.audit_directory(Path(directory))
