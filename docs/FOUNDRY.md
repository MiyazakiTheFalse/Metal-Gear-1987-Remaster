# Foundry visual pass

These are Blender 4.3 inspection renders of the shared C++ geometry. Unreal 5.7 compilation, packaging, gameplay and target performance are unverified. Blender adds edge bevels, area highlights from emissive strips, material roughness, path-traced shadows and its own exposure. Both frames omit the HUD and other actors. They show the first chamber with its panel intact.

![Player suit in the first chamber](art/suit.jpg)

![First chamber from behind the player](art/hall.jpg)

## Assets and integration

The new meshes are original procedural designs. No legacy art, third-party likenesses or external textures are required. Foundry.h describes the modular interiors in centimetres. FoundrySuit.h defines the suit profiles and palette variants. MGFoundry.cpp instantiates static details by finish and emits character mesh sections through Unreal's ProceduralMeshComponent plugin. The player variant has 47,720 triangles. The other variants reuse its proportions.

The original collision components drive interactions and poses. Detail components have collision disabled. Panel details belong to each removable actor. Floor details and light components live on the floor actor. A skeletal mesh assigned to the player should hide the procedural body.

These are rigid models with flat colour materials. The remaining character work includes skinning, locomotion and stance animation, bespoke garment and skin textures, material response, and LODs. The third person stance still inherits prototype scaling and rotation. Review that behaviour before judging silhouette in motion.

## Reproduce

From the repository root with Python, g++ and Blender 4.3 installed, run the following commands.

~~~sh
python -m unittest discover -s tools
blender -b -t 8 -P tools/foundry_preview.py
~~~

## Unreal checks before merging

1. Regenerate the 5.7 project and build the editor and packaged target with ProceduralMeshComponent enabled. Check that the cooked engine cube material exposes Color and that all suit sections render from the outside.
2. Check the starting view, both panel removals, checkpoint restoration and restart. Confirm the player can still interact with the prisoner and leave the corridor. Check camera clearance near the bunk.
3. Inspect crouch, prone and the guard pose transitions. Verify the hidden collision proxies remain invisible and adding a skeletal player mesh hides the temporary suit.
4. Profile the three shadowed lights, unshadowed fill, instance batches and full-resolution procedural characters across all four presets. Check for light leaking between rooms. No performance claim is made.
