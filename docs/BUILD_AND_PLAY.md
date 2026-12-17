# Build and play — current campaign branch

Primary external build target: UE5.9, as recorded in MGRemaster.uproject and the external build audit. Earlier 5.7 references are historical. The integrated campaign is source-only until a real Windows Editor build and playtest pass.

## Windows workflow
Use a Visual Studio Developer PowerShell with Python, Rust MSVC and the Windows SDK available. From a current checkout of `development/card-continuity-source-gate` (PR #16; until merged):

```powershell
.\scripts\diagnose_editor_build.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9'
```

If successful:

```powershell
.\scripts\prepare_content.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9' -Launch
```

Then follow the [campaign acceptance matrix](CAMPAIGN_ACCEPTANCE.md) with keyboard and controller, starting from a clean profile and retaining the last working save. Record new failures in the [fix log](../data/fix_log.csv). Record revision, first failure, screenshot/log, save state and reproduction steps. Run packaging only after those checks:

```powershell
.\scripts\build_windows.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9'
```

The packaging script validates registries and portable C++ rules, tests/builds the explicit x86_64-pc-windows-msvc Rust library and prepares native content before cooking. Do not distribute the .uproject as a playable release. The diagnostic writes a timestamped UTF-8 text log and JSON report under `unreal/MGRemaster/Saved/Logs`. The report records the revision, engine, last attempted stage, exit code and first actionable diagnostic. It copies UBT's log only if produced by the current attempt. Send the JSON and full text logs (including the copied UBT log, if present) on failure. A successful editor build is not a gameplay or packaging pass.

## Evidence boundary
Portable tests are not Unreal compilation or gameplay verification. No successful integrated Windows build is recorded. Preserve Content and Saved when changing engine versions. Windows is the only current packaging path. Steam Deck is secondary; PS5/Xbox Series X/S are prospective and Switch 2 is stretch only. Console targets require authorised SDKs and devkit testing. Original Switch, Android and iOS are excluded. See [platform policy](PLATFORM_POLICY.md). Performance presets and native asset quality still need testing.

## Front end

Launch starts at title. Continue loads a recognised campaign checkpoint; New Game requires explicit selection and briefing deployment, with a verified byte backup if a save exists. Rescue Practice uses its own GrayFoxPracticeV1 slot, including the Transfer 047 round trip. F9 reloads the current slot (no deletion); F10 returns to title and discards unsaved progress. Game Over Exit returns to title. Test invalid/legacy/corrupt saves and backup failure before native acceptance.

New Game selects difficulty before briefing. Options at title adjusts camera sensitivity, invert Y, incoming hint prompts, radar assist, security music, incoming radio ring and interface/action cue volume (mute/25/50/75/100%); these persist in local user configuration, not the campaign. Existing saves default Normal. See Doctrine 018 for scope and native acceptance.

## Public native-input preflight

The public source gate now includes the full content dependency closure, asset dimensions, source reader synthetic checks and actual temporary synthesis/PCM validation of every required feedback cue. The diagnostic and content preparation entry points run the same native-input preflight before Rust/UBT or writing Unreal Content. No generated WAVs are retained by the tests. These checks cannot certify UE imports, UHT, linking, actual rendering or play. Exact-edition reader checks remain skipped without the private archive. Use the current PR revision and attach the diagnostic report plus complete console log; do not treat a source-gate result as a successful editor build.

Normal deployment pause: Escape / controller Menu. Resume or explicitly confirm Return to Title (unsaved progress discarded, checkpoint preserved). Codec remains optional and nonpausing; equipment selection remains slow-time. Native pause/input testing required.

Pause > Options provides the same operator preferences without leaving deployment; changes persist in user configuration. Escape/Menu goes back to the pause menu, not directly into gameplay from Options.
