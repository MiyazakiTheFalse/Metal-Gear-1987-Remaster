# Fire Trooper — thermal service approach

**Source prototype only.** This is the independent rehearsal described in [late.fire](SECOND_HALF_DESIGN_BIBLE.md). The source edition has not established the exact Fire Trooper adjacency, weapons, defeat consequence or scientist event. The later [optional Fire Trooper trial](FIRE_TROOPER_TRIAL.md) adds a proxy actor without a forced fight, award or new progression gate.

## Spatial and mechanical contract

Extend the existing Card 6 2F floor east from X 45800 to 48200, at existing floor height (pawn Z 289). Two 1000 × 440 cm fictional heat sectors centred at (46800, ±400) are exactly the marked footprint. A solid central plant barrier (46800, 0) separates them. Continuous outer edges at Y approximately ±800 bypass both sectors, and meet the eastern dry refuge (47800, 0). The vent at (46000, −700) is outside either sector and accessible from the west vestibule. Both existing service walks and the return lift remain available. The east endpoint now leads to the separate [paired security wing](BLOODY_BRAD_PAIR.md); the heat cycle ends before its threshold.

The cycle begins clear, then warning, hot, cooling, and clear again. Warning lasts two simulation seconds; hot lasts 2.8, cooling 1.4 and clear 2.0. A player inside the active footprint accumulates 0.75 seconds of uninterrupted contact before a small prototype damage pulse. Leaving the footprint resets contact. The other sector and both dry edges are safe. No extra damage is applied on transition frames. Time-step clamping prevents a hitch skipping a cue. The existing E/X vent input can redirect the next sector once during clear/cooling, never cancel a warning or extinguish the current active sector. It costs nothing and creates no durable state.

Both pads and corresponding world labels must exist before activation. The labels and HUD use words, not colour alone. Missing visual proxies, retreat, wrong floor, death and reload reset the cycle. The hazard does not depend on the earlier dozer being present or unparked. No ordinary guards are placed in this rehearsal. The optional actor is manually activated. No new assets or audio recordings are claimed; the vent uses existing cues.

## Tests and next action

The existing portable B2 suite adds dry-route flood checks with both heat sectors treated as impassable, 30/60/120 Hz phase and contact checks, vent lockout, long-frame and NaN handling, wrong-floor and retreat resets. Native acceptance: verify both edges, mark-to-contact agreement, camera shoulders, labels, controller input, low effects, actual damage and safe reload; compare players' route choice and phase comprehension before and after the rehearsal. The optional actor and bounded handgun reserve now exist. Original-edition victory and any required specific supply remain source-gated. No source-playback or packaged-playtest claim.
