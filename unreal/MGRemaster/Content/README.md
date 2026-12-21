# MGRemaster Unreal Content

This directory is the project /Game mount. Run from the repository root on a Windows UE5.9 machine:

```powershell
.\scripts\prepare_content.ps1 -UnrealRoot 'C:\Program Files\Epic Games\UE_5.9' -Launch
```

The script compiles the project, produces original WAV inputs, imports the required 32 sound waves and six existing mesh modules, creates the Foundry material and a native OuterHeavenTest map, validates the actual files and asset classes (41 native packages), then opens that map in the editor. Press Play to run the current fresh-game opening through Machinegun Kid, or resume an existing checkpoint. Existing valid assets are preserved. The test map is a blank native launch shell: the existing GameMode constructs the level and actors at runtime. Engine Entry remains the default to preserve existing transfer and checkpoint travel. Native .uasset/.umap files are created on the UE host; this repository commit is not a claim that they have already been generated. Final character rigs, authored cinematics, VO and the remaining boss arenas are not delivered by this process.

## Independent modules
The same manifest is the single source of truth for all 41 currently required packages. No native path was moved or renamed: /Game/Foundry, /Game/Greybox, /Game/Feedback, /Game/Bosses and /Game/Maps remain compatible with existing runtime references and artist replacements.

| Module | Contents | Existing native path |
| --- | --- | --- |
| surface | Shared material | /Game/Foundry |
| geometry | Six reusable, dimension-checked mesh modules | /Game/Greybox |
| ui_audio | Menu, selection and denial | /Game/Feedback |
| player_audio | Combat, injury and surface knock cues | /Game/Feedback |
| mission_audio | Rescue and breach | /Game/Feedback |
| surveillance_audio | CCTV cues | /Game/Feedback |
| shoot_gunner_audio | Nine encounter-specific cues | /Game/Feedback |
| machinegun_kid_audio | Four warning, burst, reload and defeat cues | /Game/Feedback |
| test_map | Native launch shell, depends on all nine asset modules | /Game/Maps |

For targeted iteration (no launch), e.g.:
```powershell
.\scripts\prepare_content.ps1 -UnrealRoot 'C:\Program Files\Epic Games\UE_5.9' -Module shoot_gunner_audio,player_audio
```
For a complete test/packaging use the existing full command with no module filter. Dependencies resolve in order, repeated dependencies are deduplicated, and missing/cyclic/duplicate definitions fail before compilation. Partial preparation does not delete or overwrite anything outside its selection and cannot be used with -Launch unless the closure is complete. The Windows package builder always calls full preparation. The preparation stamp records selected packages, byte lengths, module IDs and complete/partial status; the launcher checks every expected file.

### Future feature packs
The manifest reserves a unique root per boss (/Game/Bosses/ShootGunner, /Game/Bosses/MachinegunKid, etc.), /Game/Characters/Snake, /Game/Equipment, /Game/Levels and /Game/Cinematics. These are planned paths, not populated native assets. Keep shared skeletons, materials and common interaction meshes reusable; character-specific meshes, rigs, animations, audio and sequences belong to their own packs. A boss pack references shared assets rather than duplicating them. Each mission-level module owns its authored geometry/placement/sequence data, not the global inventory, save schema, AI controller or combat rules. Existing hard-coded soft-load paths stay stable until an explicit tested migration; no bulk rename or redirector removal. Do not require absent future packs for present-day launch.

### Validation
```sh
python tools/content_catalog.py --require-complete
python tools/content_catalog.py --modules shoot_gunner_audio
python -m unittest discover -s tools -p 'test_content_catalog.py'
```
These are source-level checks. Unreal package creation, loading and gameplay still require a real UE5.9 host.

### Regression evidence (modularisation pass)
- Local Python 3.13 execution of the four tests in `tools/test_content_catalog.py` passed. The resolver, manifest, tests and audio generator were reconstructed locally and verified against their Git blob SHAs (`bf51f2bd...`, `979f0fb6...`, `ad3fc3f2...`, `75bff86c...`).
- Full profile retains all 32 previously registered native paths. Partial Shoot Gunner/player sound selection excludes unrelated packages; requesting a launch with an incomplete dependency closure fails. Invalid dependency, cycle, duplicate asset path, wrong type and incomplete package profile fail.
- All 24 generated WAVs were checked as non-empty 48 kHz, mono, 16-bit PCM. Their SHA-256 hashes match the previous full generator (blob `db6e5e78...`) byte for byte. Two independently selected cues also match their full-build output byte for byte.
- No runtime C++ classes, original gameplay files, map placements, mission flags, save schemas, existing native paths or import source meshes were removed or changed in this modularisation pass. Unreal Editor and PowerShell are unavailable in the local validation environment; native package generation, Windows launch and gameplay remain unverified. No binary native assets were fabricated.

### Equipment Content Drawer
`/Game/Equipment/DT_EquipmentCatalog` is a native editable DataTable generated from the source CSV. It exposes stable item IDs, labels, gameplay roles and placement notes. It is metadata only at this stage; runtime ownership and progression remain in C++. Existing tables are not overwritten; missing required rows fail validation. Native generation and editing require the UE5.9 host.

Runtime now consumes valid catalogue labels by stable ID, falling back to compiled labels when the asset or row is missing. Ownership, quantities and mission flags remain code-controlled. The equipment HUD displays owned/available entries and a bounded scrolling window, including weapon ammunition.

### Authorable gameplay actors
`MGEquipmentPickup` and `MGSecurityDoor` are native Blueprint parent classes. Create child Blueprints in `/Game/Equipment` and `/Game/Levels/Shared` to author meshes and visual presentation. The opening uses the native classes for handgun/ration and both security gates. Existing mission progression controls collection and unlocked state; do not place arbitrary pickups in production maps until their persistent mission IDs are wired. No Blueprint binaries are generated by this source commit.

Weapon feedback now has distinct original synthesized handgun_fire and smg_fire assets. Existing equipment tables must include SMG; add the missing row in the editor without replacing artist changes.

### Versioned original production art

Full closure now requires 103 native packages; title_production_art and physical_surface_art import the four source-hash-verified original PNGs from assets/production_art. `surface` depends on physical_surface_art and prepares M_ConcreteDetailV1, M_SteelDetailV1 and M_ConsoleHousingV1. The steel material is preferred only on opted-in static profiled Iron environment batches and direct Iron Annex3Structure; moving objects and cue finishes keep earlier bindings. Use `-Module title_production_art,surface` for selective art iteration (no launch). Old title and material packages are retained; new preferred runtime bindings use versioned paths rather than overwriting an existing artist asset. See docs/PRODUCTION_ART_REPLACEMENT.md. Existing earlier counts describe the original modularisation snapshot, not the current closure. Source-only; actual UE package import is not verified.

`production_mesh` depends on `surface` and `physical_surface_art`, imports six original versioned OBJ sources (two console shells, shutter fold, low cover, cargo case and lamp tray) into /Game/Foundry, checks centred min/max within 0.25 cm and one material slot, and leaves old greybox assets intact. Use `-Module production_mesh` for selective preparation. See docs/PRODUCTION_ART_REPLACEMENT.md for actual visual-only binding and native acceptance.
