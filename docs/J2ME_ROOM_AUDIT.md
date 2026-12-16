# Building 1 in the mobile edition

The supplied Connect2Media v3.3.0 (a1) data supports **wearing the blast suit against wind**. It also places the **detector on the roof** and **Card 4 in a separate room off the courtyard**. Keep those rewards distinct. The current [rooftop prototype](ROOFTOP_TRAVERSAL_DESIGN.md) ends at the lookout. Its two bridges, speed limits and exhaust are design decisions pending playback. The unsupported parachute bridge gate has been removed; departure remains closed.

## Evidence for the route

Numbers use zero-based group/slot and table indices. Language IDs are one-based. Script offsets count bytes from the start of a script body. A room may have multiple states and a recorded exit can still be closed during play.

| Location | Evidence in the supplied build | Consequence for the remake |
|---|---|---|
| 1/11 → 4/27 | Script 9 at +985 and checkpoint 16 agree on the transfer. Its binding checks flag 71. | Compare the capture handover and saved inventory here. Trigger conditions still need playback. |
| 4/35 and 2/30 | Pickups 46 and 53 resolve to blast suit and parachute. Radio entries 239–241 name the basement, second floor and roof in the corresponding equipment guidance. | The utility store and post-barracks cache compress the route. Retain them as provisional placements. |
| 7/13 | Port 0 links to 6/2. Radio candidate 207, item guidance 48 and message 228 describe wind. Script 38 at +213 checks active item ≠ 6. Wearing the suit skips the block at +222 through +260. | Apply wind protection only while the suit is selected. The script does not establish a speed in cm/s. |
| 7/10 and 7/26 | Room 7/10 pairs actor type 80 with the Hind D radio candidate 256. Room 7/26 contains detector pickup 52 and candidate 231. Port 1 of 7/0 points to 7/26. The exit from 7/26 points to 7/15. | Compare the encounter and detector room separately. Verify the return variant before building a reverse link. |
| 7/14 → 1/13 | Script 10 and checkpoint 17 agree on the courtyard destination. The checkpoint stores (152, 128), facing 0. | Check a fresh landing and a reload separately. Preserve the last working save until both are reliable. |
| 1/13 ↔ 1/12 ↔ 1/34 | Both pairs have return ports. Pickup 56 with variant 3 appears in 1/34. | Keep Card 4 off the rooftop and out of the landing reward. Which doors are open still needs observation. |

Pickup 56 with variants 0, 1, 2 and 3 places Cards 1–4 in 1/27, 3/35, 4/30 and 1/34 respectively. These placements give each card a room, without implying a required order of collection.

### A loop to check before locking the encounter

The roof exit table has two chains from slot 13 to the detector in 26. One goes through 12, 11, 10 and 8. The other visits 9, 7, 6 and 5. Both reach 4, then 0 and 26. The return goes through 15 to 4. The second chain avoids room 10 on paper. Check doors, hazards and story state on both paths before making the encounter a prerequisite for the detector.

### Three parachute checks

| Origin | Script | Active item = 13 | Conditional body, end excluded | Later destination call |
|---|---|---|---|---|
| 7/14 | 10 | +96 | [105, 446) | +448 → 1/13 |
| 7/6 | 74 | +84 | [93, 441) | +443 → 1/8 |
| 7/5 | 75 | +84 | [93, 441) | +443 → 1/7 |

Each transfer sits **outside** the immediately preceding conditional block. The decoder does not simulate other control flow, damage, failure or saving. A nearby equipment check cannot establish a mandatory bridge gate or a safe jump. No new gate or automatic transfer has been added.

## Reproduce locally

Use the original ZIP or its (a1) JAR. The tool checks the inner SHA-256 before reading records. These PowerShell commands run from the repository root.

```powershell
$env:MG_J2ME_ARCHIVE = 'C:\reference\Metal-Gear_J2ME_EN_v330.zip'
python tools/audit_j2me_rooms.py $env:MG_J2ME_ARCHIVE --manifest
python -m unittest discover -s tools -p test_j2me_rooms.py
```

Omit `--manifest` for counts alone. The optional `content/j2me_rooms_v1.json` stays ignored. The archive, bytecode, assets, text and local manifest stay off GitHub. Without the environment variable the synthetic tests run and the four private integration tests skip.

| Input | SHA-256 |
|---|---|
| Supplied ZIP | `cfb4a3e0a84d8b0d8f7163b2bb9e728694d4d5a3446add904276a867062bcbac` |
| Reference JAR | `9e884ba7d935c3e55e286144f54f42fd7d4f550fe5f94fa7d5a910707ccc1229` |

## Reading the records

The [loader trace](J2ME_BYTECODE_FINDINGS.md), [room reader](../tools/audit_j2me_rooms.py), [event reader](../tools/j2me_events.py) and [tests](../tools/test_j2me_rooms.py) cover this build only. No Java game code runs during the audit.

| Reader | Interpretation | Result |
|---|---|---|
| `j.z()`, `j.o(int)`, `j.n(int)` | Resource 21 + group holds 52 wrapped slots. Each has seven length-prefixed sections for tiles, exits, actors, variable data, pickups, ten-byte rows and objects. The variable section remains opaque. Tile stride is 30 × 24 at 8 pixels per tile. | 18 groups, 936 slots, 252 populated. 244 have one screen, four have three and four have four. Variants can share geography. |
| `j.g(int[])`, `j.f(...)` | Seven-byte exit rows hold a packed port/facing, rectangle, destination slot and arrival port. Triples in f74 override the destination group. Group 99 changes state. | 600 directed exits resolve to arrival ports. One terminal exit. Three unmatched overrides at (8,35,1), (8,37,0) and (15,30,0) remain visible for review. |
| `j.w()`, `j.b(int[],boolean)`, `i.c(int)` | Basic equipment uses type − 40. Numbered card variants above zero use 28 + variant. Item names start at 141 + 12 + item. | 58 pickup rows. Selected names cross-checked against the English index. |
| `j.d(int,int)`, `j.a(int,int,boolean,int)` | Each f73[10] row has a location and five triples. Nonzero modes index message bases 195, 214, 234, 252 and 265. | 111 location rows. Contact flags and retuning may alter availability. |
| `j.E()`, `j.e(int[])` | Five-byte f73[11] rows bind script 8 + event in f72. A set guard byte requests a check of bit 70 + event. Command 33 reads the active item into register 26. Command 28 gives a local or cross-group destination. | 75 bindings to 51 scripts, two empty. 3,534 instructions and 279 relative branch targets checked at instruction boundaries. Only simple adjacent equipment comparisons and literal transfers are interpreted. |
| `j.b(int,int,int,int)` | f73[12] stores endpoints, a variable label, two coordinates biased by 1,000 and signed facing. | 44 records including placeholders. |

## Next playback checks

1. Enter 7/13 with the suit stowed and selected. Compare movement, contact availability and whether re-entry repeats the event.
2. Trace the path from 7/10 to the detector and record which exit state returns after pickup.
3. At each of the three departure rooms compare a stowed and selected parachute. Record the destination, retained equipment, failure behaviour and restart point. Reload at the courtyard and check both legs to the Card 4 room.
