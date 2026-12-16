# DOCTRINE 003 — Mission Pacing and Dramatic Agency

**Status: BINDING, subordinate to [Doctrine 000](DOCTRINE_000_HOW_WE_BUILD.md) and [Doctrine 005](DOCTRINE_005_SPATIAL_STRUCTURE.md) for spatial pacing.** Applies to cinematic and emergent events, stealth spaces, camera direction, encounter difficulty, and checkpoint placement; complements DOCTRINE 001 and 002.

## The rule

Game-wide [Doctrine 004](DOCTRINE_004_INTEGRATED_EXPERIENCE.md) requires audiovisual cues, control affordances, event state and their exact relative timing to be designed and validated together for every beat; the pacing doctrine cannot be satisfied by a timing-only checklist.

**Pace the experience through space, information and consequence, not artificial waiting.** Design the intended tension curve but let the player vary speed and tactics. Preserve original story/event dependencies. If the game forces a stop, it must be needed for a meaningful interaction, not for a timer or animation budget.

### Gray Fox prison vertical slice

| Phase | Player feeling | Design intent | How implemented |
|---|---|---|---|
| Capture | Shock | One brief loss, regain agency | First mission-state transaction confiscates equipment; spawn in cell |
| Cell discovery | Vulnerability / curiosity | Safe observation, clues, camera control | First weakened wall can be breached immediately; hint increases if stuck |
| Breakthrough | Short exertion | Fast, tangible progress | Breach reveals adjacent cell; player moves freely |
| Revelation | Narrative emphasis / release | Time to absorb Gray Fox's intelligence | Rescue commits once; no automatic unrelated reinforcement wave or forced wait |
| Escape | Rising threat | Consequence-driven urgency | Second wall opens the route; guard pressure resumes, player chooses tactics |
| Recovery | Relief | Let story resonate before next challenge | Milestone records completion; avoid instant extra threats |

### Behaviour constraints

1. **No compulsory dwell times.** The first wall and rescue interactives are actionable as soon as prerequisites are met. Narrative cue playback must not gate the state transaction.
2. **Hints only after inactivity.** First optional environmental nudge no earlier than 28 seconds since mission progress and only after 6 seconds without meaningful movement/camera scanning; stronger hint no earlier than 75 seconds and after 10 seconds quiet. Anti-stall overrides allow a soft hint after 100 seconds and stronger one after 150 seconds, even if the player is still moving. All values are *untested tuning hypotheses*, and manual radio is available immediately. Values are tuning hypotheses and require playtests; never overlay during a real guard alert.
3. **Earned quiet.** The revelation phase should not spontaneously spawn unrelated combatants. It does not magically erase guards who actually saw or heard Snake.
4. **Play-space is pacing.** Player cell supports observation; first breach is short; Fox cell has room to stand and hear dialogue; escape route supports cover, camera clearance and an approaching threat. Verified J2ME geometry remains source-of-truth; greybox coordinates are provisional.
5. **Interrupt safely.** If danger, death, save/reload or fast repeat interrupts a cue, committed flags remain correct; uncommitted state must roll back.
6. **Restraint in presentation.** Use one distinct cue per revelation, not a cascade of pop-ups. Target clear voice priority, subtitle readability and no unnecessary camera seizure.
7. **Pace isn't fixed runtime.** Record first-time and repeat playthroughs, skill levels, failure/stuck time, duration in each beat, camera collisions, awareness and player-led deviations; adjust topology, affordances and hints based on evidence.
8. **Respect player tactics.** Stealth success may feel quiet; detection creates legitimate pressure. Do not rubber-band enemy awareness simply to force the intended emotional arc.
9. **Allow exploration.** Optional environmental details should reward attention without becoming critical-path chores.
10. **Finish with a clean checkpoint.** Avoid making players replay the entire sequence after a late failure.

### Engineering policy

- Rust \`gray_fox.rs\` owns ordered event flags; \`pacing.rs\` maps committed flags and time since last advance to optional pacing guidance; neither renders nor spawns enemies.
- Unreal owns geometry, camera, prompts, audio, animation and guard behaviour; it must not treat a target-intensity number as an order to fabricate detection.
- Progression is independent of elapsed time. Timing only affects optional hints and presentation.
- Test: correct order, no duplicate rescue, all steps usable immediately, rising/relaxing intensity phases, hint threshold candidates, suppression during active exploration and alert, save/load no replay.
- Status: implementation source in progress. Unreal integration and playtests are **not** certified by document creation.

## Rationale and references

- [The Level Design Book — pacing](https://book.leveldesignbook.com/process/preproduction/pacing): distinguish authored pacing from emergent player action.
- [The Anatomy of a Stealth Encounter](https://www.gamedeveloper.com/design/the-anatomy-of-a-stealth-encounter): emotional variation and enemy placement influence stealth encounter difficulty.
- [Hideo Kojima, TIME interview (2014)](https://time.com/2862423/interview-hideo-kojima/): tension release and changes of mood are deliberate ingredients in Metal Gear.
- [GDC 2017 Level Design Workshop](https://www.gamedeveloper.com/design/gdc-2017-level-design-workshop): early blockout and encounter testing for multiple play styles.

**Acceptance:** a polished animation is never proof of good pacing. The sequence must be playable with mouse and gamepad, no mission dead-ends, and recorded evidence of sensible tempo on first and repeated attempts.

## Doctrine 025 — location identity and earned arrivals (MGS-27)

Doctrines 002/003/004/005/009/017/018/021/024/025; P03/P06/P09/P12/P21. Use existing physical area/floor predicates and actual local position, not changing objective strings, hazard state or mission progress as a location identifier. One calm arrival accent replaces the existing mission heading after .70s continuous occupancy; 2.6s maximum, no full-screen card, forced wait, animation, fade, automatic call, new sound or save field. Seed loaded location as already visited. Within a loaded deployment, each area is seen once, busy arrivals are consumed rather than queued, rapid boundary oscillation cannot retrigger an arrival, and returning through known spaces remains uninterrupted. Reset on load, not persistent discovery credit. Intro, lift transit, alert and combat, active trials, hazard, dialogue, pending saves, item feedback, optical/aim/evade and UI overlays take priority. Existing legitimate transport fades and camera handoff own timing; this adds no teleport or save effect. Late provisional spaces use physical labels, not future plot or a claim of original topology. Portable state tests at 30/60/120 Hz cover initial seed, dwell, boundary jitter, one-shot display, danger suppression, return and reload. Native acceptance: capture new-game insertion, capture fade, first/return routes, lift and roof/service transfers, failed destination/save, B2 floor stacking, label fit and interaction priority at 720p/1080p/Deck; compare actual traversal time, comprehension and atmosphere with experienced and first-time players. REV-ALL-LEVEL/CIN/PACE/UI/SOUND/LIGHT/UX; FIX-013/024/030/031/041. No native acceptance claim.
