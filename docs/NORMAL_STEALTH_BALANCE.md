# Normal stealth fairness and franchise staples — source pass
This pass is governed by Doctrine 000. It deliberately preserves four Snake patrols (corridor, manifold, pump, quay), one inspector on the normal Vale transfer, and no extra patrol in either cell, the gallery, Night Issue or the Foreman's yard. The older FreightMode practice hall uses its own three watch rounds and is not an extra campaign patrol set. Keep the original 1987/J2ME mission graph distinct from additions.

## Implemented in this branch
- Ordinary footstep sound is blocked by solid visibility geometry. Loud stimuli are reduced to a provisional 4 m radius and 45% amplitude when obstructed; use the near face of the obstacle. Open-space sound points are rounded to a 2 m region, not used as confirmed player coordinates.
- Sound-only suspicion cannot exceed 0.58 or create a new confirmed alert. Weak noise below 0.06 is ignored. Vision respects direction and physical line of sight; the target height follows the player capsule. Knock events retain their independent investigation behaviour.
- Normal recognition coefficients in Rust and the C++ fallback mirror are 1.25 visual / 0.55 sound, with 0.23/s decay. Old native coefficients were 2.4 / 1.1. Rebuild native library before comparing engine runs; no ABI layout change.
- A confirmed alert retains contact memory for 1.2 seconds after loss, followed by a 5-second evasion/search and 5-second caution period. Credible reacquisition during evasion restarts alert. Search uses last seen location; patrol resumes after caution. A suspicious glimpse never switches the radar to evasion.
- Strikes require alert, real line of sight, torso trace, facing and 145 cm reach. The 0.35-second wind-up cancels if the target escapes or the guard staggers; damage remains 12 with 1.2 s cooldown.
- HUD supplies visible question/exclamation marks, strike warning, radar blackout in alert/evasion and recovery countdowns. Symbols are occluded by world geometry.
- The [franchise staple register](../data/franchise_staples.csv) defines placement, applicability, source/homage classification and implementation status. No unverified original items or story gates are silently promoted to source truth.

## Measured rule-level evidence
Compiled local copies of the C++ header and test with g++ C++17, -O2 -Wall -Wextra -Werror. Run from repository root:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Irust/include tools/test_guard_perception.cpp -o guard_test
./guard_test
cd rust && cargo test
```
The C++ rule tests passed at 30/60/120 Hz:
| Rate | First suspicion warning | Full alert | Warning-to-alert |
|---|---:|---:|---:|
| 30 | 0.300 s | 1.233 s | 0.933 s |
| 60 | 0.283 s | 1.217 s | 0.933 s |
| 120 | 0.275 s | 1.217 s | 0.942 s |
Scenario: fixed standing walking target at 5 m, unobstructed, directly ahead, zero prior suspicion. Not a player reaction study. Tests also passed for 20 seconds of sound-only evidence, 20 seconds of ordinary blocked footsteps, silence, behind-facing, posture comparison, strike rejection, recovery phase order and reacquisition. Native Rust tests authored but not executed (no Rust toolchain in this environment). Unreal build/packaged playtest not executed.

## Patrol and mission sign-off still required
1. Both intact cells must remain quiet during normal walking; test loud deliberate actions and existing knock cues independently.
2. Test corridor crossing unarmed at different patrol phases; demonstrate a safe observation point, concealment, and an escape after detection.
3. Compare all three pump routes, gallery access, and archive detour without optional equipment; map simultaneous guard sightlines and exposure time. Move or retime a patrol only if measured unfair overlap or route domination is found.
4. Verify lift checkpoint safe arrival and recovery; no additional arrival wave or hidden immunity. Check restart, backtracking, and re-entering the gallery.
5. Test inspector tagless walking, phone, bell, vest and close scrutiny; verify the four yard approaches, including race with no crew/tag and after report. Existing 7.7/6.7-second race and retry assist are unchanged pending actual measurement.
6. Verify HUD at 720p and both shoulders; add original audio/animation cues once available. Validate C++ and native Rust builds against the same scenarios.
7. Wardrobe/design-register branch PR 11 edits shared guard/HUD files; reconcile changes explicitly before merging either PR. Do not overwrite its work.

## Franchise references
- https://metalgear.konami.net/manual/mc1/mgs2/pc/en/page12.html (alert phases)
- https://metalgear.konami.net/manual/mc1/mg1_msx/pc/en/page11.html (numbered cards)
- https://metalgear.konami.net/manual/mc1/mgs3/pc/en/page22.html (contextual box)
- https://metalgear.konami.net/manual/mc1/mgs3/pc/en/page16.html (camouflage)
- https://metalgear.konami.net/manual/mc1/mgs3/pc/en/page07.html (codec)
Original timing values are tuning hypotheses, not Konami specifications. The source-specific J2ME audit remains a blocker for faithful future placement.
