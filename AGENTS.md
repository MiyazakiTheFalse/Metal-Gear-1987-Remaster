# Metal Gear remake development instructions

Read [Doctrine 000](docs/DOCTRINE_000_HOW_WE_BUILD.md) before modifying gameplay, content or production. Read the relevant section of the [Metal Gear design field guide](docs/METAL_GEAR_DESIGN_FIELD_GUIDE.md), its [research register](data/series_design_research.json), and the [production review worksheet](data/production_review.csv). These guide all subsequent development, including before the formal refinement passes.

- Verify the current branch, work package, fix log, dependencies and source evidence before editing; respect concurrent work.
- Implement the player experience rather than a checklist or shooting gallery. Explain the decision, alternative, counterplay, consequence, resource impact and recovery. Give every encounter a distinct reason to exist. Use actual playtest evidence to tune.
- Do not confuse original J2ME source, MSX comparison, later-series inspiration or a remake hypothesis. Never promote optional rehearsal outcomes into canonical flags without verified prerequisites.
- Use existing save, input, AI, interaction, UI and production contracts. Update design register, source map, fix log and affected review IDs. Keep original assets and dialogue off the repository unless rights and provenance are established.
- Run the public source gate; native Unreal build, packaged run and user research are separate. Never claim an unrun test passed. Target desktop/console, not mobile. 

**Central creative rule: Depth through interaction, rather than complexity through accumulation.** Read [Doctrine 024](docs/DOCTRINE_024_INTERACTION_DEPTH.md). Prefer combinations of existing systems over isolated new features; explicitly justify exceptions. Record the intended player decision, interaction, discoverable cue, genuine alternative and counterexample in the implementation/design evidence.

**Series identity gate:** Read [Doctrine 025](docs/DOCTRINE_025_SERIES_IDENTITY.md) and [series convention matrix](data/series_conventions.csv). For each meaningful change record applicable MGS IDs, at least two materially relevant specialist doctrines (or justify an isolated exception), research principles, affected stage/pass review IDs, recognition and a counterexample. Doctrine 000/024 always apply. Carry this into implementation, not just retrospective polish; do not add tropes indiscriminately or infer canon from later titles.

**Visual quality and motion gate:** [Doctrine 026](docs/DOCTRINE_026_DYNAMIC_VISUAL_IDENTITY.md) is binding across all gameplay and metagame presentation. Highest achievable coherent visual quality; every screen a composition, every transition a performance, real state-driven audiovisual response, and intentional stillness. Review motion-off, visibility, frame-time, existing beat/state ownership and rights; no source-only final-art claim.

Owner-approved development policy (17 December): proceed with sufficiently designed authored adaptations even when fidelity or native acceptance is outstanding. Label authored dependencies, preserve legacy recovery and practice isolation, and never promote uncertain facts as original evidence. See Doctrine 000.
