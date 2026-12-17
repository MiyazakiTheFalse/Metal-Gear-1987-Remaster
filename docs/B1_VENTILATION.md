# B1 ventilation and chemical store — level design and implementation

## Goal and lineage
The MSX original uses gas rooms and a gas mask to make equipment discovery matter. The remake adapts that idea into a local systemic choice, drawing on Shadow Moses' readable industrial rooms, the Big Shell's facilities and power-control interactions, and MGSV's alternative infiltration routes. Comparative source: https://thesnakesoup.org/metal-gear-msx-walkthrough/. Exact J2ME room/order remains unverified. This is an authored branch, not a reconstructed room.

## Spatial design
The existing 60 x 20 m opening remains intact except for two gaps in its southern security-wing wall. The new 18 x 12 m floor shares the same height. Both entrances are between the existing numbered gates, so the branch cannot bypass either progression requirement. West opening 4 m wide; east opening 3 m wide. The 5.2 m baffle extends from the north wall into the hazardous interior, separating the two clean-air vestibules. Cover breaks long sightlines; extraction duct, wall-mounted extractor props, signs and threshold strips distinguish this room from the yard. All are procedural stand-ins, not finished art.

| Placement (cm) | Reason |
|---|---|
| Respirator (-6980,-650) | Accessible immediately after the first gate, outside gas and near the existing safe anchor |
| West airlock (-6700,-1000) | Early choice to avoid the main patrol corridor; return route before commitment |
| East airlock (-5850,-1000) | Rejoins the security wing on the Card 2 side, without bypassing Card 2 |
| Isolation (-5680,-1160) | Safe east vestibule; accessible via normal corridor without gas exposure |
| Emergency ration (-6200,-1960) | Optional detour deeper in gas; only consumed if inventory has room |
| Baffle (-6250,-1260) | Prevents walking between clean vestibules inside the branch without crossing the hazardous section |

Three choices: continue through ordinary security; equip the mask and use the branch as an alternate flank; approach the eastern control and permanently isolate the hazard for later return. This is not a guaranteed stealth sanctuary: existing guards may pursue based on actual evidence. Do not add another patrol until observing the combined route in UE. No mandatory combat, gas damage or resource consumption. The longer physical route trades distance for different sightlines and supplies, not guaranteed time saving.

## Mechanics and experience
Gas is the region south of y=-1340 inside wing bounds. The first damage pulse is after 1.25 s of unprotected exposure, then 4 health every .5 s. Mask ownership alone does not protect: equip in the item window. Exit, equip protection or isolate ventilation clears exposure immediately. No forced camera or new controls. Local light and signs establish the hazard before entering; phase text distinguishes clean air, mask active, unprotected and isolated states; radar extends to new footprint. Dedicated fog, breathing, spatial ventilation sound and finished mask/face rig are pending. Existing injury and item feedback used. Ration cache remains if full; fixed the original ration pickup likewise to avoid wasting a resource.

Opening flags 64/128/256 add mask, isolation and ration; old flags 0–63 retain identical meaning. Capture requirements unchanged. Mask carried in the opening snapshot, confiscated normally and restored only with gear. Existing saves already beyond capture receive no free mask. This is the first gas room, not a completed campaign-wide distribution of masks or gas hazards.

## Validation
Exact source headers reconstructed locally and matched Git blob hashes 17d82594978daf08790df4ca23d8f162f7fa35f4 (opening) and 70ca4f8f9ae43461c024ff6009ef7ed75bdf8afd (ventilation). C++17 compiled with g++ -Wall -Wextra -Werror: 71 legal opening states, all 15 old legal states preserved; acquiring optional flags cannot change card gates/capture. At 30/60/120 Hz first pulse 1.267/1.267/1.258 s; 32 damage in five seconds; safe-state reset and invalid dt passed. Test: tools/test_ventilation_rules.cpp (local include paths adjusted only).

Static layout regression using actual header blocks and pickup positions, with all three optional prisoner colliders retained, 25 cm grid and 42 cm conservative radius: all 71 legal states preserve gate ordering and hazard-free main route; mask, east isolation and existing Card 2 available before capture; both vestibules connected through gas and not through clean air inside branch; ration reachable. This does not prove facing, LOS, camera clearance, actual physics, or dynamic patrol feasibility. tools/validate_ventilation_layout.py adds the check to packaging preflight.

UE acceptance: approach both entrances with keyboard/controller and both shoulders, verify text alignment and light visibility, equip/unequip in gas, isolate from clean side, cross after isolation, leave and return while alerted, check full and empty ration, fresh and legacy save, capture and recover mask, verify no mandatory route change. Current UE5.9 build remains unverified. No native binary packages or finished gas effects claimed.

Doctrine 026: ventilation surfaces use the shared dry industrial PBR profile (concrete, painted walls, steel duct and threshold). Three softened steady practicals retain gas versus isolated colour distinction, derived solely from the existing committed VentOff bit. The isolation caption, gas mask and damage rules are unchanged; no fog or visibility change is asserted. Native hazard readability, colour-blind play and shader/performance checks remain open.
