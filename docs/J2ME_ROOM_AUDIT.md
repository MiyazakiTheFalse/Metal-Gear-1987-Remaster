# Building 1 and Building 2 in the supplied edition

The supplied Connect2Media v3.3.0 (a1) data supports **wearing the blast suit against wind**. It also places the **detector on the roof** and **Card 4 in a separate room off the courtyard**. Keep those rewards distinct. The current [rooftop prototype](ROOFTOP_TRAVERSAL_DESIGN.md) continues via the courtyard to Building 2. Its two bridges, speed limits and exhaust are design decisions pending playback. The unsupported parachute bridge gate has been removed; departure now uses an explicit selection and a validated destination.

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

Each transfer sits **outside** the immediately preceding conditional block. The decoder does not simulate other control flow, damage, failure or saving. A nearby equipment check cannot establish a mandatory bridge gate or a safe jump. The current source uses a manually selected parachute and a reversible return.

## Building 2 and the roof store

The [Building 2 route table](B2_DRAINAGE.md) and the private test `test_building_two_static_links` record the two 1F approach chains, distinct north lift checkpoints and both roof directions. Pickup 56 variant 4 resolves to Card 5 at 13/27. The actor type at 8/1 is a candidate. This audit cannot establish a compulsory encounter, the exact drainage geometry or a specific tool requirement.

## Reproduce locally

Use the original ZIP or its (a1) JAR. The tool checks the inner SHA-256 before reading records. These PowerShell commands run from the repository root.

```powershell
$env:MG_J2ME_ARCHIVE = 'C:\reference\Metal-Gear_J2ME_EN_v330.zip'
python tools/audit_j2me_rooms.py $env:MG_J2ME_ARCHIVE --manifest
python -m unittest discover -s tools -p test_j2me_rooms.py
```

Omit `--manifest` for counts alone. The optional `content/j2me_rooms_v1.json` stays ignored. The archive, bytecode, assets, text and local manifest stay off GitHub. Without the environment variable the synthetic tests run and the private integration tests skip.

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

## Lift directions and later scene evidence

The room lookup for 13/0 points to English message 243 and the one for 8/30 to 244. These describe ascent on the north lift and descent on the south lift. Checkpoints 27, 29 and 31 match the relevant landings. Although a reverse port exists at the north lift, using it to descend would contradict this guidance. The [works prototype](B2_DRAINAGE.md) models the two directions separately.

Room 8/28 holds the antenna (51, variant 0) and radio row 209. Room 10/28 holds Card 6 (56, variant 5). Check the south basement arrival at 10/31, the routes from 10/6 to 10/5 and the north lift at 10/2. The room graph alone does not establish access requirements. The private tests check both items against the English labels.

The [later scene entries](CUTSCENE_IMPLEMENTATION.md#unbound-proposals) distinguish radio references, text identifiers, room actors, event bindings and actual implemented events. In particular, the apparent final directive at 15/0 is earlier on the static route than the 15/5 → 15/6 checkpoint. Retain provisional stage IDs until a playthrough establishes when each call is available. The east-room encounter at 14/28 and the paired actors at 9/4 have edition-specific names. Confirm identity and sequence before binding them.

## Contact candidates

The 25 object records of types 87–90 have distinct fourth-byte indices 0 through 23 and 25. Adding 115 gives a plausible dialogue identifier. The language table independently supplies the speaker or topic in the rows below. This is a correlation. It does not establish the interpreter’s branch conditions. The private test checks each entry against the original bytes without exporting dialogue.

| Room | Type and index | Candidate message | Check in playback |
|---|---|---|---|
| 4/26 | 88 · 0 | 115 | Gray Fox interaction |
| 9/27 | 90 · 1 | 116 | Scientist’s request on the second floor |
| 4/29 | 89 · 2 | 117 | Ellen’s rescue |
| 3/37 and 9/31 | 87 · 6 and 18 | 121 and 133 | Independent contact introductions |
| 14/28 | 87 · 20, 21 and 22 | 135–137 | Identify which rescue gives the exit clue |
| 15/26 | 87 · 23 | 138 | Identity revelation |
| 10/29 | 90 · 25 | 140 | False meeting beside the Card 6 room |

Index 24 is absent, so message 139 may be a conditional reply. Test the same scientist after the rescue. The two type 90 records are especially important. Only 10/29 has script 14, mode 1, guard 76. Its two links go to 10/5 and 10/28. The [reserved room](B2_DRAINAGE.md#basement-and-antenna) keeps both routes. The exact player action and consequence still need verification.

## Late progression evidence pass

The [source-fidelity pass](SOURCE_FIDELITY_PASS.md) consolidates eleven playback cases from the existing room and scene audit. `python tools/trace_source_fidelity.py <private-archive>` extracts candidate numbered-card rooms and checks recorded static actor, script, contact, radio and path metadata against the exact edition. It writes only private metadata and a blank observation worksheet into ignored `content/source_fidelity/`. A match does not establish actual event order, rewards or gates. The current session did not have the archive; no new source facts are claimed.

## 17 December static reproduction

The exact private ZIP and inner JAR have been recovered and both recorded SHA-256 digests match. An independent metadata-only recheck reproduced the above counts and all eleven late-campaign static case predicates. See [source fidelity pass](SOURCE_FIDELITY_PASS.md) for method and limitations. No mobile gameplay was executed; Cards 7/8 have no static numbered pickup rows, but event awards remain possible.
