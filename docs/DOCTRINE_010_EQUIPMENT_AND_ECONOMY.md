# Doctrine 010 — Equipment, weapons and resource economy
Binding under 000/009. Konami MSX manual pages 8, 10, 11 establish acquisition, numbered cards, class-dependent limits, weapon and equipment roster. All placements below are remake candidates until J2ME evidence is acquired. Do not overwrite current prototype quantities or identities silently.

## Equipment placement and function
| Definition | Earliest proposed availability | Function / why | Cost / limit / alternative |
|---|---|---|---|
| Cigarettes | Insertion, retained source baseline | Character detail and source-specific endgame callback | No required health loss or timer exploit; investigate original variation |
| Cards 1–8 | Stages 01,02,06,09,11,12,12,15 | Individually numbered doors; preserve lower cards and mark matching symbols | Not cumulative clearance; wrong card denial never mutates state |
| Ration | First truck; labelled stores thereafter | Recovery and resource planning | Explicit equip/use; optional emergency auto-use setting; class cap; no mandatory purchase |
| Binoculars | First truck yard | Scout exterior patrols and entrances | Player stops; no X-ray or through-door knowledge |
| Gas mask | Card 1 store before gas rooms | Hazard protection | Equip before exposure; exit possible; no compulsory unannounced damage |
| Box | B1 3F logistics store | Contextual concealment and camera bypass | Stationary plausible placement, exposed movement or inspection compromises it |
| Silencer | Optional four-guard encounter | Reduce in-game gun report | Limited to compatible weapons; visible shots still evidence |
| Enemy uniform | B1 basement hidden cache | B2 entrance social access | No global invisibility or electronic immunity |
| Blast suit | B1 basement via Card 3 | Explosion protection and rooftop traversal precedent | Mobility trade-off candidate; no stacking hidden immunities |
| Thermal goggles | B1 sensor area before tougher laser route | Show otherwise hard-to-read sensors | Reduced field detail; alternative readable timing |
| Parachute | B1 upper floor after Machinegun Kid route | Safe descent from designated roof exit | Prompt and clear launch/landing; no blind leap required |
| Mine detector | Roof control room | Reveal game mines in local range | No global map reveal; safe verge and observation |
| Antenna | Source-gated comms store | Restore codec access during jamming | No effect on physical guard alert |
| Flashlight | B2 storage before tunnel | Reveal traversal hazards | Beam can reveal presence; tactile/contrast equivalent for accessibility |
| Antidote | B2 store before second desert | Cancel poisoning | Finite; no permanent damage on missed pickup |
| Compass | Jennifer-linked B2 cache | Navigate second desert | Landmark route and readable heading; no random teleport |
| Body armour | B1 revisit, Card 4 | Reduce bullet damage | Does not protect gas, drowning or laser hazards |
| Oxygen tank | B3 preliminary visit | Access B2 submerged path | Readable oxygen meter, air pockets and return routes |
| Transmitter | Gear recovery | Original unwanted tracking reveal | Remove through inventory; no clairvoyant guard tracking, clear feedback |
| Chaff | Existing armoury candidate | Electronic disruption | Two, eight seconds, own radar disabled; no guard stun or memory reset |
| Maintenance coveralls | Existing gallery | Contextual service disguise | Optional, no original identity-gate bypass |

## Weapon definitions
Handgun (baseline aimed shot, ammunition); SMG (sustained in-game fire, accuracy/ammo trade-off); mine (Tank encounter requirement pending source, recoverable supply); plastic explosive (authored weak walls and TX-55, no free-form real-world recipe); remote missile (authored control panels, player stationary in control mode); grenade launcher (Bulldozer/Hind comparative dependency); rocket launcher (resistance-linked late-game countermeasure); prototype stun pistol (later-series nonlethal option, never substituted as source-verified handgun). Each needs equip animation, HUD quantity, fire/impact sound, obstruction check, inventory cap, pickup source, damage category, alert and recovery behaviour. Do not force real-world equipment details or mimic proprietary assets.

## State and economy
Use stable item definitions separate from pickup instances. Track owned, quantity, equipped, active effects, source ID, consumed/looted flag, class, checkpoint snapshot; capture moves owned resources into confiscated snapshot, not a fabricated starter loadout. Restore exactly once. Never award duplicate unique equipment on reload or Vale replay. Finite tactical caches and explicitly marked renewable essential supplies; refill only to cap, no stacking or shop grind. If full, leave pickup available. Never require an item located beyond its own gate. Every mandatory boss has a reachable supply reserve and retry snapshot. Verify checkpoint atomicity at pickup, use, death, capture and optional mode change.

Normal tuning candidate: 4 class bands; initial ration cap 2 then 3/4/5, handgun reserve 12/18/24/30, other capacities derived from encounter needs rather than copying an undocumented table. These are not original values; reconcile actual source and playtest before applying. Existing stun 8, ration 1 and chaff 2 remain prototype unchanged until migration. UI shows count/cap, contextual help, worn marker, invalid selection reason and acquisition location in log. Test low/zero resources, max-cap pickup, repeated reload, required item accessible, all optional tools absent. 
