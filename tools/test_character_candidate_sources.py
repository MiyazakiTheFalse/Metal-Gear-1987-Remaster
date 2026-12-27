import hashlib
import tempfile
import unittest
from pathlib import Path
from import_character_candidates import CLIPS, ROOT, STEMS, checked_file

class CharacterCandidateSources(unittest.TestCase):
    def test_hash_gate(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            path=root/"test.glb"
            path.write_bytes(b"candidate")
            known={"sha256": {"test.glb": hashlib.sha256(b"candidate").hexdigest()}}
            self.assertEqual(checked_file(root,"test.glb",known)[0],path)
            path.write_bytes(b"altered")
            with self.assertRaises(ValueError):
                checked_file(root,"test.glb",known)

    def test_review_only_contract(self):
        self.assertEqual(STEMS,("Guard","Operative"))
        self.assertEqual(CLIPS,{"Idle","Walk","Run","CrouchWalk"})
        self.assertIn("/Candidates/",ROOT)
        script=Path(__file__).with_name("import_character_candidates.py").read_text()
        self.assertIn("replace_existing=False",script)
        self.assertNotIn("create_asset(",script)
        self.assertIn("runtime_approved",script)

if __name__ == "__main__":
    unittest.main()
