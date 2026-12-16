# Doctrine 015 — Narrative, characters and codec
Binding under 000/004/009. Retain 1987 plot causality; new scenes support it. Source-specific lines/frequencies must be verified, not invented as canon. Narrative pillars: mission confidence → isolation/capture → resistance and human cost → unreliable command → informed sabotage → personal betrayal and escape.

| Character / thread | Role | Timing and consequence |
|---|---|---|
| Snake | Initially capable but inexperienced operative | Player learns independently; no dialogue explaining puzzles before observation |
| Big Boss | Mission authority and unreliable guidance | Credible early advice; discrepancies accumulate; reveal only in source-appropriate late gate |
| Gray Fox | Missing operative, emotional and mission revelation | Existing rescue; precise information retained in log |
| Schneider | Architecture and route expertise | Manual contextual contact; hints describe affordances without granting clue |
| Diane | Enemy/encounter knowledge | Introduce through prisoner intel; hints for observation, weaknesses and recovery |
| Jennifer | Resistance logistics and personal stakes | Earn access/support via verified class/story dependencies; no dialogue-skip softlock |
| Madnar | Scientist whose cooperation depends on Ellen | First encounter request, return after rescue, then repeatable sabotage intel |
| Ellen | Person with stakes, not a disposable gate | Rescue leads to cooperation and changes journal, permanent return path |
| Impostor | False lead | Fair environmental contradictions; avoid cheap unavoidable trap |
| Vale / Len | Existing optional extension | Intelligence may preview an alternate route or corroborate relocation; cannot replace source event |
| Jennifer's brother | Hostage and escape intelligence | Preserve survival and repeatable clue; accessible reminder at escape |
| Final prisoner | Betrayal revelation | Source-gated, no premature spoiler via optional codec |

Codec architecture: keyed conversation ID, speaker/channel, prerequisite, priority, location, hint tier, first/repeat lines, spoiler flag, actionable intel and persistence. Manual channel selection remains non-pausing except approved accessibility option; urgent calls may queue, never seize camera during attack. Accept, skip, interrupt and transcript all commit the same earned clue. Hints progress observation → context → optional explicit instruction only after stall/request; never automatically solve puzzle. Humour via optional unusual equipment observations and human guard exchanges during low-pressure moments, not rescue or final betrayal. Original writing and voice recordings only. Maintain per-stage dialogue matrix; record who knows what and when, so resistance and Snake cannot act on future knowledge. Test duplicate calls, skip, language subtitles, interruption, missed call, return, checkpoint and source spoiler boundary.

Signature betrayal execution: [The order that must not be obeyed](BIG_BOSS_AUTHORITY_DESIGN.md). Distinguish diegetic HQ orders from local facts and real application controls. Only the authored command voice may mislead, never the system, factual log, actual access or accessibility. Physical continuation resolves refusal; exact source sequence must be verified before activation.

## Master script register
Track every spoken, radio, prisoner, environmental and optional character line with a stable ID, speaker, stage, exact prerequisite, variant, repeat policy, knowledge boundary, implementation and source evidence. Do not promote an original-text draft into canon. The manual codec now includes ten paired late-first-act contexts in MGCodecExpansion.h. New resistance frequencies are source-gated; avoid premature introduction or granting progression through radio alone. Every implemented line must fit the actual eight-line transcript, and later long conversations require pagination, not silent truncation. Use the register to plan voice casting, localisation and continuity review. Dialogue may illuminate the environment, not replace its legibility.

The [cinematic bible](CUTSCENE_BIBLE.md) and [cinematic dialogue register](../data/cutscene_dialogue.csv) extend the master script. Stable line IDs connect scene, speaker, trigger and source status. Proposed lines are not canon or implemented voice-over; replace blocked source placeholders only after verifying the actual source event and earned factual intelligence.

Use the [implementation map](CUTSCENE_IMPLEMENTATION.md) to distinguish exact caption matches from planned lines. [Codec rows](../data/codec_expansion.csv) include five paired contexts in the Building 2 works.

## Doctrine 025 — incoming call etiquette (MGS-07/23)

Doctrines 002/003/015/017/018/024. Single optional Schneider offer using the existing prison stall predicate and AutomaticHints preference, not a new story event. Original short ring plus five-second non-flashing speaker/frequency caption. C/Start while offered tunes Schneider and snapshots actual advice; manual tuning remains available. Ignore, danger, aim, inventory/journal/optics or cinematic suppress the offer; no queue or repeat. No durable flag, guard stimulus, forced pause or progress dependency. Source tests at 30/60/120 Hz; native import, mix, caption and controller review pending. REV-ALL-UX/UI/CIN/SOUND; FIX-041/035.
