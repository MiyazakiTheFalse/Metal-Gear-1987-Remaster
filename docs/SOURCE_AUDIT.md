# Original-data reference: confirmed facts vs unknowns

The supplied archive is Metal-Gear_J2ME_EN_v330.zip, with three Connect2Media J2ME editions.
The selected reference is the MIDP 2.0 / CLDC 1.1 (a1) JAR. Previous analysis of the supplied source recorded:
- 74 numbered f1..f74 game-data records with 0x40000000 | byte-count wrappers.
- 56 MIDI tracks.
- 84 embedded PNG images, counted separately from any standalone graphics.
- Matching numbered resource bytes across the three bundled variants.

The [room and event audit](J2ME_ROOM_AUDIT.md) now checks the exact reference edition against room, exit, pickup, radio, event and checkpoint records. Static links establish candidates for comparison. Actual triggers, timing and successful traversal need mobile playback. The Unreal geometry remains provisional.

Keep the original archive, JAR, assets, extracted bytecode and local manifests out of this public repository. The ignored `content/` directory holds local reference data.
