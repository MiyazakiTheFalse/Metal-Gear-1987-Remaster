# Doctrine 026 — Dynamic visual identity and premium presentation

**BINDING, game-wide under Doctrine 000, 024 and 025.** Read with 003/004 (rhythm and integration), 005 (space), 007 (register), 013/022/023 (encounter and character), 015 (narrative/Codec), 017 (audiovisual), 018 (accessibility), 019 (balance) and 021 (return). MGS-04/05/06/07/08/14/16/17/18/19/21/22/23/26/27/28; P02/P03/P06/P07/P09/P10/P12/P13/P14/P16/P17/P18/P20/P21/P22. Original extension and later-series craft homage, never a claim about original J2ME assets or event chronology.

> Every screen is a composition. Every transition is a performance. Every meaningful change in gameplay deserves an appropriate audiovisual response.

## 1. Creative north star

**Maximum achievable visual quality in service of coherent, dynamic Metal Gear identity.** The visual system must feel authored rather than like an Unreal default scene or generic sci-fi dashboard. Grounded 1995 military-industrial material culture, analogue intelligence technology, strong silhouettes, hard architectural forms against organic weather, cinematic depth and controlled contrast. Realistic material and light response, not photorealism at the expense of readability. Use deliberate composition, typography, performance and original music together. Stillness is an expressive state; visual movement must earn its place. Never use constant particles, HUD decoration, gratuitous bloom, chromatic aberration or arbitrary camera shake as a proxy for quality.

Three kinds of movement, in order of authority:
- **World/state:** actual machinery, weather, actor pose, evidence, local hazard or committed event; geometry, simulation and cues agree.
- **Player response:** focus, selected equipment, manual radio reception, control/camera handoff. Confirmed input changes immediate visual hierarchy; cosmetic transitions never own or delay input.
- **Atmospheric:** slow parallax, light sweep, fog, environmental vibration, filmic composition. Express tone only; no hidden information or change in perception. May be reduced independently.

Use a visible dominant focal point, readable secondary information and purposeful negative space. Design at gameplay distance first, then close-up. When art, animation, lighting, music and camera disagree, resolve through the actual beat contract rather than adding another effect.

## 2. Shared grammar

| State | Image / typography | Motion / audio | Authoritative input and interruption |
|---|---|---|---|
| Calm | charcoal, warm off-white, desaturated olive; stable frame | environmental rhythm and deliberate silence | actual local calm; no fabricated patrol cue |
| Suspicion / caution | amber accent with text/symbol | measured restrained punctuation | real security read; no false confirmation |
| Alert | local red, strong graphic weight, readable exit | sharp onset, bounded accent; distinct alarm priority | actual threat, attack or report; no full-screen red wash |
| Evasion / search | amber, negative space and recovery text | decaying pressure and relief when earned | actual search/recovery; never imply safety early |
| Acquisition | off-white type, green edge | compact original sound/typography | durable award only, not refill/denial |
| Arrival | strong local place type within existing HUD | earned quiet accent | actual region + dwell; no repeated crossing animation |
| Codec | analogue waveform, original portraits and clear speakers | reception/selection/response, silence is valid | actual offered/manual snapshot; no fabricated signal quality |
| Inventory | familiar spatial panels, readable silhouette & stock | immediate focus, non-modal slow-time | matching release confirms, interrupted selection cancels |
| Boss | distinct composition, silhouette, phase cue | character-specific performance, warning above score | actual observed engagement, credit and durable victory |
| Failure | red/black restraint, loss of contact and recovery choices | one dramatic punctuation; no forced wait | real failure state, no faux crash |
| Finale | diminishing environmental stability; earned release | authored tension then silence/results | only verified campaign ending can unlock final result |

Palette anchors (sRGB art target, not UE lighting constants): near black #0B1211, petrol #213C39, olive #566453, warm ivory #E1E1CE, phosphor #9BC6A0, alert #D45D51, caution #C5A16A. Text uses contrast and symbols independent of colour. Avoid importing later hardware into 1995. Hero titles use custom permission-cleared letterforms; secondary UI uses disciplined readable type, tabular numeric displays, consistent spacing. Do not copy official logos, art, dialogue, title footage or recordings.

## 3. Signature title — The Birth of a Legend

Working creative direction, not a claim about source history: Snake approaching an imposing Outer Heaven across a night coast. Hero image uses a diagonal coastal horizon, immense fortress silhouette, small human scale, hard searchlight structures, distant warm windows and muted atmospheric depth. The wordmark and menu have independent stable columns; image is a composition not a busy background behind type. Original motif: restrained low-register ostinato, ambiguous harmony, sparse metallic punctuation, long negative space. Relate future score to environment/mission rhythm without lifting a franchise melody.

**Timeline and control:** input live from the first visible menu frame. On load: establish identity immediately; no compulsory intro or press-start screen. 0–8s coastal establishing composition, 8–20s gentle atmosphere and fortress illumination, 20–32s return to the original composition; all layers loop continuously without jump or flash. Slow sweep and haze are illustrative, never live enemy data. The first implementation is an original procedural graphic with bounded moving haze and sweep, not a final 3D scene or high-resolution hero asset. Wide view reserves a separate right art field; narrow view retains the entire menu and removes the decorative field. Selection always changes instantly; menu layout does not drift. Options and briefing remain in the existing title flow; no mission actor, AI, save or training preview spawned for art. In title subpages the art recedes to preserve comprehension. No autoplay cinematic while navigating or viewing options. Later optional idle attract film must be explicitly skippable, no auto-deployment or real checkpoint read/write, and exit on any relevant input with no lost selection.

**Production target:** original Snake portrait/silhouette (permission-cleared art and rig), actual hero camera and small isolated art-only fortress set; physically based material families, deep fog layers, controlled searchlight motion, animated foreground grass and fabric where appropriate, custom wordmark and a commissioned/original score. Reuse the opening coastal visual language, not the live opening mission or its AI. Compose the deployment fade using existing loading/intro handoff; no wait on real input, no false loading animation. Review first frame, idle loop, focus, select, back, briefing, unavailable Continue, protected save error, Practice, New Game, Options, exit and restart. Do not hide warning text behind artwork. Record native 16:9 and 16:10 captures and 30s uninterrupted footage, keyboard/controller, reduced motion, no audio, and low-quality setting. No asset or native quality sign-off before actual captures.

## 4. Whole campaign art direction and dynamic state matrix

Use the existing area/beat/cinematic/character registers; this layer specifies direction rather than new room placements or fabricated canonical events. Each actual area gets a lookdev reference frame, material/lighting brief, camera envelope, focal point, environmental motion source, state-dependent cues, audio priority, scalability and negative-case evidence. Pair art and mechanics in the same review.

| Area family | Baseline identity | Dynamic changes and causality | Never do |
|---|---|---|---|
| Coastal insertion / exterior | dark blue-green depth, wet rock, truck silhouettes, hard perimeter lights | wind/ripples/splash tied to local movement, restrained fortress reveal, changing view through actual route | false motion cues or forced camera during stealth |
| B1 security / Bell House | cool concrete, petrol steel, utilitarian amber fixtures, stencilled signage | real lift/shutter positions, gas isolation, camera alarms, material-dependent footsteps and resonant props | decoration that imitates interactable doors; gas obscures usable exits |
| Prison / Tideworks | narrow concrete, isolated practical pools, water and industrial texture | actual wall contact, breach dust on confirmed state, machinery/pressure, Gray Fox reaction on committed rescue | show destroyed wall before save, artificial jump scare |
| Annex / armoury / utility | strong geometry, original guard silhouette, clear cover, industrial painted surfaces | actual Gunner/Kid warning/credit states, sensor cycles, power isolation, earned equipment, real camouflage context | arbitrary full-screen boss effects or damage before cue |
| Roof / courtyard / desert I | cold high horizon, sparse wind, later warm mineral ground | real wind/bridge state and safe lanes; original aircraft/vehicle cues, dry return identity | heavy haze hiding hazard; fake radar contacts |
| Building 2 / works | tall industrial volumes, work lighting and vertically legible colour families | actual machinery, Card 5/6 access, drainage, lift floors, thermal sectors, door commitment | scenery changes physical cover or detection silently |
| Late survey / flooded / detention / observation | distinct terrain/material/weather, readable waterline, quiet lab scale | existing provisional trials only: real wet/dry, breath, marker, local opponent and observation states | imply source-verified B3 story from rehearsal visuals |
| Escape / finale | emergency practicals, diminishing safety, strong route landmarks | rehearsal: real clock and saved local result; actual finale only after SF-09/10/11 | artificial panic light, fake campaign clear or source-unverified destruction |

High quality is a production requirement, not a preset name. Define material scale, trim sheets, texture density, consistent roughness/metalness, seams and meaningful wear. Use PBR, physically plausible practical lights, contact shadow and reflection where budget supports. Evaluate Nanite/Lumen/virtual shadows against current project/hardware and actual render path; do not indiscriminately enable, assume availability, or sacrifice frame pacing. Hero assets/characters need original rights-cleared high-quality meshes, rig, materials, authored animation; gameplay proxies remain clearly marked. Particle effects follow real origin/state; no depth-of-field that obscures aiming, no cinematic exposure change that hides threats. Keep gameplay visibility independent of decorative lighting unless explicitly implemented, designed and tested. Use real performance measurements: PC 1080p Balanced 60fps target (16.7ms), lower-quality 30fps target (33.3ms), secondary Deck 800p review. Provisional targets, not achieved claims. Record GPU/CPU, resolution/preset, frame timing, memory, hitch and visual parity; degrade reflections/volumetrics/LOD/decoration before geometry, critical cues or simulation. No mobile.

## 5. Motion/accessibility and compositional timing

Always prioritise accurate critical text, symbols and focus. Nonessential animation can be frozen by the shared **Presentation motion** preference at title/pause. This increment affects the title atmosphere and subtle radar accent only; camera motion, rig motion and existing environmental effects need later scoped controls and tests. No flickering, full-screen pulses, high-frequency interference or flashing red. Use slow smooth bounded motion, not per-frame random jitter; critical indicators remain readable with motion off. Visual authority changes immediately with state, while decorative elements may ease. Pause keeps the field frozen; menu navigation remains responsive. No artificial delay, save mutation, extra gameplay state or reward from art.

## 6. Delivery sequence, work packages and sign-off

1. **Source title foundation (this increment):** isolated original layered visual, responsive graphic menu, continuous time sampler, reduced presentation motion setting and shared actual-security-state accent. Tests for loop, finite time, bounds, layout, motion-off, settings and source ownership. MENU/CIN/ART/PASS_UI/PASS_ART/PASS_CIN/PASS_LIGHT. This is a graphic source prototype; native rendering not verified.
2. **Title lookdev benchmark:** original hero visual/wordmark, authored isolated camera/art set, original music theme, title-to-deployment continuity and actual render capture. No fabricated native benchmark. Source work may continue on original asset authoring; engine scene integration and quality sign-off need native host.
3. **First-act vertical visual benchmark:** coast, security, Bell House, prison, Tideworks and Gunner. Use captures in calm, suspicion, alert, evasion, acquisition, rescue, backtracking and failure at each relevant location. Establish measured quality/performance before scaling.
4. **Campaign-wide propagation:** all stage families, distinct boss identity, all ten production passes. Reopen review rows on concrete evidence; record material/geometry, animation and effects, actual state authority, narrative and accessibility, audio and frame-time evidence. Do not mark the passes complete based on source only.
5. **Metagame closure:** Codec portraits/reception, inventory responsiveness, radar state, cinematics, Game Over performance, actual final results when source verified; original audio and typography across the complete experience.

Per-change contract: stable ID; player-facing what/when/where/who/why/how; actual state owner; input and suppression; palette/shot/material; transition and motion budget; audio and accessibility; provenance; native captures and acceptance. Reviewer must ask: does this look and feel coherent with series expectations without copying? Does it improve clarity, atmosphere or emotional rhythm, and is it responsive when a player ignores, repeats, skips, retreats, mutes, reloads or changes settings? Counterexample: beautiful animated title that delays input, or alert UI that pulses independently of actual threat, fails this doctrine. Link applicable MGS IDs and stage reviews; use REV-ALL-ART/UI/CIN/PACE/LIGHT/SOUND/UX/NUANCE/LEVEL/DRESS and FIX-025/028/030/031/033/034/035/036/041/042. No packaged/native or source-fidelity promotion from the doctrine alone.

### Title score source increment

A new original 16-second low-register synth study (two phrases per 32-second visual cycle, not hard-synchronised) is generated by the existing audio pipeline and registered as /Game/Feedback/title_theme. Separate local title component uses the shared Music / Score gain, updates it while options are open, stops on mute, deployment, quit and teardown, and avoids repeated missing-asset loads. No delay or progress effect. This is original procedural music, not a finished recorded orchestral title. Native import, loop seam, mix and motif development remain open.

### Title lookdev asset increment

Original authored 1600×1600 coastal fortress illustration with human silhouette, directional industrial planes, water, weather and depth, plus a 1600×320 custom geometric wordmark. Dependency-free raster generator is the editable art source; no extracted art or font. Required Title texture module imports into /Game/Title, preserves existing artist assets and is included in cook closure. Native HUD caches both textures once and centre-crops hero without stretching; existing atmospheric sweep/haze runs over the art, reduced motion freezes the sampler. Missing assets retain the original graphic/text fallbacks. No menu logic changed. This is a high-resolution illustrated lookdev prototype, not the final photoreal 3D benchmark; native import, colour/alpha, crop, visual quality and motion capture remain open. Next: isolated 3D title scene/lookdev and first-act physical material/light benchmark.

### First-act visual benchmark: coastal source increment

The original coastal environment now has a separate PBR material profile and bounded world-space variation, dedicated gently moving water finish, authored cool fill/warm loading lighting and small fixture/shore details. See [B1_COAST.md](B1_COAST.md). Existing collision, guard perception and progression are unchanged. This is a source lookdev benchmark candidate, not the approved benchmark. Native capture and profiling must establish the actual appearance and cost before propagating its tuned values. Next source candidate: B1 yard/Bell House material and lighting identity with the same presentation grammar; do not copy coastal lighting everywhere.

B1 yard/Bell House and chemical store source lookdev increment: reused PBR shader with dry industrial material profiles, purposeful local lighting, fixture detailing and actual lift interlock / committed ventilation colour cues. See B1_BELL_HOUSE.md and B1_VENTILATION.md. All native benchmark approval remains open. Next first-act source candidate: prison and Tideworks, preserving actual wall/breach and machinery conditions.

Prison, Tideworks and Shoot Gunner security wing source lookdev candidates: distinct finish profiles, shared shader, purposeful local light treatment and committed-state exit/crew line accents. See TIDEWORKS.md. No invented story event, collision change or native approval. First-act source lookdev coverage now reaches Gunner; next actionable creative increment is isolated 3D title benchmark preparation, while native capture is needed before wholesale tuning propagation.

### Title depth follow-on
The original hero now has independent opaque distant and transparent near planes in source. A small differential UV drift with shared overscan gives depth; atmospheric cues sit between planes rather than over the operative. Keep the 32-second continuous loop, centred reduced-motion frame, flat/procedural fallback, and stationary controls. Native texture import, alpha edge quality, frame budget and final 3D character/scene remain unverified. See TITLE_AND_BRIEFING_DESIGN.md.

### Versioned production art replacement

[Production art replacement](PRODUCTION_ART_REPLACEMENT.md) is binding for every future asset swap. Original raster coastal planes now take precedence as an atomic pair over earlier prototype planes. A new original neutral concrete albedo gives selected Stone surfaces scale-consistent detail; previous profiles, collision, state and cues remain authoritative. Audit all 63 current area contracts and shared asset families with exact old/new path and native evidence; never treat a new material or imported file as final area approval. Keep fallback until native/playtest evidence, then retire only unused prototypes. No exact existing game artwork. All native and formal reviews remain pending.
