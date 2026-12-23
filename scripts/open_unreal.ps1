[CmdletBinding()]
param([string]$UnrealRoot, [switch]$CheckOnly, [switch]$NoLaunch, [switch]$HeadlessSmoke, [switch]$Package)
$ErrorActionPreference = 'Stop'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'unreal\MGRemaster\MGRemaster.uproject'
$Version = (Get-Content -LiteralPath $Project -Raw | ConvertFrom-Json).EngineAssociation
$Candidates = @()
if ($UnrealRoot) { $Candidates += $UnrealRoot }
else {
 if ($env:UE_ROOT) { $Candidates += $env:UE_ROOT }
 $Manifest = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
 if (Test-Path -LiteralPath $Manifest) {
  $Candidates += @((Get-Content -LiteralPath $Manifest -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -eq "UE_$Version" } | ForEach-Object { $_.InstallLocation })
 }
 $Candidates += (Join-Path $env:ProgramFiles "Epic Games\UE_$Version")
}
$Engine = $null
foreach ($Candidate in $Candidates) {
 if (!$Candidate) { continue }
 $Metadata = Join-Path $Candidate 'Engine\Build\Build.version'
 if (!(Test-Path -LiteralPath $Metadata)) { continue }
 $Info = Get-Content -LiteralPath $Metadata -Raw | ConvertFrom-Json
 if ("$($Info.MajorVersion).$($Info.MinorVersion)" -ne $Version) { continue }
 if ((Test-Path (Join-Path $Candidate 'Engine\Build\BatchFiles\Build.bat')) -and (Test-Path (Join-Path $Candidate 'Engine\Binaries\Win64\UnrealEditor.exe')) -and (Test-Path (Join-Path $Candidate 'Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll'))) { $Engine = $Candidate; break }
}
if (!$Engine) { throw "Complete Unreal Engine $Version installation not found. Install the matching engine or pass -UnrealRoot with its location." }
Write-Host "Engine and UnrealBuildTool: $Engine"
foreach ($Command in @('python','cargo','rustup')) {
 if (!(Get-Command $Command -ErrorAction SilentlyContinue)) { throw "Missing prerequisite: $Command. Install Python 3 and Rust MSVC, then reopen PowerShell." }
}
$VsWhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (!(Test-Path $VsWhere)) { throw 'Install Visual Studio with Desktop development with C++ and Windows SDK.' }
$VS = & $VsWhere -latest -version '[17.14,)' -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$VS) { throw 'Visual Studio x64 C++ tools not found.' }
Write-Host "Visual Studio: $VS"
$VsDev = Join-Path $VS 'Common7\Tools\Launch-VsDevShell.ps1'
if (!(Test-Path -LiteralPath $VsDev)) { throw 'Visual Studio developer shell is missing.' }
& $VsDev -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) { throw 'MSVC compiler unavailable after developer shell setup.' }
if (!$env:WindowsSdkDir -or !$env:WindowsSDKVersion) { throw 'Windows SDK unavailable in developer shell.' }
$SdkVersion = [version]($env:WindowsSDKVersion.TrimEnd('\'))
if ($SdkVersion -lt [version]'10.0.22621.0') { throw "UE5.9 requires Windows SDK 10.0.22621.0 or newer; found $SdkVersion." }
if (!$env:VCToolsVersion -or ([version]$env:VCToolsVersion.TrimEnd('\')) -lt [version]'14.38') { throw 'UE5.9 requires MSVC 14.38 or newer.' }
Write-Host "SDK: $SdkVersion; MSVC: $env:VCToolsVersion"
if ($CheckOnly) { Write-Host 'Basic prerequisites found; compilation and content are not yet verified.'; return }
& rustup target add x86_64-pc-windows-msvc
if ($LASTEXITCODE -ne 0) { throw 'Rust target installation failed.' }
$Logs = Join-Path $Repo 'unreal\MGRemaster\Saved\Logs'
New-Item -ItemType Directory -Force -Path $Logs | Out-Null
$Log = Join-Path $Logs ("Preflight-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + ".txt")
Start-Transcript -Path $Log
try {
 & (Join-Path $PSScriptRoot 'verify_checkout.ps1')
 & (Join-Path $PSScriptRoot 'verify_sdk.ps1') -UnrealRoot $Engine
 & python -m unittest discover -s (Join-Path $Repo 'tools') -p 'test_*.py'
 if ($LASTEXITCODE -ne 0) { throw 'Source contract tests failed.' }
 & (Join-Path $PSScriptRoot 'build_rust_windows.ps1') -RunTests
 & (Join-Path $PSScriptRoot 'diagnose_editor_build.ps1') -UnrealRoot $Engine -SkipRustBuild
 if ($LASTEXITCODE -ne 0) { throw "Editor build failed: $LASTEXITCODE" }
 & (Join-Path $PSScriptRoot 'prepare_content.ps1') -UnrealRoot $Engine -SkipRustBuild -SkipEditorBuild -Launch:(!$NoLaunch -and !$HeadlessSmoke -and !$Package)
 if ($HeadlessSmoke -or $Package) {
  & (Join-Path $PSScriptRoot 'headless_smoke.ps1') -UnrealRoot $Engine
  & (Join-Path $PSScriptRoot 'native_automation.ps1') -UnrealRoot $Engine
 }
 if ($Package) {
  & (Join-Path $PSScriptRoot 'build_windows.ps1') -UnrealRoot $Engine
 }
} catch {
 try { & (Join-Path $PSScriptRoot 'archive_diagnostics.ps1') } catch { Write-Warning "Diagnostic archive failed: $_" }
 throw
} finally {
 Stop-Transcript
 Write-Host "Preflight report: $Log"
}
