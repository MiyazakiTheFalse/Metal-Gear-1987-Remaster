# DOCTRINE 008 — Surveillance, placement and counterplay
Status: binding design policy. Current security-annex cameras are source-stage remake extensions, not verified J2ME placements. Subordinate to Doctrine 000; cross-reference 005–007. All figures are provisional Normal tuning, not historical Konami values.

## Franchise provenance
- 1987 MSX2: fixed room challenges using sweeping surveillance cameras, environmental concealment and the cardboard box; see https://thesnakesoup.org/metal-gear-msx-walkthrough/ and https://gamefaqs.gamespot.com/msx/578853-metal-gear/faqs/65155. The first Building 1 camera rooms and later guarded openings are source-audit targets; do not copy their locations into a different edition without verifying room IDs, geometry and progression.
- MGS1: camera cones on radar, approach timing, electronic disruption with chaff and temporary loss of Snake's own radar. Official Konami manual: https://metalgear.konami.net/manual/mc1/mgs1/pc/en/page08.html and https://metalgear.konami.net/manual/mc1/mgs1/pc/en/page19.html.
- The implemented annex is a new security wing following the existing rescue/lift and boss. These two instances demonstrate the franchise language without pretending to recreate the exact original rooms. Future original rooms must supersede a provisional instance if source fidelity requires it.

## Placement contracts
Coordinate system is the existing centimetre world, +X east, +Y south, floor -100. The camera origin Z=155 is 255 cm above floor. See data/surveillance_placements.csv and MGSurveillanceRules.h. No camera is added to the existing prison, intake, pump hall, optional maintenance gallery, quay, Night Issue or Foreman's yard. Transfer 047 remains unchanged. Keep the armoury and Shoot Gunner encounter free of CCTV; they already have their own preparation/pressure beats.

| ID | What / when | Where / who | Why / how |
|---|---|---|---|
| cctv.annex.card | First camera, after Shoot Gunner | (8890,-958,155), north wall; security control | Protects Card 3 cache (8750,-560); introduces surveillance without ordinary guards or combat. Approach through the central victory doorway (8500,0), observe from its jamb/central lane and time movement. |
| cctv.annex.charge | Second camera, after Card 3 | (9320,958,155), south wall; security control | Watches breach-charge store (9160,650); reverses scanning side to test learning. Approach via central card gate (8950,0); retreat behind bulkhead. |
Neither is added to the concealed uniform room. Neither scans through a wall, magically knows the player's location or creates a reinforcement wave in the current prototype. A camera should guard a credible asset rather than an arbitrary corridor.

## Normal baseline
A visible motorised head turns through +/-46 degrees around a fixed heading, 8-second triangular cycle, second unit offset 3 seconds; 42-degree horizontal field, 650 cm range. Near-body exclusion is a provisional camera abstraction; validate it on actual geometry. A full unobstructed scan takes approximately 1.12 seconds to confirm, warning at approximately 0.32 seconds. Partial exposure decays; existing confirmed contact persists through loss of sight. Local alert lasts first second after losing contact, evasion until 5 seconds, caution until 10 seconds. The corresponding cache interaction is locked in alert/evasion, opens in caution. No forced damage, spawned enemies, gate trapping or reset of unrelated flags. No local save of temporary suspicion or jam state; respawn at last committed safe checkpoint. Electronic locks are abstracted by denial prompt; physical lock art and alarm network response remain future work.

## Counterplay and acquisition
1. **Observation and timing:** Always available, no consumable or uniform required. Provide readable camera direction, full-cycle observation position, retreat, and a way to approach each mandatory cache unobserved. Cover must actually occlude the scan. Static or partial visual obstruction is not a guarantee; verify in UE. Every mandatory route must remain possible with zero chaff/ammunition.
2. **Chaff:** MGS homage. Two charges recovered with the armoury equipment; LB/Tab select, Y use. Affects active cameras within 800 cm for 8 gameplay seconds, disables own radar for the same interval. No use without an eligible camera; no effect on human guards or boss, no removal of previous alert memory. Charge consumption follows checkpoint rollback. Current implementation is an abstract local burst, not a thrown grenade; final throwing animation, effect and sound mix required.
3. **Prototype weapon disruption:** Valid weapon line-of-sight hit temporarily interrupts that camera for 5 seconds; ammunition is spent, radar remains available, existing alarm memory persists. The stun pistol is a prototype stand-in, not an original firearm claim. No permanent camera destruction until specific original/later-series precedent and resource economy are reviewed.
4. **Cardboard box:** Required future staple, original 1987 precedent. Introduce at the first source-verified appropriate logistics store before a matching camera challenge. Stationary plausibly placed box may conceal Snake; exposed movement, direct human inspection and active alert remove that benefit. No universal invisibility. Model, acquisition and runtime recognition are not implemented in this pass; do not require it.
5. **Uniforms and social stealth:** Existing maintenance/enemy outfits retain their own recognition rules. They do not spoof electronic security or clear an alarm. Clothing change is interrupted by camera observation or confirmed alert. Later checkpoint identity access needs its own source contract.
6. **Alternative routes:** Vents, blind corners, machinery and wall geometry where the room design supports them. No generic remote hacking mechanic. Any power-control puzzle must be explicitly authored, signposted and source-justified before implementation.

## Audiovisual contract
Industrial pan/tilt silhouette, physical lens, housing and bracket; green scanning, amber suspicion, red confirmation, blue disruption. Shape, motion, captions and radar state must communicate the same information without relying only on colour. Radar depicts actual sweep direction and approximate field edges; geometry determines actual occlusion. Chaff obscures radar; alert/evasion display takes priority. Sound events: motor/servo ambience (future), short warning, distinct alarm, interference burst, recovery cue (future). Original sound design only; no extracted proprietary assets. Keep threat cue independent from UI selection sounds, directional when possible. Camera, lighting, audio, safe routes and AI state are one Doctrine 004 beat. Existing runtime loads original WAV assets when available; silent fallback is not audiovisual sign-off.

## Verification gates
- Per-camera source audit: ID, mount, orientation, phase, field, prerequisites, guarded asset, safe observation point, route without resources, recovery route, consequence, counterplay and evidence.
- All phases: approach and withdraw without optional tools; no forced alarm from a checkpoint or first entry. Simulate sightlines and then measure actual UE traces at 30/60/120 Hz; test both camera shoulders, stand/crouch and controller.
- Occlusion: no scan across walls, closed gates, or between districts through opaque geometry. Validate camera mounting, no collisions with walking path, no world-space warning through solid geometry.
- State: warning precedes alert; break contact clears local lockdown; chaff does not reset confirmed alert; no resource softlock; no duplicates on reload. Transfer 047 save round trip must retain consumed chaff count and annex progress.
- Integration: zero extra patrols in boss arena or legacy rooms; no universal disguise; radar and local caption remain truthful; ensure no stale camera target after checkpoint reload.
- Normal difficulty: use first-time and experienced players, measure alerts, observed sweep, tool usage, recoveries and whether failures were understood. Never certify based on geometry or rule-level tests alone.

Current status: source implementation, not UE compiled or packaged. Exact J2ME placement ledger remains blocked by edition-specific room/event verification. This document is binding for future rooms, not a claim that the entire campaign has already been designed.

## Executed source-level placement audit
A 40 cm time-expanded grid, 0.25 s steps, 160 cm/s movement, 35 cm clearance and sampled 3D ray occlusion against authored boxes found a route to within 140 cm of each cache and back at all 32 starting phases (32/32 for Card 3; 32/32 for charge). Card challenge round-trip 18.5–23.25 s, charge 11–16.75 s. No optional items used; no sampled cone exposure. These are approximate search results, not engine navigation or an actual player-time target. The camera assets are procedural; original synthesized warning, alarm, jamming and boss cues now have a build/import pipeline, but neither audio playback/mix nor rendered quality is verified. The Windows packager refuses missing required cue assets.

## Placement review and release checklist
Each camera must have a one-to-one entry in the placement ledger and source definition. On the room plan mark the mount height, extreme sweep angles, guarded object, legal approach, observation refuge, retreat, and neighbouring patrol coverage. Record a screenshot or capture at both sweep extremes and at the first warning. Verify the camera never acquires a target through the mount wall, behind opaque cover or during a disabled interval. Test interaction facing and reach at each cache, not merely proximity. No camera may be signed off without a successful no-resource run in the packaged build and a deliberate detection/recovery run. Record initial phase, frame rate, input device, approach, resources spent, alerts and recovery time. Future original rooms must carry source room IDs, reference capture and a written reason for any relocation; unknown locations remain blocked. See balance contracts bal.cctv.01–04.

## Integrated surveillance and equipment pass (Doctrine 024)

Camera eligibility now uses the existing annex security district (X 8200–10200, Y ±1200) and the player's capsule feet within 75 cm of its authored −100 cm floor. This avoids comparing a crouching player's centre to a ceiling mount. The same locality governs camera scanning, chaff targeting, radar/alert and clothing/personal-kit safety. Chaff still uses its existing 800 cm range and only spends stock when an eligible active camera exists; electronic disruption through nearby cover remains the existing abstract burst, not human invisibility. Camera alarm memory persists and decays normally after departure. Ordinary guard combat-state and uniform privacy use the same floor boundary as mission gating. Authored dog and vehicle alert behaviour unchanged.

Posture and cover visibility now influence the scan accumulation rate, not the cone or trace: an exposed upright target uses 1.0, cautious posture has a 0.65 floor, and an exposed box uses 1.0. A settled plausible box still has its own existing concealment predicate, including transmitter and camera-memory restrictions. Tracking still accelerates acquisition. Sustained exposed crouch therefore remains detectable (nominal ~1.71 s instead of ~1.11 s before transmitter); these are source tuning estimates, not player observations. Uniforms do not spoof CCTV. No new controls, gear, camera, patrol, gate or persistence flag. Native test feet under posture changes/stairs, both routes, camera cone/occlusion, transmitter, box, chaff, privacy, HUD and save/return. Do not promote authored provisional annex to canonical placement.

## Annex camera assembly and signal contract

**system.cctv_assembly · original adaptation · s06**. Applies only to
`annex3.card_camera` and `annex3.charge_camera`. The two fixed plates meet
the inside faces of the north and south walls. The head turns from the first
frame at its assigned phase. The same pivot drives the lens, shot targets,
scan and radar. Players can read a turn from the central lane, time the dash
and withdraw without spending stock. A chaff charge trades radar for time.
A shot spends ammunition and can make noise. Neither cancels a recorded alarm.

| What the player sees | What the player can infer |
|---|---|
| One steady bar | Camera running without a warning |
| Two steady bars | Suspicion or lingering caution |
| Three steady bars | Confirmed contact or evasion. The associated cache is locked |
| A diagonal shutter stripe over the lens | No new scan. A previous lockdown can still be in force |

The motor keeps its phase under interference. A quiet mechanical cue may
punctuate a nearby visible turn or restart. Suppress it on a warning or
alarm, behind cover, during a call and when feedback is muted. No artificial
wait or camera cut. Preserve actual cache denial, radar suppression, warning
text and the local memory timer. A blue shutter during lockdown is the
counterexample to assuming the store has unlocked. Radar describes the
horizontal sweep up to structural walls. Live sight still requires the
visibility trace and the current posture and concealment checks.

Doctrines 000, 004, 005, 008, 010, 017, 018, 024, 025 and 026.
MGS-05/09/13/24/28. P02/03/04/05/14/15/16/18/19/22.
Game design, environment art, UX, UI, lighting and sound review under
REV-S06-NUANCE, REV-S06-LEVEL, REV-S06-DRESS, REV-S06-ART,
REV-S06-UX, REV-S06-UI, REV-S06-LIGHT, REV-S06-SOUND and REV-ALL-ART.
Check both mounts from either shoulder, both directions and every sweep
phase. Try no equipment, the box, chaff, repeated hits, an interrupted
interaction, a failed save, reload, radar off, motion reduction and silence.
Require a native test of trace agreement, fallback, wall fit, mix, frame
time and player recognition before approval. No original-edition placement
or measured player performance is inferred.

### Source rehearsal · 21 December

[The repeatable route test](../tools/test_camera_routes.cpp) walks from each
entry along the aisle, approaches to 120 cm from the cache, stays for 0.4 s
and returns. It assumes 160 cm/s, a 35 cm radius, no concealment and
unobstructed sight. It tries starts in quarter-second increments rounded up
to the next frame. At 30, 60 and 120 Hz both stores admitted an unexposed
round trip for every one of 32 starting phases. Immediate departure exposed
the path in 19 card phases and 24 charge phases at each rate. On this model
the longest waits were 4.77 s and 6.00 s respectively. This is a test of one
route and the sweep, with no measurement of player speed changes, facing,
interaction execution, contact shadows or native line traces.

The original [surveillance tests](../tools/test_surveillance.cpp) now run in
the public gate, with disruption during contact, retained memory, early
restarts, phase and hitch tests. [Asset tests](../tools/test_camera_assets.py)
check wall fit, bindings and generated audio. Inspect the [studio view](art/camera-assembly-v1.jpg)
beside the two live stores before art approval.
