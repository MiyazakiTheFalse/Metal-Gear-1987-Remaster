# DOCTRINE 000 — HOW WE BUILD (supreme development doctrine)

**Status: BINDING, GAME-WIDE AND ABOVE ALL PROJECT DOCTRINES.**

> It is not only what we build. It is how we build it — and how we know it works for the player.

## Intent

The product is the complete experience the player actually encounters, not a checklist of features, files or attractive screenshots. Research, narrative truth, physical coherence, sound, image, animation, timing, responsiveness, level structure, accessibility, implementation quality and validation must be designed as a coupled system. How a feature is made determines whether it belongs in the game.

## Decision process — mandatory for every meaningful feature

1. **Establish truth before assumption.** Identify authentic 1987/J2ME edition evidence, later-series comparison, and remake invention. Mark uncertainty clearly. Do not invent franchise lore to make a mechanic convenient.
2. **State the player experience before the code.** Describe what a newcomer sees, understands, chooses, hears and feels, in the moment and after it. Include fast players, curious players and players who struggle; account for accessibility.
3. **Design interactions and dependencies together.** For each beat describe geometry, sightlines, audio source/mix, animation, camera, input, latency, AI knowledge, world consequences and durable mission flags in one contract. The environment must do real narrative and tutorial work.
4. **Choose the smallest coherent implementation.** Prefer reusable state machines, explicit contracts, deterministic mission logic, source-controlled data, ownership boundaries, measured budgets and clear failure cases. Don't solve a local problem with a global hack or add polish that masks broken mechanics.
5. **Make it respond to player intent.** Fast solvers should not wait for a timer; exploration should defer intrusive hints. Actions give prompt, honest feedback. AI reacts to evidence, not concealed developer knowledge.
6. **Verify in layers and report status accurately.** Source review, unit tests, game-engine compile, integration tests, packaged capture and unfamiliar-player tests are separate evidence levels. Never call a rendered mockup a functioning feature, an authored test an executed test, or a greybox a finished animation.
7. **Learn and iterate.** Define falsifiable hypotheses and measurable observations (comprehension, input-to-cue latency, stall points, camera collisions, encounter success and recovery). Change timing or layout using player evidence, not arbitrary universal 'best' numbers.
8. **Do not introduce avoidable debt.** Preserve compatibility with existing flags/saves/controls; document exceptions and migration. Reuse infrastructure, ensure tests can run locally without paid CI, and retain readable diffs/reviewable scope.

## Six-question design bible — mandatory
Every new object, outfit, pickup, guard, hazard, room, interaction, event, cinematic and UI system must have a stable contract ID, with these explicit fields before authoring:
- **What:** the actual object, action, state and role in the game loop.
- **When:** earliest valid progression state, prerequisites, trigger, timing, later lockouts and recovery.
- **Where:** area, coordinate/anchor or known source room, approach, sightlines, placement reason and route consequences.
- **Who:** player character, owner, relevant NPCs, observers and authority over state.
- **Why:** diegetic logic, player value, narrative or mechanical function, trade-offs, and franchise evidence.
- **How:** inputs, cues, animation, audio, AI response, state transaction, dependencies, persistence, interruption and testing.
Mark each as source-faithful, later-series homage or original extension. A missing source fact is a blocker for fidelity claims; it is not a licence to fabricate. Use the beat/area registries for linked implementation and the specialist design bible for feature-specific detail. Existing contracts are audit candidates, not retrospectively certified. [Doctrine 007](DOCTRINE_007_DESIGN_REGISTER_AND_DIFFICULTY.md) adds the game-wide spreadsheet-compatible register and Normal difficulty acceptance gates; every new placement or player-facing entity requires an entry and linked evidence before sign-off. [Doctrine 006](DOCTRINE_006_UNIFORMS_AND_PLACEMENT.md) is the initial outfit/placement exemplar.

## Precedence and resolution of conflicts

**Non-negotiable constraints:** law, legitimate asset/licensing permissions, safety, accessibility of critical information, source-truth labelling and honest claims of verification. These cannot be traded away for cinematic effect.

**Within those constraints:**
- Preserve original story/mission causality and edition-specific evidence before introducing remake embellishment (Doctrines 001/002).
- Protect player agency, correct state transitions and input reliability before fixed presentation timing (Doctrines 002/003).
- Resolve actual experienced flow across sight, sound, action, timing and consequences rather than maximizing individual departments (Doctrine 004).
- Use spatial structure/legibility to create pacing and choices; scripted prompts are secondary (Doctrine 005).
- Performance, maintainability and technical constraints are part of experience quality; do not silently degrade one platform to optimize another.
- [Platform policy](PLATFORM_POLICY.md) is binding: PC and physical controller first, no Android/iOS or touch-only gameplay; Steam Deck and a possible Switch 2 port may scale presentation, not remove core stealth simulation. Main is the integration authority after the consolidated campaign PR merges.

When two requirements conflict, add a short Architectural Decision Record in docs/decisions/ that describes the user-facing conflict, the source evidence, considered options, accessibility/technical cost, chosen compromise, test plan and explicit owner. **No undocumented exception and no stealth rewrite of canon.** Where uncertainty remains, implement a reversible prototype behind a clearly named tuneable, not a falsely definitive rule.

## Creative justification gate
Every non-source feature requires a meaningful justification (3D adaptation, expansion of an original mechanic, later-series homage, diegetic immersion or player agency) and a falsifiable acceptance test. Mandatory story, item and traversal dependencies require stronger source evidence than optional local counterplay. Remove test-only spaces from campaign play. Review route dominance and aggregate pacing, not just individual feature value. Weak or moderate additions are candidates for redesign, relocation or removal. See [fidelity decision](decisions/ADR_2026-12-16_FIDELITY_CORRECTIONS.md).

## Definitions of ready and done

**Ready:** source status known; intended player experience and spatial flow described; a Doctrine 004 beat contract exists with material/VO/visual, timing, AI and interruption behaviour; source, build, animation and sound dependencies identified; test scenarios specified.

**Done:** implementation compiled, has integrated rather than isolated audio/visual/action state, survives interrupts/skip/save/load, meets performance/accessibility targets on relevant hardware, passes documented player tests, and has authentic or permission-cleared assets. Missing components or unevaluated timings remain explicitly **in progress**, even if source unit tests pass.

## Anti-patterns and review questions

- A feature added because it sounds exciting but does not reinforce the game loop or source.
- An environment that merely hosts a scripted hint instead of conveying one through layout and material.
- Arbitrary fixed delays, omniscient guards, unexplained controls, silent feedback, forced camera takeover or cutscenes that own mission flags.
- Separate art/audio/AI sign-offs when their combined experience has never been tested.
- Disguising missing licensed rigs, audio or UE builds behind aspirational labels.

Before approval ask: **What is the player trying to do? What can they reasonably perceive and infer? Does every response causally agree? Is the flow respectful of both novice and expert play? Which source supports it? What did we actually test? What will break when the player does something unexpected?**

## Implementation and review enforcement

- All future doctrines must reference Doctrine 000, describe their scope and not silently weaken its gates.
- Docs 002, 003, 004 and 005 supply specialized rules, not alternative definitions of 'done'.
- Reviews identify affected beat and area contract IDs, evidence level, deviations and unverified assumptions.
- Validators can check contract completeness and format. They **cannot** substitute for Unity/Unreal playtesting, subjective pacing studies or licensed final art. The build gate must report this honestly.

**Adoption note (2026-11-18):** Established as a project-wide engineering and game-design policy. Existing source-only systems are candidates for audit, not automatically compliant or completed.

## Surveillance design gate
[Doctrine 008 — Surveillance, placement and counterplay](DOCTRINE_008_SURVEILLANCE.md) is mandatory for camera placement, route fairness, audiovisual feedback, and original-edition provenance. No camera may be added without a placement contract and a resource-free route or a specifically verified original exception. Camera and item records are maintained in the design register; source-stage implementation is not playtest sign-off.

## Unified campaign and return-journey gate
[Doctrine 009](DOCTRINE_009_CAMPAIGN_AND_WORLD.md) through [Doctrine 018](DOCTRINE_018_DIFFICULTY_ACCESSIBILITY_EVALUATION.md) govern campaign topology, equipment, rank, AI, boss identity, hazards, narrative, exploration, audiovisual quality and evaluation. [Doctrine 019](DOCTRINE_019_CAMPAIGN_BALANCE.md) synchronises available equipment, mechanical pressure and story progression. [Doctrine 020](DOCTRINE_020_EASTER_EGGS.md) governs optional discoveries; [Doctrine 021](DOCTRINE_021_BACKTRACKING.md) governs physical return paths, world memory and resource recovery. Every new major beat must link the appropriate stage, area, item/encounter records and actual portal predicates before production. The campaign validator is a mandatory packaging preflight, not proof of runtime quality.

[Doctrine 023 — Character production and performance](DOCTRINE_023_CHARACTER_PRODUCTION.md) binds both Snake and the entire boss roster to individual models, motion, audio and animation verification. No procedural proxy or untested clip may be called a finished character.

[Remake delivery tracker](REMAKE_TRACKER.md) is the delivery-status view; `data/remake_backlog.json` is authoritative for dependency and evidence state. Existing placement contracts remain authoritative for individual entities. Every development pass updates the tracker and reports source, engine and packaged evidence separately. Packaging preflight validates its structure and synchronised view.

## Mandatory post-major-implementation refinement

The ten [production review passes](PRODUCTION_REVIEW_PASSES.md) are binding acceptance work, not optional polish: game design nuance, UX, level design, cutscene direction, pacing, set dressing, UI, art, sound and lighting. Each has a stage-by-stage worksheet and issue-log parent. Major gameplay implementation must itself already honour this doctrine; the later passes do not excuse poor design now. Formal passes follow a native playable baseline, iterate across disciplines and finish with integrated packaged evidence. No pass may be marked complete merely because its plan exists.

## Series research standard

[Metal Gear design field guide](METAL_GEAR_DESIGN_FIELD_GUIDE.md) and [research register](../data/series_design_research.json) translate comparative evidence into actionable principles and tests. Apply the relevant P IDs during implementation, not only at review. Do not import later-game mechanics without a purpose or substitute research for exact-edition playback. Repository [agent instructions](../AGENTS.md) require this process.

## Binding central creative principle

**Depth through interaction, rather than complexity through accumulation.** User-approved 2026-12-16; applies game-wide to every discipline, mechanic, area, encounter, narrative beat and review pass. [Doctrine 024 — Interaction depth](DOCTRINE_024_INTERACTION_DEPTH.md) defines the required design test. Prefer a compact vocabulary of reusable, causally connected systems. Design for possibilities, not prescribed solutions; reward ingenuity, not obedience. Fidelity, accessibility, safety and actual evidence remain binding. Never mistake more features, rooms, enemies, assets or scripted phases for depth.

## Failure is part of game design

[Game Over design](GAME_OVER_DESIGN.md) is binding for campaign failure and recovery. Explicit, source-justified failure only; detection, missed optional rewards and failed practice do not arbitrarily terminate the mission. Never delete or replace a checkpoint during failure or Continue. Review series conventions across UI, UX, sound, cinematics and pacing.

## Binding series identity and cross-doctrine review

[Doctrine 025](DOCTRINE_025_SERIES_IDENTITY.md) binds the existing [series convention matrix](../data/series_conventions.csv) to specialist doctrines, research and production review. Before substantive changes, identify applicable convention IDs, at least two materially relevant specialist doctrines (or record a justified isolated exception), and affected stage/pass IDs. Doctrine 000 and 024 always govern. Recognisability comes from integrated experience, not mechanical accumulation or borrowed assets.

**Game-wide visual quality / dynamism:** [Doctrine 026](DOCTRINE_026_DYNAMIC_VISUAL_IDENTITY.md) is binding alongside 024/025. Quality, meaningful motion, composition, material/lighting identity, performance and accessibility are part of every feature's player experience, not optional end-of-project polish. Real gameplay state and control remain authoritative; do not use visual flair to hide an incomplete mechanic.

## 17 December — authored adaptation and evidence separation

Owner direction: missing original-edition playback or native build must not stop independent implementation of sufficiently designed remake content. An authored campaign dependency may proceed after a documented reversible adaptation decision, clear recovery and negative tests, without claiming source fidelity. Verified historical evidence still overrides contradictions; native and packaged acceptance remain mandatory for release. Practice results do not automatically grant campaign ownership. This supplements the creative justification gate; no invented claim becomes original-edition truth.
