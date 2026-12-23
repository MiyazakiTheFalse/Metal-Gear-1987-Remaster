# Tideworks gallery and route fittings

## Player decision

The service route is an original extension. At the pump hall, choose the single-bar relay, vent and turn the two-bar wheel, or use the three-bar credential. Approach from the service side or return from the quay. The marks identify the route. Only the gap between the guides tells you whether the passage is open. Look from cover before spending time at a locker. A spare tag can save a detour if the first one was missed. The folded kit remains optional.

## What broke at 7176cc0

The gallery passed the geometry batch by value. Its lighting callback still ran five times inside the room, while none of the seven tiles in the first column reached the receiving batch. Losing the room also lost the patchboard, observation bay and door surrounds. Simply restoring the batch would have drawn a second solid box through the separately dressed issue cabinet.

All six count marks at the bulkhead had centres at X 3909 cm, inside the closed 48 cm plate centred at 3920. Their backs faced the return route. The crosswise gallery openings have 40 cm leaves but the shared decoration assumed 48 cm. The folding service shutters in other rooms have a separate design.

## Contract

| Question | system.tideworks_fittings |
|---|---|
| What | A continuous service gallery, route plates on fixed supports, pressed steel shutters, storage and two removable supplies. |
| When | Dress the room on creation. Refresh the tag when access or ownership commits and on restoration. Retain the folded bundle until successful collection. |
| Where | The spare rack at (950, 215), the three lanes at X 3920, the gallery entrances at X 2680 and 4180 and issue cabinet at (4700, -1790) in centimetres. Freight practice shares the moving leaf and uses its own storage. |
| Who | Environment art owns the permanent room. The interaction owner controls tag eligibility, the wardrobe owns the bundle and the original movement or removal controls each barrier. |
| Why | A closed route should be identifiable before operating anything. Returning players should recognise what changed. A second active-looking credential after collection is a false invitation. |
| How | Follow the count and actual opening with either input method. Reuse the existing interaction, feedback, save rollback and controller focus. Leave detection, patrols, light powers, elapsed time, inventory, sound and collision untouched. No new tick, interaction, grant, HUD marker or saved flag. |

## Design and review

Doctrines 000, 024, 025 and 026 govern this change. Specialists 004 and 005 cover sightlines and action ownership, 006 covers availability, 017 and 018 cover material contrast and silent play, and 021 covers returning to a changed place. Apply P03, P04, P06, P14, P15, P18 and P22.

| Convention | Recognition | Counterexample |
|---|---|---|
| MGS-13 | Read the return route after gaining access | A backward-facing or buried marker |
| MGS-24 | Match the physical clue to an existing control | A decorative vent that looks like a switch |
| MGS-26 | See a supply disappear on committed acquisition | An empty rack after a failed save |
| MGS-27 | Recognise the threshold in either direction | A label or forced camera that masks the actual opening |

FIX-053 and FIX-034. Review the existing tideworks.intake, tideworks.pumps, tideworks.gallery, tideworks.uniform, tideworks.quay and freight.sorting beats. Environment art, level design, lighting and UX share REV-S05-ART, REV-S05-LEVEL, REV-S05-DRESS, REV-S05-LIGHT and REV-S05-UX. Check the approach in REV-S04-ART and the shared kit in REV-ALL-ART and REV-ALL-DRESS. Review IDs identify pending native work.

## Native checks still required

Walk both directions with sound muted and motion reduced, then with normal settings. Check both shoulders, controller and keyboard at 720p and 1080p. Ask a new player which shutter each control operates before using it and which route is clear afterwards. Repeat the gallery visit after switching the line, reading the record and restoring a save. Test tag already held, taking the spare, failed writes, kit collection and crossing from either door. Compare the linked hall and freight practice without the gallery. Check the grille in motion, shadows, overhead camera clearance and the case of a missing mesh or skin. Measure draw calls and frame time on the target device. No native, packaged or player evidence is claimed.

## Source geometry and inspection

The geometry batch now reaches the room by reference. The permanent room omits the independently dressed cabinet. The shared shutter reads the actual local opening dimensions before rotation. Each body uses the existing steel material and falls back independently to its original box when the mesh, dimensions or material fail validation.

| Mesh | Local dimensions in cm | Triangles | Separate detail |
|---|---|---|---|
| works_shutter_v1 | 48 × 280 × 380 | 980 | Battens and side strips move with the grille. Lane plates remain on the building. |
| crew_cabinet_v1 | 110 × 180 × 196 | 988 | Hinges, louvres, two handles, empty cradle and removable coveralls |
| stores_bin_v1 | 180 × 70 × 120 | 860 | Vent slits, badge and removable spare slip on the tagged bin |
| shift_locker_v1 | 69 × 30 × 196 | 748 | Painted fronts and handles beside the freight hanger |

The [authoring script](../tools/author_works_meshes.py) generates the centred local-UV sources. The [mesh ledger](../data/production_mesh_sources.json) records their paths, bounds and hashes. The [portable test](../tools/test_industrial_kit.cpp) checks all 210 tiles, both reels, cabinet ownership, approach and return signs outside the closed leaves, both opening thicknesses, locker clearance and the spare predicate on valid service states, failed save and retry. Repeat with the gallery disabled to guard the independent freight layout.

### Gallery looking east

![Service walkway with twin-reel patchboard on the left, observation bay and closed crosswise door on the right](art/works-gallery-v1.jpg)

### Relay approach

![Fixed single-bar plate visible in front of the closed ribbed shutter](art/works-shutter-v1.jpg)

These are Blender inspections of the game geometry. The preview reads the C++ placements, OBJ triangles and local UVs. The lamps, materials, exposure and camera are approximations. Reproduce from the repository root with Blender, Python and a C++20 compiler.

```sh
python tools/run_source_gate.py
POSE=gallery SAMPLES=80 blender -b -t 8 --python-exit-code 1 -P tools/foundry_preview.py
POSE=lanes SAMPLES=80 blender -b -t 8 --python-exit-code 1 -P tools/foundry_preview.py
```
