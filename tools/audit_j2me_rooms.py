"""Build a local, metadata-only room index from the supplied 3.3.0 (a1) archive.

Usage: python tools/audit_j2me_rooms.py path/to/archive.zip [--manifest]
Only the summary goes to stdout. No Java execution, tile data or dialogue export.
See docs/J2ME_ROOM_AUDIT.md for the exact scope of the evidence.
"""
import argparse
from collections import Counter
import io
import json
from pathlib import Path
from zipfile import BadZipFile, ZipFile

from inspect_and_extract import PREFERRED, parse_record, sha256
from j2me_events import link_events

REFERENCE = "9e884ba7d935c3e55e286144f54f42fd7d4f550fe5f94fa7d5a910707ccc1229"
OUTPUT = Path(__file__).resolve().parents[1] / "content" / "j2me_rooms_v1.json"
GROUPS, SLOTS, CELLS = 18, 52, 30*24
RADIO_BASES = (195, 214, 234, 252, 265)


def reference_bytes(path):
    """Check the edition before trusting the inner ZIP or its table layout."""
    if path.suffix.lower() == ".jar":
        with path.open("rb") as source:
            data = source.read(1_000_001)
    else:
        with ZipFile(path) as outer:
            entries = [entry for entry in outer.infolist() if entry.filename.endswith(PREFERRED)]
            if len(entries) != 1 or entries[0].file_size > 1_000_000:
                raise ValueError("expected one bounded (a1).jar")
            data = outer.read(entries[0])
    if sha256(data) != REFERENCE:
        raise ValueError("unknown JAR digest, expected the audited 3.3.0 (a1) build")
    return data


def sections(data, count, wrapped=False):
    result = []
    pos = 0
    for index in range(count):
        if pos + 4 > len(data):
            raise ValueError(f"missing length for section {index}")
        header = int.from_bytes(data[pos:pos+4], "big")
        if header >> 30 != int(wrapped):
            raise ValueError(f"wrong section flags at offset {pos}")
        end = pos + 4 + (header & 0x3fffffff)
        if end > len(data):
            raise ValueError(f"section {index} exceeds container")
        result.append(data[pos+4:end])
        pos = end
    if pos != len(data):
        raise ValueError(f"unexpected bytes after {count} sections")
    return result


def rows(data, width):
    if not data or data[0] * width + 1 != len(data):
        raise ValueError(f"bad count for {width}-byte rows")
    return [data[i:i+width] for i in range(1, len(data), width)]


def decode_slot(data):
    tiles, ports, actors, paths, pickups, fixtures, objects = sections(data, 7)
    if not tiles:
        if any((ports, actors, paths, pickups, fixtures, objects)):
            raise ValueError("data attached to empty slot")
        return None
    if len(tiles) not in (CELLS, CELLS*3, CELLS*4) or not paths:
        raise ValueError("invalid tile extent or missing variable section")
    # Only materialise the metadata with traced readers. Section 3 is opaque.
    links = []
    for tag, x, y, w, h, target, arrival in rows(ports, 7):
        if (tag & 15) > 3 or not w or not h:
            raise ValueError("invalid exit rectangle or facing")
        links.append({"port": tag >> 4, "facing": tag & 15, "rect": [x, y, w, h],
                      "slot": target, "arrival": arrival})
    return {
        "screens": len(tiles)//CELLS,
        "exits": links,
        "actor_types": [a[3] for a in rows(actors, 6)],
        "pickups": [{"type": k, "x": x, "y": y, "variant": v}
                    for k, x, y, v in rows(pickups, 4)],
        "fixture_count": len(rows(fixtures, 10)),
        "object_types": [a[0] for a in rows(objects, 8)],
        # The fourth byte correlates with a dialogue index across contact
        # objects. Store the observation without inferring a dispatch event.
        "contact_candidates": [{"type": a[0], "index": a[3]}
                               for a in rows(objects, 8) if 87 <= a[0] <= 90],
        "radio": [],
        "events": [],
    }


def connect(rooms, tables):
    """Resolve a port within its own group unless overridden by f74."""
    overrides = {}
    for group, table in enumerate(tables):
        if len(table) % 3:
            raise ValueError(f"partial f74 override in group {group}")
        for i in range(0, len(table), 3):
            slot, port, dest = table[i:i+3]
            key = group, slot, port
            if key in overrides or slot >= SLOTS or port > 15 or (dest >= GROUPS and dest != 99):
                raise ValueError(f"invalid or duplicate f74 key {key}")
            overrides[key] = dest

    ports = {}
    for (group, slot), room in rooms.items():
        for link in room["exits"]:
            key = group, slot, link["port"]
            if key in ports:
                raise ValueError(f"duplicate exit {key}")
            link["group"] = overrides.get(key, group)
            ports[key] = link["group"], link["slot"], link["arrival"]
    for key, target in ports.items():
        # j.f(99, ...) changes state before looking up another room.
        if target[0] != 99 and target not in ports:
            raise ValueError(f"missing arrival port {key} -> {target}")
    return sorted(overrides.keys() - ports.keys())


def link_radio(data, rooms):
    """Base candidates from j.d(int,int). Availability depends on game state."""
    if len(data) % 17:
        raise ValueError("truncated radio table")
    seen = set()
    for pos in range(0, len(data), 17):
        key = tuple(data[pos:pos+2])
        if key in seen or key not in rooms:
            raise ValueError(f"invalid or duplicate radio location {key}")
        seen.add(key)
        for column, base in enumerate(RADIO_BASES):
            start = pos + 2 + 3 * column
            tuning, mode, message = data[start:start+3]
            if mode > 3:
                raise ValueError(f"invalid radio mode at {start}")
            if mode:
                rooms[key]["radio"].append({"column": column, "tuning": tuning,
                                            "mode": mode, "base_message_id": base + message})


def checkpoints(data, rooms):
    """f73[12] has a variable label, two biased coordinates and a facing."""
    result = []
    pos = 0
    while pos < len(data):
        if pos + 11 > len(data):
            raise ValueError("truncated checkpoint header")
        before, after = list(data[pos:pos+2]), list(data[pos+2:pos+4])
        size = int.from_bytes(data[pos+4:pos+6], "big")
        end = pos + 6 + size
        if end + 5 > len(data):
            raise ValueError("truncated checkpoint label or position")
        if before != [255, 255] or after != [255, 255]:
            if tuple(before) not in rooms or tuple(after) not in rooms:
                raise ValueError(f"unknown checkpoint endpoint at {pos}")
        result.append({"from": before, "to": after,
                       "x": int.from_bytes(data[end:end+2], "big")-1000,
                       "y": int.from_bytes(data[end+2:end+4], "big")-1000,
                       "facing": int.from_bytes(data[end+4:end+5], "big", signed=True)})
        pos = end + 5
    return result


def decode(record):
    rooms = {}
    for group in range(GROUPS):
        resource = 21 + group
        for slot, data in enumerate(sections(record(resource), SLOTS, wrapped=True)):
            try:
                room = decode_slot(data)
            except ValueError as exc:
                raise ValueError(f"f{resource}[{slot}]: {exc}") from exc
            if room:
                rooms[group, slot] = room

    unused = connect(rooms, sections(record(74), GROUPS))
    tables = sections(record(73), 17)
    link_radio(tables[10], rooms)
    events = link_events(tables[11], sections(record(72), 84), rooms)
    saves = checkpoints(tables[12], rooms)
    sizes = Counter(room["screens"] for room in rooms.values())
    links = [link for room in rooms.values() for link in room["exits"]]
    summary = {
        "slots": GROUPS*SLOTS, "populated": len(rooms),
        "screens_per_slot": {str(k): sizes[k] for k in sorted(sizes)},
        "resolved_ports": sum(link["group"] != 99 for link in links),
        "terminal_ports": sum(link["group"] == 99 for link in links),
        "unused_overrides": len(unused),
        "pickup_rows": sum(len(room["pickups"]) for room in rooms.values()),
        "radio_rows": len(tables[10])//17,
        "checkpoint_rows": len(saves), "event_bindings": len(tables[11])//5,
        "bound_scripts": len(events), "empty_scripts": sum(not e["instructions"] for e in events.values()),
        "instructions": sum(e["instructions"] for e in events.values()),
        "branch_boundaries": sum(e["branches"] for e in events.values()),
    }
    return {"schema": 1, "evidence": "static", "summary": summary,
            "rooms": [dict(group=g, slot=s, **room) for (g, s), room in rooms.items()],
            "unused_overrides": unused, "checkpoints": saves,
            "scripts": {str(k): v for k, v in sorted(events.items())}}


def audit(path):
    data = reference_bytes(path)
    with ZipFile(io.BytesIO(data)) as game:
        report = decode(lambda n: parse_record(game.read(f"f{n}")))
    report["jar_sha256"] = REFERENCE
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--manifest", action="store_true",
                        help="Also write the ignored local content/j2me_rooms_v1.json")
    args = parser.parse_args()
    try:
        report = audit(args.archive)
        if args.manifest:
            OUTPUT.parent.mkdir(parents=True, exist_ok=True)
            OUTPUT.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    except (OSError, BadZipFile, ValueError, KeyError) as exc:
        parser.error(str(exc))
    print(json.dumps(report["summary"], indent=2))


if __name__ == "__main__":
    main()
