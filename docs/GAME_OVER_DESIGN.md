# Game Over and series conventions

Comparative authority: [MGS1 official manual](https://metalgear.konami.net/manual/mc1/mgs1/pc/en/page11.html), [MGS3 official manual](https://metalgear.konami.net/manual/mc1/mgs3/pc/en/page17.html), [MG2 official manual](https://metalgear.konami.net/manual/mc1/mg2/pc/en/page10.html). MGS1 documents depleted player or hostage life and a Continue/Exit screen; these are comparative, not proof of J2ME event conditions.

## Failure taxonomy

| Situation | Behaviour |
|---|---|
| Snake life reaches zero from any damaging mechanic | Global Game Over; implemented source path |
| Required hostage lost | Global failure only after exact source and story requirement verified; reserved reason, not wired |
| Canonical escape countdown expires | Global failure only after actual source-gated finale; reserved reason, not wired |
| Detection, alert, loss of disguise, running out of ammunition | Recoverable gameplay, not Game Over |
| Scripted capture | Story progression, not failure |
| Optional rescue harmed, optional item missed | Existing consequence and recovery rules; no invented global failure |
| Optional detention trial, escape practice expiration | Local retry or abandonment |
| Checkpoint failure | Preserve prior save, show error; never pretend it is Game Over |

## Presentation and flow

1. On first committed failure, stop gameplay, clear active fire, movement and overlays, restore time scale, pause world; first cause wins.
2. Original restrained failure cue, dark background, distinct red GAME OVER typography, 1995 radio-loss status, readable cause. No copied game assets or recordings. No flashing. Default Continue, keyboard arrows/D-pad and Enter/A.
3. Continue loads the existing checkpoint without using the developer restart that deletes a slot. Practice mode option retained. Exit currently explicitly quits the game; eventual title-screen return must replace it when a functional title menu exists. No failure-state save. No artificial delay or forced repeated speech.
4. Presentation follow-on: original contextual radio response, e.g. a brief failed contact attempt by a relevant support character, authored voice and caption, a readable fall/transition, skippable and reduced-motion friendly. These are not yet implemented. No impersonated actor recording or copied stinger.

## Series-wide expectation register

The project already has doctrines for LIFE/gear, ALERT/EVASION/CAUTION, radio/Codec, keycards, uniforms, cardboard box, wall knock, boss identity, cinematic agency and equipment. Preserve and refine those together with Game Over/Continue, rank and mission debrief, title/briefing/load, warning punctuation, dynamic music, expressive character performances and small optional surprises. Each convention must serve a decision, story, expression or clarity; never import a mechanic merely to imitate another title. Track presentation and missing bindings in fix log; apply all ten review passes and Doctrine 024.

## Verification

Portable tests classify explicit failure and latch selection/confirmation. Native acceptance: life zero from all damage sources, paused HUD and input on keyboard/controller, no repeated damage or checkpoint writes, preserve save bytes before/after failure, Continue from opening/capture/field/practice and transfer, exit confirmation semantics, selected option readability at 720p/1080p, sound cue and no forced delay. Test pause success and no stale menu or movement on reload. Native title menu, voice, finished transition, exact source-dependent failure triggers and packaged acceptance remain pending.

## Track the complete series vocabulary

[Series conventions spreadsheet](../data/series_conventions.csv) tracks 28 expected conventions, their current source or planned state, work/fix IDs and acceptance. It complements, rather than replaces, the 180 production reviews. No row is native-certified. FIX-040 records the interrupted prior restraint work as unfinished; it remains independent of Game Over. Both opening and field save paths reject failed players; failure input is non-consuming when ordinary gameplay shares the same controller keys. Native testing is required for actual paused input arbitration.

## Title integration

Game Over Exit now returns to the actual title world, without writing any checkpoint. Continue reloads the current campaign or isolated rescue practice slot; no automatic New Game or deletion. Title provides an explicitly confirmed Quit. See [title and briefing design](TITLE_AND_BRIEFING_DESIGN.md). Previous description of Exit quitting directly is superseded.

Game Over now includes the current attempt's mission-record snapshot. Continue restores the last durable snapshot instead of counting discarded actions a second time. The display is not a mission-clear debrief and makes no change to checkpoint bytes. See [mission record design](MISSION_RECORD_AND_DEBRIEF.md).

## Doctrine 025 — failure punctuation (MGS-01/02/17)

Doctrines 002/003/015/017/018/024. Original Big Boss loss-of-contact caption for life failure; neutral HQ status for reserved causes. Normalised separate title, cause, radio, four record lines, Continue/Exit and footer bands; width and height fitted text, no forced delay. Existing original stinger and immediate Continue unchanged. No copied voice or new canonical failure binding. Portable layout check across six heights; native font, paused input, audio, fall and recorded VO remain open. REV-ALL-UX/UI/CIN/SOUND; FIX-039/041/043.

The life-failure caption is now source-bound; recorded speech, fall performance and native presentation remain outstanding. The original attempt-record label is preserved above the separate record band.
