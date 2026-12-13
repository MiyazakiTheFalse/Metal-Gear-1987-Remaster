# Tideworks • The Foreman

Standalone PC encounter for Unreal 5.7. The project still boots into its existing mission. This mode reads a completed version 2 checkpoint once and never writes to the mission slot. The browser route study is a separate layout tool.

## Launch

On a Windows development host with Unreal 5.7 and C++ build tools, run `./scripts/play_freight.ps1` from the repository. Supply `-EngineRoot` if needed. The script builds the editor target and requests the FreightMode override on the Entry map. This launch path awaits verification on an Unreal host.

| Action | PC | Standard Gamepad |
|---|---|---|
| Move and look | WASD and mouse | Left and right sticks |
| Run | Hold left Shift | Hold left stick click |
| Swap shoulder | Q | Right stick click |
| Use nearby station while facing it | E | Left face button |

## Playtest

Stand at the arrival bay. The amber cab travels along the overhead rail. Find Dispatch and watch the operator cross towards you. Reach Return first. A loss costs the attempt. After two losses the cab slows. Once the first crossing succeeds, the foreman parks above Dispatch. Ring the bell to call him to the crew landing. See whether the player can explain what made him leave.

With no register, reclaim Dispatch during his absence. Missing the opportunity leaves the bell available. With a record, the crew keeps him at the landing. Dispatch releases the car without him. Return brings him down. Read the local register before ringing if the saved run lacks the quay record. The record and register unlock the same choice.

Beyond the partition, collect the basket and then the receipt before boarding. These are encounter-local story flags with visible props. The headphones do not restore the main inventory. The receipt reveals that someone received nine minutes of audio and issued eleven seconds. The final radio line depends on the player's choice.

## Evidence and limits

Run `g++ -std=c++17 -Wall -Wextra -Werror tools/test_freight.cpp -o freight-test` and execute the resulting binary. It covers the rules used by the mode, including malformed flags, both decisions, missing evidence, retries and item order. It does not run Unreal.

Before joining the mission, verify startup and possession, shoulder clearance, stick response, cab visibility, station reach from either side, collision around the rising partition, readable dialogue and both endings with unfamiliar players. Capture first-run completion, missed cues and recovery times. Current figures are procedural proxies. In-engine animation, voice, environment art, actual inventory handover and persistent post-encounter progression remain open.
