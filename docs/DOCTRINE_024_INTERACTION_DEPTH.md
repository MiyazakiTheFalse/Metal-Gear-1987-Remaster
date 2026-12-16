# Doctrine 024 — Interaction depth

**Binding across the entire game; subordinate to Doctrine 000. Approved 16 December 2026.**

> Depth through interaction, rather than complexity through accumulation.

A small number of legible rules can create many meaningful situations. The player should be able to observe, infer, experiment and exploit legitimate interactions. Do not add a separate mechanic solely to make a level or boss seem new. Narrative, accessibility and expressive art are valid purposes in their own right; not every prop needs a mechanic.

## Required design gate

For any feature or significant revision, answer:
1. What interesting decision does the player make? What information do they reasonably have?
2. Which existing systems interact, and how do their state changes agree?
3. What genuine alternative or recovery exists? If mandatory, why does verified source or narrative require it?
4. What benefit and limitation are experienced, rather than just stated? What happens on repeated use or unexpected input?
5. Can an existing interaction be reused or combined instead? Does new complexity justify its cost?

Record design ID, affected areas/beat IDs, research principles, intended choice, counterexample, resource and state implications, and the relevant native test. Keep the single authoritative state; do not multiply progression flags for decorative variants. A standalone scripted trial may be a prototype but is not evidence of integrated depth.

## Game-wide application

| Discipline | Test of depth |
|---|---|
| Nuance | Different viable approaches and trade-offs using the same systems; each boss asks a different question. |
| UX | Clear causal signals and optional help; no menu or interaction burden merely for complexity. |
| Level | Space, sightlines, patrols, cover, information, supplies and return routes form decisions, not a shooting gallery. |
| Cinematics | A scene changes meaning or stakes and preserves coherent agency, not redundant exposition. |
| Pacing | Learning, discovery, pressure and relief emerge from decisions; no filler waves or mandatory idle timers. |
| Set dressing | Functional objects and environmental clues reinforce established affordances; avoid false interactions. |
| UI | One consistent language for world evidence, risk, ownership and feedback; avoid duplicated meters or prompts. |
| Art | Form, animation and materials express existing rules and setting; no unnecessary asset proliferation. |
| Sound | Distinct spatial evidence interacts with perception and player decisions; no repeated cue spam. |
| Lighting | Reveal meaningful affordances and danger, support atmosphere; no unexplained perception changes. |

## Worked implementation: local stealth evidence

A wall knock changes the guard's attention, opening an opportunity to move, hide or observe. Repeated identical knocks cannot freeze the guard in reaction. A genuinely different source may redirect investigation within a finite budget. Combat memory beats a mere sound. Local floor identity prevents impossible cross-floor awareness and melee. Resting, investigation, patrol, cover, box concealment and radio reporting retain their existing roles. No new player control, enemy, item, mandatory gate or save flag.

The portable tests cover decision rules; actual geometry, animations, sound, camera, input and perceived fairness require native testing. See [security response design](SECURITY_RESPONSE_DESIGN.md). Source fidelity remains independent; never infer a canonical event or requirement from a later game's interaction.

Design for possibilities, not prescribed solutions. Reward ingenuity, not obedience. Create memorable experiences, not merely completed objectives.

### Worked implementation: surveillance as a shared system

Existing posture, cover, box plausibility, transmitter, chaff, camera memory, radar and clothing privacy now share a local CCTV boundary. A cautious player buys time but cannot stand indefinitely in the scan; a box offers different concealment at an appropriate location; disruption trades a consumable and radar availability for temporary relief. The counterexample is a camera directly above/below Snake or an already jammed camera: no remote detection or wasted chaff. See Doctrine 008 for the provisional tuning and required native evidence.

### Worked implementation: footsteps and functional materials

Existing tagged collision surfaces now influence movement noise and the corresponding spatial footstep cue. The player can observe the surface, move cautiously or choose another route rather than receive a new stealth gadget. Metal decks trade faster movement for louder evidence, wood is quieter, default concrete is neutral; shallow-water and waders retain their separate existing model. A HUD metal caption supplements the sound. Airborne, stationary and inactive states do not produce grounded footsteps. No new door, mandatory route, input or durable flag. Native surface, guard reaction, caption and audio acceptance pending.

### Worked implementation: ordinary duties and evidence priority

Taking a guard out is no longer simply a way to remove a patrol from the route: a visible colleague can interrupt a nearby mobile guard's ordinary sound investigation. The player may evade or choose a different route rather than force combat; a knock cannot erase observed evidence. Search is bounded, and recovery uses existing authored patrols. No new state is checkpointed and no canonical consequence is inferred. See security response design and its native acceptance requirements.

### Worked implementation: cooperative security

A report now changes a particular teammate's duty rather than drawing every enemy towards the same point. Keeping out of sight, interrupting an unfinished report or allowing a completed response and choosing a different route are distinct outcomes. The reserve is reused; stronger observed evidence and existing duties constrain dispatch. No new wave, weapon or gate. The original mercenary encounter and bypass still own progression; native route and fairness tests remain necessary.

### Worked implementation: restraint

Existing melee, cover, body evidence, guard cooperation, time and optional reward persistence interact. Temporary neutralisation costs proximity and time, not ammunition; a successful knockout offers a window to leave, while body discovery and recovery create consequences. The counterexamples are repeated input at an inactive actor, blocked recovery and a failed encounter checkpoint. See [non-lethal restraint](NONLETHAL_RESTRAINT.md).

## Series identity integration

[Doctrine 025](DOCTRINE_025_SERIES_IDENTITY.md) applies this gate alongside all relevant specialist doctrines and the [convention matrix](../data/series_conventions.csv). A convention is not a reason to add a separate system. Prefer its meaningful function using the existing vocabulary; record the interaction and the counterexample.

### Worked implementation: props as part of the existing sound vocabulary

A truck panel or bed frame can be tapped using the existing melee input when actual character contact is absent. Existing collision and material, line of contact, finite investigation, wall knock cooldown, guard evidence priority, placement, risk and route choice now interact. Noise comes from the contacted object; the caption names the material, never a hidden guard. The lift and shutter use the mechanism's own floor layer, not a mission actor transform. No new resource or scripted mandatory solution. Counterexamples: inaccessible decorative trim, protected cache/door, guard in reach, other floor, confirmed combat and body/report evidence. See security response design for native acceptance.
