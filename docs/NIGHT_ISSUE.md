# Night issue · a room the player can solve twice

**Design target.** Let players work out that Vale can take the night shift, then decide whether helping Len leave is worth a trip back. This is an original Transfer 047 episode. The historical reference is the way a single room presents a patrol puzzle, described in [GameSpot's coverage of Kojima's 2009 GDC talk](https://www.gamespot.com/articles/gdc-2009-kojima-on-forging-metal-gear-teases-next-mgs/1100-6206802/) and [the GO3 presentation](https://www.gamedeveloper.com/game-platforms/go3-kojima-talks-i-metal-gear-i-history-future) (reviewed 14 December 2026). No claim of an equivalent room or shift mechanic in the 1987 MSX2 game or the J2ME edition.

**First visit.** The rails give a bearing from a quiet landing. Follow one light to the printer. The ticket releases two striped grilles beside the scales. Through the first, the same stripes are hanging on a peg with Vale’s name. Wear them, step past the bench and watch the inspector from the other end. Walk to the phone. On hearing the call for relief, decide whether to approach Return in uniform or investigate who arranged this. Going to the phone first should suggest looking for the stripes. Neither order is mandatory.

**Expert visit.** Take III on the tag, observe the crossing, walk through without stopping. Alternatively time the southern aisle, use the phone alone and bluff at Intercom. Neither route requires opening the issue room. A missed call or report must leave a way to finish. Test the return journey from the yard without resetting timers or replaying the insert.

![Night Issue locker and Vale's vest, Blender study](art/issue.jpg)

## Placement decisions

| Placement | Reason | If skipped |
|---|---|---|
| Scales to the west of the north grille | Paper, gate and lift brake share an industrial function. The stub releases both issue grilles and III. It also rings the wired collection bell at the far end. Even a player carrying the seal gains access and can change the patrol. | Both aisles stay open. A tag still opens III. |
| Lit peg just inside the west grille | Vale’s name and the vest repeat the marks on the doors. The story clue arrives before the paperwork in the yard. The locker bank shelters the change. | Watch the inspector, use low cover or present a tag once. |
| Inspector between parcels and the phone | One moving worker can be observed leaving either bay. No spawn on pickup. The landing, printer and vest remain outside the routine sightline. No second guard at the yard threshold. | A report shortens the first race by about a second and prompts Len to ask for a number. No restart. |
| Bell above the east grille | The inspector follows the parcel aisle to the indicator. The player chooses when to print. The bell cannot override a check, challenge or active search. There is no repeat printing. | The inspector continues the ordinary round. |
| Handset in the opposite aisle | The phone offers an immediate bluff and a reason to recognise the vest. A low parcel gives a crouching player a place to wait and watch. | Race the cab, read the register for a bluff, or build a case at Intercom. |
| Offer at Return | The new choice is made at the place where a worker would come off shift. A different input prevents a routine interaction from committing to a handover. | Evidence remains the way to learn who changed the paperwork. |

Walk past in the vest. Sprinting draws attention. Linger in front of the inspector and they will ask to read the badge. Keep moving on the warning to pass without a check. Slowing down after a check starts does not cancel it. Break contact or show the tag once with E or gamepad X. That leaves the shift call available. A report or a failed bluff makes Len ask for the shift number. Read the register to recover. A previously read register is honoured.

At Return press **R or D-pad left** while wearing the vest and knowing the phrase. Once Len accepts, use Return to take him along or Dispatch to leave alone. Taking him along confirms the destination and keeps the evidence ending distinct. Contact with the inspector, the vest and the phrase last for this transfer. Only the existing lead and tape result are written on completion. Backtracking into sorting does not pause a race or reset a spent bluff.

## What the homage keeps

| Design precedent | Decision in Transfer 047 |
|---|---|
| The 1987 MSX2 game treats a room as a patrol puzzle, as described in the talks above. | Watch from the landing, pick an aisle and time the crossing. Both aisles work without a tag or a uniform. The reward for observing the room is a route you can use immediately. |
| [Konami's series history](https://www.konami.com/mg/archive/mgs_tlc/sp/index.html) places the deliberate knock to draw a guard in Metal Gear 2, released in 1990. | Printing a real claim ticket calls the inspector to east collection. The player controls the timing and can see where the inspector goes. The bell has a job even on a shift with no intruder. |
| [Konami's MGS3 disguise advice](https://www.konami.com/mg/archive/ssg/advice_3/advice_mgs3_06.html) describes the risk of being recognised up close. | The vest buys an ordinary walk past. The inspector asks to see the badge before a prolonged stop becomes a check. The same clothing has a second purpose when Len needs relief. |
| [MGSV's support calls](https://eu-support.konami.com/hc/en-gb/articles/9667024720151-Metal-Gear-Solid-V-Call-Menu) let players request advice about the situation. | Ask about a locker bearing your name. Control denies assigning it. If you connected the crew line earlier, the crew can say when they hung the vest. A second call during the same exchange gives direct help. |

The shift change, forged booking and choice of who leaves are original to this episode. Use **V or D-pad right** for a captioned call on the sorting floor or before committing in the yard. Time keeps moving. Opening the plan or interacting ends the call. A badge warning, check, challenge or search takes priority on the floor. No call grants the shift phrase or substitutes for inspecting the evidence.

## Verification and playtest

Use the normal completed lift or **scripts/play_freight.ps1 -SortingOnly** on a Windows Unreal 5.7 build host. The practice option runs without a tag and never reads or writes the rescue save. Tab or D-pad up displays a floor plan with the two stations, grille state, player heading and acquired phrase. The inspector is absent from the plan. Feedback uses synthetic cues and captions. The images use the same procedural geometry with Blender lighting.

Run the checks in [FREIGHT.md](FREIGHT.md). The following are deterministic source simulations in **tools/test_link.cpp**, with a 40 cm clearance radius, point-to-point eye traces through the solid box layout and scripted input speeds. They exclude engine movement acceleration, camera correction and human reaction time.

| Experiment | Observed in the model at 30, 60 and 120 Hz |
|---|---|
| Go directly to the phone and stay three seconds | A check starts at 6.5–6.6 s walking or 3.7–3.8 s running, followed by a challenge |
| Visit the scales first, walk the same route twice, open the same gates both times | Normal bell draws the inspector away. Suppressing only the response produces a challenge |
| Leave the landing ten seconds later with no gear | Same phone visit stays clear. This samples a patrol phase, there is no ten-second unlock |
| Sample the bell every half second across 40 seconds at each rate | 240 independent calls, one visit each to the east indicator, no repeat trigger |
| Vary clue order, imported seal and archive, report, expired bluff and departure | 192 combinations. Both departure outcomes still require a receipt |
| Walk past in uniform, stop nearby in view, or move on during the warning | Walking passes. Lingering leads to a check. Moving on during the warning avoids it |
| Call about the locker with and without the crew line | The answer changes. A repeat call can explain the next step while leaving the clue state intact |

For a first playthrough, record when the player links the stripes, phone and shift change. Distinguish independent discovery, discovery after one radio exchange and use of the direct hint. Check the badge warning can be read and acted on at normal walking speed in the engine.

**Still to verify in Unreal.** Try a blind run without the plan. Ask the player what they expect the bell to do before they use it. Repeat muted, with both shoulders and on a controller. Check whether the watchman's turn is visible from cover, whether the player recognises the bands without colour, whether the phone caption survives a challenge via the plan and whether the player understands the choice between relief and confrontation. Check actual capsule clearance, camera framing, arm motion after changing, the saved lead, replay and the practice launch. These tests are needed to judge fairness and enjoyment.
