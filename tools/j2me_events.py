"""Read the room-bound subset of f72. No VM or game code is executed.

Offsets are relative to one script, excluding its length word. The dispatch
and operand formats come from j.e(int[]) and j.a(int[],int,int[],String[]).
Only simple literal transfers and adjacent equipment tests are interpreted.
"""
from dataclasses import dataclass
from typing import Optional


@dataclass(frozen=True)
class Instruction:
    offset: int
    op: int
    args: tuple
    end: int

    @property
    def skip_to(self) -> Optional[int]:
        if self.op in (2, 3, 11, 12):
            # The upper nibble identifies a control slot.
            return self.end + (self.args[0] & 0xfff)
        return None


def instructions(data):
    """Decode instruction boundaries, including branches over nested blocks."""
    pos = 0

    def read(width):
        nonlocal pos
        if pos + width > len(data):
            raise ValueError(f"truncated script operand at {pos}")
        start = pos
        pos += width
        return int.from_bytes(data[start:pos], "big")

    def operand():
        tag = read(1)
        if tag in (0xc0, 0xe0):
            return None  # Deferred stack value. Never interpret as a literal.
        if 0x40 <= tag < 0x80:
            return (tag << 8) | read(1)
        if tag in (1, 2, 4):
            return read(tag)
        raise ValueError(f"unsupported room operand {tag} at {pos-1}")

    result = []
    while pos < len(data):
        start = pos
        op = read(1)
        if op == 0:
            command, count = read(1), read(1)
            args = (command,) + tuple(operand() for _ in range(count))
        elif op == 10:
            args = (read(1), operand(), operand())
        elif op in (1, 5, 6, 7, 8, 9):
            args = (operand(), operand())
        elif op in (2, 3, 11, 12):
            args = (read(2),)
        elif op in (4, 13, 14, 20, 21):
            args = (read(1),)
        elif op == 16:
            args = (operand(),)
        elif op in (15, 17, 18, 19):
            args = ()
        else:
            raise ValueError(f"unknown room opcode {op} at {start}")
        result.append(Instruction(start, op, args, pos))

    boundaries = {inst.offset for inst in result} | {len(data)}
    for inst in result:
        if inst.skip_to is not None and inst.skip_to not in boundaries:
            raise ValueError(f"invalid branch at {inst.offset} to {inst.skip_to}")
    return result


def describe_script(data):
    """Keep offsets and predicates separate from downstream destination calls."""
    code = instructions(data)
    transfers, checks = [], []
    for i, inst in enumerate(code):
        if inst.op == 0 and inst.args[0] == 28:
            target = inst.args[1:]
            if len(target) not in (1, 2) or any(x is None or x >= 0x4000 for x in target):
                raise ValueError(f"nonliteral room transfer at {inst.offset}")
            # One argument retains the current group, two change it.
            transfers.append({"offset": inst.offset, "target": list(target)})
        if inst.op != 0 or inst.args != (33,) or i+2 >= len(code):
            continue
        # Command 33 copies the active item to N[26]. A comparison against
        # that register followed immediately by an if-block is local evidence.
        compare, branch = code[i+1:i+3]
        if compare.op != 10 or branch.op != 2:
            continue
        relation, register, item = compare.args
        if register == 0x501a and relation in (0, 1) and item is not None and item < 0x4000:
            checks.append({"offset": compare.offset, "item": item,
                           "test": "eq" if relation == 0 else "ne",
                           "body": branch.end, "skip_to": branch.skip_to})
    return {"instructions": len(code),
            "branches": sum(x.skip_to is not None for x in code),
            "equipment_checks": checks, "transfers": transfers}


def link_events(bindings, scripts, rooms):
    """j.E() uses f73[11] rows and an eight-script prefix in f72."""
    if len(bindings) % 5:
        raise ValueError("truncated room event binding")
    events = {}
    for pos in range(0, len(bindings), 5):
        group, slot, event, mode, once = bindings[pos:pos+5]
        key, index = (group, slot), 8 + event
        if key not in rooms or index >= len(scripts) or once not in (0, 1):
            raise ValueError(f"invalid event binding at f73[11]+{pos}")
        if index not in events:
            try:
                events[index] = describe_script(scripts[index])
            except ValueError as exc:
                raise ValueError(f"f72[{index}]: {exc}") from exc
        for transfer in events[index]["transfers"]:
            target = transfer["target"]
            dest = tuple(target) if len(target) == 2 else (group, target[0])
            if dest not in rooms:
                raise ValueError(f"f72[{index}] refers to empty room {dest}")
        rooms[key]["events"].append({"script": index, "mode": mode,
                                     "guard_flag": 70 + event if once else None})
    return events
