# Upper wing / roof staging — 14 December

> This is the initial deck pass. The [current rooftop design](ROOFTOP_TRAVERSAL_DESIGN.md) supersedes its suit and bridge notes.

Remake-authored adaptation, not verified J2ME geography. The utility wing gains wall-mounted conduits and cabinet faces outside the walkable envelope. The east wall opens into a 12 x 20 m exposed service deck behind the existing boss gate. Central floor bands warn of exhaust; both side verges are permanently safe and the far parapet closes the unfinished route. The blast suit protects only against this authored exhaust, not electricity or gunfire. Ownership is not enough: select it in the existing item window. No new mandatory acquisition, save bit, enemy, or reward is introduced. The parachute remains persistent and is not consumed here. No Hind or descent yet.

## Design rationale
The deck turns a previously inert item into a traversal choice and previews a later outdoor set-piece, without forcing a player into an untested irreversible transition. The utility dressing is non-colliding to preserve the existing cover and paths. Existing boss approach and reserve remain unchanged. The safe verges provide equivalent access without requiring the suit to remain selected. All visuals are provisional procedural geometry. Existing feedback cue is reused as a placeholder; no new audio recording, exhaust particles, finished lighting or animation is claimed.

## Acceptance matrix (pending UE)
- Cross central strip without suit: bounded 8 damage per 0.85 seconds; feedback names the counterplay.
- Equip suit: no exhaust damage; unequip and re-enter: damage resumes. Verify gas and electrical hazards unchanged.
- Traverse either verge, retreat west and return with/without parachute. Check no actor fall, camera clipping, or HUD map loss.
- Die on deck, reload last checkpoint, verify Kid stays defeated and parachute ownership reflects the last save.
- Add real exterior silhouette, exhaust emitter, spatial wind/exhaust cue and captions before art approval.
- Next: actual rooftop bridge, wind and Hind encounter; then a separately tested parachute landing checkpoint. Do not open the parapet until landing is implemented.

Portable assertions added to test_opening_upper.cpp; not executed in this connector environment. Unreal not compiled. Tracker remains partial.
