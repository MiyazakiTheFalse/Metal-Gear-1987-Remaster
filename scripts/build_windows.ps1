# Windows package builder: requires Windows, UE5.9 (primary), VS C++ and Rust MSVC.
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
& python (Join-Path $Repo 'tools\validate_ventilation_layout.py')
if ($LASTEXITCODE -ne 0) { throw 'Ventilation layout regression failed' }
& python (Join-Path $Repo 'tools\validate_exterior_layout.py')
if ($LASTEXITCODE -ne 0) { throw 'Exterior layout regression failed' }
& python (Join-Path $Repo 'tools\validate_bell_house.py')
if ($LASTEXITCODE -ne 0) { throw 'Bell House layout regression failed' }
& python (Join-Path $Repo 'tools\validate_remake_backlog.py')
if ($LASTEXITCODE -ne 0) { throw 'Remake delivery tracker validation failed' }
& python (Join-Path $Repo 'tools\run_portable_cpp_tests.py')
if ($LASTEXITCODE -ne 0) { throw 'Portable C++ gameplay tests failed' }
Write-Host 'Testing and building explicit Windows x64 Rust gameplay core...'
& (Join-Path $Repo 'scripts\build_rust_windows.ps1') -RunTests
# One native content path for both editor test and packaging.
& (Join-Path $Repo 'scripts\prepare_content.ps1') -UnrealRoot $UnrealRoot -SkipRustBuild
Write-Host 'Cooking, staging and packaging Unreal...'
$UatArgs = @('BuildCookRun', "-project=$Project", '-noP4', '-platform=Win64', '-clientconfig=Development', '-build', '-cook', '-CookAll', '-map=/Game/Maps/OuterHeavenTest', '-stage', '-pak', '-archive', '-prereqs', "-archivedirectory=$ArchiveDirectory")
& $UAT @UatArgs
if ($LASTEXITCODE -ne 0) { throw "Unreal packaging failed: $LASTEXITCODE" }
Write-Host "Build archive: $ArchiveDirectory. Smoke-test before sharing."
