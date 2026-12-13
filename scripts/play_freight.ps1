[CmdletBinding()]
param([string]$EngineRoot = $env:UE_ROOT)
$ErrorActionPreference = 'Stop'
if (-not $EngineRoot) { $EngineRoot = 'C:\Program Files\Epic Games\UE_5.7' }
$project = (Resolve-Path (Join-Path $PSScriptRoot '..\unreal\MGRemaster\MGRemaster.uproject')).Path
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
foreach ($file in @($build, $editor)) {
    if (-not (Test-Path -LiteralPath $file)) { throw "Missing UE 5.7 tool at $file. Supply -EngineRoot." }
}
& $build MGRemasterEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Editor build failed ($LASTEXITCODE)" }
& $editor $project '/Engine/Maps/Entry?game=/Script/MGRemaster.FreightMode' -game -log
