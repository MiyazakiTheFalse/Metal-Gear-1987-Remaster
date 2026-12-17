# UE5.9 first external build — compatibility audit
User-supplied test ran UnrealBuildTool MGRemasterEditor Win64 Development from UE_5.9 on revision 2802a83ecc41ea94da3e2b6101c594fec3bfa83b. The excerpt reports V5 build settings, Unreal5_4 include order and exit 6, but does not include the first fatal diagnostic. Exit 6 is not a root cause. The tested revision predates current integrated campaign work. Do not claim that the original fatal error has been diagnosed or fixed.

## Changes
- Both game and editor targets select V8/Unreal5_9 for UE5.9, V7/Unreal5_8 for 5.8, V6/Unreal5_7 for 5.7 (UBT engine-version preprocessor branches), retaining the legacy baseline for older toolchains. Keep warning checks and inline/FP defaults from the engine, rather than suppressing warnings or overriding the shared build environment. Project association is now 5.9. Native assets written by a newer engine may not load in an older engine; preserve existing copies. Only 5.9 is the primary next-test target; older source branches are not certified.
- Explicit StaticMesh and DamageType includes eliminate dependence on incidental include order in guard/player/actor code. Guard movement min uses matching double operands. No tuning changes intended.
- Win64 Rust builds now explicitly target x86_64-pc-windows-msvc and verify the .lib. The existing Build.cs recognises the explicit target path and declares the standard Windows import libraries used by Rust std; retain the legacy library lookup and source fallback for direct IDE builds. Actual MSVC linking remains untested. The same Rust build script is used by editor preparation, diagnostic build and Windows packaging.
- Fixed a regression-test error: repeated boss credits were attempted in the same recovery phase rather than in successive cycles. Fixed GCC misleading-indentation diagnostic without changing AI.
- Added a standalone C++20 regression runner, usable with GCC/Clang or cl in a VS Developer PowerShell. No engine install needed for these pure rule tests.
- No content package paths, progression flags, save schema, boss rules, actor geometry, character assets or input mappings removed. No original engine binaries or native assets fabricated.

## Executed source verification
The four repository C++ tests (annex/wardrobe, combat, boss roster and Snake performance) were reconstructed locally from fetched GitHub source. All ten input file Git blob hashes match the repository: six headers (25e609f8, 790ecc8e, 3962228b, f59e7928, 3fe3cea8, 2ab135ce) and four tests (4289f80a, de1d0ea0, b62a8e5c, c50cc19d). All four compile and execute under both GCC and Clang, C++20, -Wall -Wextra -Werror -pedantic. Boss and combat timings exercised at 30/60/120 Hz. The four modular content catalog Python tests also passed using the previous hash-matched local sources; manifest/runner unchanged in this audit. This checks portable rules, not Unreal Header Tool, UBT C# compilation, Windows linker, Rust on Windows, generated assets or runtime game behaviour.

## Next external test
Use the current campaign branch, not the old Tideworks archive. With UE5.9, VS C++ build tools and Rust MSVC installed, run:
```powershell
.\scripts\diagnose_editor_build.ps1 -UnrealRoot 'Z:\Programs\Epic Games\UE_5.9'
```
If successful, run prepare_content.ps1 with the same root and -Launch. If unsuccessful, retain Saved/Logs/EditorBuild-*.txt and %LOCALAPPDATA%/UnrealBuildTool/Log.txt. Fix the earliest fatal error with its exact source location before further speculative migration. If building from an already converted local project, back up Content/Saved before switching engine versions. No need to delete assets or saves.

References: Epic UBT target reference https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-build-tool-target-reference ; Rust static library linkage https://doc.rust-lang.org/reference/linkage.html ; user-supplied UE5.9 upgrade log. 

## Native diagnostic follow-up

The revised diagnostic separates preflight, Rust and UBT stages, preserves a UTF-8 console transcript, copies only a fresh UBT log and writes a machine-readable report. The parser is covered by synthetic diagnostic tests (not a native build). Windows packaging now invokes the same public source gate as CI in addition to the existing full Python test discovery. The original fatal diagnostic is still unknown; FIX-001 remains blocked until a current Windows run is supplied.

### Native input readiness — source-only follow-on

The shared public gate now exercises full content catalog/geometry checks, literal feedback package paths, actual generated PCM for every required SoundWave, required OBJ inputs and synthetic J2ME readers. Both editor diagnosis and content preparation invoke native-input preflight before Rust/UBT or editor mutation. The preflight uses a temporary output directory; it does not overwrite artist assets or existing generated audio. This catches source-input errors, not Unreal API compatibility. The private archive and complete current Win64 log were not available. FIX-001/003 stay blocked.

### Revision-specific native handoff
PR #27 passed source CI (50130321638); native evidence remains absent. The diagnostic accepts an optional full `-ExpectedRevision` and rejects a mismatch or dirty/unknown tree before invoking the engine. The JSON parser reports exact revision, expected revision, tree status and `baseline_build_candidate` only for a matching clean UE5.9 successful UBT attempt. Ordinary exploratory diagnostics remain available without a pin. The build guide no longer points to the obsolete PR #16. Synthetic tests exercise the candidate gate; no Windows build was performed.
