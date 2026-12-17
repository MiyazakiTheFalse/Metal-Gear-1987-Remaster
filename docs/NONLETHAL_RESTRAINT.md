# Non-lethal restraint and recovery — FIX-040

Doctrine 024: create different decisions from the existing contact, patrol, equipment, sound, investigation and checkpoint systems. No new action mapping, gadget, mandatory encounter or saved kill count.

| State | Behaviour |
|---|---|
| Ordinary unarmed contact | Existing same-floor facing and clear trace; 35/35/40 credits, separate from life; expires after 1.4 s without contact. Interrupts reporting and strike. |
| Temporary down | 100 credits; 24 simulation seconds, no movement, perception, radio or strike; visible as existing body evidence. Repeated hits cannot refresh or convert the state. |
| Blocked recovery | Remains down at the original location until standing capsule is clear; no teleport or forced overlap. |
| Rising | 1.2 seconds; restores collision and visible warning before active perception; cannot attack. |
| Active again | Cautious local perception, brief recovery, no hidden player position. Body discovery can recur only for a new incident. |
| Ordinary weapon defeat | Existing health damage and permanent session removal; unchanged boss path. |
| Secured encounter | Existing optional four-mercenary all-down condition can be satisfied by either outcome. Commit the checkpoint before converting temporary states to secured removals. |

Timing is provisional game tuning, not physiological modelling or source evidence. A missed encounter deadline permits a return or bypass; a failed save does not grant the reward or freeze the guards. Knockouts are transient and reset on checkpoint reload unless the existing encounter completion bit was committed. Permanent session removal is not a new lethal-stat counter. Existing melee against Machinegun Kid stays unchanged. Guards on the ground cannot be targeted for further damage by the current collision proxy; do not mistake this limitation for a finished combat animation system.

The optional store still requires four present, down actors simultaneously; its reward is unchanged and its existing main route bypass remains. The save-failure retry is throttled for three simulation seconds and must recheck all four. On success the existing durable flag owns reload and secured guards stay down. No new canonical prerequisite.

Acceptance: 30/60/120 Hz portable transitions, contact expiration, repeat rejection, blocked recovery, recovery once, durable store rollback and commit. Native: clear and obstructed capsule, climb/stair transitions, visual/audio read of DOWN/RISING without X-ray, proximity and blocked contacts, existing body discovery, radio interruption, ordinary weapon defeat, mixed store approaches, failed checkpoint and reload. Measure whether players can actually choose restraint versus evasion or combat; rebalance timings from observations. Finished rigs, animation and wider non-lethal weapons remain outstanding.
