# Character and environment review

These are original stand-ins. The [recognisability requirement](ASSET_ACQUISITION_AND_ANIMATION_PLAN.md#solid-snake-recognisability--binding-acceptance-gate) remains open. The character faces, capture framing, portraits and in-game motion have not passed that review.

![Close-up of the equipped stand-in](art/detail.jpg)

## Motion study

[Download the rigged model](../assets/FieldStudy.glb) · [Watch the walk cycle](art/walk.mp4)

![Three poses from the re-imported GLB](art/stride.jpg)

The portable GLB contains an 18-joint rig, a 1.2-second walk and a 3.6-second breathing cycle. The walk uses a 0.70 m/s reference speed, alternating foot contact, a return arc and a two-link leg solve. The video repeats the walk three times. The exported garment weights, narrower rest stance and hand clearance are specific to this study.

Blender 4.3 re-imported the model and both actions. The left ankle stayed within 1 mm of its expected height and floor position over the planted half-cycle after compensating for travel. The Khronos glTF validator reported zero errors, warnings, info messages or hints. These checks do not establish foot contact on slopes, full-body collision clearance or Unreal animation compatibility.

## Playable field outfit

![Sprint, crouch, confiscated walk and aimed strafe with four current procedural outfits](art/field-outfits-v1.jpg)

The [player movement study](SOLID_SNAKE_PERFORMANCE.md#fix-051-source-evidence) evaluates the runtime joint transforms on the original procedural meshes. Blender supplies the inspection lights and level reference floor. Check the same stances in the editor and packaged build. The original static geometry counts below describe the older comparison models.

## What the Unreal source uses

The Unreal code still uses procedural sections attached to the existing collision proxies. The GLB is a review asset. The runtime has breathing, speed-dependent lean and a 1.35-second head and chest response to rescue. It does not play the GLB walk or have a full skeletal animation system. A restored rescue selects the final pose immediately. Panel removal, collisions, checkpoints and control remain with the gameplay actors.

| State | Triangles | Visible treatment |
|---|---:|---|
| Equipped | 73,288 | Field shirt, fitted face, pack, vest, gloves and knee pads |
| Confiscated | 48,236 | Same shirt and head, exposed hands, pack and detachable gear removed |
| Detained | 37,654 | Blue uniform, separate face and hair, lowered head and shoulders |
| Patrol | 52,072 | Helmet, covered face, teal uniform and gloves |

The comparison view places the original stand-ins together to check their silhouettes. In the mission they spawn in separate rooms. The chamber begins with equipment already seized. The fully equipped view shows a comparison state.

![Prisoner and disarmed player under chamber lighting](art/pair.jpg)

![Starting view after confiscation](art/hall.jpg)

![Equipped comparison state](art/suit.jpg)

The stills use shared mesh data and vertex paint rendered at 1280 × 720 in Blender. Cycles lighting, material response, edge bevels and exposure differ from Unreal. None of the images are engine captures.

## Surface and geometry pipeline

FoundrySurface.h calculates linear colour and roughness per vertex in the rest pose. Skin uses separate eye socket, jaw and cheek shading. Hair, cotton, eyes and equipment use distinct roughness ranges. These are vertex treatments. Bespoke texture maps, detailed hair grooming, facial animation and LODs remain outstanding.

The Windows package script attempts to create /Game/Foundry/M_FieldSurface with the editor before cooking and preserves an existing material. For editor testing run tools/build_field_material.py from the Unreal Python console before opening the level. The material reads vertex RGB for base colour and alpha for roughness. If absent, the runtime falls back to the cube's tint material. Check the editor log and inspect the cooked result. Unreal 5.7, the editor Python step and Windows packaging remain unverified.

The face and hand geometry derives from [MakeHuman](https://github.com/makehumancommunity/makehuman/tree/a8bc2d54ff0ac92e78ff71431b1023eda42bf482) under [CC0](https://github.com/makehumancommunity/makehuman/blob/a8bc2d54ff0ac92e78ff71431b1023eda42bf482/LICENSE.ASSETS.md). The source headers credit Manuel Bastioni, Data Collection AB, Joel Palmius and Jonas Hauquier. Input files are base.obj and three adult macro targets listed with SHA-256 hashes in tools/bake_anatomy.py. The generator extracts head and hand regions, fits them to the clothing, adds brows and hair and writes compact C++ geometry tables. The original source mesh is unnecessary at runtime.

## Reproduce

From the repository root, with Python 3, NumPy, g++, Blender 4.3 and FFmpeg available, run the following commands. Rebuilding the committed anatomy tables is optional. For that step run python tools/bake_anatomy.py followed by the path to a checkout of the pinned MakeHuman revision.

~~~sh
python -m unittest discover -s tools
python tools/validate_beat_contracts.py
python tools/validate_area_contracts.py
python tools/export_field_rig.py
blender -b --python-exit-code 1 -P tools/check_field_rig.py
blender -b --python-exit-code 1 -P tools/render_stride.py
for pose in pair seized equipped detail field
do
    POSE=$pose blender -b --python-exit-code 1 -P tools/foundry_preview.py
done
~~~

## Checks before merging

1. Compile the editor and packaged game. Check material creation and cooking, exterior face winding, eye placement, the neck seam and shoulder clearances.
2. Inspect confiscation on new and restored saves. Verify both panel removals, rescue reaction, checkpoint restoration and restart.
3. Test crouch and prone transitions, unmasked character readability at 720p and guard postures. Validate skeletal animation separately before replacing the pose driver.
4. Profile three shadowed lights, fill lighting and full-resolution meshes on each preset. Look for light leaks between rooms.
