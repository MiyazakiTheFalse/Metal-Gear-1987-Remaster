import tempfile
import unittest
from pathlib import Path
from audit_native_content_disk import audit
from content_catalog import load, plan


class NativeContentDiskTests(unittest.TestCase):
    def test_package_inventory(self):
        manifest = load()
        rows = plan(manifest, profile="package")["required"]
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            result = audit(root, manifest)
            self.assertFalse(result["disk_complete"])
            self.assertEqual(len(result["missing"]), len(rows))
            for row in rows:
                path = root / (row["package"][6:] + row["extension"])
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"synthetic package fixture")
            result = audit(root, manifest)
            self.assertTrue(result["disk_complete"])
            self.assertFalse(result["engine_verified"])
            first = root / (rows[0]["package"][6:] + rows[0]["extension"])
            first.write_bytes(b"")
            self.assertFalse(audit(root, manifest)["disk_complete"])
            first.write_bytes(b"version https://git-lfs.github.com/spec/v1\n")
            self.assertFalse(audit(root, manifest)["disk_complete"])
            first.write_bytes(b"fixture")
            (root / "Extra.uasset").write_bytes(b"fixture")
            self.assertEqual(audit(root, manifest)["unregistered"], ["Extra.uasset"])


if __name__ == "__main__":
    unittest.main()
