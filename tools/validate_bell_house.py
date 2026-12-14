"""Bell House floor and return-path tests. Run with ordinary Python before packaging.

Sample the solid geometry on a 20 cm grid with a conservative 42 cm radius.
The lift and stairs are explicit transitions. Test the building with both doors
sealed as well as each parked car. This is a geometry check, not UE physics.
"""
import json
import re
from collections import deque

from validate_ventilation_layout import B, HEADERS, ROOT, items, prisoners

SRC = (HEADERS / "MGBellHouseRules.h").read_text(encoding="utf-8")


def values(name, size):
    match = re.search(r"\b" + name + r"\{([-\d,]+)\}", SRC)
    assert match, name
    numbers = tuple(map(int, match[1].split(",")))
    assert len(numbers) == size, name
    return numbers


def blocks(name):
    body = SRC.split(name + "[]={", 1)[1].split("};", 1)[0]
    found = re.findall(r"\{([-\d,]+)\}", body)
    assert len(found) == body.count("{") and found, name
    result = [tuple(map(int, row.split(","))) for row in found]
    assert all(len(row) == 5 for row in result)
    return result


def scalar(name):
    return int(re.search(r"\b" + name + r"=(-?\d+)\b", SRC)[1])


GROUND, DECKS = values("GroundSlab", 5), blocks("Decks")
LOW, HIGH = blocks("GroundWalls"), blocks("LoftWalls")
YARD, EAST = values("YardGate", 5), values("CardGate", 5)
DESK, CAR = values("Desk", 2), values("Car", 2)
FLIGHTS = scalar("SecurityX"), scalar("TransferX")
START, TREAD, RISER = scalar("StairStart"), scalar("Tread"), scalar("Riser")
STEPS, WIDTH = scalar("StairCount"), scalar("StairWidth")
END, RISE = START + STEPS * TREAD, scalar("Rise")
SIZE = scalar("CarSize")
LOWER, UPPER = CAR[1] - SIZE//2, CAR[1] + SIZE//2
RADIUS, GRID = 42, 20
assert RISE == STEPS * RISER and 0 < RISER <= 25 and TREAD % GRID == 0
assert "CarSize,36,Rise" in SRC and "CarSize,36,380" in SRC
LIPS = [(CAR[0], y, SIZE, 36) for y in (LOWER, UPPER)]
GATES = [(-7200, 0, 48, 400), (-5200, 0, 48, 400)]


def cells(rect, expand=0):
    x, y, w, d = rect[:4]
    left = ((x - w//2 - expand + GRID-1)//GRID)*GRID
    top = ((y - d//2 - expand + GRID-1)//GRID)*GRID
    return {(i, j) for i in range(left, x+w//2+expand+1, GRID)
            for j in range(top, y+d//2+expand+1, GRID)}


def blocked(rects):
    return set().union(*(cells(r, RADIUS) for r in rects))


def surfaces():
    # No overlap between decks in this footprint except the two lift stops.
    # Deliberately leave out the hazardous room. Every tested route must work in clean air.
    low = cells((-6600, 0, 6000, 2000)) | cells(GROUND)
    high = set().union(*(cells(r) for r in DECKS))
    assert not low & high
    z = dict.fromkeys(low, 0)
    z.update(dict.fromkeys(high, RISE))
    for x in FLIGHTS:
        for y in range(START, END, GRID):
            for a in range(x-WIDTH//2, x+WIDTH//2+1, GRID):
                z[a, y] = (1 + (y-START)//TREAD)*RISER
    return z


def flood(z, allowed, start):
    assert start in allowed, ("obstructed start", start)
    dist, q = {start: 0}, deque([start])
    while q:
        x, y = p = q.popleft()
        for n in ((x-GRID,y), (x+GRID,y), (x,y-GRID), (x,y+GRID)):
            if n in allowed and n not in dist and abs(z[n]-z[p]) <= RISER:
                dist[n] = dist[p]+GRID
                q.append(n)
    return dist


def make_floor(stop=None):
    z = surfaces()
    # The bottom backing ends flush with 2F. The upper backing starts above
    # 1F. Rasterise these opposite walls only where they block the current deck.
    obstacles = B + prisoners + [(*DESK,88,74)]
    obstacles += [b for b in LOW if b[4] != RISE]
    obstacles += [b for b in HIGH if b[1] != LOWER-20]
    if stop is not None:
        z.update(dict.fromkeys(cells((*CAR, SIZE, SIZE)), stop*RISE))
    doors = [r for i,r in enumerate(LIPS) if i != stop]
    obstacles += doors
    return z, set(z) - blocked(obstacles)


def main():
    route = json.loads((ROOT/"data/opening_route.json").read_text(encoding="utf-8"))
    assert route["bits"]["yard_link"] == 512
    assert route["capture"]["require"] == 15
    assert len(set(route["rooms"])) == len(route["rooms"])
    assert all(e["reverse"] and e["from"] in route["rooms"] and e["to"] in route["rooms"]
               for e in route["edges"])
    z, base = make_floor()
    immovable = blocked([a for a in items if not a[4]])
    base -= immovable
    removable = [(cells(a, RADIUS), a[4]) for a in items if a[4]]
    ground_one, ground_two, upper_two, yard = map(lambda r: cells(r, RADIUS), [*GATES, EAST, YARD])
    start, lobby, top = (-9300,0), (CAR[0],LOWER-120), (CAR[0],UPPER+120)
    office, east, supply = (DESK[0],DESK[1]-140), (-4800,2500), (-8500,800)
    # Exhaust all legal opening snapshots. The lift is absent throughout:
    # the main route, the office and every unlocked return must survive.
    count = 0
    for mask in range(1024):
        if (mask & ~1 and not mask & 1) or (mask & 1000 and mask & 6 != 6):
            continue
        one, two, link = mask & 6 == 6, bool(mask & 8), bool(mask & 512)
        available = base.copy()
        for cell_set, flag in removable:
            if not mask & flag:
                available -= cell_set
        if not one:
            available -= ground_one
        if not two:
            available -= ground_two | upper_two
        if not link:
            available -= yard
        walk = flood(z, available, start)
        for point in (lobby, top, office, (-5800,2140), (-6080,-460)):
            assert (point in walk) == one, (mask, point)
        for point in (east, (-4800,2140), (-4200,140)):
            assert (point in walk) == two, (mask, point)
        assert supply in walk
        # The only arches across these cuts must obey the same predicates.
        assert any(x > -7200 for x,y in walk if y < 1000) == one
        assert any(x > -5200 for x,y in walk) == two
        assert ((-7200,1400) in walk) == link
        reached = {"opening.perimeter"}
        for _ in route["rooms"]:
            for e in route["edges"]:
                if mask & e["require"] == e["require"] and {e["from"], e["to"]} & reached:
                    reached.update((e["from"], e["to"]))
        assert ("opening.bell_house" in reached) == one
        assert ("opening.east_landing" in reached) == two
        assert ("opening.transfer" in reached) == two
        assert ("opening.yard_link" in reached) == link
        count += 1
    assert count == 135
    # Guard starts at (-6560,650), walking 180 cm each way. Sample the line
    # to the foot of the lift through the actual entrance. A clank behind
    # solid cover is attenuated to 55 percent and cannot reach this patrol.
    source = CAR[0], LOWER-30
    radius = scalar("BrakeRange")
    assert radius*.55 < source[1]-650
    sound_cells = set().union(*(cells(r) for r in B+LOW))
    samples = []
    for x in range(-6740,-6379,20):
        if ((x-source[0])**2+(650-source[1])**2+46**2) > radius**2:
            samples.append(False)
            continue
        line = {(round((x+(source[0]-x)*i/100)/GRID)*GRID,
                 round((650+(source[1]-650)*i/100)/GRID)*GRID) for i in range(101)}
        samples.append(not (line & sound_cells))
    assert any(samples) and not all(samples)
    print(f"Lift brake: {sum(samples)}/{len(samples)} approximate clear approaches on the security round.")

    # Isolate the new paths to prevent an existing corridor from hiding a break.
    # All remaining pickup/prisoner footprints are obstacles on the return walk.
    kept = base - blocked(items)
    walk = flood(z, kept, lobby)
    assert supply in walk and office in walk and east in walk
    shorter = flood(z, {p for p in kept if p[1] >= 800}, lobby)
    assert supply in shorter
    longer = flood(z, kept-yard, lobby)
    assert longer[supply] > shorter[supply]
    assert supply not in flood(z, {p for p in kept-yard if p[1]>=800}, lobby)
    for a,b in ((top,office), (office,east), (east,office)):
        assert b in flood(z, {p for p in kept if p[1]>=END}, a)
    assert east not in flood(z, {p for p in kept-upper_two if p[1]>=END}, office)
    for x in FLIGHTS:
        assert all((x,y) in walk for y in range(START-80, END+120, GRID))
        assert all(abs(z[x,y+GRID]-z[x,y]) <= RISER for y in range(START-GRID, END, GRID))
    for stop, entry in enumerate((lobby,top)):
        heights, footprint = make_floor(stop)
        local = {p for p in footprint if abs(p[0]-CAR[0])<=SIZE//2 and abs(p[1]-CAR[1])<=SIZE}
        assert CAR in flood(heights,local,entry)
        assert entry in flood(heights,local,CAR)
        assert (top,lobby)[stop] not in flood(heights,local,CAR)
    print(f"{count} opening states, 20 cm grid / 42 cm radius. Both stairways, isolated links, "
          "closed shaft and both parked lift stops passed.")
    print(f"Lift lobby to yard supply approach, orthogonal grid: "
          f"{longer[supply]/100:.1f} m closed, {shorter[supply]/100:.1f} m open. No AI or UE simulation.")


if __name__ == "__main__":
    main()
