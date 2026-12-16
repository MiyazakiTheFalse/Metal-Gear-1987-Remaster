# DOCTRINE 006 — Uniforms, disguises and equipment placement
Status: design contract and source prototype on the wardrobe feature branch; subordinate to Doctrine 000 and integrated experience / spatial structure doctrines. Original MSX2 references are comparative until the supplied J2ME edition is verified. Engine compilation, animation, balancing and playtest remain pending. The standalone wardrobe transaction test was compiled and run with g++ C++17 (30/60/120 Hz cases), independently of Unreal.

## Authority and scope
Every outfit, item, NPC, encounter and UI interaction must answer WHAT, WHEN, WHERE, WHO, WHY and HOW before implementation. Record source/provenance, player-facing consequences, dependencies, interruptions, persistence, and acceptance tests. Classify each as faithful adaptation, later-series homage, or original extension; original extensions must preserve original progression and demonstrate a distinct player benefit. Unverified source coordinates must never be invented as historical fact.

## Outfit registry
| ID / what | When / prerequisite | Where / placement | Who / diegetic owner | Why / player and world purpose | How / rules |
|---|---|---|---|---|---|
| snake.field — infiltration fatigues | Mission start; retained through capture | Worn by Snake, not a pickup | FOXHOUND / Snake | Baseline silhouette and conventional stealth; preserves identity | Default; free to reselect; capture seizes weapons, not worn clothing |
| snake.maintenance — blue industrial coveralls | Optional after Gray Fox rescue and second breach; access gallery via quay record or Tag III + intake; crew line opens alternate route | Existing gallery service fixture at (4700,-1790) cm, east of switchboard, in recessed service space. Reuse existing obstacle; do not block a route. | Outer Heaven maintenance crew; spare issue clothing, not a uniform assigned to Snake | Rewards detour and backtracking; lowers recognition in industrial annex only; never replaces enemy uniform gate | Inspect with E/X, acquire once, then manually equip from item window. Normal walking at distance buys time; sprinting, aiming, crouching, lingering, close scrutiny or existing suspicion invalidates benefit. |
| snake.enemy — enemy uniform | After Shoot Gunner/Shotmaker and relevant original access prerequisites; before Building 2 uniform check | Building 1 basement concealed equipment room behind a destructible wall (MSX2 comparison); exact J2ME room pending decode | Outer Heaven security supply | Faithful original puzzle; grants access through a specific identity check, rather than global immunity | Find wall clue, breach using appropriate equipment, retrieve uniform, equip, pass applicable checkpoint. Credentials, behaviour and guard memory still matter. No early substitute. |
| snake.blast — bomb blast suit | After enemy uniform in observed MSX2 route; before original relevant explosive hazard | Original storage room to be confirmed against J2ME; do not spawn until verified | Outer Heaven protective equipment stores | Faithful environmental equipment puzzle, not RPG armour | Equip for relevant damage mitigation; remove when conventional stealth preferred. Validate actual hazard and protection against source. |
| vale.relief — striped relief vest | Transfer 047 Night Issue, after north scales claim | Existing Night Issue locker/peg, stripes echo grille | Vale / crew; anomalous prior issue under his name | Existing story and alternative relief approach | Retain current acquisition, scrutiny, shift phrase, roster, and outcome logic. Episode-scoped; must not transfer inventory to Snake. |

## Placement contract: first optional Snake outfit
The gallery's service fixture is already present in geometry. Dress it as an issue cabinet with folded navy kit, stamped crew label, and ordinary task lighting. Place it where a worker would collect clothing, not in a random crate. The player must see the garment before taking it. Existing patrols and routes must stay unchanged until a navigation review proves a change beneficial. No pickup through a wall or locked grille. Both gallery entry directions must work if their existing prerequisites are satisfied. No new mandatory gate or key. The outfit is useful on a return through the annex and later industrial areas; it is not needed to complete the current slice. An optional transceiver hint may point to the crew issue cabinet only if exploration stalls; it cannot grant the item. At the rescue lift, the player's clothing remains Snake's; Vale's optional interlude uses Vale's own clothing state.

## UI and audiovisual direction
Use MGS-style lower-left item and lower-right weapon windows, compact framed monochrome equipment cards, muted green/grey panels, amber focus, clear equipped marker, context text and short selection feedback. Hold LB/Tab, cycle D-pad or brackets, release to select, Y/top face to use/change. Keep weapons independent. MGS3's explicit uniform selection motivates a labelled UNIFORM category/description; no modern rarity colours, XP gates, cosmetic shop, or generic RPG inventory grid. Show actual worn outfit and changing progress, not a fake camo percentage. No copied proprietary art/sounds; create original icon silhouettes and short audio cues. A future dedicated equipment viewer is permitted once the inventory warrants it. Changing requires a standing, stationary, concealed Snake; initial duration target 2 seconds in live world time. Movement, aiming, damage, observation or alert interrupts, preserving previous clothing. No instant alert reset or guard memory wipe.

## Runtime and save contract
Separate acquisition, selected item, worn outfit and pending change. Reject unavailable/unknown IDs. Clothing is not a consumable; no duplicates, ammo grants, or capture bypass. Save acquired and committed worn outfit with the existing Snake checkpoint; never save pending changes. Old saves default to field fatigues. Validate acquisition against mission/access state. Reload and death must not duplicate or erase legitimate ownership. Vale practice and replay must not affect Snake ownership. UI reports the same authoritative state that visuals and guard perception use. The maintenance model must retain Snake's face and proportions; no borrowed guard head. Wardrobe asset swap must preserve collision/camera and other attachments.

## Acceptance and evidence
1. No maintenance pickup before rescue/breach or from outside gallery; test both approaches, sight line, physical clearance and backtracking.
2. Compare no pickup vs pickup; both finish the slice. Compare walking in annex, close observation, military zone, crouch, sprint, aim and alert. No change to existing credential/door requirements.
3. Select an unowned outfit; reject. Equip, cancel by movement/damage/observation, equip again; only a completed change modifies the model and recognition.
4. Save/load in each outfit, legacy save, invalid ID, death during change, Vale transfer/replay; test with and without Tag III.
5. Test keyboard and controller, 720p and widescreen, colour-independent labels and no overlap with radio/alerts. Test actual Unreal build; standalone rule tests alone are insufficient.
6. For original enemy uniform and blast suit, complete J2ME provenance and room graph before implementing; compare the MSX2 sequence, verify source triggers and preserve necessary later gates.

## Evidence ledger
- Konami MGS3 Survival Viewer: https://metalgear.konami.net/manual/mc1/mgs3/pc/en/page15.html
- Konami MGS3 Camouflage: https://metalgear.konami.net/manual/mc1/mgs3/pc/en/page16.html
- MSX2 comparative walkthrough: https://gamefaqs.gamespot.com/msx/578853-metal-gear/faqs/65155
- MSX2 recorded comparative progression: https://www.youtube.com/watch?v=ehlAMTh42Ko
- MSX2 concealed uniform and Building 2 discussion: https://goombastomp.com/metal-gear-msx-1987-retrospective/
- Internal: Private/MaintenanceGallery.h, Private/FreightRules.h, Private/SortingFloor.h, Private/MGGrayFoxMission.cpp, Private/MGPrototypeHUD.cpp, docs/NIGHT_ISSUE.md.

## Review gate
No item passes design review with an unanswered six-question field. No implementation is declared finished without evidence for its visuals, interactions, AI, progression, persistence and actual playtest. Extend the registry as the game expands rather than inventing future placement or unlocks.
