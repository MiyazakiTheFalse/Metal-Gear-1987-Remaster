# Production character intake and integration
The priority register is [production_character_intake.json](../data/production_character_intake.json). It describes required deliverables, not a collection of finished models. Use only original or permission-cleared models, materials and motion.

## Priority order
| Priority | Deliverable | Gate |
|---|---|---|
| P0 | Playable protagonist, five wardrobe variants, standard guard | Shared skeleton within each pack, complete motion set, LODs, reviewed material and deformation quality |
| P1 | Individual boss and supporting-role packs | Approved role-specific rig, distinct motion and interaction timing; no substitution with the ordinary guard |
| P2 | Modular personnel | Shared infrastructure, controlled variation, individually approved source assets |

## P0 intake in Unreal Editor
Use a single full-body, foot-origin skeletal mesh per variant (centimetres, +X forward, +Z up); variants in a role must share the exact Unreal Skeleton. Import original/permission-cleared PBR assets with base colour, normal, roughness, metallic and appropriate skin/cloth shading. Set correct colour spaces and inspect shader compilation. Supply at least three LODs. Target 45–75k LOD0 triangles and 2K textures as starting budgets, not measured performance. Use distinct in-place animation sequences for the keys listed in the JSON, with measured authored locomotion speeds in cm/s. Disable root-motion extraction. Verify true in-place root travel, orientation, foot contact and skin weights visually; the structural check alone cannot establish those traits.

Create a Data Asset of class MGProductionCharacterPack in each exact package:
- /Game/ProductionCharacters/Player/DA_Player (Role = Player)
- /Game/ProductionCharacters/Guard/DA_Guard (Role = Guard)

Set Source Version, Rights Record, Meshes, Clips and Reference Speeds. Use the exact keys in the register. Assign all slots; the meshes must have bounds consistent with the capsule and a standing foot origin. The runtime rejects structurally incomplete packs. An explicitly authored player Blueprint mesh retains priority. No changes to player capsule, guard visibility trace or movement speeds. A specialist using the guard actor retains its separate representation.

A full modular MetaHuman assembly (face, body, clothing, groom, Control Rig) is **not** a drop-in mesh for this single-skeleton, single-node pilot. Author or convert an approved body/wardrobe set, or build a dedicated multi-component presentation adapter with facial and clothing rig support before approving such an assembly. Full facial performance, look/aim offsets, hand IK, blend spaces and transition graphs are later production acceptance work, not delivered by this pilot.

Run normal content preparation; Saved/ProductionCharacterAudit.json lists awaiting assets, rejected packs, structurally ready candidates or reviewed runtime candidates. This is not a render test. A structurally valid but unapproved pack can be tested using Unreal process argument -MGPreviewProductionCharacters; -MGNoProductionCharacters forces the existing baseline. Normal runtime selects only a structurally complete pack with Reviewed By populated and Approved For Runtime set after review. Never set approval to bypass visual validation. The game can still launch without these optional assets.

## Native sign-off
Capture the same route with candidate and baseline, including walk/run, crouch walk / aim walk, prone crawl, cover, knock, evade, hit and down, equipment changes, rest, guard report, pursuit and strike. Check feet stay at the actual floor in each stance; look for sliding, clipping, texture failures, shoulder/hand alignment, camera occlusion and model disappearance. Confirm detection, collision, damage and movement are unchanged. Inspect skin and cloth in representative PBR lighting, LOD transitions, face at dialogue distance and stable animation timings. Profile gameplay and packaged performance; record review evidence and source version. Do not call any pack finished before these checks.

## V1 source studies
The [original guard and operative candidate release](CHARACTER_CANDIDATES_V1.md) is ready for isolated source staging. Its four motion studies and three mesh LODs are not sufficient to approve either runtime pack.
