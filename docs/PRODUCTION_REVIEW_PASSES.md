# Ten mandatory production review passes

**Planned, not performed.** These reviews are a release requirement after major implementation, not a substitute for good design during implementation. The source of truth is [production_review.csv](../data/production_review.csv), a spreadsheet-compatible matrix of 17 stages × 10 passes plus ten campaign-wide reviews. The [fix log](../data/fix_log.csv) owns actual issues; the [delivery tracker](REMAKE_TRACKER.md) owns work packages.

## Entry gate

First complete major mechanics and verify a native playable authored campaign from insertion to epilogue. Exact-edition source fidelity is a separate tracked release requirement; it must not be conflated with native playability. Record revision, engine, controls, difficulty, known placeholders, route and representative playthrough. Temporary assets are acceptable for the baseline; a source-only prototype or optional rehearsal is not a playable canonical baseline. The first-act quality benchmark should establish coherent visual/audio and interaction standards before applying them across the game. Review early design problems now when evident, but do not mark the formal passes performed before this gate.

## Review disciplines

| Pass | What it must achieve | Parent fix |
|---|---|---|
| Game design nuance | Distinct decisions, counterplay and justified combat; no shooting gallery | FIX-027 |
| User experience | Understand goals, choices, consequences and recovery without developer explanation | FIX-028 |
| Level design | Justified topology, cover, guard/item placement, landmarks and return routes | FIX-029 |
| Cutscene direction | Purposeful staging and performance; no redundant interruption; skip and control handoff parity | FIX-030 |
| Pacing | Varied pressure and relief, learning progression, no artificial waits or filler waves | FIX-031 |
| Set dressing | Every prop serves place, story, affordance or believable function; clutter never hides important cues | FIX-032 |
| User interface | Consistent readable MGS-inspired visual hierarchy, responsive input states and accurate data | FIX-033 |
| Art production | Cohesive original asset language, convincing materials, silhouettes, rigs and animation; no placeholder falsely final | FIX-034 |
| Sound design | Distinct spatial cues, material feedback, music and dialogue priorities; accessible equivalent cues | FIX-035 |
| Lighting | Atmosphere and wayfinding with fair readable hazards, enemies and affordances; no accidental stealth rule | FIX-036 |

## Nuance is the central design criterion

Metal Gear should reward observation, preparation, improvisation, patience and restraint. Each encounter needs a defensible reason to exist, a different decision from adjacent encounters, and readable feedback. Test whether a player can choose stealth, distraction, avoidance, information gathering, equipment use or direct combat where consistent with source and world logic. Do not force an arbitrary pacifist solution to a verified boss, or add fake alternatives. Give tools benefits and drawbacks; justify enemy/item placement and reward exploration with meaningful consequences. Avoid replacing every boss with another shoot-during-exposure loop. Quiet traversal and narrative discovery are gameplay, not filler. Use actual player behaviour rather than an imposed kill quota.

## Sequence and cross-discipline rework

1. Establish baseline, run nuance and level-design passes together; identify structural rework before expensive assets.
2. Review UX and pacing with first-time and repeat players; revise spatial and mechanic decisions if they fail.
3. Direct cutscenes and establish art/animation benchmark. Develop set dressing, lighting and sound against the same spatial and beat contracts.
4. Refine UI alongside UX (UX is the experienced interaction; UI is the concrete visual and input interface). Repeat pacing and accessibility checks with finished presentation.
5. Re-run all affected reviews on the integrated build; package and test the complete route, including skip, retreat, death, reload and both input methods.

These are overlapping workstreams, not an assembly line. Every change to lighting, collision, audio, animation, UI, geometry or timing may invalidate another pass. Record cross-pass dependencies and reopen impacted rows. Preserve prior evidence and actual defects in the fix log.

## Evidence and status

Planned → In review → Changes required → Ready to verify → Verified. Blocked is available for an external dependency. Record revision, capture or test link, actual observation, reviewer and resulting fix IDs. "Verified" requires evidence from the integrated native/packaged build, not source tests or screenshots alone. For each review, record failures, player choices and confounds; distinguish proposed targets from measured outcomes. Use keyboard and controller, representative settings, normal difficulty baseline plus other modes and accessibility where relevant. Native build, source, packaging and user evaluation remain separate gates. No mobile target is introduced.

The structural validator checks every stage/pass pair, links to existing issues/work packages, and requires evidence fields before verification. It does not validate game quality. The initial matrix is deliberately entirely Planned.

## Research-backed review references

The [field guide](METAL_GEAR_DESIGN_FIELD_GUIDE.md) defines reusable comparative principles and specific acceptance questions. Each review row now links to the corresponding P IDs; stage focus lives in the [research register](../data/series_design_research.json). Use these alongside its existing task and evidence requirements; research does not mark a pass performed.

All ten passes apply [Doctrine 024 — Interaction depth](DOCTRINE_024_INTERACTION_DEPTH.md). Compare existing-system interactions before requesting new features. Each review must identify the resulting player decision and a counterexample; if there is no meaningful decision, justify the purely expressive or accessibility purpose rather than manufacture busywork.

The [series conventions worksheet](../data/series_conventions.csv) is a cross-disciplinary checklist. Review each convention against its linked fixes, including Game Over, actual title/Continue, distinct warnings, character performances and original radio/music. Do not infer acceptance from a source prototype.

Difficulty and accessibility review: use Doctrine 018 and FIX-042, compare real route viability and cue comprehension across profiles, radar modes and independent settings. No numerical tuning claim from source-only tests.

## Series identity cross-pass gate

For every stage review, check relevant MGS convention IDs, specialist doctrines and recognition counterexamples in the [matrix](../data/series_conventions.csv). All ten campaign-wide reviews own their linked convention families; stage rows retain their own evidence requirements. Use [Doctrine 025](DOCTRINE_025_SERIES_IDENTITY.md) to record dependencies and deliberately omitted tropes. No review is verified from a matrix entry alone.
