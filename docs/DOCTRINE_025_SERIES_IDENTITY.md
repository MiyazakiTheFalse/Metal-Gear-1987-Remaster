# Doctrine 025 — Series identity and cross-doctrine integration

**Binding game-wide under Doctrine 000 and Doctrine 024.** This is a design/review gate, not a new gameplay feature or a claim of native completion.

Metal Gear identity is the interaction between stealth, character, performance, information, absurdity, physical space, interface, consequences and dramatic contrast. Do not treat the series as a collection of skins, catchphrases, recognisable sounds or mechanics to accumulate.

## Required cross-doctrine review before implementation

1. Identify applicable convention IDs in [series_conventions.csv](../data/series_conventions.csv), relevant research principles and all materially affected specialist doctrines. Doctrine 000 and 024 always apply. Use at least two relevant specialist doctrines for any substantive gameplay or presentation change; justify a genuinely isolated exception. Affected discipline owners and actual stage review IDs must be recorded in the design/implementation evidence.
2. State the player-facing recognisable function of each relevant convention, its original-edition evidence status, how it interacts with existing systems, and one counterexample. Later-series comparison is craft inspiration only. Distinguish faithful 1987/J2ME events from later homage and original extension; source-verified mandatory causality wins.
3. Integrate visual, sound, animation, input, UI, AI, geometry, progression and narrative as applicable. The review is incomplete if a system is technically functional but the combined experience does not communicate its intent. Example: an alert's punctuation, sound, HUD, guard animation and recovery must agree with actual perception and player options.
4. Include negative cases (ignore, repeat, retreat, save/reload, failed transaction, muted audio, accessibility, both input methods). Preserve the real system UI, correct mission state, permissions and player agency. No copied proprietary assets, voices, recordings, lines or obsolete-peripheral tricks.
5. Record deliberate omissions and why. Do not force every trope into every room. Before new mechanics or content, reuse existing interactions and remove weak repetition. Prototype coverage does not constitute recognition, quality or release acceptance.

## Recognition without imitation

The convention matrix links 28 current convention families to specialist doctrines, research principles, cross-pass reviews, work/fix IDs and recognition counterexamples. Use it as a living release checklist. Every row remains a hypothesis or source-level claim until native evidence is collected. All ten production passes must review their linked convention families at campaign level, and applicable stage rows must be reopened when a related implementation changes. The source gate validates reference integrity only.

For bosses specifically combine 013 (encounters), 022 (character-led AI), 023 (performance), 017 (AV/cinematics), 015 (narrative), 019 (balance), 018 (accessibility), 003/004 (pacing/integration) and 024 (interaction depth). Ask what the player learns about the character from the fight, what different decision they make compared with the previous boss, how silhouette/voice/animation/arena/phase/actual feedback reinforce it, and how they can retreat or retry. An intro, HUD, music and defeat beat must belong to the same encounter state, never a decorative identity overlay. A stationary observation or knowledge puzzle does not need a fake health bar.

For guards, item windows, radio, Game Over, exploration and optional humour, use the corresponding rows rather than inventing isolated rituals. Preserve the period and narrative tone. Surprise should arise from an established rule, not a trick imposed on the player.

## Verification

Native review: play without prior franchise knowledge and with experienced fans, observe rather than prompt recognition, ask what they understood and what they tried. Compare route/encounter decisions, player agency, actual state agreement, audio/caption priority and retry behaviour. Record revision, inputs/settings, captures, findings, confounds, fix IDs and reviewer. Missing source evidence, engine, final assets or player tests stay explicit blockers. No new native tests are claimed by adopting this doctrine.

The [series identity implementation pass](SERIES_IDENTITY_IMPLEMENTATION_PASS.md) provides the current 28-convention coverage and actionable sequencing. It supplements the matrix, not the formal native review.

Apply [Doctrine 026](DOCTRINE_026_DYNAMIC_VISUAL_IDENTITY.md) to every visual/metagame change and the whole-campaign production reviews: dynamic style is a series convention expressed through actual world, input and narrative state. Do not add gratuitous motion or imitate a specific title's assets.
