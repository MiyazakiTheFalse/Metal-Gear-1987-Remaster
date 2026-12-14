# The Foreman · Transfer 047

[Watch the ten-second cab study](art/Transfer-047.mp4). The Blender preview uses the project's procedural worker mesh, captions and synthesised lift brake, paper and radio sounds. Unreal stages the shot live and displays the transfer as a readable insert. There is no recorded voice performance.

## Where it fits

Gray Fox's rescue leaves the player looking for a scientist. The freight record links the scientist's equipment to a supposedly empty car. Use the lift once to complete the escape and secure the checkpoint. Face the same console and interact again to follow the transfer from Vale's perspective. This is an optional original side story. Tideworks names the industrial site.

The second interaction loads the sorting floor. Walk into the yard to trigger the insert once. A completed checkpoint carries the service tag and quay record forward if acquired. In the yard, Vale discovers that someone filed a transfer in Vale's name at 23:40, before the rescue briefing at 03:10. The file is available with Tab or D-pad up even if the scene is skipped.

Collect the receipt and board at Outbound. The optional tape changes the radio exchange. The radio exchange plays without a mandatory delay before returning. Press E or X to return to the completed rescue checkpoint. The log records the latest finished run. Replaying to completion replaces the previous lead.

| Outcome | Mission log |
|---|---|
| Vale leaves alone | The receipt points to Annex 3. The destination remains unconfirmed. |
| Len accompanies Vale | Len identifies the east intake at Annex 3. |
| Vale challenges Len with evidence and takes him along | Len also identifies who altered the paperwork. |

Annex 3 is a lead for a future area. This change adds no playable Annex 3 map. The interlude loads a separate game mode and pawn. The rescue checkpoint retains the mission and service flags. No equipment or patrol state is copied back.

## Following the empty car

[Sorting floor](art/sorting.jpg) · [Maintenance gallery](art/gallery.jpg) · [Spatial design precedent](DOCTRINE_005_SPATIAL_STRUCTURE.md)

In the normal mission, inspect the completed lift a second time. There is one level load and a change to Vale. The 34 by 22 metre sorting floor has a safe landing, an optional [Night Issue room](NIGHT_ISSUE.md) off the north wall and one inspector crossing the east aisle. The rails point to the yard. The three-bar gate repeats the pump hall language. There is no mandatory stop or timer here. Each side aisle leads back to the rails.

| Landmark | What the player learns | Consequence |
|---|---|---|
| I · North printer | The signed weigh ticket shows zero load at 22:50 | Recovers the seal, opens III and Night Issue, and rings the east bell. A copied seal cannot count twice. |
| II · South telephone | Dispatch asks Len to collect 047 at Return | Bluff at Intercom or use the relief phrase with the vest at Return. The bluff gets one attempt. |
| Night Issue · Striped vest | Vale’s name is on a locker already | Walk past an unsuspecting inspector. Sprinting or lingering in front of them risks a check. Move on when they ask to read the badge. |
| III · Centre rail | The tag still works on this floor | Straight through without spending the shift call. |
| Yard threshold | The booking predates the briefing | The insert runs once. Backtracking for either clue leaves the clock running. |

Radio advice is optional on the sorting floor and before committing in the yard. Connecting the gallery crew line changes who answers some questions. Ask again while the same exchange is on screen for a direct hint. The call leaves the clock running.

Sort-floor clues last for this run. Reloading returns to the rescue checkpoint. Verify in Unreal by returning during a bluff, crossing the threshold twice, and finishing with just the receipt. Check that the phone cannot refresh a spent bluff. Add `-SortingOnly` to practise this room without importing a save.

## Rescue area

[View the threshold](art/threshold.jpg) and [records alcove](art/records.jpg). The stills are Blender environment studies from the same geometry tables. They omit character proxies. The lamp, ledger and numbered enamel plate identify an optional stop opposite the bunk. The light by the second panel fades up as the conversation resolves.

| Location | Opportunity | Effect if missed |
|---|---|---|
| First bunk, wall opposite | Copy the three-bar tag for the centre route | A spare waits in the three-bar locker beyond the second panel |
| Records desk 047 | Copy Len’s empty-car seal before or after the conversation | The quay record and the yard duplicate remain available |
| Corridor locker | Pick up the same tag if still missing | The north relay and south wheel still work |
| Quay archive | Recover a second record before boarding | Compare the register at Return in the yard |

The desk copy survives a checkpoint reload. It never toggles the later quay or shutter flags. No optional pickup bypasses the conversation. One round crosses the corridor beyond the second panel. The manifold, south pumps and quay each have a separate worker. No new round starts at the rescue. The route checker samples each segment at 30, 60 and 120 Hz with an expanded capsule footprint. It checks both optional stops, all route gates, the room sequence and standing clearance at checkpoints. It cannot establish live AI behaviour or player difficulty.

The first tag now sits on the approach to the seam. The corridor locker covers players who rushed the conversation. The corridor round starts beyond the second panel to leave space for the revelation. Separate manifold and pump rounds give the two approaches different rhythms. The quay round crosses the bays and leaves the lift checkpoint clear. The gallery gives a view of the archive and a route back across the pump hall. Tag III opens the west entrance early. The quay record opens both entrances even without a tag. Connecting the reels opens the east passage, restores crew help on reload and grants three seconds on the first race independently of the caller.

| From intake | Lift | Via archive to lift |
|---|---:|---:|
| I · Relay | 53.36 m | 55.73 m |
| II · Vent and wheel | 43.62 m | 70.10 m |
| III · Tag | 41.62 m | 58.56 m |
| Gallery plus crew line | — | 59.72 m |

These are shortest walks from (1620, 0) on a 20 cm eight-direction grid with a 40 cm clearance radius and 150 cm interaction reach. They exclude patrol waits and animation. Route I earns its length when visiting the archive. II is the quick untagged exit. III saves only two metres over II on the direct walk, so early gallery access, the next shutter and the shift call carry most of the tag's value. No ending requires it.

To reproduce the room studies, run `POSE=records SCALE=80 SAMPLES=48 blender -b -t 8 -P tools/foundry_preview.py` from the repository and repeat with `POSE=threshold`.

## Playtest launches

Use Unreal 5.7 on Windows with C++ build tools. Start the normal mission for the save and return path. For independent tests, run `./scripts/play_freight.ps1` from the repository with `-EngineRoot` if needed. It starts Vale in the pump hall. Add `-YardOnly` to start at the yard and read any valid completed version 2 rescue checkpoint. All practice launches leave the rescue save unchanged. The offline browser study covers the earlier layout only.

| Action | Keyboard | Standard gamepad |
|---|---|---|
| Move and look | WASD and mouse | Left and right sticks |
| Run | Hold Shift | Hold left stick click |
| Swap shoulder | Q | Right stick click |
| Use a nearby station while facing it | E | Left face button |
| Shift caller | F | Top face button |
| Bluff at Intercom | R | D-pad left |
| Ask over radio, press again for direct advice | V | D-pad right |
| Offer relief at Return | R | D-pad left |
| Review the plan in sorting or the file in the yard | Tab | D-pad up |
| Skip the insert | Space or fresh movement | Bottom face button or fresh movement |

## Four ways through

**Take the night shift.** Print the ticket at the scales, put on the vest in Night Issue, then listen at the south phone. The phone can also come first. Use R or D-pad left at Return before starting the race. A report or an exposed bluff requires a shift number from the register. Choose Return to take Len along or Dispatch to leave him. Only the evidence route reveals who changed the paperwork.

**Investigate.** Bring the seal and quay amendment straight to Intercom. With only one, read the register. Compare it with the quay log or the signed crew statement. In a direct yard start without either, inspect the duplicate seal at Return. Show the conflicting records at Intercom. Len gives up control of the car indefinitely. Use Return to take him along or Dispatch to leave him behind.

**Bluff.** Listen to Dispatch on the sorting floor or read the register, then impersonate Dispatch at Intercom. You get one ten-second window to reach Dispatch. Missing it exposes the bluff. The investigation and the race remain available. With evidence you can still change your mind and confront Len during that window.

**Race.** Start at Dispatch and reach Return before the cab crosses the rail. The initial crossing takes roughly 7.7 seconds, or 6.7 after a watch report. After two losses the window stretches to 15.6 seconds. The shift caller can turn the cab back for three seconds or draw Len away once he blocks Dispatch. A second signal is recognised. The intercom remains available. With the register or log, a successful crossing and call unlock the departure choice. Without either, reclaim Dispatch before the landing check ends. Retry a missed call from Intercom.

## Verification

Build each of `tools/test_manifest.cpp`, `tools/test_freight.cpp`, `tools/test_link.cpp` and `tools/tideworks_check.cpp` with `g++ -std=c++17 -O2 -Wall -Wextra -Werror`, then execute the binaries. Rebuild the video with `bash tools/render_manifest.sh`.

Unreal build and playtest still required. Test a fresh rescue, a restored checkpoint, missing records, all three practice launches, save failure, replay and return. Check whether a new player can explain whose name appeared, why the time matters, and what evidence changes Len's response. Repeat muted and with the cutscene skipped. Check held movement through the doorway, controller prompts, caption clipping, intercom reach, cab clearance and the saved log after restart.

## Watch and recovery

In the connected PC mode the operator starts on foot with no combat loadout. There are three watch rounds. The north lane is the short crossing, the crossover changes direction between the centre and south aisles, and the quay round puts the optional record in play. No new watch members spawn on arrival. The foreman retains his own encounter rules.

| Player choice | Keyboard | Standard pad | Consequence |
|---|---|---|---|
| Toggle low posture | C | Right face | Shorter gait, lower shoulder camera and smaller capsule |
| Walk slowly | Hold left Ctrl | Hold LB | Deliberate pace without changing stance |
| Review deck | Tab | D-pad up | See walls, stations and the last bell while play continues |
| Ring the last activated panel | R | D-pad left | A nearby available watch member investigates. A successful ring consumes that panel's callback |
| Answer a challenge with a service tag | E | Left face | Each watch member accepts the explanation once |
| Sign out the crew | E at clock | Left face at clock | After venting, earn three seconds of help on the first freight attempt |

A question mark shows growing attention. An exclamation mark shows the remaining opportunity to answer. Losing contact starts a search that uses the last known location. Search gives way to caution and ordinary rounds. The plan never displays live guard positions. A report can draw one colleague and changes the first cab attempt from roughly 7.7 to 6.7 seconds. The later recovery window remains available.

The crew room adds a two-door loop between the vent and wheel. Take the long way, cut through the room, or turn back from the clock without committing to a lane. The completion summary tracks reports, accepted checks and crew help.

### Review before sign-off

Watch actors use non-blocking procedural meshes. Search movement is limited to authored waypoint paths. The hall callback, radio and crew use caption feedback. The local C++ checks exercise round trips, collision envelopes, lost contact, report relay, repeat checks, crouch settling and route state. Verify perceived fairness, overlap, visibility, shoulder framing, camera transitions, controller ergonomics and readable HUD timing in Unreal. Run a blind playtest where one player must finish after a report and another must explain the crew-room consequence without a walkthrough.
