# Build and play — current campaign branch

Primary external build target: UE5.9, as recorded in MGRemaster.uproject and the external build audit. Earlier 5.7 references are historical. The integrated campaign is source-only until a real Windows Editor build and playtest pass.

## Windows workflow
Use a Visual Studio Developer PowerShell with Python, Rust MSVC and the Windows SDK available. From a current checkout of campaign/outer-heaven-continuation:

```powershell
.\scripts\diagnose_editor_build.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9'
```

If successful:

```powershell
.\scripts\prepare_content.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9' -Launch
```

Then play the opening, capture, prison, annex, utility wing and roof staging with keyboard and controller. Record revision, first failure, screenshot/log, save state and reproduction steps. Run packaging only after those checks:

```powershell
.\scripts\build_windows.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9'
```

The packaging script validates registries and portable C++ rules, tests/builds the explicit x86_64-pc-windows-msvc Rust library and prepares native content before cooking. Do not distribute the .uproject as a playable release. The diagnostic log includes revision, engine metadata and Rust prebuild output; send the complete log if blocked.

## Source GLB integrity (no Editor needed)
Run from the repository root before native content preparation:

```bash
python unreal/MGRemaster/Content/Python/glb_integrity.py
```

The strict audit returns exit code 1 if any discovered source is invalid. To
collect a machine-readable report without blocking other diagnostics, pass
`--report-only`. It reports file hashes, declared and actual lengths, chunk
and embedded-buffer checks, and the known malformed-base64 signature where
detected. It does not change source files. Pass `--directory` to audit an
alternate directory of user-owned embedded GLBs.

The Editor importer uses the same checks and records the result in
`Saved/RecoveredCharacterImport.json`. Only a verified trailing NUL JSON
padding correction is written to `Saved/RecoveredGLB`; BIN bytes and source
files remain unchanged. An encoding reversal that restores a header but
leaves unexplained extra bytes is diagnostic only, not a valid repair.
For the ten historical malformed sources, the second defect was confirmed:
literal `undefined` represented `/` and literal `NaN` represented `//` in
the stored base64. Both reversals restore the declared GLB size. The recovery
tool independently checks the original shared animation/skin block against
multiple intact source files, validates numeric accessors and skin indices
and weights, and writes separate copies without inventing any mesh data.
The tracked repairs and their hashes are recorded in
`data/character_glb_recovery.json`.

```bash
python -m unittest discover -s tools -p "test_character_glb_payload.py"
# For a separate checkout containing the historical damaged sources only:
python tools/repair_legacy_glb_encoding.py --output SavedGLBRecovery
```

The recovery command deliberately refuses unexplained damage, mismatched
motion/skin data, or an existing output directory. Run normal content
preparation after pulling the repaired sources so missing native packages
can be imported. Neither a structural/numeric pass nor a native package
inventory verifies animation, material/shader appearance or runtime selection.

## Provisional character gait and material verification
Character preparation now reports optional `generated_crouch_gaits` and
`material_report.repair_status` in `Saved/RecoveredCharacterImport.json`.
The existing crouch and crouch-aim clips remain unchanged. Separate native
gaits use the existing crouched pose, solve alternating two-bone foot
contacts, and scale cadence with actual locomotion speed. The generated
clips have no extracted root motion. If either generation fails, the
runtime retains its original pose and logs the missing gait; do not mistake
that fallback for working crouch locomotion.

After preparing content, verify both generated clips play in the Animation
Editor and confirm idle, forward crouched movement, stopping, aim toggling
while moving, standing again, and prone transitions in PIE. Inspect whether
feet remain planted during stance, the knees bend naturally, the skeleton
stays grounded and the capsule does not move vertically unexpectedly.
Single-node stance transitions and directional aiming/strafe animation
remain provisional. The geometry tests do not certify imported native
bone transforms, compression or visual quality.

The vertex-colour material uses the colour data already in the supplied
GLBs, not invented texture maps. It only replaces the known imported
single-material assignment when all source primitives have colours and
the native mesh reports vertex colours. Existing custom material
assignments are preserved. Missing vertex colours are reported rather
than silently reimporting or replacing native meshes. Confirm the
rendered colour and shader quality under the actual scene lighting.

## Evidence boundary
Portable tests are not Unreal compilation or gameplay verification. No successful integrated Windows build is recorded. Preserve Content and Saved when changing engine versions. Windows is the only current packaging path. Steam Deck is secondary; PS5/Xbox Series X/S are prospective and Switch 2 is stretch only. Console targets require authorised SDKs and devkit testing. Original Switch, Android and iOS are excluded. See [platform policy](PLATFORM_POLICY.md). Performance presets and native asset quality still need testing.
