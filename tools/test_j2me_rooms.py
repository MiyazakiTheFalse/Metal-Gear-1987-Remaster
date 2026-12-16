"""Synthetic checks run everywhere. Set MG_J2ME_ARCHIVE for exact-edition checks."""
import io
import os
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from zipfile import ZipFile

from audit_j2me_rooms import (CELLS, audit, checkpoints, connect, decode_slot, link_radio,
                              reference_bytes, sections)
from inspect_and_extract import parse_record
from j2me_events import describe_script, instructions, link_events


def pack(payload, flags=0):
    return (flags | len(payload)).to_bytes(4, "big") + payload


def slot(tiles=bytes(CELLS), pickups=b"\x00"):
    fields = [tiles, b"\x00", b"\x00", b"\x00", pickups, b"\x00", b"\x00"]
    return b"".join(map(pack, fields))


class RoomFormat(unittest.TestCase):
    def test_wrappers_and_empty_slots(self):
        empty = pack(b"") * 7
        filled = slot(bytes(3 * CELLS), bytes([1, 42, 11, 12, 0]))
        block = pack(empty, 1 << 30) + pack(filled, 1 << 30)
        a, b = sections(block, 2, wrapped=True)
        self.assertIsNone(decode_slot(a))
        self.assertEqual(decode_slot(b)["screens"], 3)
        self.assertEqual(decode_slot(b)["pickups"], [{"type": 42, "x": 11, "y": 12, "variant": 0}])

    def test_reject_malformed_lengths_and_counts(self):
        for invalid in (slot()[:-1], slot()+b"x", slot(b""), slot(bytes(CELLS+1)),
                        slot(pickups=b"\x01"), slot(pickups=b"\x00\x00")):
            with self.subTest(length=len(invalid)), self.assertRaises(ValueError):
                decode_slot(invalid)
        for invalid in (b"", pack(b""), pack(b"", 2 << 30), b"\x40\x00\x00\x01"):
            with self.assertRaises(ValueError):
                sections(invalid, 1, wrapped=True)

    def test_group_override_terminal_and_missing_port(self):
        rooms = {(0, 0): {"exits": [{"port": 2, "slot": 1, "arrival": 3}]},
                 (1, 1): {"exits": [{"port": 3, "slot": 4, "arrival": 0}]}}
        tables = [bytes([0, 2, 1, 5, 1, 1]), bytes([1, 3, 99])]
        self.assertEqual(connect(rooms, tables), [(0, 5, 1)])
        self.assertEqual(rooms[0, 0]["exits"][0]["group"], 1)
        for broken in (b"", tables[0][:-1], tables[0]*2):
            with self.assertRaises(ValueError):
                connect(rooms, [broken, tables[1]])
        rooms[0, 0]["exits"][0]["arrival"] = 2
        with self.assertRaisesRegex(ValueError, "arrival port"):
            connect(rooms, tables)

    def test_checkpoint_bounds_and_bias(self):
        rooms = {(0, 1), (1, 2)}
        data = bytes([0, 1, 1, 2, 0, 1, 65, 3, 232, 3, 231, 255])
        self.assertEqual(checkpoints(data, rooms)[0],
                         {"from": [0, 1], "to": [1, 2], "x": 0, "y": -1, "facing": -1})
        for bad in (data[:6], data[:-1], data+b"x", bytes([3])+data[1:]):
            with self.assertRaises(ValueError):
                checkpoints(bad, rooms)

    def test_radio_lookup_and_disabled_columns(self):
        row = bytes([1, 2]) + bytes(6) + bytes([42, 3, 4]) + bytes(6)
        room = {"radio": []}
        link_radio(row, {(1, 2): room})
        self.assertEqual(room["radio"], [{"column": 2, "tuning": 42, "mode": 3,
                                         "base_message_id": 238}])
        for bad in (row[:-1], row*2, bytes([3])+row[1:], row[:9]+bytes([4])+row[10:]):
            with self.assertRaises(ValueError):
                link_radio(bad, {(1, 2): {"radio": []}})

    def test_unknown_or_ambiguous_archive_rejected(self):
        with TemporaryDirectory() as folder:
            path = Path(folder) / "example.zip"
            with ZipFile(path, "w") as outer:
                outer.writestr("one(a1).jar", b"wrong")
            with self.assertRaisesRegex(ValueError, "digest"):
                reference_bytes(path)
            with ZipFile(path, "a") as outer:
                outer.writestr("two(a1).jar", b"wrong")
            with self.assertRaisesRegex(ValueError, "one bounded"):
                reference_bytes(path)


class RoomEvents(unittest.TestCase):
    def test_decode_by_instruction_boundary(self):
        # The value of an immediate operand resembles a command. It is data.
        result = describe_script(bytes([1, 0x50, 1, 4, 0, 28, 1, 1]))
        self.assertEqual(result["instructions"], 1)
        self.assertFalse(result["transfers"])

    def test_equipment_check_and_relative_skip(self):
        code = bytes([0, 33, 0, 10, 0, 0x50, 26, 1, 9, 2, 0x10, 1, 19])
        self.assertEqual(describe_script(code)["equipment_checks"],
                         [{"offset": 3, "item": 9, "test": "eq", "body": 12, "skip_to": 13}])
        self.assertFalse(describe_script(code[3:])["equipment_checks"])

    def test_binding_and_group_local_transfer(self):
        room = {"events": []}
        bindings = bytes([1, 0, 0, 1, 1])
        scripts = [b""]*8 + [bytes([0, 28, 1, 1, 2])]
        with self.assertRaisesRegex(ValueError, "empty room"):
            link_events(bindings, scripts, {(1, 0): room})
        linked = link_events(bindings, scripts, {(1, 0): room, (1, 2): {}})
        self.assertEqual(room["events"], [{"script": 8, "mode": 1, "guard_flag": 70}])
        self.assertEqual(linked[8]["transfers"], [{"offset": 0, "target": [2]}])
        for bad in (bindings[:-1], bytes([1, 0, 1, 1, 0])):
            with self.assertRaises(ValueError):
                link_events(bad, scripts, {(1, 0): room})

    def test_bad_branch_and_unknown_operand(self):
        for data in ([2, 0, 1, 13, 0], [3, 0, 8], [10, 0], [0, 31, 1, 1],
                     [22], [16, 0x80], [16, 0x50], [0, 28, 1, 0xc0]):
            with self.subTest(data=data), self.assertRaises(ValueError):
                describe_script(bytes(data))
        self.assertEqual(instructions(b""), [])


@unittest.skipUnless(os.environ.get("MG_J2ME_ARCHIVE"), "private reference archive not supplied")
class ReferenceEdition(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = Path(os.environ["MG_J2ME_ARCHIVE"])
        cls.report = audit(path)
        cls.rooms = {(r["group"], r["slot"]): r for r in cls.report["rooms"]}
        with ZipFile(io.BytesIO(reference_bytes(path))) as jar:
            cls.language = jar.read("language.en-GB")[4:]
            cls.save_table = sections(parse_record(jar.read("f73")), 17)[12]

    def test_coverage(self):
        self.assertEqual(self.report["summary"], {
            "slots": 936, "populated": 252, "screens_per_slot": {"1": 244, "3": 4, "4": 4},
            "resolved_ports": 600, "terminal_ports": 1, "unused_overrides": 3,
            "pickup_rows": 58, "radio_rows": 111, "checkpoint_rows": 44, "event_bindings": 75,
            "bound_scripts": 51, "empty_scripts": 2, "instructions": 3534, "branch_boundaries": 279})
        self.assertEqual(self.report["unused_overrides"], [(8, 35, 1), (8, 37, 0), (15, 30, 0)])

    def test_item_labels_and_placements(self):
        # One-based IDs. i.c(int) seeks relative to the end of the offset word.
        def label(number):
            group = self.language
            stop = 4 * number
            start = stop + int.from_bytes(group[stop-4:stop], "big")
            size = int.from_bytes(group[start+2:start+4], "big")
            self.assertEqual(int.from_bytes(group[start:start+2], "big"), size+2)
            return group[start+4:start+4+size].decode("utf-8")

        # Cross-check every annotated room in the scene map against the same
        # privately supplied edition. Text matches alone cannot identify a trigger.
        markers = {115: "GRAY FOX", 116: "ELLEN", 117: "DAUGHTER", 121: "DIANE",
                   133: "JENNIFER", 135: "LADDER", 138: "FOXHOUND", 140: "TRAP"}
        contacts = [(c["index"], c["type"], k) for k, r in self.rooms.items()
                    for c in r["contact_candidates"]]
        self.assertEqual(sorted(i for i, _, _ in contacts), list(range(24)) + [25])
        file = Path(__file__).resolve().parents[1] / "data/cutscene_bindings.json"
        seen = set()
        for scene, entry in json.loads(file.read_text(encoding="utf-8")).items():
            for c in entry.get("contact_candidates", []):
                k = tuple(c["room"])
                self.assertIn((c["index"], c["type"], k), contacts, scene)
                message = 115 + c["index"]
                self.assertIn(markers[message], label(message))
                seen.add(message)
        self.assertEqual(seen, set(markers))
        for message, words in [(116, "ELLEN"), (117, "DAUGHTER"), (135, "LADDER"),
                               (138, "FOXHOUND"), (139, "100 FLOORS"), (140, "SECOND FLOOR"),
                               (243, "NORTH"), (244, "SOUTH"), (48, "STRONG WINDS"), (207, "WIND"), (228, "WINDS"),
                               (239, "BASEMENT"), (240, "SECOND FLOOR"), (241, "ROOF")]:
            self.assertIn(words, label(message))
        for room, column, message, keyword in [
                ((7, 13), 0, 207, "WIND"), ((7, 26), 1, 231, "DETECTOR"),
                ((13, 0), 2, 243, "HIGHER"), ((8, 30), 2, 244, "LOWER"),
                ((8, 28), 0, 209, "JAM"), ((9, 4), 3, 260, "VLAD"),
                ((9, 7), 4, 265, "JENNIFER"), ((11, 2), 0, 210, "TRUCK"),
                ((14, 1), 0, 211, "LEFT"), ((14, 28), 4, 270, "DUCK"),
                ((15, 0), 0, 212, "ABORT"), ((15, 7), 3, 264, "BIG BOSS"),
                ((7, 10), 3, 256, "HIND D"), ((2, 7), 3, 255, "MACHINEGUN KID")]:
            candidate, = [c for c in self.rooms[room]["radio"] if c["column"] == column]
            self.assertEqual(candidate["base_message_id"], message)
            self.assertIn(keyword, label(message))
        for kind, variant, location, name in [
                (46, 0, (4, 35), "BLAST SUIT"), (53, 0, (2, 30), "PARACHUTE"),
                (52, 0, (7, 26), "DETECTOR"), (56, 0, (1, 27), "CARD 1"),
                (56, 1, (3, 35), "CARD 2"), (56, 2, (4, 30), "CARD 3"),
                (56, 3, (1, 34), "CARD 4"), (56, 4, (13, 27), "CARD 5"),
                (51, 0, (8, 28), "ANTENNA"), (56, 5, (10, 28), "CARD 6")]:
            slots = [key for key, room in self.rooms.items() for p in room["pickups"]
                     if (p["type"], p["variant"]) == (kind, variant)]
            self.assertEqual(slots, [location])
            item = 28+variant if kind == 56 and variant else kind-40
            self.assertIn(name, label(141+12+item))

    def test_roof_and_courtyard(self):
        # A check near a transfer is not sufficient proof that it gates the transfer.
        for slot, script, item, relation, offset, end, destination in [
                (13, 38, 6, "ne", 213, 261, None),
                (14, 10, 13, "eq", 96, 446, [1, 13]),
                (6, 74, 13, "eq", 84, 441, [1, 8]),
                (5, 75, 13, "eq", 84, 441, [1, 7])]:
            self.assertIn(script, [e["script"] for e in self.rooms[7, slot]["events"]])
            event = self.report["scripts"][str(script)]
            self.assertEqual([(c["item"], c["test"], c["offset"], c["skip_to"])
                              for c in event["equipment_checks"]], [(item, relation, offset, end)])
            if destination:
                transfer, = event["transfers"]
                self.assertEqual(transfer["target"], destination)
                self.assertGreaterEqual(transfer["offset"], end)
            else:
                self.assertFalse(event["transfers"])
        self.assertEqual(self.report["checkpoints"][17],
                         {"from": [7, 14], "to": [1, 13], "x": 152, "y": 128, "facing": 0})
        pos = 0
        for index in range(18):
            start = pos + 6
            end = start + int.from_bytes(self.save_table[pos+4:start], "big")
            if index == 17:
                self.assertIn(b"Courtyard", self.save_table[start:end])
            pos = end + 5
        # Both sides of the roof loop have static links to the detector.
        # No door, hazard or event predicate is inferred from those links.
        for group, route in [(7, [13, 12, 11, 10, 8, 4, 0, 26]),
                             (7, [13, 9, 7, 6, 5, 4, 0, 26]),
                             (7, [26, 15, 4, 8, 10, 11, 14]),
                             (1, [13, 12, 34, 12, 13])]:
            for src, dst in zip(route, route[1:]):
                with self.subTest(group=group, src=src, dst=dst):
                    exits = self.rooms[group, src]["exits"]
                    self.assertIn((group, dst), [(p["group"], p["slot"]) for p in exits])
        self.assertIn((6, 2), [(p["group"], p["slot"]) for p in self.rooms[7, 13]["exits"]])
        self.assertEqual(self.rooms[7, 10]["actor_types"], [80])

    def test_building_two_static_links(self):
        # Static exits are candidates. No claim that either route is open in play.
        for route in [
            [(5,5),(8,3),(8,0),(8,1),(8,2)],
            [(8,3),(8,4),(8,5),(8,2)],
            [(8,2),(12,2),(12,3),(13,0),(13,5),(13,3),(13,2),(13,27)],
            [(13,27),(13,2),(13,6),(13,28),(12,1),(12,0),(8,30),(8,6),(8,3)],
            [(8,4),(8,28),(8,4)],
            [(10,5),(10,29),(10,28),(10,29),(10,5)],
            [(12,0),(10,31),(10,6),(10,7),(10,4),(10,5),(10,28),(10,5),(10,2),(12,2)],
            [(15,4),(15,0),(15,1),(15,2),(15,3),(15,5),(15,6),(15,7),(17,0),(17,1),(17,2),(99,3)],
            [(13,27),(13,2),(13,4),(13,5),(13,1),(12,3),(12,2),(8,2)],
        ]:
            for a,b in zip(route,route[1:]):
                self.assertIn(b,[(e["group"],e["slot"]) for e in self.rooms[a]["exits"]],a)
        self.assertEqual(self.rooms[8,1]["actor_types"],[79])
        self.assertIn({"script":14,"mode":1,"guard_flag":76}, self.rooms[10,29]["events"])
        self.assertEqual(self.report["scripts"]["14"]["transfers"], [])
        self.assertEqual(self.rooms[13,27]["pickups"],[{"type":56,"variant":4,"x":72,"y":40}])
        self.assertEqual(len(self.rooms[13,27]["exits"]),1)
        pos=0
        for index in range(34):
            start=pos+6
            end=start+int.from_bytes(self.save_table[pos+4:start],"big")
            if index in (20,23,27,29,31,33):
                pair,label={20:([8,3],b"1F Entrance"),23:([12,2],b"North Elevator 1F"),
                            27:([12,3],b"North Elevator R"),29:([12,1],b"South Elevator R"),
                            31:([12,0],b"South Elevator 1F"),33:([12,0],b"South Elevator B1")}[index]
                self.assertEqual(self.report["checkpoints"][index]["to"],pair)
                self.assertIn(label,self.save_table[start:end])
            pos=end+5

    def test_capture_transfer_and_event_guards(self):
        self.assertIn({"script": 9, "mode": 2, "guard_flag": 71}, self.rooms[1, 11]["events"])
        self.assertEqual(self.report["scripts"]["9"]["transfers"], [{"offset": 985, "target": [4, 27]}])
        save = self.report["checkpoints"][16]
        self.assertEqual((save["from"], save["to"]), ([1, 11], [4, 27]))
        self.assertIn({"script": 10, "mode": 2, "guard_flag": 72}, self.rooms[7, 14]["events"])
        self.assertIn({"script": 74, "mode": 2, "guard_flag": None}, self.rooms[7, 6]["events"])
