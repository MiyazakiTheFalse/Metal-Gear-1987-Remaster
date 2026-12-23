# Remake delivery tracker

The [delivery backlog](../data/remake_backlog.json) owns status and acceptance criteria. Preserve existing code and placement contracts. Dependencies govern integration and acceptance. Parallel prototypes can proceed. The [mobile audit](J2ME_ROOM_AUDIT.md) covers static room, item and event data. Mobile playback and Unreal verification remain open. MSX provides comparisons and modern MGS informs presentation.

The [fix log](../data/fix_log.csv) is the issue-level record; see [triage rules](FIX_LOG.md) and [campaign acceptance](CAMPAIGN_ACCEPTANCE.md).

Follow Doctrine 000 for acceptance tests, evidence and compatible saves and controls. Reserve done for a packaged playtest with all dependencies complete.

Reviewed source baseline: PR #33 at `64b3c671582135fdbb515409fac35599a74607c9` (CI 50701448858: success). Main remains at `551e98b2053661b0e36f7d2b8bfb175954ed1bc0`. Native build: not verified; native playthrough: not verified; packaged: not verified.

| ID | Priority | Work | Status | Dependencies |
|---|---|---|---|---|
| BUILD | P0 | Compile current UE5.9 and fix actual errors | blocked | — |
| SOURCE | P0 | Decode and compare supplied mobile edition | partial | — |
| INV | P1 | Generalise inventory, stable item IDs, capacity and capture snapshot | partial | — |
| RANK | P1 | Prisoner rescue, four class levels, capacity and harm consequence | partial | INV |
| CARDS | P1 | Cards 1–8 and reusable numbered door actors | partial | INV |
| WEAPONS | P1 | Handgun, SMG, silencer and original game weapon classes | partial | INV |
| TOOLS | P1 | Cigarettes, binoculars and cardboard box | partial | INV |
| GAS | P2 | Gas mask and toxic gas rooms | source_implemented | INV |
| CHARGES | P2 | Plastic charges, mines, remote missile and specialist launcher game tools | partial | INV |
| FLOORS | P2 | Building 1 actual floors, lift hub and numbered doors | partial | CARDS |
| INSERT | P2 | Water insertion, exterior trucks and fortress reveal | partial | FLOORS |
| EARLY | P2 | Pre-capture exploration, gas, moving security and supplies | partial | FLOORS, GAS, TOOLS, WEAPONS, CHARGES |
| MERC | P2 | Four Mercenaries and silencer reward | partial | EARLY, WEAPONS |
| CAPTURE | P2 | Capture performance, confiscation and interrogation | partial | INV, EARLY |
| PRISON | P2 | Weak wall sound, punch interaction and Gray Fox revelation | partial | — |
| GUNNER | P2 | Reconcile Shoot Gunner gear recovery timing | partial | SOURCE, INV, WEAPONS |
| TRACKER | P2 | Unwanted transmitter and discovery/discard | source_implemented | INV |
| BASEMENT | P2 | Hidden passages, dogs and blast suit store | partial | FLOORS, CHARGES, DOGS |
| DOGS | P2 | Guard dogs and distinct perception | partial | — |
| SECURITY | P2 | Sleeping guards, communications, reinforcement and body discovery | partial | — |
| DISGUISE | P2 | Enemy uniform social gate and context recognition | partial | CARDS |
| UTILITY | P2 | Utility wing and infrared/power depth | partial | FLOORS, SECURITY, CHARGES |
| KID | P2 | Machinegun Kid encounter and alternatives | partial | WEAPONS, UTILITY |
| MOVEMENT | P2 | Roll/dive animation, stance and CQC finish | partial | — |
| CODEC | P2 | Contacts, frequencies, evolving hints and transcript | partial | RANK |
| ROOF | P3 | Rooftop wind, bridges, blast suit, parachute descent | partial | KID, FLOORS |
| HIND | P3 | Hind D rooftop encounter, detector and Card 4 | partial | ROOF, CHARGES |
| DESERT1 | P3 | First desert, mine detector, mines and B2 approach | partial | HIND, CHARGES, DISGUISE |
| TANK | P3 | Tank | partial | DESERT1 |
| DOZER | P3 | Bulldozer and Building 2 drainage/roof | partial | TANK, CHARGES |
| B2 | P3 | B2 floors, antenna, Card 6, impostor trap | partial | DOZER, CARDS, CODEC |
| FIRE | P3 | Fire Trooper | partial | B2 |
| MADNAR | P3 | Madnar, Ellen, resistance and return journey | partial | FIRE, RANK, CODEC |
| BRAD | P3 | Bloody Brad pair, rocket supply and Card 7 | partial | MADNAR, WEAPONS |
| TUNNELS | P3 | Dark tunnels, flashlight, body armour and Ellen return | partial | MADNAR, CARDS |
| DESERT2 | P3 | Second desert, compass, poison, antidote and B3 visit | partial | BRAD, TUNNELS |
| WATER | P3 | Oxygen, underwater routes and air refuge | partial | DESERT2 |
| DUCK | P3 | Coward Duck and hostages, Card 8 | partial | WATER, RANK |
| TX55 | P3 | Metal Gear facility and source-verified sabotage | partial | DUCK, MADNAR, SOURCE |
| FINAL | P3 | Big Boss, countdown and escape | partial | TX55, SOURCE |
| CIN | P2 | Opening, capture, boss and narrative cinematics | partial | BUILD |
| ART | P2 | Snake and all boss character models, rig and animation | partial | BUILD |
| AUDIO | P2 | Original VO, spatial sound and adaptive music | partial | BUILD |
| MENU | P2 | Main menu, New Game/Continue/practice, difficulty, save UI | partial | BUILD |
| EGGS | P3 | Optional discoveries and series homages | partial | FLOORS |
| QA | P0 | Full insertion-to-ending playtest and regression | blocked | BUILD |
| PASS_BASELINE | P0 | Playable major implementation baseline for refinement passes | blocked | BUILD, SOURCE, INV, RANK, CARDS, WEAPONS, TOOLS, GAS, CHARGES, FLOORS, INSERT, EARLY, MERC, CAPTURE, PRISON, GUNNER, TRACKER, BASEMENT, DOGS, SECURITY, DISGUISE, UTILITY, KID, MOVEMENT, CODEC, ROOF, HIND, DESERT1, TANK, DOZER, B2, FIRE, MADNAR, BRAD, TUNNELS, DESERT2, WATER, DUCK, TX55, FINAL, QA, FAILURE |
| PASS_NUANCE | P1 | Game design nuance pass (whole campaign) | planned | PASS_BASELINE |
| PASS_UX | P1 | User experience pass (whole campaign) | planned | PASS_BASELINE |
| PASS_LEVEL | P1 | Level design pass (whole campaign) | planned | PASS_BASELINE |
| PASS_CIN | P1 | Cutscene direction pass (whole campaign) | planned | PASS_BASELINE, CIN |
| PASS_PACE | P1 | Pacing pass (whole campaign) | planned | PASS_BASELINE |
| PASS_DRESS | P1 | Set dressing pass (whole campaign) | planned | PASS_BASELINE |
| PASS_UI | P1 | User interface pass (whole campaign) | planned | PASS_BASELINE, MENU |
| PASS_ART | P1 | Art production pass (whole campaign) | planned | PASS_BASELINE, ART |
| PASS_SOUND | P1 | Sound design pass (whole campaign) | planned | PASS_BASELINE, AUDIO |
| PASS_LIGHT | P1 | Lighting pass (whole campaign) | planned | PASS_BASELINE |
| FAILURE | P1 | Game Over, checkpoint Continue, failure taxonomy and series presentation | partial | BUILD, MENU |

## Next-action register (not delivery status)

Delivery status measures full acceptance; dispatch gate determines next action. Do not select a partially implemented work package merely because its status is partial. A source or native gate is not an instruction to rewrite existing mechanics. Separate implementation from fidelity/native acceptance: a documented, reversible authored adaptation may advance while original-edition verification is pending; never certify it as historical fact. Existing practice and saves remain protected. Stage priorities are delivery categories; open P0 defects take precedence (see fix log). Dispatch sequence: BUILD and QA when native host is available; SOURCE when exact-edition playback is available; otherwise take independently implementable work identified by a concrete design/implementation gap; original title and Stone material replacement candidates now await native benchmark; independent rights-cleared art authoring may proceed, prioritising the shared environment kit and verified actual runtime bindings. Do not repeat an implemented package or close formal passes.

| ID | Next gate | Specific remaining action |
|---|---|---|
| BUILD | native | Run current UE5.9 diagnostic with full expected revision and clean checkout; attach JSON, console and fresh UBT log; fix first fatal compiler/linker error. |
| SOURCE | source | Exact private archive recovered and SF-01–11 static candidates matched; witness gameplay and checkpoint cases; do not promote static hypotheses. |
| INV | native | Verify implemented stock, selection, capture and transfer; generic ownership migration only if a concrete unsupported item requires it. |
| RANK | native | Fifteen authored eligible sites support Class 4; native-test all routes, clue comprehension, rank changes, harm, checkpoint rollback and practice isolation; compare exact-edition roster independently. |
| CARDS | native | Authored Card 7/8 collection and numbered access implemented; native geometry, save, return and legacy recovery acceptance; compare exact-edition acquisition independently. |
| WEAPONS | source | Shared specialist recovery and durable thermal encounter credits implemented; compare unbound original weapon classes and their distinct gameplay purpose before adding new stock; native combat and checkpoint acceptance. |
| TOOLS | native | Cigarettes, binoculars, box and existing tools implemented; test actual contexts, camera and concealment. No duplicate implementation. |
| GAS | native | Test mask acquisition, both airlocks, exposure, isolation, optional ration and capture restore; native fog/audio. |
| CHARGES | source | Verify distinct original abstract game-tool roles not yet bound; no duplicate stock; native test existing breach, mine and specialist transactions. |
| FLOORS | native | Traverse every actual lift, floor and reverse route, including Bell House and B2; measure clearance and saved-floor recovery. |
| INSERT | native | Test insertion skip parity, supply truck choices, first patrol sightlines and coastal material/lighting benchmark. |
| EARLY | native | Test both early numbered gates, optional gas/loft/intel branches and capture at minimum stock. |
| MERC | native | Test four-guard store, temporary restraint, retreat/bypass, durable silencer and mixed approaches. |
| CAPTURE | native | Verify actual confiscation/snapshot, scene and skip parity, restore and no arbitrary grant. |
| PRISON | native | Test audible wall evidence, both breaches, Fox rescue and safe return; review reaction performance. |
| GUNNER | native | Test unarmed/small-arms alternatives where available, pressure/recovery, empty stock and durable gear recovery; compare original timing separately. |
| TRACKER | native | Test unwanted transmitter acquisition, local CCTV sensitivity, discard rollback and legacy isolation. |
| BASEMENT | native | Test kennel avoidance, blast suit store, uniform and optional service-return route; original spiral layout separate. |
| DOGS | native | Test rest, movement evidence, occlusion, pursuit recovery and handler/rig presentation. |
| SECURITY | native | Test evidence priorities, ordinary patrols, reporting, camera and body discovery, difficulty and recovery across floors. Check both cameras under disruption, shutter reopening and prior lockdown (FIX-050). |
| DISGUISE | native | Test attire privacy, interrupted change and B2 re-entry inspection with safe egress. |
| UTILITY | native | Test power/infrared, service loop, hazard, floor-local sound and supplies. |
| KID | native | Test four-counter encounter, alternative weapons, reserve and chute unlock on both approaches. |
| MOVEMENT | native | Test stance, roll, prone, cover, restraint and controller input/camera; refine animation from observed defects. Check FIX-051 with both shoulders, all outfits, slopes, water, stoppage and capture on a restored save. Inspect FIX-052 toe clearance on stairs and kit clearance while crouching. |
| CODEC | native | Check the first scientist conversation and all five return contexts, final directive, unvoiced silence and no-radio route. Compare SF-06/09/11 playback separately. |
| ROOF | native | Test wind, bridge, suit, detector, selected parachute and return landing; original sequence separate. |
| HIND | native | Test distinct rooftop encounter, durable specialist credits, reserve and retreat; source placement separate. |
| DESERT1 | native | Test detector, vehicle supplies, tank approach and return; actual original topology separate. |
| TANK | native | Test vehicle pressure, game-tool reserve, saved victory and B2 admission. |
| DOZER | native | Test machine movement, safe bays, optional hold, rooftop Card 5 and both lift directions. |
| B2 | source | Verify original impostor event, antenna and late story; native test existing Card 6 route and factual note. Do not invent an extra mandatory gate. |
| FIRE | native | Test optional thermal encounter, four saved panel credits, dry-edge bypass, reserve and reload; original consequence separate. |
| MADNAR | native | Test earned request, Ellen release, report, both return routes and no-radio TX-55 briefing; original story separate. |
| BRAD | native | Test paired credits, reserve and independent Card 7 pickup in campaign; practice optional; original roster/tool separate. |
| TUNNELS | source | Verify original dark passage, flashlight and armour roles; native test existing two-way earned service shortcut; no duplicate route. |
| DESERT2 | source | Verify original poison/antidote and false-order/topology; native test existing optional compass and both return paths behind Card 7. |
| WATER | native | Test optional air kit, both dry edges, oxygen, wet/dry restore and gear switching; true swimming/source geometry remain open. |
| DUCK | native | Native-test telegraphed exposure pressure, real cover and recovery timing, protected contacts, clean victory and both releases, Card 8 pickup, rollback and practice isolation; original attack pattern, final rig/audio and roster separately. |
| TX55 | native | Test earned briefing/Card 8, all observation orders, explicit durable disable, actual presentation and reload; original sabotage separately. |
| FINAL | native | Test refusal, confrontation, protected countdown retry, both extraction routes, committed report and title; finish rig/credits/audio and compare original separately. |
| CIN | native | Review current scripted and source-bound scenes in engine; source gate actual late narrative events. |
| ART | implementation | FIX-052 needs supplied character sources and independent likeness checks in UE. Audit the remaining wall and floor assemblies. Inspect the camera kit, shared props and FIX-053 in UE5.9 with full and missing packages. Walk both directions through Tideworks, verify collection and restore, and compare freight practice. Keep area and character approvals open. |
| AUDIO | native | Original title study, independent score/ring/interface cue controls implemented; native import, loop/mix, world-space mix, VO and warning-priority acceptance remain. |
| MENU | native | Native-check newly preferred original coastal pair, previous-pair/flat fallback, alpha/crop, motion-off, all input/navigation, frame time and texture memory; final original 3D lookdev and score remain open. |
| EGGS | native | One optional discovery source prototype implemented; test discovery and tone before adding more. |
| QA | native | Run s01–s17 keyboard/controller acceptance through final report and title after clean UE5.9 build; record failures, both routes and slot integrity. |
| PASS_BASELINE | dependency | Blocked on native build and s01–s17 playable authored-route acceptance; track original-edition fidelity independently, not as a reason to rewrite implemented mechanics. |
| PASS_NUANCE | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_UX | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_LEVEL | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_CIN | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_PACE | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_DRESS | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_UI | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_ART | dependency | After playable baseline, execute all 18 ART reviews against the 63-area replacement register, record actual preferred asset/native path and verified capture; link dress/light/UI/cinematic and packaged evidence. Do not certify a room from shared material alone. |
| PASS_SOUND | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_LIGHT | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| FAILURE | source | Life-depletion and authored campaign escape expiry Game Over implemented; verify original required-hostage and escape rules independently; native Continue/Exit and final report acceptance. |

For subsequent passes update the JSON and regenerate this view with `python tools/validate_remake_backlog.py --write`. Run the validator without flags to verify the view. Source-only testing is not UE playtesting.
