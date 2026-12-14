# Combat readiness — design and implementation in tandem
Binding under Doctrine 013/018/019/021. Extend current controller, actor, equipment, map and save infrastructure; never replace working systems merely to fit a new boss.

## Existing Shoot Gunner quality benchmark
Implemented source delta: Space or aim + B (Ctrl while aiming) directional evasive step; ordinary crouch remains B/Ctrl without aim. Direction follows current movement intent, backwards if neutral. Uses existing CharacterMovement collision and acceleration, 0.46s active, 0.85s start-to-start cooldown, speed cap 700cm/s, acceleration 4800cm/s². No invulnerability or teleport. From prone requires existing safe rise check, from wall contact releases cover; no new jump/dive animation. Fire, melee, interaction, item use and menus do not start during active step; damage interrupts step; noise is loud. Movement returns to previous stance/aim speed. Controller timing and button ergonomics need real-device testing.

Aiming now resolves one camera/muzzle trace pair used by both HUD and actual shot, with stance-relative muzzle and 5cm endpoint extension. A conflicting obstruction displays MUZZLE BLOCKED and does not consume a round. Ordinary misses still consume ammo. No new weapon type, damage or magazine model. Shoot Gunner retains 3-hit victory, existing geometry, rewards, flags and resource cache. Aim/strike/recovery still use existing state machine; during cooldown choose among existing firing positions using line of sight to last observed target rather than hidden current location. Engagement hysteresis (6870cm entry, 6750cm exit) prevents micro-crossing immediate reset; actual full retreat remains allowed. Projected attack boundary and phase bar communicate timing. No new AI framework or new boss actor.

## Evidence
- Compiled C++17 with g++ -Wall -Wextra -Werror -pedantic using the exact fetched rule header verified by git blob SHA f59e79286943f842a5ce3acd43907cb2776cf098. Tests passed at 30/60/120Hz. Active 0.467s each, conservative idealised displacement 240/258/266.8cm respectively, cooldown/interrupt/obstruction/hysteresis predicates passed. This is not Unreal physics. Test source: tools/test_combat_rules.cpp.
- Source-derived static geometry sampled at 20cm grid, 35cm inflated player clearance, 42cm boss radius, 3D standing visibility and 16 candidate directions with sampled 160cm paths. 6522 reachable grid cells for each boss position. Exposed cells with one such escape: 5582/5582 at centre, 5554/5554 at each flank; all three retain west retreat. Nearest modelled entry shelters along west wall: 360cm centre, 320cm each flank. This is a straight-line geometric existence test, not an assessment of player perception, actual movement, aim or obstacle sweeps. No arena redesign justified yet.

## Production gate by encounter
| Encounter | Next capability dependency | AI / arena requirement |
|---|---|---|
| Four Mercenaries | Existing aim/evade; future handgun and nonlethal choice | Local coordination and independently recoverable patrol lanes |
| Shoot Gunner | Validate step, aim and recovery in packaged build | Verify existing arena, actual cover, no forced hits, safe retreat |
| Machinegun Kid | Sustained weapon and reload model; reliable cover transitions | Suppression, lane shifts, cover/reload windows |
| Hind D | Actual vertical aiming, required weapon and parachute | Authored aircraft pass, roof refuge and clear descent |
| Tank | Game mine item and reserve before commitment | Authored vehicle route, safe margins |
| Bulldozer | Required weapon and reserve | Movement and safe alcove contract |
| Fire Trooper | Hazard volumes, readable boundary | Telegraph and recoverable heat zones |
| Bloody Brad | Rocket equipment and guaranteed supply | Alternating pair behaviour with no unavoidable overlap |
| Coward Duck | Precision target feedback, hostage transactions, oxygen traversal | Hostage-safe shot windows and retreat |
| TX-55 | Game charges, journal and source sequence | Security cycle and sabotage interaction |
| Big Boss | Validated accumulated movement and weapon vocabulary | Final authored pressure/escape timer and fair retry |

## Before sign-off
Run actual UE5.7 compilation, input latency, both shoulders, corner peek, standing/crouch/prone/cover, full and neutral direction input, collision on walls and ledges, interruption, reload, 720p readability, audio playback, controller ergonomics, empty ammo retreat and all 3 cycles. Capture a packaged first-time playtest. Do not call the remaining encounters implemented or infer final balance from these source tests. Exact J2ME encounter geometry and acquisition remain pending. 
