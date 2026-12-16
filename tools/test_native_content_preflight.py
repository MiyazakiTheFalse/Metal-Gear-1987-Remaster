"""Public, engine-neutral rehearsal of actual content inputs; never a native build claim."""
import contextlib
import io
import re
import struct
import tempfile
import unittest
import wave
from pathlib import Path

from content_catalog import ROOT, load, plan, audio_names
from generate_surveillance_audio import CUES, RATE, build

class NativeContentPreflight(unittest.TestCase):
    def test_all_required_audio_is_generated_and_decodable(self):
        names = audio_names(plan(load(), profile="package"))
        self.assertEqual(set(names), set(CUES))
        self.assertEqual(len(names), len(set(names)))
        with tempfile.TemporaryDirectory(prefix="mg-audio-preflight-") as tmp:
            out = Path(tmp)
            with contextlib.redirect_stdout(io.StringIO()):
                build(names, output=out)
            self.assertEqual({p.stem for p in out.glob("*.wav")}, set(names))
            for name in names:
                with self.subTest(cue=name), wave.open(str(out/(name+".wav")), "rb") as w:
                    self.assertEqual((w.getnchannels(), w.getsampwidth(), w.getframerate(), w.getcomptype()), (1,2,RATE,"NONE"))
                    expected = round(CUES[name][0]*RATE)
                    self.assertEqual(w.getnframes(), expected)
                    samples = struct.unpack("<"+"h"*expected, w.readframes(expected))
                    self.assertGreater(max(map(abs,samples)), 0)
                    self.assertLessEqual(max(map(abs,samples)), 24501)
                    self.assertEqual(w.readframes(1), b"")

    def test_literal_runtime_feedback_packages_are_registered(self):
        root = ROOT/"unreal/MGRemaster/Source/MGRemaster"
        names = set(audio_names(plan(load(), profile="package")))
        found = set()
        for p in root.rglob("*"):
            if p.suffix not in (".cpp",".h"):
                continue
            for key in re.findall(r'/Game/Feedback/([A-Za-z0-9_]+)\.\1\b',p.read_text(encoding="utf-8")):
                found.add(key)
        self.assertTrue({"radio_incoming","knock_metal","water_soft"} <= found)
        # Feedback dispatched by name uses the manifest too, but has no
        # literal /Game path at the call site.
        self.assertTrue({"game_over","item_acquired","select","denied"} <= names)
        self.assertEqual(found-names,set())

    def test_required_mesh_import_sources_exist(self):
        for row in plan(load(),profile="package")["required"]:
            if row["type"]=="StaticMesh":
                stem=row["package"].rsplit("/",1)[-1]
                self.assertTrue((ROOT/"assets/greybox"/(stem+".obj")).is_file(),row["package"])

if __name__=="__main__":
    unittest.main()
