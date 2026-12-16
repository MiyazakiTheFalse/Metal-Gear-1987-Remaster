# Rooftop traversal

## s09 · upper.parachute · upper.roof_deck · upper.roof_lookout

A player reaching the hot deck can put on the blast suit and cross directly, or keep another item selected and use the outer verge and sheltered bridge. Either path allows retreat. The player can change their mind on the bridge, including while crouched. The new wind protection follows [the mobile edition's equipment evidence](J2ME_ROOM_AUDIT.md). The layout, speed limits and exhaust are original adaptations under Doctrines 005, 014 and 016.

| Contract | Decision |
|---|---|
| What | The equipped blast suit prevents central exhaust damage and removes the wind speed limit. Carrying it in the pack grants neither effect. |
| When | Defeating the barracks boss opens the store and deck. Both crossings open on barracks victory; the parachute is reserved for later departure. The far parapet stays closed. |
| Where | The 12 × 20 m deck leads to two 7 × 4 m bridges between x = 19000 and 19700 cm. The exposed line is centred on y = 0, the sheltered line on y = 650. Both join an 18 × 20 m lookout. |
| Who | The equipment component owns active selection. Player movement and the mission sample the same wind rules and game clock. No change to guard knowledge. |
| Why | The player can use the suit immediately, learn the exposed route from either end and return without supplies or additional pickups. |
| How | Select the suit in the existing item window. Both signs show weather state. Captions and wind or creak cues accompany bridge entry and changes in phase or protection. No forced camera, input inversion, displacement or forced fall. |

## Decisions and verification

The mobile equipment description, radio guidance and script 38 support protection against wind. An earlier prototype only protected against exhaust. The revised rule removes the entire wind cap while equipped, including the calmer interval. Normal stance and evasion speeds still apply. No other hazard or damage rule changes.

A cycle comprises five calm seconds and three gust seconds in game time. Exposed travel without the suit is capped at 280 and 160 cm/s respectively. The sheltered crossing never applies a wind cap. Hot exhaust allows 0.6 seconds on entry and repeats every 0.85 seconds. Equipping the suit resets this exposure. Dropping protection starts a fresh grace interval. Loading restores ownership from existing flags and recomputes protection from the active item. Crossing consumes nothing.

Keep the parachute milestone but remove its unsupported bridge lock. The direct crossing is 7m between mouths; from central thresholds the offset crossing adds 13m of lateral travel along the reference centreline. The sheltered route arrives behind a transverse machinery screen, preserving cover and freeing the active item slot. Actual shortest paths and travel time need UE measurement. A mobile playthrough must establish the precise conditions of the three transfers before departure is enabled. No scripted fall, forced landing or new inventory gate follows from a static reference. Card 4 belongs in a separate courtyard-side room in the source data. The lookout reserve and existing store checkpoint remain available.

Portable checks cover the shared rules, both directions, seams, phase boundaries and changing gear. Unreal verification still needs both shoulders, capsule and camera clearance, muted feedback, sprint, crouch, evasion, menu slow time, save/load and retreat from both ends. Existing cues use the feedback channel. Spatial audio, wind animation, finished exterior art, the encounter and a durable landing remain open.
