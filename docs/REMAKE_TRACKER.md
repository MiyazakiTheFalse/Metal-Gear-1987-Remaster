# Remake delivery tracker

**Single status source:** [data/remake_backlog.json](../data/remake_backlog.json). Preserve all existing code and placement contracts. Dependencies indicate integration/acceptance, not a prohibition on parallel prototypes. The supplied J2ME edition remains unverified; MSX is comparative. Modern MGS references inform player experience, not new canon.

Statuses: planned, partial, blocked, source_implemented, engine_verified, done. Never promote a source-only implementation to done. Every gap needs its acceptance test, evidence path and compatible save/controls; follow Doctrine 000.

| ID | Priority | Work | Status | Dependencies |
|---|---|---|---|
| BUILD | P0 | Compile current UE5.9 and fix actual errors | blocked | — |
| SOURCE | P0 | Decode and compare supplied mobile edition | blocked | — |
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
| DOGS | P2 | Guard dogs and distinct perception | planned | — |
| SECURITY | P2 | Sleeping guards, communications, reinforcement and body discovery | partial | — |
| DISGUISE | P2 | Enemy uniform social gate and context recognition | partial | CARDS |
| UTILITY | P2 | Utility wing and infrared/power depth | partial | FLOORS, SECURITY, CHARGES |
| KID | P2 | Machinegun Kid encounter and alternatives | partial | WEAPONS, UTILITY |
| MOVEMENT | P2 | Roll/dive animation, stance and CQC finish | partial | — |
| CODEC | P2 | Contacts, frequencies, evolving hints and transcript | partial | RANK |
| ROOF | P3 | Rooftop wind, bridges, blast suit, parachute descent | partial | KID, FLOORS |
| HIND | P3 | Hind D rooftop encounter, detector and Card 4 | partial | ROOF, CHARGES |
| DESERT1 | P3 | First desert, mine detector, mines and B2 approach | planned | HIND, CHARGES, DISGUISE |
| TANK | P3 | Tank | partial | DESERT1 |
| DOZER | P3 | Bulldozer and Building 2 drainage/roof | partial | TANK, CHARGES |
| B2 | P3 | B2 floors, antenna, Card 6, impostor trap | planned | DOZER, CARDS, CODEC |
| FIRE | P3 | Fire Trooper | partial | B2 |
| MADNAR | P3 | Madnar, Ellen, resistance and return journey | planned | FIRE, RANK, CODEC |
| BRAD | P3 | Bloody Brad pair, rocket supply and Card 7 | partial | MADNAR, WEAPONS |
| TUNNELS | P3 | Dark tunnels, flashlight, body armour and Ellen return | planned | MADNAR, CARDS |
| DESERT2 | P3 | Second desert, compass, poison, antidote and B3 visit | planned | BRAD, TUNNELS |
| WATER | P3 | Oxygen, underwater routes and air refuge | planned | DESERT2 |
| DUCK | P3 | Coward Duck and hostages, Card 8 | partial | WATER, RANK |
| TX55 | P3 | Metal Gear facility and source-verified sabotage | blocked | DUCK, MADNAR, SOURCE |
| FINAL | P3 | Big Boss, countdown and escape | partial | TX55, SOURCE |
| CIN | P2 | Opening, capture, boss and narrative cinematics | partial | BUILD |
| ART | P2 | Snake and all boss character models, rig and animation | partial | BUILD |
| AUDIO | P2 | Original VO, spatial sound and adaptive music | partial | BUILD |
| MENU | P2 | Main menu, New Game/Continue/practice, difficulty, save UI | partial | BUILD |
| EGGS | P3 | Optional discoveries and series homages | planned | FLOORS |
| QA | P0 | Full first-act playtest and regression | blocked | BUILD |

For subsequent passes update the JSON and regenerate this view with `python tools/validate_remake_backlog.py --write`. Run the validator without flags to verify the view. Source-only testing is not UE playtesting.
|---|---|---|---|---|
| BUILD | P0 | Compile current UE5.9 and fix actual errors | blocked | — |
| SOURCE | P0 | Decode and compare supplied mobile edition | blocked | — |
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
| DESERT1 | P3 | First desert, mine detector, mines and B2 approach | planned | HIND, CHARGES, DISGUISE |
| TANK | P3 | Tank | partial | DESERT1 |
| DOZER | P3 | Bulldozer and Building 2 drainage/roof | partial | TANK, CHARGES |
| B2 | P3 | B2 floors, antenna, Card 6, impostor trap | planned | DOZER, CARDS, CODEC |
| FIRE | P3 | Fire Trooper | partial | B2 |
| MADNAR | P3 | Madnar, Ellen, resistance and return journey | planned | FIRE, RANK, CODEC |
| BRAD | P3 | Bloody Brad pair, rocket supply and Card 7 | partial | MADNAR, WEAPONS |
| TUNNELS | P3 | Dark tunnels, flashlight, body armour and Ellen return | planned | MADNAR, CARDS |
| DESERT2 | P3 | Second desert, compass, poison, antidote and B3 visit | planned | BRAD, TUNNELS |
| WATER | P3 | Oxygen, underwater routes and air refuge | planned | DESERT2 |
| DUCK | P3 | Coward Duck and hostages, Card 8 | partial | WATER, RANK |
| TX55 | P3 | Metal Gear facility and source-verified sabotage | blocked | DUCK, MADNAR, SOURCE |
| FINAL | P3 | Big Boss, countdown and escape | partial | TX55, SOURCE |
| CIN | P2 | Opening, capture, boss and narrative cinematics | partial | BUILD |
| ART | P2 | Snake and all boss character models, rig and animation | partial | BUILD |
| AUDIO | P2 | Original VO, spatial sound and adaptive music | partial | BUILD |
| MENU | P2 | Main menu, New Game/Continue/practice, difficulty, save UI | partial | BUILD |
| EGGS | P3 | Optional discoveries and series homages | planned | FLOORS |
| QA | P0 | Full first-act playtest and regression | blocked | BUILD |

For subsequent passes update the JSON and regenerate this view with `python tools/validate_remake_backlog.py --write`. Run the validator without flags to verify the view. Source-only testing is not UE playtesting.
