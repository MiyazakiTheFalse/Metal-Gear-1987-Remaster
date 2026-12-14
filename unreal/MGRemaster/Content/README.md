# MGRemaster Unreal Content

This directory is the project /Game mount. Run from the repository root on a Windows UE5.7 machine:

```powershell
.\scripts\prepare_content.ps1 -UnrealRoot 'C:\Program Files\Epic Games\UE_5.7' -Launch
```

The script compiles the project, produces original WAV inputs, imports the required 24 sound waves and six existing mesh modules, creates the Foundry material and a native OuterHeavenTest map, validates the actual files and asset classes (32 native packages), then opens that map in the editor. Press Play to run the current prison / Tideworks / annex slice. Existing valid assets are preserved. The test map is a blank native launch shell: the existing GameMode constructs the level and actors at runtime. Engine Entry remains the default to preserve existing transfer and checkpoint travel. Native .uasset/.umap files are created on the UE host; this repository commit is not a claim that they have already been generated. Final character rigs, authored cinematics, VO and the remaining boss arenas are not delivered by this process.
