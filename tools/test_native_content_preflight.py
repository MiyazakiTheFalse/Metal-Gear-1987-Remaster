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

    def test_title_art_is_reproducible_native_input(self):
        import zlib
        from generate_title_art import build as build_art, ASSETS
        selection=plan(load(),["title_art"])
        self.assertEqual({r["package"] for r in selection["required"]},
                         {"/Game/Title/"+name for name in ASSETS})
        with tempfile.TemporaryDirectory(prefix="mg-title-preflight-") as tmp:
            files=build_art(Path(tmp))
            for path in files:
                png=path.read_bytes()
                self.assertEqual(png[:8],b"\x89PNG\r\n\x1a\n")
                width,height=ASSETS[path.stem]
                self.assertEqual(struct.unpack(">II",png[16:24]),(width,height))
                offset=8;payload=[]
                while offset<len(png):
                    size=struct.unpack(">I",png[offset:offset+4])[0]
                    tag=png[offset+4:offset+8];data=png[offset+8:offset+8+size]
                    self.assertEqual(zlib.crc32(tag+data)&0xffffffff,struct.unpack(">I",png[offset+8+size:offset+12+size])[0])
                    if tag==b"IDAT":payload.append(data)
                    offset+=size+12
                raw=zlib.decompress(b"".join(payload))
                self.assertEqual(len(raw),height*(width*4+1))
                stride=width*4+1
                alpha=set()
                for row in range(height):
                    self.assertEqual(raw[row*stride],0)
                    alpha.update(raw[row*stride+4:(row+1)*stride:4])
                if path.stem in {"intrude_wordmark","title_fortress_depth","title_snake_depth"}:
                    self.assertEqual(alpha,{0,255})
                    self.assertGreater(raw.count(bytes([255])),1000)
                else:
                    self.assertEqual(alpha,{255})
                    self.assertGreater(len(set(raw)),20)
    def test_title_depth_recomposes_existing_art_at_neutral_alignment(self):
        from generate_title_art import hero
        w=h=256
        flat=hero(w,h).data
        coast=hero(w,h,"coast").data
        fortress=hero(w,h,"fortress").data
        near=hero(w,h,"snake").data
        self.assertEqual(set(coast[3::4]),{255})
        for plate in (fortress,near):
            self.assertEqual(set(plate[3::4]),{0,255})
            self.assertGreater(plate[3::4].count(255),w*h//20)
        composed=bytearray(coast)
        for plate in (fortress,near):
            for p in range(0,len(plate),4):
                if plate[p+3]:composed[p:p+4]=plate[p:p+4]
        self.assertEqual(composed,flat)
    def test_required_mesh_import_sources_exist(self):
        for row in plan(load(),profile="package")["required"]:
            if row["type"]=="StaticMesh":
                stem=row["package"].rsplit("/",1)[-1]
                self.assertTrue((ROOT/"assets/greybox"/(stem+".obj")).is_file(),row["package"])

if __name__=="__main__":
    unittest.main()
