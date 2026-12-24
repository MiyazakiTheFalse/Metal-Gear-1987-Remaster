# Shadow War — multiplayer design
Status: proposed design, approved for documentation; no implementation or playtest claim. Companion: [Legacy Protocol](LEGACY_PROTOCOL.md).

## Intent and doctrine
GoldenEye-style reuse of campaign systems, with Splinter Cell Chaos Theory Spies vs Mercenaries as the asymmetric reference, MGS Online and MGSV as systemic references. Depth through interaction rather than complexity through accumulation. Outthink friends rather than outshoot them. Apply Doctrines 000, 004, 005, 007 and 008; preserve campaign fidelity and progression. Multiplayer is a non-canonical simulation, not a rewrite of 1995.

## Flagship
3v3 FOXHOUND infiltrators (third person, mobility, concealment, espionage tools) versus Outer Heaven defenders (first person, firepower, surveillance and containment). Swap sides after each round. Prototype two eight-minute rounds; compare objective completion, then extraction, then elapsed time, with a draw if tied. Kills alone do not win. Recon, infiltrate, manipulate, recover intelligence, extract. Defenders win a round by preventing extraction. Prototype limited team reinforcement tickets and spectator/reconnect rules; tune downtime in human tests. Private hosts can change rules.

## Interacting systems
- Cardboard boxes and decoys: believable props, inspectable counterplay, readable placement and movement cues.
- CQC: restraint, disarm, rescue and limited in-game interrogation; counter windows and interruption, no indefinite stun locks.
- Codec: team communication and contextual intelligence, accessible captions.
- Cameras: defender-controlled surveillance, temporary loops, local verification and resource-free alternative routes.
- Lighting: local power disruption and emergency lights; no settings-based visibility advantage.
- Sound: movement, knocks, machinery and distractions; spatial cues and equivalent accessible feedback.
- Camouflage and disguises: movement/context-dependent concealment; suspicious behaviour exposes impersonation of AI guards.
- Electronic warfare: false radar signatures and alerts; corroboration and counterplay, no unavoidable misinformation.
- Doors, vents, lockers, cover and machinery: shared interaction grammar and networked state.
- Extraction: changing pressure and multiple viable approaches; no single mandatory campable choke.

Each interaction requires an integrated audiovisual/input/timing contract, clear failure feedback, readable counterplay, accessibility and server validation. Example: a false alert draws a defender to a box while a teammate loops a camera and a third extracts; defenders can corroborate, inspect or hold the objective. Third-person corner visibility must be balanced against defender surveillance, not ignored.

## Modes and maps
Flagship first. Later: Sneaking Mission 1v5; Nuclear Threat 4v4 sabotage; Double Agent 6–8 hidden traitor; Ghost Protocol 2v2; Outer Heaven 4v4 reciprocal infiltration; Classic 2–4 local split-screen subject to performance. Unrestricted Legends is a separate casual ruleset. Bots, private lobbies, full-roster host override, custom rules and controller support.
Candidate maps: Outer Heaven compound, Metal Gear Hangar, Communications Array, Detention Block. Reuse campaign assets only after multiplayer topology and sightline audits. First slice: Detention Block with multiple routes, security room and extraction choices.

## Engineering and acceptance
P0: confirm native UE build; isolate multiplayer game mode/state/controller from campaign saves and Rust mission flags. Authoritative server, replication, movement prediction, relevancy and server-side validation of interaction, damage, inventory and objective state. Never replicate hidden enemy information to unauthorized clients. Separate lobby, team and match state; reconnect and match abandonment policy.
P1: one map, two roles, side swap, objective and extraction; then camera, box, sound, CQC and deception interactions. Test dedicated server with six clients, latency/loss, simultaneous actions, reconnect, controller and accessibility.
P2: telemetry, debrief/replay with delayed enemy information, performance and balance; test role win rates, route diversity, detection clarity, downtime and nonlethal victories. Provisional target 45–55% role win rate after skill/map controls; not verified.
P3: additional modes, maps, bots and split-screen. PC first, Steam Deck secondary, other platforms per existing policy. No mobile.
Gate: campaign regressions pass; native build and human playtest evidence required before claiming playable. No campaign priority displacement until build baseline is stable. Asset rights and provenance required; no unlicensed franchise assets committed.
