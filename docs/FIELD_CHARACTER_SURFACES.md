# Field character surfaces and identity

FIX-052 covers an original rendering and motion study based on 486f19b. Character recognition remains an open requirement. The [art brief](ASSET_ACQUISITION_AND_ANIMATION_PLAN.md) and [performance contract](SOLID_SNAKE_PERFORMANCE.md) still govern acceptance. The examples are fictional adults. They do not establish a likeness, a historical fact or a new event.

## What the player should see

Read an empty shoulder and missing pouches after confiscation. Keep the same face through the change. A moving player can choose to stop in cover or keep moving in a different stance. A transfer over the supporting leg, wrist follow-through and a trailing boot help show when the foot is off the floor. Sighted movement suppresses shoulder twist. Switching clothes offers an alternative route under the existing recognition rules. The choice still costs exposure and equipment access. Backing away or changing stance remains immediate. If the player cannot tell an empty shirt from a carrier, confuses two different people in the cell, or sees a full step against a blocked wall, the presentation fails. A badge, caption or uniform colour alone cannot pass the identity check.

The changes read existing velocity, stance and wardrobe. No new input, disguise authority, visibility check, inventory, AI knowledge, additional footstep, action delay, root movement or checkpoint state. Prison fixtures broaden the specular response without a new light or change to luminous power, shadow count or attenuation. Confirm this in a native capture.

## Independent head bindings

The existing full player skeletal mesh still takes precedence. The procedural body optionally accepts one original or supplied, reviewed UStaticMesh per role. These optional paths are outside the required launch inventory and under the project's cooked Foundry directory.

| Role | Optional package | Behaviour |
|---|---|---|
| Player | /Game/Foundry/Heads/SM_FieldLeadV1 | Reused for field clothing, confiscation and maintenance. The helmet wins in the masked uniform. |
| Rescue subject | /Game/Foundry/Heads/SM_RescueLeadV1 | Follows the existing recovery lean, bow and restore. No other captive reads this slot. |
| Background contact | Neither | May use the original portrait study when the matching material is available. |
| Other authored leads | Neither | Keep their separate presentation paths. |

Supply the entire head, including hair, eyes, neck overlap and assigned materials. Use centimetres, forward +X, up +Z, local origin at the neck pivot (5, 0, 53) cm in suit space. See FoundryPortrait::Fits for import bounds. Missing packages, incorrect types, missing materials or mismatched bounds leave the existing procedural head intact. Full head replacement is rigid on this path. Animated faces need the skeletal path. No named head mesh or approved likeness ships with this study.

## Asset record and reproduction

The character art owner is the project character team. Version 1 uses the existing MakeHuman CC0-derived tables and new authored geometry. See [Foundry provenance](FOUNDRY.md). The two original adult front and profile images and neutral cloth reference were AI-generated for this study. The head cage uses an unrolled diffuse atlas with one row per face. Fabric uses a mirrored tile. The two PNGs are the versioned import sources. Resolution and SHA-256 are in data/production_art_sources.json. No extracted character art, film still, actor scan or external game mesh is used. The shared material build preserves existing artist assets. Missing detail materials recover independently to painted surfaces.

Run the usual editor preparation for the surface module. Its physical_surface_art prerequisite imports the textures first. The fallback does not require these textures in an unprepared editor project. For portable inspection run the following from the checkout with Python, NumPy, SciPy and a C++20 compiler named g++.

```sh
python tools/export_field_models.py out/characters --styles field visitor shirt work uniform
python tools/run_source_gate.py
```

The GLBs are technical studies and intentionally opt into the fictional heads. Do not install them as either lead. Four in-place clips sample the same portable body transforms. Look uses a synthetic breath and gaze. Walk, Run and Low use constant speeds on level ground. The 13-node hierarchy binds rigid sections. Left and right blink and brow controls are portable morph targets on the unmasked studies only. They do not drive the procedural Unreal head. The visitor export exercises the moving variant for inspection. The actual captive remains on the existing recovery controller.

## Evidence and open checks

- The exported equipped study has 64,890 triangles and the moving blue study has 40,889. The in-game procedural equipped fallback with original crop has 74,072 triangles. No LOD, native rendering cost, console budget, material compile, packaged play or final art claim.
- Inspect the brow, sclera, ears, jaw, nape and cuffs under side light. Check UV transitions, eye wetness, folded fabric, material mips, contact shadows and hand clearance. Look for hard intersections on deep crouches. The current rigid joints, hair fibres and projected skin remain provisional.
- Test equipment loss and recovery, all wardrobe swaps, the helmet, both independent head paths, a missing material, an invalid head, a supplied skeletal player and level reload. Verify only one visible head and no collision, trace or camera changes. Check contact on actual stairs and moving surfaces. At 720p and 1080p repeat with reduced motion, sound off and the same camera.
- Obtain the relevant supplied art for both leads and review the result in a neutral three-quarter view and at gameplay distance without role labels. Record who the player identifies. An anonymous stand-in never closes this check.

Review basis includes doctrines 000, 004, 006, 017, 018, 023, 024, 025 and 026, principles P02, P05, P13, P17, P18 and P22, and MGS-09, MGS-10, MGS-11, MGS-12, MGS-15 and MGS-24. Recheck REV-S01-ART, REV-S03-ART, REV-S04-ART, REV-S04-LIGHT, REV-S06-ART, REV-ALL-ART, REV-ALL-LIGHT, REV-ALL-UX and REV-ALL-NUANCE before signing off.
