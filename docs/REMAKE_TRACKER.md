# Remake delivery tracker

The [delivery backlog](../data/remake_backlog.json) owns status and acceptance criteria. Preserve existing code and placement contracts. Dependencies govern integration and acceptance. Parallel prototypes can proceed. The [mobile audit](J2ME_ROOM_AUDIT.md) covers static room, item and event data. Mobile playback and Unreal verification remain open. MSX provides comparisons and modern MGS informs presentation.

The [fix log](../data/fix_log.csv) is the issue-level record; see [triage rules](FIX_LOG.md) and [campaign acceptance](CAMPAIGN_ACCEPTANCE.md).

Follow Doctrine 000 for acceptance tests, evidence and compatible saves and controls. Reserve done for a packaged playtest with all dependencies complete.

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
| EGGS | P3 | Optional discoveries and series homages | planned | FLOORS |
| QA | P0 | Full first-act playtest and regression | blocked | BUILD |
| PASS_BASELINE | P0 | Playable major implementation baseline for refinement passes | planned | BUILD, SOURCE, INV, RANK, CARDS, WEAPONS, TOOLS, GAS, CHARGES, FLOORS, INSERT, EARLY, MERC, CAPTURE, PRISON, GUNNER, TRACKER, BASEMENT, DOGS, SECURITY, DISGUISE, UTILITY, KID, MOVEMENT, CODEC, ROOF, HIND, DESERT1, TANK, DOZER, B2, FIRE, MADNAR, BRAD, TUNNELS, DESERT2, WATER, DUCK, TX55, FINAL, QA, FAILURE |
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

Delivery status measures full acceptance; dispatch gate determines next action. Do not select a partially implemented work package merely because its status is partial. A source or native gate is not an instruction to rewrite existing mechanics. Separate implementation from fidelity/native acceptance: a documented, reversible authored adaptation may advance while original-edition verification is pending; never certify it as historical fact. Existing practice and saves remain protected.

| ID | Next gate | Specific remaining action |
|---|---|---|
| BUILD | native | Run current UE5.9 diagnostic with full expected revision and clean checkout; attach JSON, console and fresh UBT log; fix first fatal compiler/linker error. |
| SOURCE | source | Exact private archive recovered and SF-01–11 static candidates matched; witness gameplay and checkpoint cases; do not promote static hypotheses. |
| INV | native | Verify implemented stock, selection, capture and transfer; generic ownership migration only if a concrete unsupported item requires it. |
| RANK | native | Fifteen authored eligible sites support Class 4; native-test all routes, clue comprehension, rank changes, harm, checkpoint rollback and practice isolation; compare exact-edition roster independently. |
| CARDS | native | Authored Card 7/8 collection and numbered access implemented; native geometry, save, return and legacy recovery acceptance; compare exact-edition acquisition independently. |
| WEAPONS | source | Shared specialist recovery and durable thermal encounter credits implemented; compare unbound original weapon classes and their distinct gameplay purpose before adding new stock; native combat and checkpoint acceptance. |
| TOOLS | native | Cigarettes, binoculars, box and existing tools implemented; test actual contexts, camera and concealment. No duplicate implementation. |
| CIN | native | Review current scripted and source-bound scenes in engine; source gate actual late narrative events. |
| ART | native | First-act source lookdev candidates span coast, B1, prison, Tideworks and Gunner. Verify shader import, actual cameras, readability, rigs, performance and captures before wider visual propagation; continue original title asset/scene work under MENU. |
| AUDIO | native | Original title study, independent score/ring/interface cue controls implemented; native import, loop/mix, world-space mix, VO and warning-priority acceptance remain. |
| MENU | implementation | Original illustrated title, custom lettering and score source-integrated; native texture import/capture and isolated 3D title lookdev/transition benchmark next. |
| EGGS | native | One optional discovery source prototype implemented; test discovery and tone before adding more. |
| QA | native | Run keyboard/controller acceptance after clean engine build. |
| PASS_BASELINE | dependency | Authored progression reaches final report at source level; run native build and complete the s01–s17 checkpoint/route acceptance matrix, with source comparison separate. |
| PASS_NUANCE | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_UX | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_LEVEL | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_CIN | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_PACE | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_DRESS | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_UI | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_ART | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_SOUND | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| PASS_LIGHT | dependency | Execute the linked production review only after playable baseline; record concrete findings, not repeated speculative source passes. |
| FAILURE | source | Life-depletion and authored campaign escape expiry Game Over implemented; verify original required-hostage and escape rules independently; native Continue/Exit and final report acceptance. |

For subsequent passes update the JSON and regenerate this view with `python tools/validate_remake_backlog.py --write`. Run the validator without flags to verify the view. Source-only testing is not UE playtesting.
