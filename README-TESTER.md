# Metal Gear — Windows tester quick start

## Prerequisites
- Unreal Engine 5.9 installed (including UnrealBuildTool).
- Visual Studio with Desktop development with C++ and Windows SDK.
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

## If anything fails
Send the complete console error and files in unreal/MGRemaster/Saved/Logs (especially EditorBuild-*.txt and Preflight-*.txt, if created), plus %LOCALAPPDATA%\UnrealBuildTool\Log.txt if available. Include the checkout revision and engine version. Do not delete Content or Saved to troubleshoot.

## Verification
Native UE5.9 compilation and gameplay are not yet certified. NoLaunch still runs native content preparation, which can open an unattended editor; it is not a fully headless gameplay test. Once launched, test movement, stealth, combat, mission progression and controller input. Report reproducible defects with screenshots and logs.

See [Build and Play](docs/BUILD_AND_PLAY.md) for developer details.
