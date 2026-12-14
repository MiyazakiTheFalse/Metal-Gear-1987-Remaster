# Populate actual Unreal Content packages, then optionally open the test map.
[CmdletBinding()]
param(
 [Parameter(Mandatory=$true)][string]$UnrealRoot,
 [switch]$SkipRustBuild,
 [switch]$Launch
)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$Editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$Build = Join-Path $UnrealRoot 'Engine\Build\BatchFiles\Build.bat'
$Stamp = Join-Path $Repo 'unreal\MGRemaster\Saved\ContentPreparation.json'
foreach ($File in @($Project,$Editor,$Build)) { if (!(Test-Path $File)) { throw "Missing: $File" } }
if (!(Get-Command python -ErrorAction SilentlyContinue)) { throw 'Python is required' }
if (!$SkipRustBuild) {
 if (!(Get-Command cargo -ErrorAction SilentlyContinue)) { throw 'Rust cargo is required' }
 & cargo build --release --manifest-path (Join-Path $Repo 'rust\Cargo.toml')
 if ($LASTEXITCODE -ne 0) { throw 'Rust build failed' }
}
& python (Join-Path $Repo 'tools\validate_asset_dimensions.py')
if ($LASTEXITCODE -ne 0) { throw 'Asset dimension validation failed' }
& python (Join-Path $Repo 'tools\generate_surveillance_audio.py')
if ($LASTEXITCODE -ne 0) { throw 'WAV generation failed' }
& $Build MGRemasterEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Unreal editor compilation failed' }
if (Test-Path $Stamp) { Remove-Item $Stamp }
$Script = Join-Path $Repo 'tools\prepare_unreal_content.py'
# Full editor mode is needed for LevelEditorSubsystem's map creation.
$Arguments = @(('"' + $Project + '"'), '-unattended', '-nop4', '-nosplash', '-NoSound', ('-ExecutePythonScript="' + $Script + '"'))
$Proc = Start-Process -FilePath $Editor -ArgumentList $Arguments -Wait -PassThru
if ($Proc.ExitCode -ne 0 -or !(Test-Path $Stamp)) { throw 'Native content preparation failed; check Unreal Saved/Logs.' }
$Result = Get-Content $Stamp -Raw | ConvertFrom-Json
$Expected = (Get-Content (Join-Path $Repo 'unreal\MGRemaster\Content\ContentManifest.json') -Raw | ConvertFrom-Json).required
if ($Result.validated.Count -ne $Expected.Count) { throw 'Incomplete native content preparation' }
Write-Host "Validated $($Result.validated.Count) native Unreal packages."
if ($Launch) {
 Start-Process -FilePath $Editor -ArgumentList @(('"' + $Project + '"'), '/Game/Maps/OuterHeavenTest')
}
