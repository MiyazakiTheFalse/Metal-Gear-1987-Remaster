# Original character candidates, V1

Two independently styled anonymous guard/field operative studies have been assembled outside Unreal using the existing original wardrobe and anonymous face studies, plus fitted MakeHuman CC0 high-poly eyes. The original field outfit's 47-joint rig and four authored in-place takes are retained. The two faces are separate original study assets and are not named franchise likenesses. The [source register](../data/character_candidate_sources.json) pins the upstream eye mesh and image blob IDs, previous project inputs and actual delivered exchange hashes. The MakeHuman CC0 base OBJ was also retrieved and verified for future anatomy fitting; the current faces reuse the earlier project's anonymous, CC0-derived study geometry. Do not extract or assign protected game assets.

The source-model archive is delivered separately as Character-Candidates-V1.zip (not committed as large duplicated binaries). Each role has an embedded PBR animated GLB, three skeletal FBXs, four separate animation-only FBXs, packed Blender scene, material inputs, renders and an actual Blender reimport report.

| Source geometry | Guard | Operative |
|---|---:|---:|
| LOD0 triangles | 65,266 | 65,437 |
| LOD1 triangles | 33,932 | 34,021 |
| LOD2 triangles | 16,237 | 16,280 |
| Rig bones | 47 | 47 |
| Material slots | 13 | 13 |

Both exchange models reimported with normalized skin weights. Each contains four distinct inherited studio takes: Idle, Walk, Run, CrouchWalk. Separate FBX files reimport with positive frame range and animation curves. The 25 sampled times in each of four GLB takes per model kept the lowest skinned point within 1.1mm of the source studio floor. This is not a test of speed synchronization, collisions, IK or foot sliding. Full-body and close-up studio renders were inspected; eye and hair appearance, material refinement, gear fit and complete motion contracts remain open. No native Unreal render, gameplay or production sign-off is claimed.

## Source candidate staging
Close Unreal before preflight. Extract Character-Candidates-V1.zip into art/character_candidates so CandidateManifest.json is directly inside that directory. Set MG_CHARACTER_CANDIDATE_DIR to its absolute Windows path when running scripts/open_unreal.ps1. Complete content preparation then verifies every interchange file's SHA-256 and GLB envelope, checks the 47 joints, four takes, embedded images and normal map, and explicitly attempts native import into /Game/CharacterReview/Candidates/V1/{Guard,Operative}. The editor report is Saved/CharacterCandidateImport.json.

The optional source candidate staging is isolated from all authored runtime slots and the production cook directory. Missing/incompatible native LODs or clips are reported; never overwrite or substitute an artist asset, or set an approval flag to force these models into the game. The imported FBX LOD names/axes and GLB material graphs need native visual verification; the supplied separate FBX motion takes are available if the Interchange animation naming needs manual review. Normal preflight without the environment variable is unchanged.

No production pack is created. The guard still lacks nine required contextual clips (only Idle, Walk and Run are among its 12 required clips); the operative still needs the complete player state and wardrobe variants plus named identity permission. Native import and a reviewed animation graph must precede promotion to a production DataAsset.

## Rebuild
Use Blender 4.3.2. The source folder must contain working/Field.glb from the earlier original Character-Wardrobe.zip, study/Field.glb and study/Visitor.glb from the anonymous Character-Rig-Studies.zip, and high-poly.obj and brown_eye.png from the pinned CC0 MakeHuman sources in the release. Compare the source register before authoring. 
Run:
```
blender -b -t 6 -P tools/build_character_candidate.py -- SOURCE_DIR OUT_DIR guard
blender -b -t 6 -P tools/verify_character_candidate.py -- OUT_DIR Guard
```
Use a separate output folder with profile operative and verifier stem Operative for the other role. Build reports describe generated and reimported assets only. 
