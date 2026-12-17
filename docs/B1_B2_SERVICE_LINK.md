# B1–B2 earned service connection

## Design decision

The first return journey is a meaningful consequence of Madnar's request: the player learns to traverse familiar space in reverse. After the protected contact is released, a local service station becomes an optional permanent shortcut, so reporting back need not repeat the entire journey. The station is placed to the east of the protected contact, visible from the existing upper store; the matching B2 station is in the quiet west lift lobby, not inside the thermal trial. This is a compressed original-extension maintenance transfer, not a claim about the original tunnel layout. A walkable dark tunnel, source-confirmed flashlight and armour rewards require separate evidence and production.

## Interaction and route

B1 station (17400, −680) and B2 station (42800, 680), on their existing floors. Both have signs and distinct safe pads; B1 arrival (17400, −400, −11), B2 arrival (42800, 400, 289). E/X at B1 after the durable release unlocks both stations; the second action chooses transfer. B2 cannot unlock the link early. The player can take the ordinary route in either direction at any time. No consumable, rank, boss victory, flashlight, radio listening or timer is required. Both stations must exist, actual Card 6 and appropriate local state are required, and destination clearance/support and transfer eligibility are checked. No source story, equipment award or rescue rank is conferred.

## Persistence and feedback

LinkOpen is an additive bit in the existing optional LateContacts field; restore removes it without an earned request/release, valid admission and Cards 5/6. A transfer changes actor position and both roof/courtyard and B2 floor states in one checkpoint transaction. Failed destination or failed write cancels the journey and restores both flags and the old position. Exact earned safe pads may be restored; other checkpoints retain existing rules. The journal and manual paired radio announce only earned access. Local interaction gives visible denial or confirmation and the existing post-commit short fade. No cinematic owns state.

## Acceptance and next work

Portable tests cover both directions, early unlock rejection, corrupt flags, missing move and failed save rollback, exact anchor matching and conservative local pad clearance. Abstract portal tests isolate the shortcut from the original route. Native tests must inspect both actual stations and collision, alert/menus, movement, card ownership, save/load, actual travel time and usability. The source playback gate still owns original tunnel topology and reward dependencies. The next gameplay pass is Bloody Brad's pair and verified supply/clearance design; do not use this optional shortcut to bypass an original gate.
