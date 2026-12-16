# Cinematic bible — Metal Gear (1987) remake

**Production specification · 16 December 2026 · PC-first**

**[Open the implementation map](CUTSCENE_IMPLEMENTATION.md)** for location, event, C++ owner, persisted result, outstanding work and a specific test for every scene. [Stage 11 route](B2_DRAINAGE.md) and [line evidence](../data/cutscene_dialogue.csv) accompany it.

The slate covers all 32 proposed sequences. Seven have some presentation in C++. The capture event saves the transfer and fades in on arrival. Its full scene is still planned. Use the machine-readable [cutscene register](../data/cutscene_register.json) for stable IDs and production state. The [dialogue register](../data/cutscene_dialogue.csv) includes every scripted line below; use those IDs in the master narrative register. Original-edition dialogue and exact causal order require source playback, especially s12–s17. Do not add invented scenes just to imitate later MGS.

## Directorial language

- The original plot and progression relationships are the foundation. Modernise composition, animation, spatial continuity and performance, not the reason events happen. Prefer player-controlled in-world moments; reserve full cinematic control for capture, human stakes and final revelation.
- Every shot must convey geography, character, or consequential information. No action cutaway during danger, no boss monologue that delays control, no cinematic used to hide unfinished traversal. For boss introductions use normal observation and the actual warning state. Ordinary camera controls remain usable for in-world and Codec beats.
- Repeated visual motifs: shoreline/exterior horizon at opening and epilogue; concrete prison and narrow sightlines; industrial thresholds and open sky; increasingly personal eye-lines in the final act. Radio is deliberately unremarkable throughout. The false order is the same interface and tone, not a fake system prompt. See [signature authority design](BIG_BOSS_AUTHORITY_DESIGN.md).
- Target durations are hypotheses, not enforced runtime limits. Use original assets/performances and audio; do not reproduce commercial cutscenes or music. No final engine capture or VO yet. Every authored line is subtitled with speaker; critical sound has caption; avoid colour-only cues, forced camera motion, flashes, clipped captions and unskippable repetition. 720p/1080p, ultrawide, gamepad and keyboard, both shoulders; no mobile target.

## Implementation contract

Full cinematic: trigger only on validated source event and safe position; commit irreversible progression before presentation or at the explicit transaction described by the scene. Skip, natural completion, interruption, actor destruction and reload converge on the same persistent result and camera/input restoration. Never grant rewards for viewing, never force a player to hear a clue. Record facts and earned contacts independently; never play late scene in invalid/early save. Fail safely: if prerequisite or camera fails, retain control and factual state. Keep camera collision, animation/foot placement, control rotation, inventory ownership and actual physical geometry consistent. For transition scenes validate arrival, save, then present; do not add unearned travel. For Codec, use established channels; no compulsory calls. For in-world beats preserve player control; no warning, encounter phase or timer advances because a shot was viewed. Stage scripts below are candidate chronology; only verified source events can bind production order. 

## Scene register

| ID | Stage | Scene | Mode | Status | Target seconds |
|---|---|---|---|---|---:|
| cin.01.insertion | s01 | Operation Intrude N313 | full | source_prototype | 12 |
| cin.02.prisoner | s02 | A missing operative | in_world | source_prototype | 6 |
| cin.03.capture | s03 | The door closes | full | planned | 13 |
| cin.04.fox | s04 | Gray Fox | in_world | source_prototype | 8 |
| cin.05.quay | s05 | A way out | in_world | planned | 6 |
| cin.opt.047 | optional | Transfer 047 — departure and return | full | source_prototype | 10 |
| cin.06.shoot | s06 | Shoot Gunner — recognition | in_world | source_prototype | 5 |
| cin.06.armoury | s06 | The recovered equipment | in_world | planned | 5 |
| cin.07.uniform | s07 | The uniform | in_world | planned | 5 |
| cin.08.kid | s08 | Machinegun Kid — a change of pace | in_world | source_prototype | 5 |
| cin.09.roof | s09 | The horizon | in_world | planned | 6 |
| cin.09.hind | s09 | Hind D — an interruption | in_world | planned | 5 |
| cin.09.descent | s09 | Parachute departure | transition | source_prototype | 8 |
| cin.10.tank | s10 | An unequal confrontation | in_world | planned | 6 |
| cin.10.entry | s10 | Personnel inspection | in_world | source_prototype | 1.2 |
| cin.11.dozer | s11 | Bulldozer — industrial pressure | in_world | source_prototype | 5 |
| cin.12.impostor | s12 | The wrong man | full | planned | 11 |
| cin.12.fire | s12 | Fire Trooper | in_world | planned | 3 |
| cin.12.madnar | s12 | Madnar's condition | full | planned | 15 |
| cin.12.brad | s12 | The BRADs | in_world | planned | 5 |
| cin.12.resistance | s12 | A voice from inside | codec | planned | 8 |
| cin.13.ellen | s13 | Ellen | full | planned | 12 |
| cin.13.madnar_return | s13 | The promise | full | planned | 14 |
| cin.14.false_order | s14 | A discrepancy | codec | planned | 4 |
| cin.15.duck | s15 | Coward Duck — the people in the room | in_world | planned | 6 |
| cin.15.escape_intel | s15 | The way out | in_world | planned | 6 |
| cin.16.tx55 | s16 | TX-55 revealed | full | planned | 11 |
| cin.16.prisoner_reveal | s16 | The final prisoner | full | planned | 12 |
| cin.17.final_order | s17 | The order that must not be obeyed | codec | planned | 4 |
| cin.17.confront | s17 | Big Boss | full | planned | 15 |
| cin.17.escape | s17 | The escape begins | transition | planned | 3 |
| cin.17.epilogue | s17 | Beyond the fortress | full | planned | 14 |

## Script and shot breakdown

<a id="cin-01-insertion"></a>

### cin.01.insertion — Operation Intrude N313

**Stage / mode / status:** s01 · full · source_prototype. **Trigger:** New campaign; briefing not yet complete. **Purpose:** Orient the player; absence of Gray Fox creates the mission's central question.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Wide shoreline, silhouette of fortress | Let the player locate the road, lights and water; title fades | Wind, distant engine, interrupted radio |
| 2 | 4 | Medium low shot of Snake near shore | Snake listens; no exposition montage | Ordinary HQ radio |
| 3 | 4 | Same axis towards the first usable route | Snake looks towards the perimeter, then player camera resumes | Quiet acknowledgement; ambience continues |

**Script**

- `cin.01.insertion.l01` **Title:** 1995 / OUTER HEAVEN
- `cin.01.insertion.l02` **Gray Fox:** Command... I've found something. [Signal lost]
- `cin.01.insertion.l03` **Big Boss:** Snake, this is Operation Intrude N313. Find Gray Fox.
- `cin.01.insertion.l04` **Snake:** Understood. I'll find a way inside.

**Handoff / skip / persistence:** E/X, timeout and missing camera converge on FinishOpeningIntro. A failed write gives control back with a warning. Brief remains in memory until a later successful checkpoint. An earlier save may replay the opening.

**Production needs:** Snake infiltration rig, shore, distant fortress, camera anchors, radio/subtitles. **Basis:** MGOpeningCampaign.cpp::GetOpeningIntroText; existing 12-second prototype; proposed shot refinements.

<a id="cin-02-prisoner"></a>

### cin.02.prisoner — A missing operative

**Stage / mode / status:** s02 · in_world · source_prototype. **Trigger:** Interact with the fixed security-wing informant after Gate 1 while Opening::Intel is unset. **Purpose:** Make rescue an intelligence relationship, not just a reward.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Normal gameplay camera; prisoner remains visible | Prisoner checks corridor before speaking | Local room tone |
| 2 | 3 | No cut away from door | Snake acknowledges and returns attention to exit | No music accent |

**Script**

- `cin.02.prisoner.l01` **Prisoner:** They moved a FOXHOUND operative to the secret cells.

**Handoff / skip / persistence:** Commit Intel before the six-second caption and target removal. A failed write keeps the informant available. The opening log recalls the information. This encounter is separate from rank rescues.

**Production needs:** Prisoner reaction and speech pose. **Basis:** MGOpeningCampaign.cpp prisoner caption; camera/blocking draft.

<a id="cin-03-capture"></a>

### cin.03.capture — The door closes

**Stage / mode / status:** s03 · full · planned. **Trigger:** Use the transfer point after the opening prerequisites, clear of alert, and save the confiscation snapshot before travel. **Purpose:** Shift the player's relationship with their equipment; never imply a preventable death or invented choice.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Over Snake's shoulder toward the ordinary threshold | A barrier closes beyond Snake; he turns | Door mechanism, footsteps |
| 2 | 4 | Tight side angle, face and empty hand | Snake evaluates the situation; no heroic escape promise | Muffled guard order |
| 3 | 3 | Cut on the sound of a lock to darkness | Inventory transition already committed; no theft animation claiming an item he did not own | Latch; room tone changes |
| 4 | 3 | Low static frame of prison cell, then return control | Snake looks at the cell rather than directly into camera | Vent hum |

**Script**

- `cin.03.capture.l01` **Guard:** Don't move.
- `cin.03.capture.l02` **Snake:** ...

**Handoff / skip / persistence:** Existing capture saves before level transition; planned scene only after success. Skip/reload produces identical confiscation and prison anchor. No gameplay penalty for skip.

**Production needs:** Capture staging, guard rig, cell, inventory-independent blocking. **Basis:** MGOpeningCampaign.cpp capture transition; full capture scene draft; original trigger playback pending.

<a id="cin-04-fox"></a>

### cin.04.fox — Gray Fox

**Stage / mode / status:** s04 · in_world · source_prototype. **Trigger:** Rescue transaction succeeds in adjacent cell. **Purpose:** Let the person become more important than the mission marker.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Player camera with unobstructed view of Fox | Fox speaks from the cell, visibly exhausted; Snake can turn toward exit | Sparse hum |
| 2 | 4 | Stay in world | Fox gives essential intelligence; Snake's movement remains available | Dry voice; no sting |

**Script**

- `cin.04.fox.l01` **Gray Fox:** Metal Gear is real. Find the scientist behind it.
- `cin.04.fox.l02` **Snake:** Can you move?
- `cin.04.fox.l03` **Gray Fox:** Don't lose the chance to stop it.

**Handoff / skip / persistence:** Existing first Fox line implemented; subsequent lines draft; log retains scientist clue independent of viewing. Do not invent Fox's departure or medical outcome.

**Production needs:** Fox rig, seated pose, restrained speech, accessible captions. **Basis:** MGGrayFoxMission.cpp existing rescue caption; extra dialogue provisional.

<a id="cin-05-quay"></a>

### cin.05.quay — A way out

**Stage / mode / status:** s05 · in_world · planned. **Trigger:** First successful freight lift interaction after reaching the quay and completing the exit breach. **Purpose:** Show industrial machinery as a functional place, reward player autonomy.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Gameplay camera along passage | The lift responds to the player's completed action | Pump bed and lift relay |
| 2 | 3 | Continuous view; no forced pan | A new view opens onto the annex | Air changes, no triumph sting |

**Script**

- `cin.05.quay.l01` **Snake:** Still inside the fortress.

**Handoff / skip / persistence:** Physical lift interaction remains actual transition; no scene trigger substitutes for its transaction.

**Production needs:** Lift motion, machinery, ambient crossfade. **Basis:** Tideworks and existing escape routes; optional remake connective moment.

<a id="cin-opt-047"></a>

### cin.opt.047 — Transfer 047 — departure and return

**Stage / mode / status:** optional · full · source_prototype. **Trigger:** A second lift interaction opts into Transfer 047. The camera insert begins on first entry into the freight yard. **Purpose:** Preserve this independent route and its cast without making it mandatory.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Move in from the yard towards the cab | Show Len at work and let the cab settle | Brake, then radio at one second |
| 2 | 2.5 | Close view of the manifest | The name becomes legible | Paper at four seconds |
| 3 | 3.5 | Return to the cab | Len looks up, then return the camera to the pawn | Radio at 6.5 seconds |

**Script**

- `cin.opt.047.l01` **Caption:** [Lift brake engages]
- `cin.opt.047.l02` **Len:** They told you this was a rescue operation?
- `cin.opt.047.l03` **Vale:** That's my name.
- `cin.opt.047.l04` **Len:** Then why did they send it to me yesterday?

**Handoff / skip / persistence:** The insert runs up to ten seconds. Space, gamepad A, movement after neutral or a lost subject returns to the pawn. Only FileOutcome can save the independent outcome. Further dialogue remains in FreightMode.

**Production needs:** Existing freight camera, Vale/Len cast and optional mode assets. **Basis:** FreightMode.cpp BeginManifest and FrameManifest, FreightManifest.h ManifestShot. Optional mode with its own camera. The campaign can continue without this transfer.

<a id="cin-06-shoot"></a>

### cin.06.shoot — Shoot Gunner — recognition

**Stage / mode / status:** s06 · in_world · source_prototype. **Trigger:** First observed engagement in Shoot Gunner's arena. **Purpose:** Establish an opponent through readable silhouette rather than uninterruptible spectacle.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Player-controlled doorway view | Opponent becomes visible in the room; movement and cover affordances clear | Distinct existing warning cue |
| 2 | 2 | No camera cut | He notices Snake only through actual encounter state | Mechanical/room sound |

**Script**

- `cin.06.shoot.l01` **Shoot Gunner:** You made it out of the cells.

**Handoff / skip / persistence:** Line only on observed engagement; encounter timing owns control. No reaction shot during attack.

**Production needs:** Boss performance contract, native face/pose, safe camera bounds. **Basis:** Comparative original boss; dialogue invented; source and timing pending.

<a id="cin-06-armoury"></a>

### cin.06.armoury — The recovered equipment

**Stage / mode / status:** s06 · in_world · planned. **Trigger:** Existing recovery transaction succeeds. **Purpose:** Make regained agency tangible without generic inventory montage.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Close normal camera on accessible recovered kit | Snake checks what is actually present; no item-specific animation for absent stock | Cloth, metal and ordinary inventory cue |
| 2 | 2 | Same view | The player may immediately leave or inspect equipment | Room tone |

**Script**

- `cin.06.armoury.l01` **Snake:** That's better.

**Handoff / skip / persistence:** Never reveal transmitter by cinematic unless its source discovery event is verified; existing inventory and clue logic authoritative.

**Production needs:** Equipment handling, generic pouch animation. **Basis:** Recovery and unwanted transmitter mechanics; order unresolved.

<a id="cin-07-uniform"></a>

### cin.07.uniform — The uniform

**Stage / mode / status:** s07 · in_world · planned. **Trigger:** First successful private uniform change; not pickup. **Purpose:** Establish believable social stealth without explaining a future puzzle.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Normal camera; protected space | Snake adjusts collar and holsters only if actual equipped state permits | Fabric and fastening |
| 2 | 2 | Gameplay stays available after change completes | Silhouette is the information | No musical flourish |

**Script**

- `cin.07.uniform.l01` **Snake:** It'll have to do.

**Handoff / skip / persistence:** Use existing wardrobe duration; no extra freeze or forced equipment selection; optional one-time observation.

**Production needs:** Outfit rig, wardrobe animation. **Basis:** Original uniform mechanic with MGS3-inspired context; remake line.

<a id="cin-08-kid"></a>

### cin.08.kid — Machinegun Kid — a change of pace

**Stage / mode / status:** s08 · in_world · source_prototype. **Trigger:** First observed engagement in Machinegun Kid's arena. **Purpose:** Contrast personality and tempo with Shoot Gunner; preserve fair warning.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Normal approach camera | Kid is first visible around barracks cover | Existing telegraph cue |
| 2 | 2 | Hold player-controlled view | He makes eye contact only if actually observed; attack obeys gameplay warning | Short line, then combat audio |

**Script**

- `cin.08.kid.l01` **Machinegun Kid:** You picked the wrong room.

**Handoff / skip / persistence:** No attack or invulnerability granted by scene; skip simply omits optional line.

**Production needs:** Boss rig, gesture, barracks staging. **Basis:** Original boss; new line and performance draft.

<a id="cin-09-roof"></a>

### cin.09.roof — The horizon

**Stage / mode / status:** s09 · in_world · planned. **Trigger:** First entry into safe roof observation area after barracks. **Purpose:** Contrast claustrophobic interior with exposure; communicate wind and alternative routes.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Player-controlled wide sightline | Sky, service catwalk and exposed crossing visible together | Wind replaces interior hum |
| 2 | 2 | No forced camera | Snake looks out only if idle; player can move immediately | Ambient continuation |

**Script**

No new spoken dialogue. Let action and sound carry the moment.

**Handoff / skip / persistence:** No cinematic lock, no granted item; roof traversal teaches through its geometry.

**Production needs:** Weather, roof materials, view composition. **Basis:** Remake environmental transition; preserve existing roof route.

<a id="cin-09-hind"></a>

### cin.09.hind — Hind D — an interruption

**Stage / mode / status:** s09 · in_world · planned. **Trigger:** First local aircraft warning when player reaches lookout. **Purpose:** Make scale felt without stealing sight of danger.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Normal gameplay camera, aircraft visible from safe threshold | Rotor silhouette crosses sky; local warning starts only through encounter rules | Rotor motif and warning |
| 2 | 2 | No cut | Vehicle changes approach; leave camera free | Wind and cue |

**Script**

No new spoken dialogue. Let action and sound carry the moment.

**Handoff / skip / persistence:** No forced victory or film-only damage; keep detector, departure and Card 4 separate.

**Production needs:** Aircraft mesh, rotor, spatial audio, actual attack cue. **Basis:** Hind candidate 7/10; source placement/requirement unverified.

<a id="cin-09-descent"></a>

### cin.09.descent — Parachute departure

**Stage / mode / status:** s09 · transition · source_prototype. **Trigger:** Explicit valid departure; destination support and checkpoint transaction succeed. **Purpose:** Make geographic transition meaningful instead of a teleport disguised as spectacle.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 2 | Normal view from departure point | Snake commits to the descent; retain ordinary cancel before transaction | Wind, harness |
| 2 | 4 | Wide authored camera with coherent roof-to-courtyard geography | Chute opens, fortress recedes above | Wind shifts; no compulsory action |
| 3 | 2 | Low landing view dissolves to player camera | Feet reach supported courtyard; return affordance visible | Landing cloth and local ambience |

**Script**

No new spoken dialogue. Let action and sound carry the moment.

**Handoff / skip / persistence:** Current implementation is short fade/sector transfer only. Planned animation/vertical geometry must agree with verified source and valid destination; skip same anchor, no extra loss.

**Production needs:** Parachute rig, roof-to-ground geography, landing animation. **Basis:** MGRoofJourney.cpp transfer; J2ME 7/14 to 1/13 candidate, conditions provisional.

<a id="cin-10-tank"></a>

### cin.10.tank — An unequal confrontation

**Stage / mode / status:** s10 · in_world · planned. **Trigger:** First view of vehicle post from safe threshold. **Purpose:** Let machinery dominate the composition; the player observes before committing.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Low ordinary player view framed by yard entrance | Vehicle occupies distant sightline; path and refuge readable | Existing motion cue |
| 2 | 3 | No cut to vehicle interior | Player may retreat, observe or act; vehicle course remains authoritative | Engines and track rhythm |

**Script**

No new spoken dialogue. Let action and sound carry the moment.

**Handoff / skip / persistence:** No cinematic hit, no camera takeover, no invented combat solution in dialogue.

**Production needs:** Tank mesh, track animation, terrain and yard sound. **Basis:** MGTankArena.cpp course prototype; original encounter relation comparative.

<a id="cin-10-entry"></a>

### cin.10.entry — Personnel inspection

**Stage / mode / status:** s10 · in_world · source_prototype. **Trigger:** Manual checkpoint interaction; actual eligibility and inspection transaction. **Purpose:** Make the moment of walking towards an apparent enemy the reward for believable behaviour.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 1.2 | Unchanged player camera | Officer observes from duty booth; completed check opens shutter only after save | Existing check and confirmation cues |

**Script**

- `cin.10.entry.l01` **Checkpoint Officer:** Hold there a moment.
- `cin.10.entry.l02` **Checkpoint Officer:** All right. Through you go.

**Handoff / skip / persistence:** Current officer is noncombat proxy; denial/interruption have separate registered variants. Normal movement cancels check; no skip required.

**Production needs:** Booth attendant performance, shutter motion, existing caption. **Basis:** MGB2Entry.cpp and data/b2_officer_dialogue.csv.

<a id="cin-11-dozer"></a>

### cin.11.dozer — Bulldozer — industrial pressure

**Stage / mode / status:** s11 · in_world · source_prototype. **Trigger:** First unobstructed view towards the unparked machine from the safe 1F lane entrance while clear of alert. **Purpose:** Make the machine a coherent part of B2's infrastructure.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Player camera from safe entrance | Moving silhouette and safe refuge read before danger | Motor rhythm and environmental warning |
| 2 | 2 | No cinematic cut | The player keeps control while the machine follows its own cycle | Industrial ambience |

**Script**

- `cin.11.dozer.l01` **Caption:** [Bulldozer lane. Three numbered passing bays.]

**Handoff / skip / persistence:** The sightline cue is optional and once per loaded world. The player can walk away immediately. The scale desk owns the saved hold and the separate roof locker owns Card 5.

**Production needs:** Instanced vehicle and blade proxy, three marked bays, four generated sound cues and text equivalents. Native presentation pending. **Basis:** MGB2Drainage.cpp TickDrainage and B2_DRAINAGE.md. Static room links support the junction. The machine and access predicates remain provisional.

<a id="cin-12-impostor"></a>

### cin.12.impostor — The wrong man

**Stage / mode / status:** s12 · full · planned. **Trigger:** Source-mapped impostor event, actual trap and prior evidence eligible. **Purpose:** Deliver fair suspicion, not a scripted failure of player intelligence.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Medium view across safe threshold | The apparent contact avoids eye contact; environmental contradiction visible | Room tone, restrained speech |
| 2 | 4 | Reverse angle on Snake; door remains consistent | Snake questions claim without exposing final betrayal | No villain sting |
| 3 | 3 | Cut only after actual trap event is committed | Return control before first danger frame | Mechanism sound |

**Script**

- `cin.12.impostor.l01` **Impostor:** You're the one they sent?
- `cin.12.impostor.l02` **Snake:** Who told you I was coming?
- `cin.12.impostor.l03` **Impostor:** We don't have much time.

**Handoff / skip / persistence:** Exact deception and consequences require source playback. Do not trigger on conversation alone; skip preserves same legitimate state and fair warning.

**Production needs:** Impostor and Snake performances, safe staging. **Basis:** Comparative original false lead; dialogue and order provisional.

<a id="cin-12-fire"></a>

### cin.12.fire — Fire Trooper

**Stage / mode / status:** s12 · in_world · planned. **Trigger:** Actual safe encounter introduction. **Purpose:** Show distinct opponent silhouette and environment before danger.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Normal player view | Fire Trooper appears from cover; hazard readability preserved | Existing encounter warning or newly authored cue |

**Script**

- `cin.12.fire.l01` **Fire Trooper:** End of the line.

**Handoff / skip / persistence:** Only observed encounter cue; no frozen player during danger.

**Production needs:** Boss rig, distinct motion and original audio. **Basis:** Original boss; remake line, order subject to audit.

<a id="cin-12-madnar"></a>

### cin.12.madnar — Madnar's condition

**Stage / mode / status:** s12 · full · planned. **Trigger:** Reach verified Madnar interaction; no Ellen rescue yet. **Purpose:** Replace an inventory errand with human stakes while retaining original causal dependency.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 5 | Medium two-shot, barrier or room geometry in frame | Madnar keeps distance; Snake asks about Metal Gear | Low room ambience |
| 2 | 6 | Closer on Madnar, eye line towards exit | He explains his daughter is held elsewhere | No sentimental music swell |
| 3 | 4 | Return to Snake and visible route | Snake accepts condition through normal progression | Quiet acknowledgement |

**Script**

- `cin.12.madnar.l01` **Snake:** Dr. Madnar. I need to know how to stop Metal Gear.
- `cin.12.madnar.l02` **Madnar:** My daughter. They're holding Ellen.
- `cin.12.madnar.l03` **Snake:** Where?
- `cin.12.madnar.l04` **Madnar:** Get her out. Then I'll tell you what you need to know.

**Handoff / skip / persistence:** Save repeatable rescue request before handing back control; no requirement to listen. Exact canonical information and location follow source.

**Production needs:** Madnar/Snake rig, laboratory/cell staging. **Basis:** Comparative Madnar/Ellen dependency; original remake wording.

<a id="cin-12-brad"></a>

### cin.12.brad — The BRADs

**Stage / mode / status:** s12 · in_world · planned. **Trigger:** First safe actual encounter reveal. **Purpose:** Establish difference between human guards and engineered opponents.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Normal camera from safe doorway | Mechanical figures show in environment before contact | Distinct mechanical start-up |
| 2 | 2 | No cut | Player can read motion, retreat or prepare | Mechanical rhythm |

**Script**

No new spoken dialogue. Let action and sound carry the moment.

**Handoff / skip / persistence:** Do not add an invented mandatory cinematic or equipment requirement.

**Production needs:** BRAD rigs, silhouette and state-driven audio. **Basis:** Comparative boss identity; actual source room and gate pending.

<a id="cin-12-resistance"></a>

### cin.12.resistance — A voice from inside

**Stage / mode / status:** s12 · codec · planned. **Trigger:** Verified prisoner/intelligence event unlocks appropriate contact. **Purpose:** Expand the human network without turning it into a tutorial service.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Existing Codec view, no forced gameplay interruption | Contact acknowledges introduction only once | Ordinary radio tone |
| 2 | 4 | Same view | New frequency retained in factual contact list | Signal resolves |

**Script**

- `cin.12.resistance.l01` **Diane:** Call me if you need to know who you're up against.
- `cin.12.resistance.l02` **Jennifer:** I can help with supplies, if you can reach the right people.

**Handoff / skip / persistence:** Separate actual introductions at verified triggers; never imply they join simultaneously. Skip still records earned contact. These are optional first-call lines, not a mandatory camera scene.

**Production needs:** Codec portrait, original voice, contact-list UI. **Basis:** Doctrine 015; frequencies/prisoner dependencies unverified.

<a id="cin-13-ellen"></a>

### cin.13.ellen — Ellen

**Stage / mode / status:** s13 · full · planned. **Trigger:** Actual rescue interaction succeeds. **Purpose:** Make Ellen a person whose survival matters, not a card-shaped plot token.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Medium player-side two-shot at safe rescue point | Snake introduces himself without looming over Ellen | Quiet room tone |
| 2 | 5 | Close on Ellen, not on the lock | Ellen asks about her father; Snake answers what he knows | No melodramatic sting |
| 3 | 3 | Return to ordinary view of exit | Rescue state and route remain readable | Local ambience |

**Script**

- `cin.13.ellen.l01` **Snake:** Ellen? I'm here to get you out.
- `cin.13.ellen.l02` **Ellen:** My father. Is he alive?
- `cin.13.ellen.l03` **Snake:** I found him. We have to move.

**Handoff / skip / persistence:** Only validated rescue sets flag; skip same state; no unsupported escort sequence or outcome. Do not make optional scene a hostage timer.

**Production needs:** Ellen and Snake rig, accessible rescue blocking. **Basis:** Comparative Ellen rescue dependency; exact original route and dialogue pending.

<a id="cin-13-madnar_return"></a>

### cin.13.madnar_return — The promise

**Stage / mode / status:** s13 · full · planned. **Trigger:** Return to actual Madnar interaction after validated Ellen rescue. **Purpose:** Reward action with earned knowledge, not arbitrary compliance.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Repeat earlier two-shot with reduced distance | Madnar sees evidence of rescue or hears verified report | Same room tone |
| 2 | 7 | Hold on Madnar and relevant factual schematic if source supports | He supplies source-verified sabotage intelligence; no invented sequence | Voice clearly prioritised |
| 3 | 3 | Return to normal camera | Snake retains repeatable intelligence | No flourish |

**Script**

- `cin.13.madnar_return.l01` **Snake:** Ellen is safe.
- `cin.13.madnar_return.l02` **Madnar:** Then I'll keep my word.
- `cin.13.madnar_return.l03` **Madnar:** Listen carefully. I'll tell you how to stop it.

**Handoff / skip / persistence:** Insert actual verified sabotage instructions into factual log and repeatable Codec before completion; no guessed sequence. Until verified, scene remains blocked.

**Production needs:** Madnar, Snake, source-verified briefing prop. **Basis:** Comparative rescue-to-cooperation sequence; technical clue blocked pending source.

<a id="cin-14-false_order"></a>

### cin.14.false_order — A discrepancy

**Stage / mode / status:** s14 · codec · planned. **Trigger:** Verified original contradictory-order event, actual evidence and reversible route available. **Purpose:** Earn the player's doubt without announcing a twist.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Same radio panel and ordinary font; player may ignore | Big Boss issues a calm direction conflicting with observable evidence | Ordinary radio cue, no sinister music |

**Script**

- `cin.14.false_order.l01` **Big Boss:** Snake. Hold your position. Wait for my orders.

**Handoff / skip / persistence:** Candidate line only; exact original order and consequence source-gated. Physical facts remain truthful, no forced delay or new gate.

**Production needs:** Existing HQ strip, Codec transcript, normal cues. **Basis:** BIG_BOSS_AUTHORITY_DESIGN.md, candidate s14 only.

<a id="cin-15-duck"></a>

### cin.15.duck — Coward Duck — the people in the room

**Stage / mode / status:** s15 · in_world · planned. **Trigger:** Source-mapped hostage encounter safe observation trigger. **Purpose:** Direct attention to prisoners before the opponent, make restraint meaningful.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 3 | Normal view includes hostage positions | Opponent and prisoners readable together before attack | Room tone and warning |
| 2 | 3 | No cut | Player decides how to act; no camera obscures hostages | Short opponent line if safe |

**Script**

- `cin.15.duck.l01` **Coward Duck:** Careful, Snake. You're not alone in here.

**Handoff / skip / persistence:** No scripted hostage damage, no automatic rescue; actual survival/rescue state owns Card 8 and intelligence. Exact original trigger pending.

**Production needs:** Hostages, boss performance, clear silhouettes. **Basis:** Comparative original hostage encounter; new line provisional.

<a id="cin-15-escape_intel"></a>

### cin.15.escape_intel — The way out

**Stage / mode / status:** s15 · in_world · planned. **Trigger:** Verified prisoner rescue with escape clue. **Purpose:** Plant usable, repeatable escape knowledge without spoiling the end.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Normal camera; prisoner points only towards actual relevant route | Prisoner speaks after rescue transaction | Dry close voice |
| 2 | 2 | No cut | The factual log updates | Normal ambience |

**Script**

- `cin.15.escape_intel.l01` **Prisoner:** There's another way out. Remember what I tell you.

**Handoff / skip / persistence:** Actual source-mapped escape directions must replace placeholder; no invented route; save clue independently of hearing.

**Production needs:** Prisoner rig, persistent log. **Basis:** Comparative escape intelligence; exact speaker/route pending.

<a id="cin-16-tx55"></a>

### cin.16.tx55 — TX-55 revealed

**Stage / mode / status:** s16 · full · planned. **Trigger:** Reach verified observation point before sabotage; real route and safe camera. **Purpose:** Give scale and purpose to the machine without overstating spectacle.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Wide establishing frame from actual entrance | Reveal feet first, then full machine through normal spatial relationship | Low mechanical bed |
| 2 | 4 | Medium Snake profile, machine remains in background | Snake understands the objective; no glamour shot of weapons | Sparse machinery |
| 3 | 3 | Return to ordinary camera with controls and hazards visible | Player chooses when to act | No triumphant music |

**Script**

- `cin.16.tx55.l01` **Snake:** So this is Metal Gear.

**Handoff / skip / persistence:** No automatic sabotage. Only source-mapped real actions and verified sequence advance; skip returns same safe state.

**Production needs:** TX-55 rig, lab scale, collision-safe anchors. **Basis:** Comparative TX-55 reveal; exact order with final prisoner unverified.

<a id="cin-16-prisoner_reveal"></a>

### cin.16.prisoner_reveal — The final prisoner

**Stage / mode / status:** s16 · full · planned. **Trigger:** Source-confirmed identity revelation and actual prerequisite event. **Purpose:** Let a human voice, not an interface gimmick, establish the betrayal.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Medium two-shot at source-appropriate rescue location | Prisoner checks Snake's reaction; no dramatic lighting change | Quiet room tone |
| 2 | 5 | Close enough to read Snake's face | Fact delivered with restraint | No musical sting |
| 3 | 3 | Return to player view and truthful log | Snake can continue, pause or retreat where allowed | Ambient continuity |

**Script**

- `cin.16.prisoner_reveal.l01` **Prisoner:** Snake. There's something you need to know about the man who sent you.
- `cin.16.prisoner_reveal.l02` **Snake:** Tell me.

**Handoff / skip / persistence:** Exact identity line, timing and source event must be verified before replacing placeholder; do not reveal via optional calls earlier. Can be moved relative to TX-55 and final order.

**Production needs:** Prisoner, Snake facial performance, factual log. **Basis:** Doctrine 015 / signature authority design; blocked pending source playback.

<a id="cin-17-final_order"></a>

### cin.17.final_order — The order that must not be obeyed

**Stage / mode / status:** s17 · codec · planned. **Trigger:** Actual source-mapped final directive and available legitimate continuation. **Purpose:** Make the familiar command channel itself the dramatic device.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 4 | Same HQ strip and ordinary optional Codec; no forced camera | Big Boss gives order in familiar cadence; route remains available | Same radio cue, no musical warning |
| 2 | 0 | Player-controlled world | Refusal is ordinary physical continuation, not a scripted choice | Ambient sound continues |

**Script**

- `cin.17.final_order.l01` **Big Boss:** Snake. That's enough. End the operation.

**Handoff / skip / persistence:** Example line only. No fake quit dialog, no intercepted real controls, no forced dwell or requirement to listen. Persist source event; silence only after verified refusal/reveal. May precede s16 if source demands.

**Production needs:** Existing interface, repeatable transcript, actual route. **Basis:** BIG_BOSS_AUTHORITY_DESIGN.md; original final order comparative; trigger/order pending.

<a id="cin-17-confront"></a>

### cin.17.confront — Big Boss

**Stage / mode / status:** s17 · full · planned. **Trigger:** Verified confrontation prerequisite; safe starting position. **Purpose:** The familiar voice finally has a body in the room; keep the emotional stakes personal.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 5 | Wide two-shot showing actual playable confrontation space | Snake and Big Boss occupy opposite sides of same room | Quiet room tone |
| 2 | 6 | Restrained reverse angles; no gratuitous movement | Big Boss speaks with same calm cadence as HQ | Voice foreground |
| 3 | 4 | Hold on Snake; camera returns before danger | Snake chooses to continue | Combat ambience enters only after actual combat state |

**Script**

- `cin.17.confront.l01` **Big Boss:** You followed my orders a long way, Snake.
- `cin.17.confront.l02` **Snake:** Not this one.

**Handoff / skip / persistence:** Exact original confrontation dialogue and causal order source-gated. Skip and natural completion agree on boss start; no damage while locked.

**Production needs:** Big Boss and Snake rigs, facial animation, collision-safe arena. **Basis:** Comparative original finale; remake wording; source mapping pending.

<a id="cin-17-escape"></a>

### cin.17.escape — The escape begins

**Stage / mode / status:** s17 · transition · planned. **Trigger:** Verified irreversible countdown transaction after correct preceding state. **Purpose:** Let the real emergency be distinct from the earlier false order.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 2 | Ordinary gameplay view of changed route lighting | Alarm starts only after saved countdown state | Distinct real alarm |
| 2 | 1 | No forced cutaway | Timer and route cues readable; control available | Alarm and original score layer |

**Script**

No new spoken dialogue. Let action and sound carry the moment.

**Handoff / skip / persistence:** Timer starts on actual playable handoff, not movie duration; skip/reload cannot shorten or reset countdown exploitably. Checkpoint before irreversible timer.

**Production needs:** Emergency lighting, timer HUD, original audio. **Basis:** Source escape sequence pending; BIG_BOSS_AUTHORITY_DESIGN.md.

<a id="cin-17-epilogue"></a>

### cin.17.epilogue — Beyond the fortress

**Stage / mode / status:** s17 · full · planned. **Trigger:** Actual escape success committed. **Purpose:** Return to quiet; acknowledge the player's actions without explaining the twist.

| Beat | Seconds | Camera | Blocking / action | Sound |
|---|---:|---|---|---|
| 1 | 5 | Wide exterior echo of insertion framing | Snake reaches safety; fortress distant | Wind, alarm recedes |
| 2 | 5 | Medium profile, no victory pose | Snake listens or looks back only if source epilogue permits | Silence, optional original score |
| 3 | 4 | Fade to ordinary credits/end state | No fabricated additional outcome | Quiet closing motif |

**Script**

No new spoken dialogue. Let action and sound carry the moment.

**Handoff / skip / persistence:** Exact original ending communications, survival and aftermath must be source verified; no invented sequel teaser. Skip grants identical completion; credit roll separate.

**Production needs:** Exterior, Snake, original score, credits. **Basis:** Comparative original escape/epilogue; exact ending pending.

## Intentionally not separate cutscenes

Routine item collection, card use, guard discovery, rescues without unique plot information, ordinary door/lift operations, detector feedback, surveillance, ammunition replenishment, repeated wardrobe changes, boss credit/victory feedback, and repeat Codec calls stay in gameplay. If a later audit identifies a source-essential scene missing here, add it to the register before implementation. Do not manufacture a cinematic for each room or boss. The scene list covers all seventeen campaign stages and the optional Transfer 047; it is exhaustive for the **current proposed slate**, not a verified catalogue of every original event.

## Production checklist and sign-off

1. Source/event mapping and dialogue continuity reviewed; all placeholders resolved, especially Madnar's sabotage intelligence, final prisoner, original final order, escape route and ending.
2. Beat and camera blocked in actual map; no hidden progression, camera clipping or invented prerequisite; art/animation/audio references permission-cleared and native content packages recorded.
3. Script line IDs and subtitles match actual event, voice direction, variant and timing; all source-required information in repeatable factual log.
4. Run scene through natural end, skip at each beat, repeated trigger, pause, death/reload, save failure, missing camera/actor, nonstandard inventory, keyboard/gamepad. Verify input, camera, UI, actual objective, checkpoint and timer agree. Test no-radio run and accessibility settings.
5. Capture engine footage, gather formative player observations; judge pacing, geographical comprehension, agency, credibility and emotional effect. Remove or shorten scenes that add no value. No source-prototype status may be promoted without native capture and review.
