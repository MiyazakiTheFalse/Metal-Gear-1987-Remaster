# Building 1 — coastal approach and supply lorries

A new 25 × 20 m coastal approach precedes the existing yard. It continues the Bell House route without changing either card gate, lift, ventilation branch, prisoner identity or capture conditions. This is an original adaptation of the aquatic-insertion and truck-supply motifs, not verified J2ME room geometry.

## Layout and decision

- Spawn at (-11800,0) on dry shore; opening camera establishes the approach and returns to the same pawn. Lorry 01 at (-11450,650) has a rear entrance and the optional waders. Lorry 02 has a side aperture and a rear entrance, with a repeatable supply manifest at (-10200,650).
- The road patrol starts at (-10150,270). The dry route avoids the terrain penalty; the shallow basin south of the road trades slower travel for a different sightline. Equipment does not guarantee concealment. Guard phase, actual perception and LOS must be tested in Unreal.
- The wet rectangle is x -11000..-9700, y -900..100. A shared six-metre gap in the old west boundary connects the coast to the unchanged yard. There is no mandatory wader pickup, damage, forced traversal animation or new key.
- Authored procedural vehicle roofs, cargo walls and cabs match collision geometry. Nonblocking tyre, window, cargo, shoreline and road-marker details use instanced art. Labels distinguish vehicles and water even without colour. Water is currently a shallow surface on the existing walking plane, not a simulation of deep water or swimming. 
- Waders reduce the wet speed penalty: 55% of the active dry stance speed without equipment, 85% while equipped. Moving noise adds .28 or .03 to the existing stance noise factor (clamped); combat/evade noise stays unchanged. Distinct original synthesized soft/loud positional splashes play at movement-based cadence. The actual mix and appearance are unverified.
- A new additive save bool preserves waders through the capture/recovery handover. A failed pickup save rolls back ownership and preserves the cache. Existing opening flags keep their meanings. A checkpoint with no main-yard milestones starts at the dry insertion refuge; later anchors remain unchanged.

## Rendering repair

Fixed pass-by-value art sink templates in Foundry.h, TideworksArt.h and SortingFloor.h. They previously accumulated geometry on copies rather than the actual batch. This restores intended existing decorative pieces in prison, Tideworks and freight and avoids hiding the base mesh without the authored replacement. Bell House already uses references; unchanged. Verify the actual scene in Unreal: additional geometry may reveal clipping or performance issues that were hidden by the bug. This is not a claim that every area now has finished set dressing.

## Evidence

- Exact MGExteriorRules.h Git blob 27748d39d1ca8ad940eee12479d126dae028e8ed compiled with g++ C++20, warnings-as-errors, against the new portable test (local include adjusted). Boundary, terrain multiplier and 64 noise combinations passed.
- Equivalent JavaScript flood-fill using the actual exterior and opening block tables, cabinet/cab and prisoner colliders, 25 cm grid and conservative 42 cm clearance. With waders cache present: 10,324 dry-only and 12,192 unrestricted reachable cells; with it removed: 10,408 and 12,276. Both scenarios reach the original pistol/Card 1 positions, the manifest and both lorry 02 openings. This is not a dynamic patrol, facing, line trace, camera or Unreal collision proof. Reproducible Python validator is added to packaging preflight; it was not executed here.
- Two new original splash cue definitions, with corresponding manifest entries; 38 total required native packages. No existing asset paths removed. WAV generation/import and engine mix not run here.
- New source, not confirmed UE5.9 compilation. Next: test the coast, lorry headroom and camera shoulders in engine; finish water insertion animation, actual shoreline materials and ambience; continue hazard-specific player cues and atmospheric dressing in other existing areas; then the pre-capture machinery and Four Mercenaries.

See [opening route](../data/opening_route.json), [tracker](REMAKE_TRACKER.md) and [Bell House](B1_BELL_HOUSE.md).
