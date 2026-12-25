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

## Evidence boundary
Portable tests are not Unreal compilation or gameplay verification. No successful integrated Windows build is recorded. Preserve Content and Saved when changing engine versions. Windows is the only current packaging path. Steam Deck is secondary; PS5/Xbox Series X/S are prospective and Switch 2 is stretch only. Console targets require authorised SDKs and devkit testing. Original Switch, Android and iOS are excluded. See [platform policy](PLATFORM_POLICY.md). Performance presets and native asset quality still need testing.
