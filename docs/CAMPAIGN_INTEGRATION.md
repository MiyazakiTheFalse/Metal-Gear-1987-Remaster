# Outer Heaven campaign integration — provisional source pass
## What is preserved
- Original prison capture, Gray Fox, second breach, Tideworks routes and lift mission flags. The new annex uses a distinct ordered progress field and opens only after the existing rescue completion.
- Existing guard positions, gallery access, optional tag and records, crew switchboard, Vale sorting/yard and four Foreman approaches. No new ordinary guard is placed in the boss wing; the boss is the encounter.
- Transfer 047 remains explicitly optional at the lift, with its own actor, mechanics and outcome fields. Freight writes the existing save object; it does not replace AnnexProgress or wardrobe data. Returning after a new annex milestone currently resumes at that milestone rather than the old lift anchor; engine/UI continuity still needs review.
- Additive schema 2 save fields; schema 1 and earlier schema 2 saves default to zero annex progression. Existing capture-history flags remain untouched. The recovered equipment state is separate.
- Wardrobe and stealth branches reconciled at shared guard and HUD files; no claim of successful UE compilation.

## What was added
Armoury -> Shoot Gunner encounter -> Card 3 -> breach charge -> concealed enemy uniform. This is a comparative MSX2-inspired remake section, not verified J2ME coordinates or an exact boss recreation. The 1987 sequence of recovery, boss, numbered card, hidden clothing is corroborated by https://gamefaqs.gamespot.com/msx/578853-metal-gear/faqs/65155 and https://thesnakesoup.org/metal-gear-msx-walkthrough/. The precise room topology, source inventory, card-use logic and encounter choreography remain provisional. The existing stun pistol is a prototype stand-in; final weapon roster, CQC and boss animations are not complete.

## Conflict corrections
- Replaced the eastern quay wall with a physically gated aperture, removed its obsolete full-width decorative wall, and updated radar topology.
- Extended the radar to the annex instead of losing Snake at the previous map boundary. Extended inventory display, selected and worn uniforms, mission objective and contextual radio.
- Kept the optional Vale transfer separate from mandatory progression. Added explicit annex checkpoint validation and preserved earlier freight outcome fields.
- Recovery restores the prototype inventory and a small reserve; emergency ammunition remains available before the boss, so spent rounds cannot permanently block progress. Resources restore to the last committed checkpoint on death.
- Enemy uniform ownership is distinct from maintenance coveralls and Vale's vest. It cannot be used as a universal disguise; the later original checkpoint that needs it is not yet implemented.

## Evidence
A source-derived 20 cm grid flood-fill with 35 cm actor clearance was executed for all seven legal annex states (0,1,3,7,15,31,63). All six next milestones reachable from corresponding checkpoint; all seven states can retreat to the quay; the pre-rescue gate and later sector gates block early access. This is a 2D conservative geometry approximation, not a UE capsule sweep, combat playtest, or proof of camera clearance. The panel is deliberately discoverable before the charge is collected. Source checks confirmed old save schema handling, independent progress flags, and the freight writer's limited fields.
Engine-neutral regression test: tools/test_annex_rules.cpp. Authored, not executed in UE.

## Remaining blockers / gaps
P0: Compile UE5.7 and native Rust on Windows, verify the integrated source and both prior branches, test actual capsule clearance, camera, checkpoints and optional transfer round trip. Confirm original J2ME evidence before treating exact progression as faithful. No packaged build available here.
P1: Complete original pre-capture infiltration, prisoner/rank progression, original weapon economy and numerical keycard selection. Source audit exact Shoot Gunner behaviour, bomb-blast suit, enemy uniform checkpoint and Machinegun Kid progression. Add actual security challenges, patrol telemetry and blind playtests only after area contracts.
P1: Finish environmental art, encounter cues, animations and audio, and refine the long item selection list at 720p. Current boss is a stationary authored prototype with a dodge/recovery loop; no finished original encounter claim.
P1: Validate post-completion backtracking, armoury retreat and ammunition resupply, uniform change under alert and the optional Vale return location. No new chapter should ship until the next required item and return path are proven.

## 14 December roof staging follow-up
The project association is currently 5.9, unlike the earlier 5.7 integration target above. Do not silently downgrade or claim either engine verified. A reversible exposed service deck now follows the existing Kid gate; see [upper wing pass](UPPER_WING_ROOF_PASS.md).

## Current integration pass

Major stages have provisional source environments or rehearsal sections. Late-game recovery now uses earned fixed local pads, with no raw wet transform restoration, and the second-floor radar follows a clipped 48 m window. See [campaign acceptance](CAMPAIGN_ACCEPTANCE.md) for source-versus-native and canonical-event boundaries, and the [fix log](../data/fix_log.csv) for actionable issues. UE5.9 is the primary build per the later audit; the earlier 5.7 reference is historical.
