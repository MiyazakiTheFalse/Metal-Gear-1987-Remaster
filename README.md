# Metal Gear (1987) Remaster

> [The Foreman · Transfer 047](docs/FREIGHT.md) · Optional playable interlude at the completed rescue lift, pending Unreal verification. [Watch the 10-second Blender study](docs/art/Transfer-047.mp4)

> [Tideworks level review](docs/TIDEWORKS.md) · [Offline route test](docs/Tideworks.html) · [Foundry art pass and Blender previews](docs/FOUNDRY.md) · Original procedural characters and modular interiors. Unreal verification pending.

PC-first, console-oriented modern 3D remake of the supplied Connect2Media **J2ME Metal Gear v3.3.0** edition. The direction is free-camera MGS4/MGSV-style movement, stealth and aiming, while faithfully reconstructing the original game's locations and mission progression.

> **Current status: source-only vertical slice.** The first external UE5.9 compile failed (exit code 6); a successful engine compile or package has **not** been confirmed. There is no playable Windows .exe or Switch build yet. A UE-capable build host is needed to produce PC playtest packages; testers will not need the editor.

## Building 1 update

[The Bell House and the yard return](docs/B1_BELL_HOUSE.md) · [Two-floor route plan](docs/art/bell-house.svg). Through the first gate, follow the single stripe to the lift or take the centre stairs. Card 2 opens both ways to Transfer. The west office gives a reason to come back for supplies. Source and model tests passed. UE movement and playtesting remain open.

## Delivery tracker

[Remake delivery tracker](docs/REMAKE_TRACKER.md) tracks 46 work packages with dependencies and acceptance criteria. [Machine-readable backlog](data/remake_backlog.json). Current additions: optional unique prisoner rescues with class-linked caps and the unwanted transmitter. [Implementation and evidence](docs/RESCUE_AND_TRANSMITTER.md).

## Coastal approach

[Building 1 coastal supply road](docs/B1_COAST.md) extends the opening before the existing yard: two explorable lorries, shallow-water equipment choice, dry return and original splash cues. Existing Bell House and capture gates retained. Source tests only; native Unreal verification pending.

## Current continuous source route

[Scene implementation map](docs/CUTSCENE_IMPLEMENTATION.md) · [Shot and script bible](docs/CUTSCENE_BIBLE.md) · [Building 2 works](docs/B2_DRAINAGE.md)

The source route goes from the coast through capture, the cells, quay, annex, barracks, rooftop and courtyard to the desert and personnel inspection. From receiving, take the works lane or follow the drain grilles. Use the north lift with E/X, collect Card 5 in the roof store, then use the south lift to return to Door 05. Behind Door 05, descend to the basement. Either side of the pumps leads to Card 6. The north lift returns to 1F. The optional drain antenna restores Schneider downstairs. The second floor and impostor scene remain pending. The optional Transfer 047 begins with a second interaction at the quay lift. The [source audit](docs/J2ME_ROOM_AUDIT.md) distinguishes static evidence from provisional placement. UE 5.9 compilation and playtesting remain open.

Existing checkpoints resume. Press F10 twice within five seconds to back up the current checkpoint and start a fresh campaign. See [early route tests](docs/OPENING_TO_MACHINEGUN_KID.md).

## Implemented in source

- **Unreal Engine 5.9** C++ prototype chamber with three original service areas, three patrols, route controls, a freight lift and a district radar.
- Free third-person camera (mouse/right stick), camera-relative locomotion, sprint and crouch.
- Smooth over-shoulder aiming, aim strafing, shoulder swapping and prototype nonlethal stun shot.
- Guard patrol and awareness using **Rust** simulation over a native C ABI (sight, hearing, suspicion, alert).
- Original J2ME archive audit/extraction tool and synthetic tests; original content stays local.
- Four optional graphics presets, with Performance settings on first launch.

These features are unverified source implementation, not finished gameplay or production art.

## Repository

- `unreal/MGRemaster/` — UE 5.9 project, C++ character/camera, guard, game mode, HUD, video/input configuration.
- `rust/` — independent native perception, record reader and C ABI.
- `tools/` — licensed source archive inspection + local extraction, tests.
- `scripts/build_windows.ps1` — packaging entrypoint on a Windows UE5.9 build host.
- `docs/` — source audit, gameplay scope, graphics policy and build notes.

## Global production doctrine — binding

**Doctrine 000 — [How We Build](docs/DOCTRINE_000_HOW_WE_BUILD.md)** governs every other doctrine. Product quality is defined by the *method*: research and provenance, player-first intent, integrated execution, actual evidence, accessibility, source fidelity, performance and maintainability. Its [Doctrine 005 — Spatial Structure](docs/DOCTRINE_005_SPATIAL_STRUCTURE.md) companion binds topology and room rhythm to the same standards, with [area contracts](data/area_contracts.json). When requirements conflict, record an explicit decision and test the player's experience instead of allowing undocumented shortcuts.

[Doctrine 006 — Uniforms and placement bible](docs/DOCTRINE_006_UNIFORMS_AND_PLACEMENT.md) applies the six-question design gate to Snake's outfits, source progression, and the MGS-style item interface. Field fatigues, maintenance coveralls and the active blast suit are source prototypes. The mobile equipment check is documented in the [room audit](docs/J2ME_ROOM_AUDIT.md).

[Doctrine 007 — Game-wide design register and difficulty](docs/DOCTRINE_007_DESIGN_REGISTER_AND_DIFFICULTY.md) introduces the spreadsheet-compatible [design register](data/design_register.csv) and [Normal difficulty balance contracts](data/balance_contracts.csv). Their coverage is a seed; numerical targets are not verified game balance.

Every player-facing beat must be designed as **one synchronized audiovisual, interactive and temporal experience**, not mechanics first and cosmetic polish later. See [Doctrine 004](docs/DOCTRINE_004_INTEGRATED_EXPERIENCE.md) and the [beat registry](data/beat_contracts.json). Visual foreshadowing, spatial sound, inputs, timing, AI knowledge, durable state, interruptions and accessibility must agree; a polished asset is not proof of a finished beat. The registry begins with nine source/design-stage contracts and is not exhaustive. Local regression checks are required before packaging; Unreal playtesting is still outstanding.

## Local checks

```sh
python -m unittest discover -s tools -p 'test_*.py'
python tools/validate_beat_contracts.py
python tools/validate_area_contracts.py
python tools/run_portable_cpp_tests.py # from a C++ compiler-enabled shell
python tools/inspect_and_extract.py /path/to/Metal-Gear_J2ME_EN_v330.zip --output content
cd rust && cargo test && cargo build --release
```

## Populate Content and launch the editor test

On your UE5.9 Windows host, from the repository root:

```powershell
.\scripts\prepare_content.ps1 -UnrealRoot 'C:\Program Files\Epic Games\UE_5.9' -Launch
```

This imports and validates native `Content/` packages, opens `/Game/Maps/OuterHeavenTest` for Play-in-Editor, and preserves the runtime-generated map and existing art. See [Content instructions](unreal/MGRemaster/Content/README.md). The packaging script calls the same preparation step. Generated assets are prototype content; the actual editor execution has not been verified here. For independent asset iteration pass `-Module shoot_gunner_audio,player_audio` without `-Launch`; dependency-aware [content catalog](tools/content_catalog.py) preserves all native paths and requires full closure for launch/package.

## First UE5.9 compilation test
The first external compilation (revision 2802a83) ended with code 6 and V5/5.4 upgrade notices. The current branch now targets UE5.9 V8 and 5.9 include order (version-specific defaults for 5.7 and 5.8). The original compiler diagnostic was not supplied. See [compatibility audit](docs/UE59_BUILD_AUDIT.md); no successful engine compilation is claimed. Compile first with:

```powershell
.\scripts\diagnose_editor_build.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9'
```

## Windows packaging

On a Windows machine with UE5.9, Rust MSVC, Visual Studio C++:

```powershell
.\scripts\build_windows.ps1 -UnrealRoot 'C:\Program Files\Epic Games\UE_5.9'
```

The resulting `dist/Windows/` package must be smoke-tested before distribution. No UE-capable runner is currently connected; **no executable has been generated**.

The prison source prototype now includes a non-pausing, optional 1995-style transceiver with architectural dialogue from Kyle Schneider (120.79) and separate Big Boss guidance (120.85); C/Start opens it even when weapons are confiscated. The dialogue is remake-authored and currently displayed as text, not recorded VO. The early mission objective no longer gives away the wall. The prison's destructible mission walls intentionally **do not** trigger automatic cover: E/X breach interaction retains priority. Knocking is a sound-location distraction, not a direct player-position reveal. See [wall/knock implementation contract](docs/WALL_KNOCK_AND_BREACH_CONTRACT.md). No UE5.7 build validation or finished skeletal animations are claimed.

## Prototype controls

| Action | Keyboard/mouse | Gamepad |
|---|---|---|
| Move | WASD | Left stick |
| Camera | Mouse | Right stick |
| Aim | Hold RMB | Hold LT |
| Stun | LMB while aiming | RT while aiming |
| Sprint | Shift | Press left stick |
| Crouch | Ctrl | B/Circle |
| Wall cover | Move into full-height wall; V manual | Move into full-height wall |
| Knock (in cover) | F | A / face-bottom |
| Corner peek | Hold aim + slide towards wall end | Hold LT + move towards wall end |
| Breach mission wall | E (in reach, face wall) | X / face-left |
| Swap shoulder | Q (outside radio) | Press right stick (outside radio) |
| Optional transceiver | C to open/close; Q to tune | Start/left special to open/close; press right stick to tune |
| Graphics quality | F6 | Options menu pending |
| Select uniform (items) | Hold Tab; brackets/wheel; release | Hold LB; D-pad left/right; release |
| Change selected uniform out of sight | Y | Y / face-top |

## Event architecture — Doctrine 002

The [event doctrine](docs/DOCTRINE_002_EVENTS.md) governs how every rescue,
radio call, security trigger, hazard, objective and cinematic is authored.
The standalone [Rust event runtime](rust/src/mission_events.rs) now models
stable trigger IDs, atomic mission flags, once-only activations, presentation
cues and versioned mission snapshots. Five Rust unit tests are written,
but neither Rust nor Unreal has been compiled in this authoring environment.

The [event evidence ledger](data/event_ledger.json) records six event-family
candidates with sources and interruption rules. All are still marked
COMPARATIVE_PENDING_J2ME: original MSX2 documentation is not proof that
the supplied Connect2Media J2ME game shares the same exact event triggers.
Run `python tools/validate_event_ledger.py` and the associated unit tests
before promoting a candidate to verified. Event simulation is not yet
connected to Unreal Gameplay Tags, save games, AI StateTree or sequencers.

## Next checkpoints

1. Complete a real UE5 Windows compile/package test and fix any engine errors.
2. Build an install-free low-spec PC test package and distribute through GitHub Releases.
3. Upgrade animations, physical traversal, cover and CQC before claiming MGS4/MGSV-quality feel.
4. Compare the decoded J2ME rooms, events and equipment checks with mobile playback before committing the final route.
5. Introduce UI, saves, audio, advanced guard tactics, accessibility and console performance plans.

Windows PC leads; PS5 and Xbox Series X/S are prospective, Steam Deck secondary, Switch 2 stretch only. Android/iOS and original Switch are excluded. Browser route previews are design tools, not shipping platforms. Native campaign development is concentrated in draft PR #13 (`campaign/outer-heaven-continuation`); older branches are reference/integration inputs, not parallel campaign targets. See [platform policy](docs/PLATFORM_POLICY.md). GitHub Actions paid CI has not been configured.

## Asset proportions and source-of-truth ledger

The first six independently authored greybox OBJ modules live in assets/greybox,
with scale specifications in assets/asset_dimensions.json and original/later-game
source claims recorded in data/reference_ledger.json.

Run the dimension/provenance checks before every asset import:

    python tools/validate_asset_dimensions.py
    python -m unittest discover -s tools -p 'test_*.py'

On an Unreal-equipped workstation, enable the PythonScriptPlugin and run
unreal/MGRemaster/Python/import_greybox_assets.py from Unreal's Python console.
It imports the source OBJ models and rejects bounds that differ from the ledger by more
than 1 cm. Imported meshes do not constitute a completed level or a playable game.

See docs/ASSET_REFERENCE_AND_SCALING.md. The mobile screen uses a 30 × 24 tile stride. Physical scale for the Unreal layout still needs independent validation.

## Gray Fox prison rescue — source vertical slice

The first rescue scene has been authored as an Unreal 3D **greybox** and is now
the default generated mission scene. Its provisional geometry has two weakened
walls, a temporary Gray Fox proxy, a guarded escape lane, and contextual mission HUD.
Use E or the gamepad left-face button near a target to interact. F9 resets the
mission-specific save slot and reopens the current level. Capture confiscates the
prototype stun weapon; mission flags and checkpoint positions persist.

Rust now holds the ordered Gray Fox transition rules and a non-blocking pacing
model (experimental 28/75-second optional hint candidates, exploration-aware suppression, quiet narrative beat, escalating escape).
The Unreal scene has a reduced fallback state machine for iteration without Rust.
See [pacing doctrine](docs/DOCTRINE_003_PACING.md) and
[rescue implementation notes](docs/GRAY_FOX_RESCUE_IMPLEMENTATION.md).

**Still missing:** verified J2ME prison map and script, final Gray Fox/Snake
animations, real prison art, authentic scene audio, proper AI navigation/combat,
and compilation/playtesting on an Unreal-capable workstation. Source is not yet
a downloadable executable.

## Surveillance design gate
[Doctrine 008 — Surveillance, placement and counterplay](docs/DOCTRINE_008_SURVEILLANCE.md) is mandatory for camera placement, route fairness, audiovisual feedback, and original-edition provenance. No camera may be added without a placement contract and a resource-free route or a specifically verified original exception. Camera and item records are maintained in the design register; source-stage implementation is not playtest sign-off.

### Campaign-wide design and connectivity
The [campaign graph](data/campaign_graph.json), [balance model](data/campaign_balance.json), [current portal graph](data/current_portals.json), [return journey ledger](data/backtracking_contracts.json) and [Easter egg ledger](data/easter_eggs.csv) are the integrated design baseline. [Doctrine 019](docs/DOCTRINE_019_CAMPAIGN_BALANCE.md) binds pressure and available equipment to story progression; [Doctrine 021](docs/DOCTRINE_021_BACKTRACKING.md) requires purposeful, recoverable return routes. These do not claim exact J2ME topology. The equivalent JavaScript contract audit passed 416 enumerated coarse states; the Python preflight is authored and the Unreal build remains unverified. Transfer 047 now uses an explicit quay-return option preserving the Snake snapshot.
