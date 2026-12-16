# Building 2 · Card 06 and the second floor

## Design

The basement records card must open somewhere meaningful. A signed reader in the 1F lower lobby opens a manual lift to a distinct second-floor service wing. The northern and southern walks around a solid plant island meet in an east security approach. The west arrival lobby always offers a signed return lift to the existing 1F junction. The player can survey the entire new blockout and leave with empty ammunition and without the antenna or optional dozer hold.

Static room 9/27 contains a scientist contact candidate; playback has not established its trigger or exact connection. This spatial compression, reader placement and reserved east approach are an original remake extension. Optional contact and encounter prototypes do not award canonical story flags or additional cards. The [thermal service approach](FIRE_THERMAL_APPROACH.md) now extends the east wing independently, with two dry routes, optional trial, and no mandatory victory. The [paired security wing](BLOODY_BRAD_PAIR.md) extends the eastern passage. The [Desert II survey](DESERT_II_SURVEY.md) is a further provisional east extension, now connected to the [flooded service wing](FLOODED_SECTOR.md).

## Runtime contract

Coordinates: 1F reader (39100, 620); 2F arrival (42500, 0, 289); return control (42500, −600, 262); second-floor footprint X 42200–68600, Y ±1000. The offset blockout prevents overlapping the existing roof/basement collision. The existing lift transaction checks destination capsule clearance and floor support, moves the actor, commits the exclusive floor flag and saves; a failed write rolls back position and floor. Card 6 is checked against both the validated milestone and equipment. The return requires no new reward. Old saves retain their existing low bits.

## Acceptance

Both walks and their return are flood-tested with conservative capsule clearance. Test the lift without Card 6, with no stock, with blocked destination, save failure, old checkpoints, corrupt combinations and both controller/keyboard. Verify floor-local radar, location, objective, audio and camera clearance in UE 5.9. Native playtest and source playback are separate gates.

A provisional dry [detention trial](COWARD_DUCK_TRIAL.md) extends the eastern blockout; no source-verified story gate is added.
