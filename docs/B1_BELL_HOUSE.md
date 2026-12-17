# The Bell House

[Open the two-floor plan](art/bell-house.svg) · [Opening route](../data/opening_route.json) · [Delivery tracker](REMAKE_TRACKER.md)

An original optional route in the Building 1 opening, beside the [ventilation wing](B1_VENTILATION.md). It gives players a reason to revisit a room they already understand. The floor plan and timing are new to this project. The mobile edition's geometry remains unverified.

![The two floors showing the lift, release, centre stairs and east stairs](art/bell-house.svg)

## First walk

1. Find the shutter beside the yard supplies. Its plate points to the 2F office. Go through the normal first gate to reach Security.
2. Use the lift near the first gate or walk up the centre stairs. From the lift, the clock faces you. A stripe turns west into the office. At the desk, **E or gamepad X** releases the downstairs shutter. The prompt warns about the noise before you commit.
3. Go back for supplies or follow the paired lines towards the east landing. If door 02 is closed, the centre stairs return to Security. Card 2 is on the far side of the corridor by the chemical store.
4. With Card 2, either cross the loft and take the east stairs or walk through the original gate. The transfer terminal stays in the same place with the same requirements.

## Why these routes exist

| Choice | What changes | Trade-off |
|---|---|---|
| Service lift | At a closed landing, face the doors and call the car. Step inside the marked rectangle and press E or X to ride. | A 2.4 second journey with a noisy brake. A guard in the car or doorway prevents movement. |
| Centre stairs | Approach the office from behind the shelves, even when the lift is elsewhere. | Walk past the security round. Footsteps still matter. |
| West office | Opens the route between the lift and the existing supplies. Neither the reserve nor the ration is duplicated. | The shutter clanks once. The patrol can investigate the sound below while the player is still upstairs. |
| East stairs | Cross above the direct ground route. Approach Transfer from a different angle, or return the same way. | Both 02 doors require the same card. Check the lower landing before emerging. |

The upstairs office gives a short break from the three existing patrols. No guard spawns when the shutter opens. The clank uses the existing spatial metal cue and sound investigation, with a caption for muted play. The guard receives a point by the mechanism. No level reload or alert reset occurs. The route deliberately provides an alternative to the corridor, with no compulsory pickup or extra encounter.

## Geometry and persistence

The ground floor is at −100 cm and the loft at +400 cm. Each stair is 4 m wide with 25 rises of 20 cm and 40 cm treads. The 6 × 6 m platform uses the character's movement base. The two doors face opposite ways. The car closes both before moving and only releases the destination door when parked. Keep moving and looking during the ride. There is no camera cut.

The release adds bit 512 to the opening snapshot. A failed write rolls back the bit and leaves the desk available for another attempt. Existing flags retain their meanings. On reload the player uses the established downstairs checkpoint and the car starts at 1F. No position halfway up the shaft is restored. A saved release keeps the yard passage open without replaying the sound. The ordinary entry gate, ventilation, Card 2, prisoner state and transfer conditions remain independent.

The procedural art shares the wall and stair dimensions with the collision model. Console batches now retain their generated parts, and the opening has its own floor dressing. The floor plan switches decks and filters patrol markers by height. The clock, door numbers, stripes, captions and stair-edge markers supplement the lighting.

## Evidence

| Check | Result in source models |
|---|---|
| Opening states | All 135 legal combinations, including the previous 71. No route across the east boundary before Card 2. |
| Lift rules | 24 trips at 30, 60 and 120 Hz. Tested both directions, occupied and repeated requests, invalid time steps and a long frame. |
| Traversal | 20 cm grid with 42 cm clearance. Both flights, the sealed shaft, both parked stops, isolated new connections and reverse paths passed. |
| Return distance | From (−6800, 1680) to (−8500, 800), the shortest orthogonal walk is 39.0 m with the shutter closed and 25.8 m open. This excludes reaching the desk, wait time and patrols. |
| Brake sound | 11 of 19 sampled positions along the security patrol have a clear approach within the modelled sound range. This geometric sample does not predict a detection rate. |
| Geometry | 816 static pieces and 32 platform pieces. The test checks both flights, wall dimensions and shutter sizes against the rule tables. |

Run from the repo root in a Visual Studio developer shell.

```powershell
python tools/run_portable_cpp_tests.py
python tools/validate_bell_house.py
python tools/validate_ventilation_layout.py
python tools/validate_campaign_balance.py
python tools/validate_remake_backlog.py
```

## Unreal acceptance still to run

- Start from the normal opening. Walk past the office entirely, then repeat via both approaches before picking up Card 2. Confirm both locked doors and the reverse route.
- Ride standing, crouched and prone with both camera shoulders. Hold movement against each door during arrival. Call from the other floor, repeat input in transit and try a blocked car. Check for slipping, clipping and unwanted cover attachment.
- Try the desk with a failed save, then a successful write. Reload on both sides of the release and after transfer. Confirm the passage, class, inventory, prior rescues and ventilation state.
- Check the brake and shutter at several patrol phases. Verify the sound source, readability while muted, labels at low resolution, controller prompts and whether an unfamiliar player finds the return without the map.
- Profile the instanced surfaces and lights on target hardware. The source checks establish neither frame rate nor playability.

## B1 industrial lookdev — Doctrine 026

Reuses the existing environment PBR shader with a distinct dry industrial profile: rough concrete, painted petrol steel, satin zinc, high-contrast painted stair markings and steady luminous fittings. Applies to the opening static batch, moving lift deck, shutters and ventilation surfaces; original meshes retain collision. Eight yard lighting pools replace ten uniform sources, with two shadow-casting lights; Bell House uses warm office/route practicals, cool shaft and stairs, one shadowed shaft light and two small steady landing pools. Landing colour reads the existing interlock (parked/open, in transit, away or unavailable); physical doors, signs and prompts remain authoritative and readable without colour. No additional navigation, sound evidence, timing or save field. Native shader compilation, light overlap, clipping, actual readability and measured performance are pending. Review both routes, upper/lower landing, blocked calls, travel, failed release, successful release/reload, and both camera shoulders. MGS-24/27, REV-S01/02-ART/LIGHT/DRESS, FIX-034/036.
