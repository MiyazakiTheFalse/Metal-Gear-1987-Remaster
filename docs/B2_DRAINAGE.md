# Building 2 · The weighbridge

A C++ prototype for stage 11 and the opening of stage 12. At the east exit of the receiving hall, the player can see a machine at the far end of a straight lane. A double note, a moving blade and painted bays suggest a rhythm. Staying to watch should teach the crossing in one cycle. Turning away reveals a longer drain walk. Both paths lead to the north lift. The player who learns the timing can leave the works permanently quiet for the return journey.

![Three floor plans with the drain antenna, roof store, Door 05, records room and lift circuits](art/b2-drainage.svg)

## Evidence and adaptation

The [room reader](../tools/audit_j2me_rooms.py) checked the supplied Connect2Media 3.3.0 (a1) data. Group and slot indices are zero based. The following are static links. Neither route availability during play nor the identity of actor 79 is established by a port alone.

| Evidence | Design decision |
|---|---|
| Checkpoint 20 connects 5/5 to the 1F entrance at 8/3. Ports lead through 8/0, 8/1 and 8/2. Actor 79 occurs in 8/1. A second chain runs via 8/4 and 8/5 to 8/2. | Keep the earlier inspection. Give the player a direct industrial lane and a separate drain walk. The specific machine, bypass and weighbridge rules are provisional. |
| 8/2 → 12/2 → 12/3 → 13/0. Checkpoints 23 and 27 name the north lift. The return runs through 13/2 → 13/6 → 13/28 → 12/1 → 12/0 → 8/30. Radio messages 243 and 244 identify opposite directions. | Travel up by the north lift and down by the south lift. Compress the downstairs landings into a single junction. Allow descent with or without the card. |
| 13/0 → 13/5 → 13/3 → 13/2 ↔ 13/27. An additional path joins 13/4 → 13/5 → 13/1. Room 13/27 holds pickup 56, variant 4 at (72, 40). English message 185 identifies Card 5. | Use a rooftop plant loop and one side room with a single entrance. The machine and lift never award the card. |
| No verified requirement for a specific tool, compulsory victory or exact door placement here. | Both lanes work with empty stocks. The numbered door beside the lift shows the payoff for exploring. The lower lobby leads into the basement. |

## Blockout and ownership

Coordinates are Unreal centimetres. The [rules](../unreal/MGRemaster/Source/MGRemaster/Public/MGB2DrainageRules.h) own the plan and timing. [Mission code](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Drainage.cpp) builds that same geometry, samples the player, owns checkpoint writes and updates the world. See the [scene implementation map](CUTSCENE_IMPLEMENTATION.md) for the independent presentation cue.

| Contract | Where and when | Player action and consequence |
|---|---|---|
| b2.drainage | East opening at X 34200, after the personnel check. Floor Z −100. | Walk straight to the machine or turn south into the staggered drain walk. Return west on either path. |
| b2.weighbridge | Straight lane, X 35200 to 37000. Three north recesses. Scale desk at (35200, 660). | Watch the blade, step into a bay and pass behind the machine. E/X at the desk during its west dwell holds it on the scale after a successful write. An early press explains the mark. A missed cycle costs no stock. |
| b2.north_lift | 1F control at (38200, 520). Roof arrival at (38200, 200). | Stand, face the control and press E/X. Check headroom, floor and actual arrival before saving. On failure restore position and orientation. The short fade follows success. |
| b2.roof_loop | Floor Z 500. A central plant island splits the view, both paths meet at the store. | Follow the painted lines to the east junction. The floor controls which lift call, map and prompt are available. |
| b2.card5_store | Single doorway at X 40600. Locker at (41100, 500) upstairs. | E/X at the locker. Only the durable award hides it and opens the numbered door below. On failure both the item and the flag roll back. |
| b2.south_lift | Roof control at (40320, −820) outside the store. 1F arrival at (38200, −300). | E/X to descend. If the player missed Card 5, the prompt says so and the north lift remains available. |
| b2.lower_lobby | Door 05 at (38600, 0) downstairs. | A short receiving lobby lets the player see and use the unlock. Turn south for the basement control. |

The lane leaves camera and input with the player. The lift changes floors under a short fade. There is no animated lift car yet. The first safe view of the vehicle can cue a caption once per visit to the loaded world. The vehicle clock belongs to the lane, independent of looking at the machine, opening the radio or seeing a subtitle. A blocked stroke stops short and reverses after warning. No crushing, damage or automatic win. The machine stays physical when parked. The scale bay leaves room to walk around it. If the proxy cannot spawn, the drain and lift remain available.

## Basement and antenna

The [room audit](J2ME_ROOM_AUDIT.md#contact-candidates) identifies two physical pickups and a possible meeting room. The source supports the placements and the lift directions. The exact walkable layout, radio interference boundary and Door 05 condition are provisional adaptations.

| Area | Unreal position in cm | How it works |
|---|---|---|
| 1F radio recess · 8/28 | (35380, −810) off the drain | Face the box and use E/X. The antenna restores Schneider in the basement. HQ stays available. The item works while carried. |
| South lift · 12/0 → 10/31 | (39100, −620) on 1F → (39100, −300) below | The control beyond Door 05 checks Card 5. The player arrives facing west. The basement floor is Z −700. |
| Pump hall · 10/6 to 10/5 | Obstacle centred at (37600, 0) | Follow either white stripe to records. A radio call is optional. |
| Records · 10/28 | (36000, 440) | E/X collects Card 6. The pickup and ownership change together after a successful save. It opens the provisional [second-floor reader](B2_SECOND_FLOOR.md); source-specific later doors remain pending. |
| Interview room · 10/29 | Reserved mark (36000, −660), desk (35740, −680) | The east opening leads to the pumps. The north opening leads to records. Both exits work. Neither starts [the proposed impostor scene](CUTSCENE_BIBLE.md#cin-12-impostor). |
| North lift · 10/2 → 12/2 | (38400, 680) below → (38200, −300) on 1F | The player can return without the antenna or Card 6. The north and south returns share a 1F landing in this blockout. |

The private room checks support object type 90, index 25 and script 14 in 10/29. The role of the room is a strong inference. Verify the trigger, warning, skip result and consequence in the source edition before giving the desk an interaction. The second floor now has a reversible Card 6 lift and [thermal service approach](FIRE_THERMAL_APPROACH.md); the interview event remains unbound.

## Event ownership

The mission builds this area in `CreateB2Entry` → `CreateDrainage`. Its [interaction code](../unreal/MGRemaster/Source/MGRemaster/Private/MGB2Drainage.cpp) checks the active floor, range, view and clear path in `FocusedDrainage` before accepting E/X. `TravelWorksLift` handles both lift circuits. `RefreshDrainage` sets the door and locker from committed progress. The only bound cinematic cue in this area is [cin.11.dozer](CUTSCENE_BIBLE.md#cin-11-dozer). `TickDrainage` displays its three-second caption on the first clear view. Walking away needs no skip.

[Radio selection](../unreal/MGRemaster/Source/MGRemaster/Public/MGCodecExpansion.h) uses the active floor and inventory supplied by `GetTransceiverDialogue`. The [manual calls](../data/codec_expansion.csv) use suffix `.sch` for Schneider and `.hq` for Big Boss. The two channels are the current prototype channels. Historical tuning changes remain open.

| Pair | When a player calls |
|---|---|
| `b2.works` | 1F before the hold or Card 5 |
| `b2.held` | 1F after the hold and before Card 5 |
| `b2.store` | Roof before Card 5 |
| `b2.carry` | Roof after Card 5 |
| `b2.lobby` | 1F after Card 5 and before Card 6 |
| `b2.static` | Basement without the antenna. Schneider is unavailable, HQ still answers. |
| `b2.records` | Basement with the antenna before Card 6 |
| `b2.return` | Basement with the antenna and Card 6 |
| `b2.six` | 1F after Card 6 |

## Verification

Run the portable suite, the register and campaign validators and the private room tests described in [the source audit](J2ME_ROOM_AUDIT.md). The layout test expands solids by the pawn radius and follows routes in both directions. This approximates capsule clearance in plan.

In UE 5.9, test both shoulders with keyboard and controller. Enter looking away, re-enter, take each path first, obstruct a stroke, leave mid-cycle and try the desk too early. Compare a parked return with a bypass. Interrupt each write, reload on each floor and check the card before and after collection. Test both interview exits independently, with and without the antenna. Check the vertical sightlines, audio distance, caption legibility, cover release and camera boom clearance. Measure how many players discover the drain and associate the scale stop with the desk unaided. Native collision, animation, packaged sound, pacing and source-edition playback remain open.
