# Foundry visual pass

These are Blender 4.3 inspection renders of the shared C++ geometry. Unreal 5.7 compilation, packaging, gameplay and target performance are unverified. Blender adds edge bevels, area highlights from emissive strips, material roughness, path-traced shadows and its own exposure. The 1280 × 720 views omit the HUD. The side-by-side shot stages two original stand-ins together to compare posture and costume. It does not depict their actual spawn locations.

![Blue detention uniform on the left and confiscated player outfit on the right](art/pair.jpg)

![Starting room with pack and carrier removed](art/hall.jpg)

![Separate equipped state for comparison](art/suit.jpg)

## Character review

The [recognisability requirement](ASSET_ACQUISITION_AND_ANIMATION_PLAN.md#solid-snake-recognisability--binding-acceptance-gate) remains open. These are generic models for checking equipment state, poses and visibility. The faces share a base shape. No final likeness, portrait, authored capture sequence or first-time player recognition test is included.

| Visual state | Triangles | Implemented in source |
|---|---:|---|
| Equipped | 47,916 | Olive shirt, visible face, hair, carrier, pack and gloves |
| Confiscated | 24,368 | Same shirt and hair, no pack, carrier, gloves, knee pads or belt pouches |
| Detained | 17,824 | Blue clothing, shorter hair, slumped posture and a head lift before the torso straightens |
| Patrol | 47,344 | Helmet, covered face and teal uniform |

The player reads the equipment component on entry and whenever confiscation changes. This slice starts with equipment already seized. The equipped image is a comparison pose. Respawning from a rescued checkpoint selects the final posture immediately. The 1.35-second reaction uses separate rigid chest and head pivots, with the lower body fixed. The player uses breathing and speed-dependent lean. No new save data or input lock is required.

## Assets and integration

The new meshes are original procedural designs. No legacy art, third-party likenesses or external textures are required. Foundry.h describes the modular interiors in centimetres. FoundrySuit.h defines the suit profiles and palette variants. MGFoundry.cpp instantiates static details by finish and emits character mesh sections through Unreal's ProceduralMeshComponent plugin.

The original collision components drive interactions and poses. Detail components have collision disabled. Panel details belong to each removable actor. Floor details and light components live on the floor actor. A skeletal mesh assigned to the player should hide the procedural body.

These are rigid models with flat colour materials. The remaining character work includes skinning, locomotion and stance animation, bespoke garment and skin textures, material response, and LODs. The third person stance still inherits prototype scaling and rotation. Review that behaviour before judging silhouette in motion.

## Reproduce

From the repository root with Python, g++ and Blender 4.3 installed, run the following commands.

~~~sh
python -m unittest discover -s tools
for pose in pair seized equipped
do
    POSE=$pose blender -b -t 8 -P tools/foundry_preview.py
done
~~~

## Unreal checks before merging

1. Regenerate the 5.7 project and build the editor and packaged target with ProceduralMeshComponent enabled. Check that the cooked engine cube material exposes Color and that all suit sections render from the outside.
2. Check the starting view, both panel removals, checkpoint restoration and restart. Confirm the player can still interact with the prisoner and leave the corridor. Check camera clearance near the bunk.
3. Confirm the fresh start and restored checkpoint both hide the pack. Verify a fresh rescue triggers a head lift and that reloading the rescued checkpoint skips it. Inspect crouch, prone and the guard pose transitions. Verify the hidden collision proxies remain invisible and adding a skeletal player mesh hides the temporary suit.
4. Profile the three shadowed lights, unshadowed fill, instance batches and full-resolution procedural characters across all four presets. Check for light leaking between rooms. No performance claim is made.
