# Doctrine 018 — Difficulty, accessibility and player evaluation
Binding under 000/007. Normal is authored baseline; tune from tests, not arbitrary enemy scaling. Easy widens cue/reaction windows and resources; Hard tightens timing and recovery resources after fair observation, does not create omniscient guards or move mandatory items into inaccessible rooms. No mode-specific narrative lock. Optional assists independent of difficulty: remappable controls, hold/toggle equipment and aim, subtitles and speaker labels, non-colour threat symbols, text scale, camera sensitivity/invert, reduced shake/flashes, audio sliders, contrast and route hint tier. Avoid forced timing-dependent motor tasks without alternatives.

Debrief categories: mission success, discoveries, prisoners rescued, alerts confirmed (not suspicion), recoveries, nonlethal/lethal actions, retries, time and optional routes. Report first, grade only after evidence. Do not penalise reading codec or exploring in Normal; time ranking optional challenge separate from discovery. Keep no-alert/nonlethal achievement honest and boss/source exceptions explicit. Practice runs and Vale interlude excluded or shown separately. Stats persist once per event; checkpoint restart restores run-state snapshot without farming. 

Test plan: deterministic source tests for flags, resource caps, placement graph, camera/guard perception; engine tests for collision, animation, interaction, AI, audio, UI and save; packaged smoke test on clean PC; formative 8–12 players with mixed familiarity, record route, first-attempt understanding, alerts, recovery, deaths, frustration and cue comprehension. Hypotheses: >=80% complete existing rescue within 3 attempts, no mandatory softlocks, every failure understandable, no unavoidable detection, no clipping at 720p. Collect qualitative comments, not just completion; no fabricated metrics. Repeat after changes. 
Release definition: UE5.7 + native Rust compilation, real packaged build, reproducible version and settings, measured route and performance results, zero P0 progression blockers, known limitations labelled. Source checked is not engine tested or packaged playtested.

## Implemented source profile and operator preferences

Comparative references: [Metal Gear MSX Master Collection manual](https://metalgear.konami.net/manual/mc1/mg1_msx/pc/en/page08.html) (Original/Easy selection), [MGS radar manual](https://metalgear.konami.net/manual/mc1/mgs1/pc/en/page08.html) and [MGS2 alert manual](https://metalgear.konami.net/manual/mc1/mgs2/pc/en/page12.html) (radar loss and optional discovery-failure challenge). These concern those editions; our profile values are authored hypotheses, not extracted values.

| Mode | Ordinary guard vision range | Hearing range | Normal-state radar |
|---|---:|---:|---|
| Easy | 80% | 85% | Available |
| Normal | 100% | 100% | Available |
| Hard | 115% | 110% | Offline unless explicit radar assist |

Cone, occlusion, local evidence, hearing-noise attenuation, health, boss conditions, mandatory route geometry, resource caps and damage remain unchanged. Guard ranges feed the same perception frame in both portable and Rust paths; dogs and CCTV retain existing balance. Alarm and jamming still override radar assist. Hard status text retains alert/caution information without map contacts. No mode automatically fails on detection. Optional European Extreme-style discovery failure is a later design candidate only after mandatory encounters and scripted discovery are audited; no present binding or hidden unlock. No invented difficulty-exclusive endings or achievements.

New Game selects Easy/Normal/Hard before deployment. Normal is default; both opening and field checkpoint writers store the mode in one additive field. Existing saves and unknown values resolve to Normal; practice uses Normal. Continue, capture, retry and Transfer 047 restore the checkpoint mode; no mid-run difficulty switching. Retry before a checkpoint exists carries the selected mode on Game Over or the developer F9 reload path. Settings remain independent of campaign saves: three camera sensitivities for mouse/controller (including binoculars), invert Y, incoming optional radio prompt toggle and explicit radar assist. Settings apply immediately at title and persist in local user config. Turning prompts off does not remove manual Codec or mandatory feedback; it only suppresses the existing incoming hint prompt, not all objective hints. These four settings do not constitute full accessibility coverage.

Acceptance: portable selection, invalid value fallback, mode ordering, radar override and options state; source wiring for both save writers, guard perception, camera controls and prompt preference. Native test new/continue/legacy/retry, save/transfer consistency, hard without radar (including detector cues), alert/jam precedence, actual guard response, all routes and resources, options persistence and usable controls. Wider tuning, text scale, remapping, hold/toggle, sound controls, reduced motion, actual user testing and packaged acceptance remain open. Correct native target is UE5.9 per BUILD_AND_PLAY.md; older 5.7 wording above is historical.

Hard's disabled radar does not remove the existing mine detector's in-world hazard markers or notification; the instrument is distinct from radar mapping. Native readability and route safety still need verification.

## Mission record implementation

[Mission record and debrief](MISSION_RECORD_AND_DEBRIEF.md) separates source-based prisoner class from observed performance. The present record is a scoped checkpoint snapshot, not a full clear rating or lifetime attempt history. Exploration and Codec use are not penalised. No S rank, codename or medal threshold is active; full event coverage, source finale, retry history and formative evaluation remain open.

## In-field accessibility access

The seven currently implemented operator preferences can be changed from normal pause without abandoning progress. Title and pause share the same labels, value presentation, preferences and config writer. Difficulty remains deployment-owned; no checkpoint write, resume or encounter mutation from Options. A press inside pause must precede confirmation release; Back clears pending confirmation. Native validation: keyboard/controller, invalid config, current encounter frozen, post-resume sensitivity/audio/radar and 720p/800p fit. Full remapping, text scale and reduced-motion settings remain separate.

**Presentation motion:** the eighth shared operator preference reduces nonessential title motion and the decorative radar accent only, without changing alerts, text, timing, audio or gameplay. This is not a global camera/motion accessibility solution; camera shake, other effects and full text scaling remain pending. See Doctrine 026.
