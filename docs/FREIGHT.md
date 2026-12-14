# Tideworks • The Foreman

The PC FreightMode source connects the original pump hall, lift, yard and departure in one Unreal 5.7 world. The same pawn and run state persist through a brief optional camera cut. The project still boots into its existing mission. The connected mode starts fresh at intake, without touching mission saves. The browser route study is a separate layout tool.

## Launch

On a Windows development host with Unreal 5.7 and C++ build tools, run `./scripts/play_freight.ps1` from the repository. Supply `-EngineRoot` if needed. Use `-YardOnly` for the earlier isolated test that imports a valid completed version 2 record. The script builds the editor target and requests the FreightMode override on the Entry map. This launch path awaits verification on an Unreal host.

| Action | PC | Standard Gamepad |
|---|---|---|
| Move and look | WASD and mouse | Left and right sticks |
| Run | Hold left Shift | Hold left stick click |
| Swap shoulder | Q | Right stick click |
| Use nearby station while facing it | E | Left face button |
| Shift caller | F | Top face button |
| Ring last hall panel or play a yard bell | R | D-pad left |
| Replay the home call once learned | T | D-pad down |
| Leave the cab shot | Move, look or Space | Either stick or A |

## The home call

[Watch the 5.8-second Blender shot study](art/Len-reply.mp4) or [listen to the six-card departure](audio/Sixth-light.wav). The study uses the procedural worker mesh and game bell synthesis. The cab is restaged for Blender. Dialogue is captioned. The Unreal mode runs its own live camera and never loads the video.

Use the crew clock, quay log or yard register to hear three strikes. Captions pair each pitch with the marks on its console. In the yard, face **III Shift bell**, **I Dispatch**, then **II Return**, ringing each once. Take as long as you like. Starting again at III works after a mistake. The race remains available with the usual Use button. Remembering the tune works even if you skip the lesson.

On the last strike the camera moves in as Len answers. Skipping leaves the answer intact and never chooses a departure. Use Return to bring him down or Dispatch to leave him behind once the cab clears. Listen for the sixth strike at roll call and watch the card rack.

For a blind playtest, ask what the crew just taught, what Len did in response and who made it home. Repeat with sound muted and with the camera skipped. Check that the decision is clear before pressing Use.

Run `bash tools/render_reply.sh` to rebuild the study and audio. Run `g++ -std=c++17 -O2 tools/test_sixth.cpp -o /tmp/sixth && /tmp/sixth` for standalone bell, skip and ending checks.

## First run

At intake, look for the optional tag and caller on the left. Try the caller here to open the three-bar lane. The other ways through are the north relay, vent and wheel, or using the tag in person. The record is on the far side of the quay. Call the lift and walk across when the platform is level and the shutter is clear. Going back for the log does not restart the foreman.

## Playtest

Stand at the arrival bay. The amber cab travels along the overhead rail. Find Dispatch and watch the operator cross towards you. Reach Return first. A loss costs the attempt. After two losses the cab slows. Once the first crossing succeeds, the foreman parks above Dispatch. Ring the bell to call him to the crew landing. See whether the player can explain what made him leave.

The first caller signal in the yard can turn the cab back for three seconds during the race. Alternatively, save it for when the foreman blocks Dispatch. The cab light changes and the display says ANSWERING. He recognises a second signal. The physical bell always remains available. The intake demonstration does not use up this opportunity.

The initial 16.4 m cab crossing takes about 7.7 seconds. After two misses the window stretches to 15.6 seconds. These are simulated travel times, not measured player timings. Check whether a new player spots the change of direction before the delayed hint.

With no register, reclaim Dispatch during his absence. Missing the opportunity leaves the bell available. With a record, the crew keeps him at the landing. Dispatch releases the car without him. Return brings him down. Read the local register before ringing if the saved run lacks the quay record. The record and register unlock the same choice.

Beyond the partition, collect the basket and then the receipt before boarding. These are encounter-local story flags with visible props. The headphones do not restore the main inventory. The receipt reveals that someone received nine minutes of audio and issued eleven seconds. The final radio line depends on the player's choice.

## Evidence and limits

Run `g++ -std=c++17 -O2 -Wall -Wextra -Werror tools/test_link.cpp -o link-test` and execute it. The grid test checks four opening methods with and without the log. It also tests caller timing, the lift interlock, articulated limb geometry, stride reach and settling to idle. The procedural gait uses distance travelled and flat-floor contact. Slopes, turns, foot sliding, camera response and animation quality require engine review.

Run `g++ -std=c++17 -Wall -Wextra -Werror tools/test_freight.cpp -o freight-test` and execute the resulting binary. It covers the rules used by the mode, including malformed flags, both decisions, missing evidence, retries and item order. It does not run Unreal.

Before joining the mission, verify startup and possession, shoulder clearance, stick response, cab visibility, station reach from either side, collision around the rising partition, readable dialogue and both endings with unfamiliar players. Capture first-run completion, missed cues and recovery times. Current figures are procedural proxies. In-engine animation, voice, environment art, actual inventory handover and persistent post-encounter progression remain open.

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

Watch actors use non-blocking procedural meshes. Search movement is limited to authored waypoint paths. The bell, radio and crew currently use caption feedback. The local C++ checks exercise round trips, collision envelopes, lost contact, report relay, repeat checks, crouch settling and route state. Verify perceived fairness, overlap, visibility, shoulder framing, camera transitions, controller ergonomics and readable HUD timing in Unreal. Run a blind playtest where one player must finish after a report and another must explain the crew-room consequence without a walkthrough.
