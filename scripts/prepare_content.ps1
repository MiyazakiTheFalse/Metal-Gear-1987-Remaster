# Populate actual Unreal Content packages, then optionally open the test map.
[CmdletBinding()]
param(
 [Parameter(Mandatory=$true)][string]$UnrealRoot,
 [switch]$SkipRustBuild,
 [switch]$SkipEditorBuild,
 [string[]]$Module,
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
$PlanArgs = @((Join-Path $Repo 'tools\content_catalog.py'))
if ($Module) { $PlanArgs += @('--modules', ($Module -join ',')) }
if (!$Module -or $Launch) { $PlanArgs += '--require-complete' }
$PlanJson = & python @PlanArgs
if ($LASTEXITCODE -ne 0) { throw 'Invalid content dependency plan' }
$Plan = $PlanJson | ConvertFrom-Json
if (!$SkipRustBuild) {
 & (Join-Path $Repo 'scripts\build_rust_windows.ps1')
} else {
 $RustLib = Join-Path $Repo 'rust\target\x86_64-pc-windows-msvc\release\mg_legacy_core.lib'
 if (!(Test-Path -LiteralPath $RustLib -PathType Leaf)) { throw 'SkipRustBuild requires the explicit Windows x64 Rust library.' }
}
if ($Plan.modules.kind -contains 'mesh') {
 & python (Join-Path $Repo 'tools\validate_asset_dimensions.py')
 if ($LASTEXITCODE -ne 0) { throw 'Asset dimension validation failed' }
}
$Audio = @($Plan.required | Where-Object { $_.type -eq 'SoundWave' } | ForEach-Object { ($_.package -split '/')[-1] })
if ($Audio.Count -gt 0) {
 & python (Join-Path $Repo 'tools\generate_surveillance_audio.py') --names @Audio
 if ($LASTEXITCODE -ne 0) { throw 'WAV generation failed' }
}
if (!$SkipEditorBuild) {
 & $Build MGRemasterEditor Win64 Development "-Project=$Project" -WaitMutex
 if ($LASTEXITCODE -ne 0) { throw 'Unreal editor compilation failed. See %LOCALAPPDATA%\UnrealBuildTool\Log.txt or scripts/diagnose_editor_build.ps1.' }
} else {
 $EditorModule = Join-Path (Split-Path $Project) 'Binaries\Win64\UnrealEditor-MGRemaster.dll'
 if (!(Test-Path -LiteralPath $EditorModule -PathType Leaf)) { throw 'SkipEditorBuild requires the compiled editor module.' }
}
if (Test-Path $Stamp) { Remove-Item $Stamp }
$Script = Join-Path $Repo 'tools\prepare_unreal_content.py'
# Full editor mode is needed for LevelEditorSubsystem's map creation.
$Arguments = @(('"' + $Project + '"'), '-unattended', '-nop4', '-nosplash', '-NoSound', ('-ExecutePythonScript="' + $Script + '"'))
$PreviousModules = $env:MG_CONTENT_MODULES
try {
 $env:MG_CONTENT_MODULES = $Module -join ','
 $Proc = Start-Process -FilePath $Editor -ArgumentList $Arguments -Wait -PassThru
} finally {
 $env:MG_CONTENT_MODULES = $PreviousModules
}
if ($Proc.ExitCode -ne 0 -or !(Test-Path $Stamp)) { throw 'Native content preparation failed; check Unreal Saved/Logs.' }
$Result = Get-Content $Stamp -Raw | ConvertFrom-Json
$Expected = @($Plan.required)
if ($Result.validated.Count -ne $Expected.Count -or $Result.complete -ne $Plan.complete) { throw 'Incomplete native content preparation' }
foreach ($Row in $Expected) {
 $Record = @($Result.validated | Where-Object { $_.package -eq $Row.package -and $_.module -eq $Row.module })
 $File = Join-Path (Split-Path $Project) ('Content/' + $Row.package.Substring(6) + $Row.extension)
 if ($Record.Count -ne 1 -or !(Test-Path -LiteralPath $File -PathType Leaf)) { throw "Missing native package: $($Row.package)" }
 if ($Record[0].bytes -le 0 -or (Get-Item -LiteralPath $File).Length -ne $Record[0].bytes) { throw "Native package changed: $File" }
}
Write-Host "Validated $($Result.validated.Count) native Unreal packages."
if ($Launch) {
 Start-Process -FilePath $Editor -ArgumentList @(('"' + $Project + '"'), '/Game/Maps/OuterHeavenTest')
}
