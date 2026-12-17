# Tideworks

[Download the standalone route test](Tideworks.html) and open it in a browser. Choose a station below the plan or tap a marked post, then choose **Interact**. Keyboard players can move with WASD or arrows and use E or Space.

![Pump hall approach in Blender](art/annex.jpg)

The Unreal source extends the previous three rooms with a 42 × 24 metre service annex. The diagram in the browser uses the annex's actual collision rectangles and switch positions. Choose Hall only to begin at intake. Full route begins in the transfer court. The inspection render uses the same fixture generator with Blender lighting. No Unreal build or packaged playtest has been performed.

## Three-deck browser study

The default browser route connects three 42 × 24 m plans. The first and last decks and the staff stair are original browser additions. Unreal still ends at the lift. The full route saves completed actions locally if the browser permits storage. Resume replays validated choices at the current deck entrance, resetting distance and elapsed time. Restart keeps the previous checkpoint until the first successful action of a fresh full run. Finishing clears it. Hall-only studies leave it alone. Leaving a deck is a one-way decision.

| Deck | Orientation and flow | Consequence |
|---|---|---|
| Transfer court | Start west of the divider. Loop around the north end to the gallery or round the south end to entry. Check the locker recess before moving the panel. | The upper gallery changes the passenger handover. The tag enables the centre lane. |
| Pump hall | Follow one, two or three bars. Crossovers permit changing lanes. The vent also enables the staff stair between the baffles. | The stair holds the exchange open. The quay record unlocks the ledger. |
| Freight exchange | From the west landing, loop south to dispatch and return, or present the record at the west ledger. Beyond the crossing follow the conveyor to the basket, receipt and outbound car. | No optional item is required. The receipt reveals the difference between the received and issued durations. |

Run `node tools/check_decks.cjs` to exercise the generated script with simulated pointer coordinates and a stub canvas. This checks five complete routes and three hall-only runs per width. It does not validate pixels or physical touch. First-time navigation, elapsed pacing, camera clearance, audio cues and recovery in a packaged build still need testing.

## What changes during play

The first bunk faces an optional service tag. The second room uses a freestanding screen to delay the reveal. The corridor now leads into the intake instead of ending the mission on approach. In the hall, repeated bars connect posts to shutters. Turning back is always allowed. The player can open more than one shutter, return through the crossover or explore the optional record bay before committing to the lift.

| Route | First run | Reason to choose it | Browser distance |
|---|---|---|---:|
| I · North | Pull the relay on the outside wall, cross the north shutter, then call the lift | One operation along a patrol lane | 65.6 m |
| II · South | Vent the line, pass the baffles and turn the wheel near shutter II | Two interactions and more intervening cover | 52.8 m |
| III · Centre | Copy the tag in the starting room and use the central override | Prior exploration saves a second operation | 51.2 m |

For a first visit, try the south path without the tag. Use the wheel before venting to see the recovery cue, then collect the shift record in the north-east bay. For a repeat run, select **Carry service tag** to test the centre route. The distances are measurements of automatic browser walking from the intake. They exclude the earlier rooms and are not Unreal timings.

## Pacing and persistence

The intake, switch actions and quay crossing reset hint timing. Alerts suppress optional guidance. No transition waits for dialogue or suspends movement. E or the left gamepad face button uses the same range, facing and visibility checks as the contextual prompt. The radar switches district at the eastern arch. The lift requires an explicit interaction after the quay has been reached.

Route bits are stored separately from the original six mission bits. Version 2 restores to a fixed milestone. Version 1 maps to safe positions without reusing stale coordinates, and completed legacy runs remain complete. The optional record adds a log entry. Restart still clears the slice save.

## Carriage brake

At the panel, press E or tap Catch as the line enters the striped band. Opening the upper gallery widens that band. Dispatch requires the same action across three successive notches. Missing a catch preserves the previous notches. Step back or press Escape to abandon the attempt and try another route. Timing assist completes the current station immediately.

The quay log gives you a choice between a wider manual brake window and bypassing the brake via the ledger. The staff stair removes the need to use either console. A completed crossing is saved. An unfinished attempt starts over on reload. The closing report shows the crossing method, gallery status, receipt and timing results for the current session.

## Artwork and input

The plan keeps the 42 × 24 m proportions on narrow displays. Rim highlights, shadows, grilles, bolted plates and local light pools are drawn from the deck geometry and cached between changes. The directional marker and path are drawn separately. The row of station buttons provides larger targets on phones and can be reached by keyboard. Choosing a blocked station cancels the walk instead of sending the marker towards a closed wall.

## Verification

- Run `python tools/play_brake.py` with Playwright to exercise live keyboard and emulated touch timing, including a deliberate miss after two catches. The full navigation suite advances simulated time to test all routes reproducibly.

- Run `python tools/test_tide_resume.py` with Playwright and optionally set CHROMIUM to the browser executable. It exercises touch controls at 360 and 1280 pixels, blocked travel, reload on every deck, completed routes and malformed checkpoints. Emulated touch is distinct from device testing. The offline HTML requires no installed plugin.

- Run `python tools/build_tideworks.py` to compile the C++ checker and regenerate the HTML. It flood-fills a 20 cm grid using a 40 cm half-width, checks all 48 valid route states, tests closed shutters, approach points and restore anchors, and samples unobstructed patrol segments at 30, 60 and 120 Hz.
- Run `python tools/play_tideworks.py` with Playwright and Chromium. The optional CHROMIUM variable selects a browser executable. Mouse and touch runs cover all three routes plus a premature wheel attempt and the archive detour. The runner advances simulation between inputs.
- Run `POSE=annex blender -b -P tools/foundry_preview.py` for the inspection render.

The browser simulates routing and switch prerequisites. It substitutes a transfer court for the opening rooms and omits third-person camera, pursuit, combat, Unreal save files and directional interaction checks. The moving marker only illustrates patrol timing. Static tests do not establish playability or real player comprehension. In UE 5.7, verify both camera shoulders, prompt range, saves after each interaction, gate removal, controller input, alert recovery and the cost of the 15 additional unshadowed lights.

## First-act industrial lookdev — Doctrine 026

Prison cell and weak-panel art use a deliberately matte, worn concrete/steel material profile; existing beds and panels share it, while the Tideworks/maintenance batch uses contrasting satin metal, rust and painted equipment. Existing shared shader, no new import dependency. The three established prison shadow pools and Tideworks lane colours remain; softened source radii and modestly reduced intensity are candidates for native tuning, not verified render quality. Small conduit clamps follow existing overhead pipe geometry; no new cover or interactable. The exit accent is explicitly gated by committed rescue/breach flags, and crew line illumination by the existing connected state. Failed writes do not destroy walls or announce progress. Shoot Gunner's security wing uses a third distinct dry steel/concrete finish and ten deliberately authored light pools (two shadow sources), warm stores and cool arena contrast. No change to existing boss cues, encounter credit, guard sight, door or checkpoint rules. Review before/after breach, rescue and reload, each lane, blocked crew line, actual recovery and boss victory/checkpoint failure with both shoulders and mute; capture performance, no approval until native. MGS-14/24/27; Doctrines 004/005/013/017/018/024/025/026; REV-S04/05/06 ART/LIGHT/DRESS; FIX-032/034/036.
