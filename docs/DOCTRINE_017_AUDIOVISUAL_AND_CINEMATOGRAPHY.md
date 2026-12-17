# Doctrine 017 — Audiovisual direction and cinematography
Binding under 000/004. Visual identity: grounded 1995 military-industrial setting with deliberate MGS composition, not copied assets. Environment is navigation: different silhouettes and material systems, controlled contrast, stable lighting, landmarks, visible wear and physical affordances. Avoid bloom that hides interactables, generic neon, excessive smoke and unlit camouflage.

| Sector | Image | Sound | Camera / rhythm |
|---|---|---|---|
| Insertion/exterior | Damp foliage, trucks, perimeter pools of light | Wind, water, distant engines, boots | Establish geography then hand control back |
| Prison | Restrained concrete, local practical lights, worn seams | Sparse hum, muffled guards, close cloth and wall resonance | Tight framing; no forced reveal |
| Tideworks | Petrol steel, pipes, distinct route markings | Pumps, valves, local drips | Open observation and route choice |
| Armoury/boss | Functional storage, strong silhouette and cover | Mechanical ambience, distinct warning and recovery, original motif | Clear attack frames; no cutaway during danger |
| Rooftop/desert | Exposed horizon, weather and warm/cold separation | Wind, distant machinery, spatial threat cues | Wider read of traversal space |
| Labs/B3 | Cold sterile control, hazardous equipment, TX-55 scale | Low mechanical bed, restrained tension and alarm | Slow revelation, no obstruction of play |
| Escape | Changed lights and route cues, readable countdown | Escalating original score and clear warnings | No repeated forced camera, preserve agency |

Character requirements: original permission-cleared rig, readable face and hands, outfit silhouettes, foot placement, locomotion blends, cover entry/exit, crouch/prone transitions, equipment handling, reactions and boss-specific animation. Align collision with animation; no visual model implying cover while traces disagree. Cinematics have shot purpose, blocking, camera duration, input policy, subtitle and skip/resume transaction. Use in-engine transitions rather than cuts to hide incomplete gameplay.

Audio priority: threat / interaction / speech above music / ambience; 3D positional cues where relevant, UI and codec non-spatial, occlusion matches walls, no cue spam, volume controls for master/music/SFX/voice, captions for critical nonverbal events. Existing generated cues are original prototypes, not final soundtrack or VO. Every boss motif original; no extracted MGS clips. Establish dynamic exploration/alert/evasion/caution layers with smooth transitions and silence as design. 

Target quality gates: test 720p and 1080p with both shoulders, readable text, no clipped menus or camera penetration; balanced and high presets with real device performance captures. Provisional PC target 60fps at 1080p Balanced on defined test hardware; low-spec 30fps target, not guaranteed. Profile CPU/GPU, frame time, memory and hitching; no fabricated platform performance. Capture reference frames and 30–60s actual gameplay with sound, compare against approved style reference. Artist and gameplay sign-off together; no promotion without actual engine capture.

[Doctrine 023](DOCTRINE_023_CHARACTER_PRODUCTION.md) is the character-specific asset and performance gate. [Solid Snake's performance contract](SOLID_SNAKE_PERFORMANCE.md) and [boss roster](../data/boss_performance_contracts.json) govern distinct models, motion, state binding, audio, rights and actual engine sign-off.

## Cinematic production bible

[Implementation map](CUTSCENE_IMPLEMENTATION.md) links scene IDs to actual event locations and lists missing bindings.

Use [CUTSCENE_BIBLE.md](CUTSCENE_BIBLE.md) and [cutscene_register.json](../data/cutscene_register.json) as the current proposed slate and shot/script contract. All scene additions require stable ID, source or adaptation justification, event trigger, shots, dialogue, assets, handoff and skip/reload acceptance. Prefer in-world staging over forced control. Run `python tools/validate_cutscene_register.py`; native footage and source verification remain separate gates.

Footstep prototypes use the same metal/wood/default collision tags as movement noise. The B2 metal decks, lift and service treads are the initial authored test surfaces; avoid tagging an invisible collision proxy in a way that disagrees with its visible finish. Original generated mono cues are registered in the player_audio content module and preserve artist replacements. The cadence follows movement, pauses on wet ground (existing splashes own that state) and avoids catch-up bursts. Native footfall synchronisation, attenuation, material legibility, mix and controller tests remain required.

## Adaptive security atmosphere — source pass

Doctrine 024 / P02, P12, P16, P18; REV-ALL-SOUND and FIX-035. The same presentation read drives radar and score (guard floor filter, local CCTV, existing dog threat). No extra information, stimuli or mission logic. Calm is intentionally silent. Caution waits 1.1s then repeats no faster than 8s; alert waits .45s then repeats no faster than 4.5s; search waits .8s then repeats no faster than 6s. After a confirmed alert, 1.5s continuously calm permits one relief accent. State changes interrupt the previous accent; no catch-up or overlap. Existing local alarms/footsteps are unchanged. Four original synthesised low-register short cues use the existing WAV/import pipeline and low .16 runtime gain. Attack windup, shots and injury interrupt the score; equipment, Codec, cinematic, tracked annex/tank/Hind/Brad encounters and teardown suppress it. A blocked cue is skipped, not replayed. No durable score state, additional input, music-based puzzle or requirement to hear. Other encounter-specific mix priority, master/music/SFX/voice controls, native import, actual gain, occlusion, timing and silence are still open. Native acceptance: compare normal/caution/alert/search/recovery in both directions, several guards and camera, muted audio, menu/Codec/opening/retry, bosses and proximity, high frame hitch, audio capture and actual threat/score timestamps. Do not call this a finished adaptive soundtrack.

### Encounter warning priority follow-on

One shared presentation-only mission query now covers the existing annex (Gunner and Kid), Hind, tank, Brad, local thermal cycle, active local Duck trial and running local escape drill. Security accents stop/reset before the score scheduler, rather than competing with the authored encounter warning or countdown. No change to actor engagement, perception, weapon rules, mission state or save. Local trial predicates prevent stale optional state suppressing distant ambience. Source contract verifies all controller references and priority before scheduling. Native warning/mix, asset import and voice work remain separate. MGS-19; REV-ALL-SOUND; FIX-035.

### Independent player audio preferences

Title Options cycles security music, incoming ring and player interface/action feedback independently in five levels, including mute. Defaults preserve original gain; invalid stored values restore 100%. Save to user configuration, not campaign progress. Ring eligibility, offer timing, captions, equipment feedback, guard perception and world-space warning cues remain unchanged. These are scoped controls, not a master or complete SFX/voice mixer. Native menu input, low-resolution layout, actual gain and persistent reload require verification. MGS-19/21; REV-ALL-UI/SOUND/UX; FIX-035/042.

## Dynamic visual identity

[Doctrine 026](DOCTRINE_026_DYNAMIC_VISUAL_IDENTITY.md) defines the binding whole-campaign lookdev, state/motion grammar, title production direction, performance and motion-accessibility gates. This extends existing sector identities rather than replacing them. Source title and actual-state radar accent are the first increment; final hero art, score, lighting, camera, characters and native quality captures remain production work.

Title audio uses the existing original synthesis/import path and the shared Music / Score setting. Separate local title playback is explicitly stopped on deployment or teardown. See Doctrine 026; the original 16-second prototype is not final music.
