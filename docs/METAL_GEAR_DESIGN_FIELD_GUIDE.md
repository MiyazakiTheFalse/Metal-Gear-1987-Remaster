# Metal Gear design field guide

**Comparative study, not original-edition certification.** This is a living design reference for future development. It consolidates 24 sources and 22 applied principles from official mechanics documentation, developer interviews, conference reporting, critical analysis and accessibility guidance. The evidence is reading-based, not a new playthrough or measured UX test. The machine-readable [research register](../data/series_design_research.json) owns source IDs, principles and review mapping.

## Series evolution: what to carry forward

| Reference | Transfer to Outer Heaven | Avoid importing |
|---|---|---|
| Metal Gear (1987) | Infiltrate, evade, discover information; pressure comes from getting caught. R01–03 | A generic combat-action remake |
| Metal Gear 2 (1990) | Noise, patrol knowledge, prone movement and spatial puzzles. R04 | Treating later rooms or lore as 1987 facts |
| MGS (1998) | Compact memorable spaces, character-mechanic identity, dramatic reveals and surprising use of established rules. R15, R17 | Copied fourth-wall gimmicks, dialogue and assets |
| MGS2 (2001) | Interactable environments, coupled scenario and gameplay, atmospheric presence, dynamic audio. R05, R14, R16 | Copying the tanker/plant topology or assuming every prop needs physics |
| MGS3 (2004) | Environment-dependent camouflage and preparation, multiple connected survival systems. R06 | Mandatory hunting or cure menus without a worthwhile local purpose |
| MGS4 (2008) | Changing situations, contextual radio, integration of cover and modern controls. R07–08 | Unnecessary cinematics and futuristic technology in 1995 |
| Peace Walker (2010) | Mission readability and preparation, clear feedback on outcomes. R09 | Base-management grind, co-op requirements or repeated missions |
| Ground Zeroes / MGSV (2014–15) | Dense infiltration choices, reactive security, information found through play, system interaction. R10–13 | An oversized open world, mission repetition or importing every gadget |
| Delta (2025) | Modernised presentation and control with fidelity to source design. R18 | Assuming new art alone is a successful remake |

Study editions separately: MSX original, J2ME adaptation, later games and remakes. Secondary material is interpretive, official manuals establish only their own edition's behaviour, and interview descriptions are not an exhaustive spec. Portable Ops, Ghost Babel, Acid, Rising and other offshoots remain supplementary comparison candidates rather than authority; no new claims about them are made here.

## Applied design principles

### P01 — Infiltration is the objective, fighting is an option

**Application:** Author ordinary rooms around access, observation and evasion. Combat may be required by verified events, not by a generic enemy-clear lock.

**Acceptance question:** On an ordinary route compare cautious, direct and recovery runs; record whether avoiding combat actually works and whether each forced fight has source or narrative justification.

References: R01, R02. Passes: NUANCE, LEVEL, PACE.

### P02 — Information creates stealth tension

**Application:** World cues precede detection; guards respond to sensed or communicated evidence. Show readable suspicion, investigation, alert and recovery; do not let radar reveal facts the player has not earned.

**Acceptance question:** Record cue-to-response, detection cause, radio propagation, line-of-sight and successful disengagement; test with audio off and with HUD options.

References: R03, R04, R11, R20. Passes: NUANCE, UX, UI, SOUND, LIGHT.

### P03 — Small spaces support several decisions

**Application:** Give a room a purpose, an observation position, an intelligible risk and a real alternative when appropriate; routes must differ in resources, information or time rather than colour alone.

**Acceptance question:** Compare a room plan and actual traversals; test cover, route viability, camera and return; remove duplicate corridors.

References: R04, R05, R10. Passes: LEVEL, NUANCE, DRESS.

### P04 — Environment as an interactive vocabulary

**Application:** Teach reusable object affordances: hiding, noise, shelter, access, clues and state changes. Decoration must not impersonate a usable object.

**Acceptance question:** Track first recognition and reuse across rooms; verify collisions, signals, and negative interaction feedback.

References: R03, R05. Passes: DRESS, LEVEL, NUANCE, ART.

### P05 — Equipment is a trade-off, not a door token

**Application:** Give earned tools a situational advantage and limitation. Preserve actual source dependencies. Make inventory choice responsive; avoid compulsory menu churn.

**Acceptance question:** Compare a route with and without an optional tool; test switching, confiscation, depleted stock, reload and meaningful benefit.

References: R06, R12. Passes: NUANCE, UX, UI.

### P06 — Context alters the same space

**Application:** Return routes can change through earned knowledge, legitimate security state, opened shortcuts or changed environmental conditions. Do not respawn enemies solely to pad length.

**Acceptance question:** Measure return time, new decisions, persistent state and whether changes are communicated before danger.

References: R08, R11. Passes: LEVEL, NUANCE, PACE, SOUND, LIGHT.

### P07 — A boss should ask a different question

**Application:** Choose a unique central decision for each encounter; do not standardise every fight into three exposure credits. Treat phases as communication tools, not a template.

**Acceptance question:** Compare boss decision sequences and player explanations; if removing names and skins makes encounters equivalent, redesign one.

References: R03, R15, R17. Passes: NUANCE, LEVEL, CIN, PACE.

### P08 — Surprise arises from established rules

**Application:** Use established in-game information and expectations creatively. Never access unrelated personal files, fake OS failure, damage saves or require obsolete peripherals. No forced gimmick.

**Acceptance question:** Test without prior franchise knowledge and with accessibility options; reveal clue chain, recovery and actual controls.

References: R17, R21. Passes: NUANCE, UX, CIN, UI.

### P09 — Story and gameplay are written together

**Application:** Specify what is learned, what the player does, what changes, and where control returns for each beat; avoid a scene that repeats everything gameplay already told us.

**Acceptance question:** Test skip and natural completion parity, comprehension, control state, journal and persistent flags.

References: R05, R21. Passes: CIN, NUANCE, PACE.

### P10 — Radio is a relationship, not an objective billboard

**Application:** Provide optional contextual calls, character-specific knowledge and appropriately paced help; distinguish facts from hypotheses and command claims.

**Acceptance question:** Test first-time understanding without mandatory calls, optional hint escalation, interruption and caption priority.

References: R07, R10. Passes: UX, UI, CIN, SOUND.

### P11 — Freedom within a coherent mission

**Application:** Use compact authored infiltration spaces and a clear macro story; allow local choice and consequences without importing open-world scale, grinding, or base management.

**Acceptance question:** Test route variation and equivalent earned progression; measure excess walking and time lost to repeated retries.

References: R09, R10, R23. Passes: LEVEL, NUANCE, PACE.

### P12 — Contrast creates rhythm

**Application:** Sequence anticipation, decision, consequence and relief. Quiet exploration has purpose. Avoid identical consecutive boss/reward cycles and mandatory idle timers.

**Acceptance question:** Plot measured beat lengths, pressure, recovery and player-reported fatigue on first and repeat runs.

References: R05, R08, R23. Passes: PACE, CIN, SOUND, LIGHT.

### P13 — Character form expresses function

**Application:** Start with story role, movement, recognisable silhouette and spatial affordance; iterate model and mechanics together. Create original assets, not franchise lookalikes copied from references.

**Acceptance question:** Review silhouettes at gameplay distance, pose, rig, hit/collision match and authored rights/provenance.

References: R14, R15, R24. Passes: ART, CIN, NUANCE.

### P14 — A believable facility has an operational history

**Application:** Each zone needs a plausible civilian or military-industrial function, material family, service paths, wear and maintenance story. Keep props period-appropriate to 1995.

**Acceptance question:** Review function maps, prop purpose, material references, clutter budget and sightline/camera evidence.

References: R05, R13, R14. Passes: DRESS, ART, LEVEL.

### P15 — Lighting communicates before it decorates

**Application:** Use motivated light, readable silhouettes and distinct zone contrast. Any light-linked AI effect needs explicit gameplay support; art alone must not imply safe invisibility.

**Acceptance question:** Compare actual visibility rules with both bright/dark captures, exposure transitions and alternate settings.

References: R10, R13, R19. Passes: LIGHT, ART, LEVEL, UX.

### P16 — Sound is a state language

**Application:** Compose original cue families for world, equipment, threat, radio and resolution. Mix for decision-critical priority, occlusion and meaningful silence. Preserve accessible equivalent cues.

**Acceptance question:** Record synchronized state transitions, cue audibility, overlap, mute-play and caption comprehension.

References: R16, R19. Passes: SOUND, UX, PACE, UI.

### P17 — Modern controls must preserve challenge

**Application:** Modernise input, camera, readability and menu flow without secretly changing encounter geometry or challenge. Compare both shoulders, bindings and safe focus transitions.

**Acceptance question:** Test keyboard/controller, remapping, 720p/1080p, focus, cancel, pause, aim and camera obstruction.

References: R18, R19. Passes: UI, UX, LEVEL.

### P18 — Accessibility belongs to core mechanics

**Application:** Provide non-colour and non-audio equivalents, readable text and subtitles, consistent focus, configurable effects and difficulty where feasible. Do not claim guideline compliance before testing.

**Acceptance question:** Run contrast/caption/focus checks, muted audio, alternative controls and representative accessibility evaluation.

References: R19. Passes: UI, UX, SOUND, LIGHT, CIN.

### P19 — Observation before numerical tuning

**Application:** Study what players infer, where they hesitate, why they fail and what they try next. Treat timings, kill counts and completion rates as context-dependent hypotheses.

**Acceptance question:** Separate first-time and familiar testers; log revision, settings, attempts, errors, qualitative explanation and confounds; avoid leading prompts.

References: R05, R19, R20. Passes: UX, PACE, NUANCE, LEVEL.

### P20 — Fidelity is not feature accumulation

**Application:** Keep verified 1987/J2ME events and identity primary, later series as comparative craft. No new lore, economy, map scale or modern gadget merely because it appeared later.

**Acceptance question:** Link exact source evidence for mandatory gates; label invented adaptations and compare impact; cut unsupported scope.

References: R01, R03, R18, R22. Passes: NUANCE, ART, LEVEL, CIN.

### P21 — Cinematics need spatial and mechanical continuity

**Application:** Use establishing views, gaze, character blocking, screen direction and physical sound to establish place; do not teleport the player into danger or conceal a broken transition with a cut.

**Acceptance question:** Review shot purpose, scene-to-gameplay positions, subtitle timing, skip/save parity, and immediate safe control.

References: R05, R07, R18. Passes: CIN, ART, LIGHT, SOUND.

### P22 — Prototype to learn, not to certify quality

**Application:** Use greybox tests and source gates before investing in presentation. Native capture and unfamiliar-player evidence remain separate. Replace temporary practice labels, props and scripted trial loops only after canonical gates are verified.

**Acceptance question:** Check actual build, state, capture, provenance and evaluation evidence before promoting any review or asset status.

References: R03, R05, R13, R19. Passes: NUANCE, UX, LEVEL, CIN, PACE, DRESS, UI, ART, SOUND, LIGHT.

## Campaign-specific creative focus

- **s01** (P01, P02, P03): The player should enter as an infiltrator, not a soldier seeking kills.
- **s02** (P02, P04, P05): A camera, door and rescue should interact as a small readable system.
- **s03** (P09, P17, P20): Capture preserves a clear causal story and honest control policy.
- **s04** (P03, P04, P10): Discovery through sound and physical evidence, then earned intelligence.
- **s05** (P01, P03, P06): A service yard supports multiple plausible ways through.
- **s06** (P05, P07, P09): Equipment loss/recovery defines the challenge, not hit count.
- **s07** (P02, P04, P05): Dark passages and equipment have intrinsic exploration value.
- **s08** (P02, P06, P07): Power and sensors alter the space; Kid tests a distinct decision.
- **s09** (P05, P07, P12): Roof exposure, preparation and descent create spatial tension.
- **s10** (P02, P03, P05): Navigation and identification matter before vehicle confrontation.
- **s11** (P03, P06, P14): Drainage and lifts feel like a facility with real service connections.
- **s12** (P07, P09, P12): Split thermal, pair and investigation decision types; avoid repeated trial loops.
- **s13** (P06, P09, P10): Helping Ellen changes knowledge and makes returning purposeful.
- **s14** (P03, P08, P10): Let observed evidence challenge command assumptions, without deceptive actual UI.
- **s15** (P05, P07, P18): Air economy and protected contacts are fundamentally different challenges.
- **s16** (P07, P09, P20): Earned knowledge pays off in a source-verified fictional interaction; survey is not victory.
- **s17** (P08, P09, P12): Betrayal and escape change meaning of familiar systems; keep real controls trustworthy.

## Highest-value design corrections to investigate

The current late-game chain is a useful source prototype, not a final experience. In source it repeats manual trial stations, display phases and a long appended 2F blockout. These are development scaffolds. First verify original topology and required encounters; replace serial room extensions with credible floor changes, loops and dramatic transitions where source and player experience support them. Preserve prior save contracts and reversible routes until actual alternatives pass tests.

Differentiate Fire Trooper through spatial/environmental control; Bloody Brad through coordination and separation; Coward Duck through restraint and consequences; TX-55 through learned information and Big Boss through meaningful betrayal and culmination. These are creative directions, not canonical mechanics. Do not implement unverified card rewards or mandatory events from analogy. Compare with the existing boss bible and source-fidelity cases before promoting.

A signature moment must express the theme and use a rule the player can learn: an example hypothesis is revisiting a familiar place with new information that reverses its apparent purpose. No new spectacle simply for homage. No private data, hardware tricks, false OS errors, fake save corruption or copied scenes. The player should be surprised by the fictional world, not deceived by the software itself.

## Future design and implementation workflow

1. Read the relevant doctrine, source case, stage, area and review rows. Select relevant P IDs from this register.
2. Write the actual player decision, alternatives, prerequisites, feedback, cost, consequence and recovery; distinguish verified source from invented detail.
3. Implement the smallest coherent mechanic/space with native-safe interactions and reversible tests. Update the design register and fix log, not just the creative prose.
4. Evaluate first-time and familiar players. Capture actual route, actions, hesitation, failure reason, assistance use and qualitative explanation; do not invent numerical results.
5. Revisit cross-disciplinary impacts and run source, native, packaged and player-experience verification as independent gates.

## Research catalogue

- **R01** [Kojima reflects on 25 years of Metal Gear](https://blog.playstation.com/?p=80519) — Creator interview. Scope: Original infiltration concept and changing design priorities.
- **R02** [BAFTA Fellowship interview (2020)](https://www.bafta.org/stories/the-fellowship-2020-hideo-kojima/) — Creator interview. Scope: Avoidance of combat as an expressive design decision.
- **R03** [GDC 2009: Kojima's design evolution](https://www.gamedeveloper.com/game-platforms/gdc-how-kojima-defied-the-impossible-throughout-i-metal-gear-i-s-history) — Conference reporting. Scope: Hardware constraints, environmental interaction and systems evolution.
- **R04** [Metal Gear 2: Solid Snake introduction](https://www.konami.com/mg/archive/mg2/intro.html) — Official retrospective. Scope: Noise, prone movement, radar and enemy vision.
- **R05** [The Final Hours of Metal Gear Solid 2](https://www.gamespot.com/articles/the-final-hours-of-metal-gear-solid-2-sons-of-liberty/1100-6376810/) — Contemporary developer reporting. Scope: Gameplay/story co-design, environment presence, spatial prototypes.
- **R06** [MGS3 system overview](https://www.konami.com/mg/archive/mgs3/uk/system_main.html) — Official mechanics. Scope: Camouflage, stamina, survival and close interaction.
- **R07** [Ryan Payton on MGS4](https://www.gamedeveloper.com/production/infiltrating-kojima-productions-ryan-payton-talks-metal-gear-solid-4) — Developer interview. Scope: Contextual radio and battlefield integration.
- **R08** [Kojima on MGS4 situation-based stealth](https://www.gamespot.com/articles/go3-kojima-on-metal-gear-solid-4/1100-6168414/) — Creator interview. Scope: Situation and changing context rather than location alone.
- **R09** [Peace Walker field guide](https://blog.playstation.com/2010/04/16/metal-gear-solid-peace-walker-a-field-guide/) — Official guide. Scope: Planning and mission structure; co-op is comparative, not a requirement.
- **R10** [Ground Zeroes on PS4](https://blog.playstation.com/2013/11/19/hideo-kojima-talks-metal-gear-solid-5-ground-zeroes-on-ps4/) — Creator interview. Scope: Free infiltration, scattered information and player-generated stories.
- **R11** [MGSV sneaking](https://eu-support.konami.com/hc/en-gb/articles/9667348797975-Metal-Gear-Solid-V-Sneaking) — Official mechanics. Scope: Detection, reaction opportunity and persistent reinforcements.
- **R12** [MGSV tactics](https://eu-support.konami.com/hc/en-gb/articles/9667449199255-Metal-Gear-Solid-V-Tactics) — Official mechanics. Scope: Non-shooting interaction options and information gathering.
- **R13** [Photorealism Through the Eyes of a FOX](https://gdcvault.com/play/1019121/Photorealism-Through-the-Eyes-of) — Developer conference overview. Scope: Asset creation and rendering workflow; session description, not full talk transcript.
- **R14** [Yoji Shinkawa on MGS2 artwork](https://www.konami.com/mg/archive/mgs2/art/first.html) — Official artist interview. Scope: Environmental presence and art direction.
- **R15** [Metal Gear Solid 1998 developer interview](https://shmuplations.com/metalgearsolid/) — Translated contemporary interview. Scope: Character design and mechanics influence one another.
- **R16** [Creating MGS2's soundtrack](https://www.gamedeveloper.com/audio/creating-the-iconic-soundtrack-for-metal-gear-solid-2-sons-of-liberty) — Developer interview. Scope: Dynamic music and production constraints.
- **R17** [The fourth wall in Metal Gear Solid](https://www.gamedeveloper.com/design/the-4th-wall-let-s-look-at-metal-gear-solid) — Secondary design analysis. Scope: Platform-specific surprise as game interaction.
- **R18** [Metal Gear Solid Delta: Snake Eater](https://www.konami.com/games/eu/en/products/mgs3r/) — Official remake reference. Scope: Modern controls and presentation while preserving original identity.
- **R19** [Xbox Accessibility Guidelines](https://learn.microsoft.com/gaming/accessibility/guidelines) — Industry accessibility guidelines. Scope: Contrast, captions, navigation and accessible game feedback.
- **R20** [Bringing Balance to Stealth AI in Splinter Cell: Blacklist](https://www.gamedeveloper.com/design/bringing-balance-to-stealth-ai-in-splinter-cell-blacklist) — Cross-game developer conference reporting. Scope: Fairness of AI transitions and information.
- **R21** [Hideo Kojima: Progressive Game Design from Metal Gear to Death Stranding](https://waseda.elsevierpure.com/en/publications/hideo-kojima-progressive-game-design-from-metal-gear-to-death-str/) — Academic book abstract. Scope: Thematic systems, cinema and reflexive spaces; abstract only.
- **R22** [Master Collection Vol. 1](https://eu-support.konami.com/hc/en-gb/articles/18517161855895-METAL-GEAR-SOLID-MASTER-COLLECTION-Vol-1) — Official series catalogue. Scope: Edition distinctions and study of early titles.
- **R23** [BAFTA annual games lecture](https://www.bafta.org/media-centre/press-releases/2012-annual-games-lecture-delivered-by-hideo-kojima/) — Creator interview. Scope: Player-created experience and narrative ambition.
- **R24** [Inside the Artwork: Yoji Shinkawa](https://blog.playstation.com/2019/02/11/inside-the-artwork-an-interview-with-yoji-shinkawa/) — Official artist interview. Scope: Artist process; different project, comparative only.

Further study: original-edition playthrough with private evidence, comparative room walkthroughs on legitimately accessible editions, director commentary and authorised audio/visual production materials. Research is not permission to copy copyrighted game assets, dialogue or recordings. No fixed timing, kill quota or quality score is claimed empirically optimal.

## Approved governing principle

**Depth through interaction, rather than complexity through accumulation.** [Doctrine 024](DOCTRINE_024_INTERACTION_DEPTH.md) makes this a binding decision gate, not just a research recommendation. Apply it before adding mechanics or content, and during every production review.

## Cross-doctrine series convention matrix

[Doctrine 025](DOCTRINE_025_SERIES_IDENTITY.md) and [series conventions](../data/series_conventions.csv) link the existing comparative principles to specific recognisable experiences, specialist doctrines, cross-disciplinary reviews and counterexamples. The original 24 research sources and 22 principles remain the research basis; this is a new project design crosswalk, not additional historical evidence or a playthrough.
