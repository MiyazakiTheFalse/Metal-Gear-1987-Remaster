# Windows package builder: requires Windows, UE5.7, VS C++ and Rust MSVC.
# Does not use paid GitHub CI. Produces a locally archived test build.
[CmdletBinding()]
param(
  [Parameter(Mandatory=$true)][string]$UnrealRoot,
  [string]$ArchiveDirectory = ''
)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$Manifest = Join-Path $Repo 'rust\Cargo.toml'
$UAT = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\RunUAT.bat'
if (-not (Test-Path $UAT)) { throw "Unreal AutomationTool not found: $UAT" }
if (-not (Get-Command cargo -ErrorAction SilentlyContinue)) { throw 'Rust cargo is missing from PATH' }
if (-not (Test-Path $Project)) { throw "Unreal project not found: $Project" }
if ([string]::IsNullOrWhiteSpace($ArchiveDirectory)) { $ArchiveDirectory = Join-Path $Repo 'dist\Windows' }
New-Item -ItemType Directory -Force -Path $ArchiveDirectory | Out-Null
# Game-wide Doctrine 004: refuse packaging of unregistered/incomplete beat contracts.
if (-not (Get-Command python -ErrorAction SilentlyContinue)) { throw 'Python is required for source/beat-contract checks' }
Write-Host 'Validating source and integrated experience contracts...'
& python -m unittest discover -s (Join-Path $Repo 'tools') -p 'test_*.py'
if ($LASTEXITCODE -ne 0) { throw "Source contract tests failed: $LASTEXITCODE" }
& python (Join-Path $Repo 'tools\validate_beat_contracts.py')
if ($LASTEXITCODE -ne 0) { throw "Beat contract validation failed: $LASTEXITCODE" }
& python (Join-Path $Repo 'tools\validate_area_contracts.py')
if ($LASTEXITCODE -ne 0) { throw "Area contract validation failed: $LASTEXITCODE" }
& python (Join-Path $Repo 'tools\validate_design_register.py')
if ($LASTEXITCODE -ne 0) { throw 'Design register validation failed' }
& python (Join-Path $Repo 'tools\validate_campaign_balance.py')
if ($LASTEXITCODE -ne 0) { throw 'Campaign dependency or reverse portal validation failed' }
& cargo test --manifest-path $Manifest
if ($LASTEXITCODE -ne 0) { throw 'Rust tests failed' }
Write-Host 'Building Rust gameplay core...'
& cargo build --release --manifest-path $Manifest
if ($LASTEXITCODE -ne 0) { throw "Rust build failed: $LASTEXITCODE" }
# Generate the small vertex colour material on a clean checkout. Keep any
# existing artist-authored replacement. The runtime has a flat-colour fallback.
$Surface = Join-Path $Repo 'unreal\MGRemaster\Content\Foundry\M_FieldSurface.uasset'
if (-not (Test-Path $Surface)) {
    $Editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    $Build = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\Build.bat'
    $MaterialScript = Join-Path $Repo 'tools\build_field_material.py'
    if ((Test-Path $Editor) -and (Test-Path $Build)) {
        & $Build MGRemasterEditor Win64 Development "-Project=$Project" -WaitMutex
        if ($LASTEXITCODE -eq 0) {
            & $Editor $Project -run=pythonscript "-script=$MaterialScript" -unattended -nop4 -NullRHI
        }
    }
    if (-not (Test-Path $Surface)) {
        Write-Warning 'Field material unavailable. Packaging with flat-colour fallback.'
    }
}
# Original audio cues are generated and imported on the build host.
& python (Join-Path $Repo 'tools\generate_surveillance_audio.py')
if ($LASTEXITCODE -ne 0) { throw 'Feedback WAV generation failed' }
$Editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Build = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\Build.bat'
& $Build MGRemasterEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Editor compilation failed' }
$AudioScript = Join-Path $Repo 'tools\import_surveillance_audio.py'
& $Editor $Project -run=pythonscript "-script=$AudioScript" -unattended -nop4 -NullRHI
if ($LASTEXITCODE -ne 0) { throw 'Feedback import failed' }
foreach ($Cue in @('camera_warn','camera_alarm','camera_jam','boss_aim','boss_strike','boss_recover','boss_wide_aim','boss_wide_strike','boss_search','boss_reposition','boss_hit','boss_defeat')) {
    if (-not (Test-Path (Join-Path $Repo "unreal\MGRemaster\Content\Feedback\$Cue.uasset"))) {
        throw "Required audiovisual asset missing: $Cue"
    }
}
Write-Host 'Cooking, staging and packaging Unreal...'
$UatArgs = @('BuildCookRun', "-project=$Project", '-noP4', '-platform=Win64', '-clientconfig=Development', '-build', '-cook', '-stage', '-pak', '-archive', '-prereqs', "-archivedirectory=$ArchiveDirectory")
& $UAT @UatArgs
if ($LASTEXITCODE -ne 0) { throw "Unreal packaging failed: $LASTEXITCODE" }
Write-Host "Build archive: $ArchiveDirectory. Smoke-test before sharing."
