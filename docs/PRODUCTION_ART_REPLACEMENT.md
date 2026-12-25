# Production art replacement — versioned runtime preference

**Binding under Doctrine 000 / 024 / 025 / 026; relevant specialists 004, 005, 017, 018, 023.** MGS-16, MGS-21, MGS-27 (presentation, accessibility, place identity); P14/P20/P21/P22. REV-ALL-ART, REV-S01–S17-ART, REV-ALL-DRESS/UI/LIGHT/CIN. FIX-034; ART, MENU, PASS_ART. 18 December 2026. This is source candidate production work, not approval of the final art pass.

## Intent and ownership

Original high-quality visual assets must be the preferred *consumed* assets, not screenshots or unused imports. The authored world communicates material, place, scale, operational history and meaningful interactions. The player can focus on the actual route or take time to appreciate the composition; visual polish adds no additional gate, inventory, input or AI rule. If critical edge contrast, material sound, cue, collision, cover, interaction or state becomes misleading, restore the fallback and fix the replacement. Do not change an affordance to match decorative art.

### First source-integrated swaps

| Asset | Preferred runtime binding | Fallback and invariants |
|---|---|---|
| Coastal title art | /Game/Title/coast_far_v1 and coast_near_v1 | Both preferred layers must load; otherwise load the previous pair together, then existing flat/procedural fallback. Existing menu layout, timing, bounded UV parallax, haze, reduction preference, settings and input are unchanged. No mission actors. No existing character, logo, recording or official artwork. |
| Architectural stone/concrete | /Game/Foundry/M_ConcreteDetailV1 using concrete_albedo_v1 | Foundry visual batches choose the textured variant only for Stone; VentFloor and Annex3Floor use the same variant. Preserve authored profile and tint; fallback to existing Coastal material or original cube material as appropriate. Original geometry, collision/trace authority, footstep material classification, state and lighting remain untouched. Texture is neutral low-contrast albedo detail, triplanar world scale 1 m, mirrored addressing, bounded modulation, no geometry or normal change. No application to metal, water, people or critical colour-coded finishes. |
| Stationary industrial steel | /Game/Foundry/M_SteelDetailV1 using steel_albedo_v1 | Existing Iron in explicitly stationary profiled OpeningFloor, Floor, AnnexFloor and LinkFloor batches; direct Annex3Structure only when already Iron. Former Coastal material retained when new package is absent. Preserve existing tint, roughness, metallic, flow and emission values; 1 m mirrored triplanar albedo with measured-neutral gain and hard clamp [0.90, 1.12]. No displacement, collision, material sound, roughness/normal or cue change. World-anchored mapping deliberately excludes moving lift/shutter/gate, Zinc/weak-wall, Petrol and other unprofiled or cue-bearing finishes. |
| Shared stationary/mobile console-family housings | /Game/Foundry/console_pedestal_v1 + console_head_v1 and M_ConsoleHousingV1 | Atomic visual-only preference for both original closed, chamfered, recessed-rim and captive-fastener meshes + UV-anchored material. Replace former Black 50×50×124 cm and Iron 53×53×65 cm body boxes only (centred pivots, offsets Z=0 and +19 cm). Missing/wrong bounds, slot count or material: original body AND indicators. Original marker, cap, glow bars, handwheel and state colours remain the existing separate geometry. Actor collision, cover classification, interaction, attachment, motion and state unchanged; no new signal or control. |

The new source PNGs are real raster art (not geometric mockups); original ImageGen output for title, original neutral cast concrete generated with flat diffuse lighting and technically downsampled to 1024 square for world texture mip compatibility. The title layers are 1254 square RGB/RGBA; preserve the transparent foreground. Record exact SHA-256, pixel dimensions, intended usage and provenance in [production_art_sources.json](../data/production_art_sources.json). ImageGen prompts: opaque original cinematic wet coastal industrial station, night sea and atmospheric depth, no characters/text/marks; separate transparent wet rock and reeds foreground; neutral evenly lit weathered cast concrete, fine aggregates, no objects, text, borders or directional shadows. Steel source: original ImageGen square orthographic neutral rolled mild steel with fine isotropic scuffs, no directional lighting, rust, plates, seams, fixings, text or marks; technically resampled from 1254 to 1024 for mips. The source median is ~0.18 linear luminance; the shader centres the tint multiplier at 1 and clamps the response. This is an albedo-only enhancement under existing authored PBR scalar values, not a measured normal/roughness scan. No extracted art or third-party copies. Legal/release and visual review remain mandatory.

### Shared prop kit: console-family first

The generic greybox crate/console/cover OBJ files are available in the Content Drawer but their presence is not evidence of actual runtime consumption. The common `MGFoundry::DressConsole` path is the first mesh replacement because the former cube-based body is actually used by many existing systems. Verified calls at the parent revision include MGOpeningExterior, MGOpeningCampaign, MGBellHouse, MGGrayFoxMission (destroys and recreates stations on committed Used change), MGAnnexCampaign, MGB2Drainage, MGBasementReturn, MGKennel, MGDesert, MGRoof, MGSpecialistStore and FreightMode practice posts/panels. It is a generic shared pedestal/casing rather than a new named interactive device. Do not infer new functionality from cosmetic details.

The two original source OBJ bodies are deterministically authored by `tools/author_console_meshes.py`; 700 closed triangles each (including 16 low-poly captive fasteners per body), hard panel normals, centimetre units, centred pivots and local UVs. `data/production_mesh_sources.json` pins SHA-256, explicit min/max and triangle counts. One material slot; /Game/Foundry/M_ConsoleHousingV1 uses the existing original steel raster under neutral bounded [0.90,1.12] tint modulation, with Black/Iron palette retained and deliberate matte/satin roughness and metalness. Unlike world-space steel, object UVs travel with their actor. No emissive, normal, displacement or activity state added to the housing. Isolated Blender geometry render inspected; no Unreal capture or material-performance claim.

Native preparation checks both min/max within 0.25 cm, exact classes and one material slot; runtime requires both valid bounds and the material, otherwise uses the old full body and existing indicators. `production_mesh` depends on `surface` and its texture module, so both clean and already prepared content use versioned paths. Keep source and runtime fallback until native evidence and ref audit. The following audit maps the runtime consumers. Existing unused greybox files stay available.

### Shared prop and encounter audit · 21 December 2026

![Blender inspection of original folded shutter, luminaire, cover, freight case and two panel states](art/industrial-kit-v1.jpg)

Blender inspection of source geometry with the existing trim, relative scale and tint palette. The left security plate is closed. The right plate exposes three pale ribs. The props have been brought together for inspection under studio lighting. This is neither a gameplay location nor an Unreal capture.

| Source mesh | Nominal size in cm | Triangles | Where the body is replaced | Existing cue retained |
|---|---:|---:|---|---|
| shutter_fold_v1 | 53 × 400 × 24 | 476 | BellArt::Shutter, one instanced group per ServiceShutter, both axes | Black backing, amber edges and zinc bars |
| cover_baffle_v1 | 220 × 220 × 200 | 828 | BellArt::Bulkhead, 14 short blocks in the opening and loft | Foot, skirt, lid, stripe, stencil and labels |
| lamp_tray_v1 | 160 × 8 × 28 | 308 | BellArt::Interior, four wall luminaires | Separate light strip and visor |
| freight_case_v1 | 300 × 220 × 180 | 748 | Sorting::Art, five practice cases | Straps, ticket and barcode |

- [x] Author deterministic local-UV meshes in [author_industrial_meshes.py](../tools/author_industrial_meshes.py). Record original geometry, SHA-256 and centred bounds in [the mesh ledger](../data/production_mesh_sources.json). All six source meshes pass the single-slot import contract at source level. One slot and imported bounds still require Unreal checks.
- [x] Bind each family by its actual consumer. Each uses the shared local-UV skin and original tint. A missing material or invalid mesh returns the corresponding original box to its normal batch. Visual children never own traces or navigation. The parent retains original scale and collision. Long-axis swaps rotate after local scaling.
- [x] Keep the original collision proxy hidden on a dressed door or pickup when refreshing the state. An undressed fallback still shows the root. A locked door, a reclosed door and a failed award must each remain legible. Do not clear independent actor-level availability.
- [x] Restrict the drainage vehicle to its actual 400 × 340 cm actor. A security unit fits its 100 × 100 × 240 cm body, with a sliding plate driven by its own exchange state. A non-blocking survey marker has open sides. Detention and passage use existing provisional human forms, with poses on the chest and upright shot queries. Protected contacts retain the original traces. There is no new weak-point rule.
- [x] Inspect the assembly in Blender. The first cover top shared a plane with its cap. Recessing the inner face retained the outer rim and bounds and removed the black patch in the second render.
- [ ] Clean and incremental UE5.9 import and cook, missing-package trials, both approaches at card gates and lift, contact occlusion, independent shutdown and return after reload. Inspect shadows, legibility with motion reduction, original colour-independent cues, per-group cost, frame time and controller play.

Design IDs system.industrial_kit and system.encounter_silhouettes. Doctrines 000/024/025/026, specialists 005/010/013/017/018/021/022/023. MGS-13/14/22/24/26/27 and P03/P04/P06/P07/P13/P14/P15/P18/P20/P22. REV-S01-ART/DRESS/LIGHT, REV-S02-ART, REV-S05-ART, REV-S10-ART, REV-S12-ART, REV-S14-ART, REV-S15-ART, REV-S17-ART and REV-ALL-ART. FIX-034/046/047.

Players can wait behind a recognised barrier, inspect supplies and backtrack, or use the other approach. They can wait for a clear shot beside protected contacts. A false cover slab, decorative control or panel that rotates the hitbox would change the decision. The old bodies must remain usable when the preferred meshes fail. Full character work, other wall and floor families, storage, cameras and native acceptance remain open.

## Incremental rollout and replacement contract

1. **Native title and first-act benchmark:** confirm the actual new package paths load from a previously prepared project and clean checkout, inspect contrast/crop/parallax, alpha edges and motion-off, compare stone and stationary steel detail at floor/wall slopes, no visible mirrored seam, correct physical affordance, no stale prototype selected. Capture real 16:9 and 16:10/Deck-sized, no forced input delay; profile shader/frame/texture budgets. Resolve observed flaws before broad profile tuning.
2. **Shared environment kit:** audit the original runtime-used wall/floor/door/cover, packing crates, consoles, cameras, storage and machinery; produce original PBR material families with appropriate albedo/normal/roughness/metalness, period props and mesh LODs; swap visual component only, retain authored collision/pivot/trace and movement unless separately designed/tested. Test both directions and saved return.
3. **Scale through mid-campaign and late areas:** unique material/weather/lighting and identifiable local landmarks, no false interactivity or visual concealment. Replace area props in actual loaded levels, not just content drawer. Use existing movement/state cues; do not introduce unverified source-specific content or copy third-party assets. 
4. **Characters, outfits, performance and metagame:** original rights-cleared models/rigs, authored animation and responsive visual/audio cues, portraits, inventory, cinematics and failure/results presentation. Preserve actual gameplay state; likeness/asset ownership and rig quality require review.

[Coverage register](../data/production_art_coverage.json) has a row for each current area contract and shared asset families. `audit_required` means no claim of replacement or native completion. Inspect actual actors/Blueprints and meshes, record exact old/new path and affected instance/area, dimensions/pivot, material meaning, progress/fallback and native evidence. Register new areas in coverage before source CI. Shared material usage is not evidence of complete art in a room; coverage is limited to the existing explicitly seed-only area register.

Version new asset paths; do not overwrite a manually authored existing package or rely on an import skip for replacing legacy content. The full cook closure requires the new candidates; old asset modules stay for fallback. Missing or corrupt source/hash mismatches fail preparation/source gate. Check individual module preparation dependency closure. Use a new version and change the runtime preference for a revised asset, preserve old until native acceptance and reference audit; later retire unused prototypes only after proving no fallback or gameplay reference requires them.

## Native acceptance / remaining gates

- Console-family benchmark: inspect both newly prepared assets, pivot/bounds, normals/material slot, local UV under motion, source and fallback path, imported and packaged appearance. Compare all 1–5 bar and Used/unspent variants, cap/mark/handwheel and original rule/cue contrast in inspection lighting, interaction reach, no new collisions, no shadow obscuring cues, actor destruction/recreation, pickups, saved return and practice isolation. Check 720p/1080p/Deck, draw calls and frame/texture budget. If either mesh or material fails, confirm old complete body (never a mixed pair). Distinct later prop families must follow the same source/native acceptance, not imply console-like interactions.

- For the stationary steel increment specifically: capture the existing Coastal baseline and preferred material side-by-side in OpeningFloor, prison hall, stationary Tideworks annex and link, and Iron on Annex3Structure; check fine scuffs at traversal camera distances and under different existing local light pools. Inspect actual bound material and old fallback with the new asset unavailable. Test moving lift/shutter, weak walls, gates, zinc trim and Petrol separately to ensure no texture assignment or signal regression. Shader still depends on actual native import and compilation; only then profile GPU/texture budget and decide expansion to later static areas.

- Clean UE5.9 prepare and prior-workspace prepare; source paths, imports, cook, actual native asset classes, alpha, sampling, mip/texture memory, shader compilation and absence of errors; capture material and title in actual build.
- Compare old vs preferred title, stone and steel: missing either layer, missing new material, reduced motion, subpages, keyboard/controller, save/Continue/practice, muted, 720p/1080p/16:10 and reduced graphics; no progression/input side effects.
- For each gameplay area pair the actual geometry, sounds, motion and world state, including normal/alert/evasion, cover, material-dependent footsteps/knocks, breach, doors, pickup, damage, traversal/reload/backtracking. Avoid false cues and inaccessible exits. No clearance change; no extra simulation events. Confirm actual path selection. 
- Performance provisional Doctrine 026 target 1080p Balanced 60 fps / 16.7 ms, lower 30 fps, optional Deck 800p; measure not assert. Decorative quality degrades before critical cue or collision. Desktop/console only.
- A final art pass cannot be signed off until native baseline, all 18 art review rows, linked set-dressing/lighting and integrated packaged review are evidenced. Other generic greybox props, full PBR map sets and additional material families beyond concrete/steel, all original meshes/rigs and other UI/portraits remain open. Source-level coverage and tests do not certify artistic quality.

### Security store cameras · 21 December 2026

![Studio check of the source assembly in clear, lockdown and disrupted states](art/camera-assembly-v1.jpg)

Blender geometry inspection under studio lights. From left to right the three
views show one active bar, three lockdown bars and the diagonal disruption
stripe. The two-bar warning uses the same display. These views illustrate
states of the two existing cameras. The game still places one in each store.

| Model in /Game/Foundry | Size in cm | Triangles | Pivot and purpose |
|---|---|---:|---|
| camera_mount_v1 | 32 × 19 × 29.75 | 896 | Fixed bracket. Back plate sits 0.5 cm into the wall |
| camera_hood_v1 | 38 × 23 × 22 | 968 | Rotates about the scan origin with pressed cover, side vents and gasket |
| camera_optic_v1 | 6.5 × 14.4 × 14.4 | 956 | Recessed lens and barrel at local X 19.25, Z 0.7 |

[Mesh authoring](../tools/author_camera_meshes.py) uses original geometry and
local UVs. [The actor](../unreal/MGRemaster/Source/MGRemaster/Private/MGSecurityCamera.cpp)
requires all three valid centred meshes, one slot each, and M_ConsoleHousingV1.
Failed validation keeps the whole basic assembly. Both versions leave the
original three query targets in charge and use separate signal strips.
The live scan, sound origin and visual head share the same unscaled pivot.
The first rear cover cut through the wall by 0.21 cm. The revised profile
clears it by over 0.5 cm throughout the sampled sweep. The fixed shaft was
also lengthened to seat into the hood.

See [the signal contract](DOCTRINE_008_SURVEILLANCE.md#annex-camera-assembly-and-signal-contract)
and FIX-050. Compare geometry, moving contact, attenuation, camera shots,
true collision, wall occlusion, equipment and shutter return with missing
and complete package sets in UE5.9. Check both frame cost and recognition.

## Service gallery and freight storage

[FIX-053 and system.tideworks_fittings](TIDEWORKS_FITTINGS.md) cover the gallery geometry, permanent route plates, a visible spare tag and four pressed steel bodies. The runtime selects each body independently. Keep the room, controls, signs, folded kit and collision when a body falls back. The two Blender views document source geometry. Approval still requires both directions of travel in the editor and a packaged build.
