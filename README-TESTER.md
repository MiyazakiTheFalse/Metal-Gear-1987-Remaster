# Metal Gear — Windows tester quick start

## Prerequisites
- Unreal Engine 5.9 installed (including UnrealBuildTool).
- Visual Studio 2022 17.14+ or 2026 (recommended), Desktop development with C++, MSVC 14.38+ (14.50 recommended), Windows SDK 10.0.22621.0+ (10.0.26100.0 recommended). VS 2026 18.10+ users should install the v14.50 LTSC toolset.
- Python 3, Rust MSVC (cargo and rustup), available on PATH.
- Complete checkout of the main branch, including any Git LFS assets.

## Build and play
Double-click **Launch-MetalGear.cmd** in the repository root. The launcher detects the engine, initializes the compiler environment, builds Rust and Unreal, validates native content and opens the test map.

For a build/content preflight without launching, run from Command Prompt:
```bat
Launch-MetalGear.cmd -NoLaunch
```
For prerequisite checks only:
```bat
Launch-MetalGear.cmd -CheckOnly
```
For a nonstandard engine location:
```bat
Launch-MetalGear.cmd -UnrealRoot "Z:\Programs\Epic Games\UE_5.9"
```

Headless startup smoke: `Launch-MetalGear.cmd -HeadlessSmoke`.

Epic requirements: https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes

## If anything fails
Send the complete console error and files in unreal/MGRemaster/Saved/Logs (especially EditorBuild-*.txt and Preflight-*.txt, if created), plus %LOCALAPPDATA%\UnrealBuildTool\Log.txt if available. Include the checkout revision and engine version. Do not delete Content or Saved to troubleshoot.

## Verification
Native UE5.9 compilation and gameplay are not yet certified. NoLaunch still runs native content preparation, which can open an unattended editor; it is not a fully headless gameplay test. Once launched, test movement, stealth, combat, mission progression and controller input. Report reproducible defects with screenshots and logs.

See [Build and Play](docs/BUILD_AND_PLAY.md) for developer details.

The packaged game defaults to OuterHeavenTest. Always run native content preparation before standalone game startup or packaging; the Editor startup map remains Engine Entry for first-time preparation.
